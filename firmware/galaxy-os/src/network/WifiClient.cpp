#include "WifiClient.h"
#include "../locale/ProgramText.h"
#include "../system/BootDiagnostics.h"
#include <ESPmDNS.h>
#include "TcpRemoteService.h"
#include "WebReceiver.h"
#include "GalaxyWebRender.h"
#include "../display/RdsViewOptions.h"
#include <esp_app_desc.h>
#include <time.h>
#include <LittleFS.h>
#include "../storage/StorageDiscovery.h"
#include <freertos/task.h>
#include "NetworkWorkerCoordinator.h"
#include "../programmes/CwTrainer.h"
#include "../programmes/CwTrainerPage.h"

namespace {
constexpr char SETTINGS_NAMESPACE[] = "network";
constexpr char SETUP_AP_SSID[] = "GALAXY-OS-WEB";
constexpr int SETUP_AP_CHANNEL = 10;
constexpr int SETUP_AP_MAX_CLIENTS = 3;
const IPAddress SETUP_IP(10, 1, 1, 1);
const IPAddress SETUP_GATEWAY(10, 1, 1, 1);
const IPAddress SETUP_SUBNET(255, 255, 255, 0);

void applyWifiTransmitPower(WiFiEvent_t event) {
  (void)event;
  WiFi.setTxPower(WIFI_POWER_17dBm);
}

void registerWifiPowerEvents() {
  static bool registered = false;
  if (registered) return;
  WiFi.onEvent(applyWifiTransmitPower, ARDUINO_EVENT_WIFI_AP_START);
  WiFi.onEvent(applyWifiTransmitPower, ARDUINO_EVENT_WIFI_STA_START);
  registered = true;
}
}

void WifiClient::setWeatherService(WeatherService* service) {
  weatherService_ = service;
  BootDiagnostics::printf("[WEATHER] settings service attached=%s", weatherService_ ? "yes" : "no");
}

void WifiClient::setNetworkWorkerCoordinator(NetworkWorkerCoordinator* coordinator) {
  networkWorkers_ = coordinator;
  BootDiagnostics::printf("[WIFI] network worker coordinator attached=%s", networkWorkers_ ? "yes" : "no");
}

void WifiClient::setTcpRemoteService(TcpRemoteService* service) {
  tcpRemoteService_ = service;
}

bool WifiClient::stationEnabled() const {
  return mode_ == Mode::AP_CONNECT || mode_ == Mode::CONNECT || mode_ == Mode::SYNC_ONLY;
}

bool WifiClient::accessPointEnabled() const {
  return mode_ == Mode::AP_ONLY || mode_ == Mode::AP_CONNECT;
}

void WifiClient::begin() {
  BootDiagnostics::printf("[WIFI][BOOT] begin enter free_heap=%u max_block=%u", static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMaxAllocHeap()));
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  registerWifiPowerEvents();
  preferencesReady_ = preferences_.begin(SETTINGS_NAMESPACE, false, "settings");
  if (preferencesReady_) {
    loadNetworks();
    if(preferences_.getBytesLength("web_auth")==sizeof(login_))preferences_.getBytes("web_auth",&login_,sizeof(login_));
    login_.user[sizeof(login_.user)-1]=0;login_.password[sizeof(login_.password)-1]=0;
    wifiScanHidden_ = preferences_.getBool("wifiscanhidden", false);
    tcpRemoteEnabled_ = preferences_.getBool("tcpon", false);
    const uint8_t savedMode = preferences_.getUChar("wmode", static_cast<uint8_t>(Mode::AP_CONNECT));
    mode_ = savedMode <= static_cast<uint8_t>(Mode::SYNC_ONLY)
      ? static_cast<Mode>(savedMode) : Mode::AP_CONNECT;
    requestedMode_ = mode_;
    bootSavedModePending_ = preferences_.isKey("wmode") && mode_ != Mode::OFF;
  }
  if (preferencesReady_) {
    // Remove obsolete RSS/News settings left by older firmware versions.
    preferences_.remove("newson");
    preferences_.remove("nmin");
    for (uint8_t i = 1; i <= 4; ++i) {
      char key[8];
      snprintf(key, sizeof(key), "nurl%u", static_cast<unsigned>(i));
      preferences_.remove(key);
    }
  }
  // Keep setup/splash offline. An explicitly saved active mode is applied
  // after the radio screen opens; unsaved defaults remain on-demand.
  started_ = false;
  syncOnlyStartPending_ = mode_ == Mode::SYNC_ONLY;
  modeChangePending_ = false;
  apActive_ = false;
  BootDiagnostics::printf("[WIFI][BOOT] deferred; configured_mode=%u free_heap=%u",
    static_cast<unsigned>(mode_), static_cast<unsigned>(ESP.getFreeHeap()));
}

void WifiClient::suspend() {
  if (suspendPending_) return;
  if (modeChangePending_) return;
  suspendPending_ = true;
  if (mode_ == Mode::SYNC_ONLY) syncOnlyStartPending_ = false;
  if (networkWorkers_) networkWorkers_->requestStopAll();
  BootDiagnostics::write("[WIFI] suspend requested; waiting for network workers to retire");
}

void WifiClient::suspendAndWait() {
  // Decoder entry is still a synchronous compatibility boundary until the
  // main-sketch pending-decoder transaction is implemented.
  while (modeChangePending_) {
    update(false);
    vTaskDelay(pdMS_TO_TICKS(1));
  }
  suspend();
  while (suspendPending_) {
    update(false);
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

void WifiClient::finishSuspend() {
  if (!started_) {
    suspendPending_ = false;
    return;
  }
  scanner_.stop();
  connectCycleActive_ = false;
  attemptInProgress_ = false;
  if (tcpRemoteService_) tcpRemoteService_->stop();
  stopMdns();
  BootDiagnostics::write("[WIFI] suspend committed; stopping web server and radio");
  if (serverStarted_) {
    server_.stop();
    serverStarted_ = false;
  }
  WiFi.softAPdisconnect(false);
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_OFF);
  apActive_ = false;
  started_ = false;
  suspendPending_ = false;
  syncOnlyStartedMs_ = 0;
  syncOnlyConnectedAtMs_ = 0;
  lastStatus_ = WL_IDLE_STATUS;
}

bool WifiClient::ensureStarted() {
  if (modeChangePending_ || suspendPending_) return false;
  if (started_) return true;
  if (mode_ == Mode::SYNC_ONLY && !syncOnlyStartPending_) return false;
  // OFF is a runtime state, not a permanent veto: a feature that genuinely
  // requires networking may activate the saved/default network mode.
  if (mode_ == Mode::OFF) mode_ = Mode::AP_CONNECT;
  syncOnlyStartedMs_ = mode_ == Mode::SYNC_ONLY ? (millis() ? millis() : 1) : 0;
  syncOnlyConnectedAtMs_ = 0;
  BootDiagnostics::write("[WIFI] on-demand activation requested");
  applyMode();
  started_ = true;
  if (mode_ == Mode::SYNC_ONLY) syncOnlyStartPending_ = false;
  if (mode_ != Mode::SYNC_ONLY) startWebServer();
  return true;
}

void WifiClient::stopMdns() {
  if (mdnsStarted_) {
    MDNS.end();
    mdnsStarted_ = false;
  }
  mdnsRetryMs_ = 0;
}

void WifiClient::updateMdns() {
  const bool networkAvailable = started_ && mode_ != Mode::OFF &&
    mode_ != Mode::SYNC_ONLY && (apActive_ || WiFi.status() == WL_CONNECTED);
  if (!networkAvailable) {
    stopMdns();
    return;
  }
  if (mdnsStarted_) return;
  const uint32_t now = millis();
  if (mdnsRetryMs_ && now - mdnsRetryMs_ < 5000) return;
  mdnsRetryMs_ = now ? now : 1;
  if (MDNS.begin("galaxy-os")) {
    MDNS.addService("http", "tcp", 80);
    mdnsStarted_ = true;
    BootDiagnostics::write("[WIFI][MDNS] galaxy-os.local HTTP service started");
  } else {
    BootDiagnostics::write("[WIFI][MDNS] start failed; retry scheduled");
  }
}

void WifiClient::applyMode() {
  scanner_.stop();
  if (tcpRemoteService_) tcpRemoteService_->stop();
  stopMdns();
  connectCycleActive_ = false;
  attemptInProgress_ = false;
  syncOnlyConnectedAtMs_ = 0;
  WiFi.setAutoReconnect(false);
  WiFi.softAPdisconnect(false);
  WiFi.disconnect(false, false);
  apActive_ = false;
  if (mode_ == Mode::OFF) {
    WiFi.mode(WIFI_OFF);
    lastAttemptMs_ = millis();
    Serial.println("[WIFI] mode OFF: station and setup access point disabled");
    return;
  }
  if (accessPointEnabled() && stationEnabled()) WiFi.mode(WIFI_AP_STA);
  else if (accessPointEnabled()) WiFi.mode(WIFI_AP);
  else WiFi.mode(WIFI_STA);

  if (accessPointEnabled()) {
    // Keep Mini_OS's setup SSID while matching the reference AP network settings.
    apActive_ = WiFi.softAP(SETUP_AP_SSID, nullptr,
                            SETUP_AP_CHANNEL, false, SETUP_AP_MAX_CLIENTS);
    if (!apActive_) {
      BootDiagnostics::write("[WIFI][AP] softAP start failed");
    } else if (!WiFi.softAPConfig(SETUP_IP, SETUP_GATEWAY, SETUP_SUBNET)) {
      BootDiagnostics::write("[WIFI][AP] static IP configuration failed");
    }
  }
  if (stationEnabled()) connectNextNetwork();
  Serial.printf("[WIFI] mode=%u AP=%s STA=%s\\n",
    static_cast<unsigned>(mode_), apActive_ ? "ON" : "OFF",
    stationEnabled() ? "ON" : "OFF");
}

bool WifiClient::setTcpRemoteEnabled(bool enabled) {
  // Menu and web interface use the same persistent, explicitly chosen
  // opt-in. The existing update() still owns the listener lifecycle.
  if(!preferencesReady_ || preferences_.putBool("tcpon",enabled)!=sizeof(bool)) return false;
  tcpRemoteEnabled_=enabled;
  return true;
}

bool WifiClient::setMode(Mode mode) {
  if (suspendPending_ || modeChangePending_) return false;
  if (static_cast<uint8_t>(mode) > static_cast<uint8_t>(Mode::SYNC_ONLY)) return false;
  if (preferencesReady_ &&
      preferences_.putUChar("wmode", static_cast<uint8_t>(mode)) != sizeof(uint8_t)) return false;

  // Persist the request, but keep mode_ as the active hardware mode until
  // every network worker has been externally retired by the loop coordinator.
  requestedMode_ = mode;
  modeChangePending_ = true;
  syncOnlyStartPending_ = mode == Mode::SYNC_ONLY;
  if (networkWorkers_) networkWorkers_->requestStopAll();
  BootDiagnostics::printf("[WIFI] mode transition requested=%u active=%u",
    static_cast<unsigned>(requestedMode_), static_cast<unsigned>(mode_));
  return true;
}

String WifiClient::networkName() const {
  if (connected()) return WiFi.SSID();
  if (apActive_) return String(SETUP_AP_SSID);
  return String();
}

String WifiClient::ipAddress() const {
  if (connected()) return WiFi.localIP().toString();
  if (apActive_) return WiFi.softAPIP().toString();
  return String();
}

void WifiClient::loadNetworks() {
  for (uint8_t i = 0; i < NETWORK_COUNT; ++i) {
    char key[12];
    snprintf(key, sizeof(key), "ssid%u", static_cast<unsigned>(i + 1));
    String ssid = preferences_.getString(key, "");
    snprintf(key, sizeof(key), "pass%u", static_cast<unsigned>(i + 1));
    String password = preferences_.getString(key, "");
    ssid.toCharArray(ssid_[i], sizeof(ssid_[i]));
    password.toCharArray(password_[i], sizeof(password_[i]));
  }
}

bool WifiClient::saveNetworks() {
  if (!preferencesReady_) return false;
  bool ok = true;
  for (uint8_t i = 0; i < NETWORK_COUNT; ++i) {
    char key[12];
    snprintf(key, sizeof(key), "ssid%u", static_cast<unsigned>(i + 1));
    ok &= preferences_.putString(key, ssid_[i]) > 0 || ssid_[i][0] == '\0';
    snprintf(key, sizeof(key), "pass%u", static_cast<unsigned>(i + 1));
    ok &= preferences_.putString(key, password_[i]) > 0 || password_[i][0] == '\0';
  }
  return ok;
}


void WifiClient::startWebServer() {
  if (serverStarted_) return;
  BootDiagnostics::printf("[WIFI][WEB] preparing routes free_heap=%u", static_cast<unsigned>(ESP.getFreeHeap()));
  if (!routesRegistered_) {
    const char* headers[]={"Origin","Range"};
    server_.collectHeaders(headers,2);
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/config", HTTP_GET, [this]() { handleConfig(); });
    server_.on("/setconfig", HTTP_POST, [this]() { handleConfigSave(); });
    server_.on("/config/display", HTTP_POST,[this](){handleDisplayConfigSave();});
    server_.on("/splash.png", HTTP_GET,[this](){handleSplashPreview();});
    server_.on("/wifi/save", HTTP_POST, [this]() { if(webGuard(true))handleSave(); });
    server_.on("/wifi/status", HTTP_GET, [this]() { if(webGuard())handleStatus(); });
    server_.on("/weather/save", HTTP_POST, [this]() { if(webGuard(true))handleWeatherSave(); });
    server_.on("/rds.json",HTTP_GET,[this](){handleWebRds();});
    server_.on("/memories.json",HTTP_GET,[this](){handleWebMemories();});
    server_.on("/radio/tune-status.json",HTTP_GET,[this](){handleWebTuneStatus();});
    server_.on("/radio/tune",HTTP_POST,[this](){handleWebCommand(0);});
    server_.on("/radio/step",HTTP_POST,[this](){handleWebCommand(1);});
    server_.on("/radio/volume",HTTP_POST,[this](){handleWebCommand(2);});
    server_.on("/spectrum/start",HTTP_POST,[this](){handleWebSweep(true,true);});
    server_.on("/spectrum.json",HTTP_GET,[this](){handleWebSweep(true,false);});
    server_.on("/all-spectrum/start",HTTP_POST,[this](){handleWebSweep(false,true);});
    server_.on("/all-spectrum.json",HTTP_GET,[this](){handleWebSweep(false,false);});
    server_.on("/memory/data.json",HTTP_GET,[this](){handleMemoryData();});
    server_.on("/memory",HTTP_GET,[this](){handleWebSection("/memory");});
    server_.on("/memory",HTTP_POST,[this](){handleMemorySave();});
    server_.on("/radio/ft8-logs",HTTP_GET,[this](){handleFtxLogs(false);});
    server_.on("/radio/ft8-log",HTTP_GET,[this](){handleFtxLogs(true);});
    server_.on("/radio/diagnostics.log",HTTP_GET,[this](){if(webGuard())server_.send(404,"text/plain; charset=utf-8",GalaxyLocale::WebText::UsbOnly);});
    server_.on("/update",HTTP_GET,[this](){handleWebSection("/update");});
    server_.on("/patches",HTTP_GET,[this](){handleWebSection("/patches");});
    server_.on("/patches",HTTP_POST,[this](){handlePatchSave();});
    server_.on("/log",HTTP_GET,[this](){handleWebSection("/log");});
    // The local trainer endpoints share the existing synchronous main-loop server.
    // No routes start Wi-Fi, add a worker, or serve training data unless the user opened the page.
    server_.on("/morse/paddle.json", HTTP_GET, [this]() {
      if(!webGuard())return;
      server_.sendHeader("Cache-Control", "no-store");
      if(!cwTrainer_||!cwTrainer_->active()||!cwTrainerNetworkAvailable()){server_.send(404,"text/plain; charset=utf-8",GalaxyLocale::WebText::CwTrainerClosed);return;}
      if(!cwTrainer_->authenticated(server_.arg("key").c_str())){server_.send(403,"text/plain; charset=utf-8",GalaxyLocale::WebText::CwCodeRequired);return;}
      cwTrainer_->poll(millis());
      char json[48];snprintf(json,sizeof(json),"{\"connected\":true,\"event\":%u}",static_cast<unsigned>(cwTrainer_->take()));
      server_.send(200,"application/json",json);
    });
    server_.on("/morse/exit", HTTP_POST, [this]() {
      if(!webGuard(true))return;
      if(!cwTrainer_||!cwTrainer_->active()||!cwTrainerNetworkAvailable()){server_.send(404,"text/plain; charset=utf-8",GalaxyLocale::WebText::CwTrainerClosed);return;}
      if(!cwTrainer_->authenticated(server_.arg("key").c_str())){server_.send(403,"text/plain; charset=utf-8",GalaxyLocale::WebText::CwCodeRequired);return;}
      cwTrainer_->requestClose();server_.send(200,"text/plain; charset=utf-8",GalaxyLocale::WebText::CwTrainerClosed);
    });
    server_.on("/morse", HTTP_GET, [this]() {
      if(!webGuard())return;
      server_.sendHeader("Cache-Control","no-store");server_.sendHeader("Referrer-Policy","no-referrer");
      if(!cwTrainer_||!cwTrainer_->active()||!cwTrainerNetworkAvailable()){server_.send(404,"text/plain; charset=utf-8",GalaxyLocale::WebText::CwOpenOnDevice);return;}
      const char* page=cwTrainer_->authenticated(server_.arg("key").c_str())?pageMorseRemote:pageMorseLogin;
      server_.setContentLength(CONTENT_LENGTH_UNKNOWN);
      server_.send(200,"text/html; charset=utf-8","");
      GalaxyWeb::render(server_,page,{});
      server_.sendContent("",0);
    });
    server_.onNotFound([this]() { server_.send(404, "text/plain; charset=utf-8",GalaxyLocale::WebText::NotFound); });
    routesRegistered_ = true;
  }
  BootDiagnostics::write("[WIFI][WEB] calling WebServer.begin");
  server_.begin();
  serverStarted_ = true;
  BootDiagnostics::write("[WIFI][WEB] WebServer.begin returned");
}
String WifiClient::htmlEscape(const String& value) {
  String out;
  out.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value[i];
    if (c == '&') out += F("&amp;");
    else if (c == '<') out += F("&lt;");
    else if (c == '>') out += F("&gt;");
    else if (c == '"') out += F("&quot;");
    else if (c == '\'') out += F("&#39;");
    else out += c;
  }
  return out;
}

bool WifiClient::webGuard(bool write){
  if(login_.user[0]&&login_.password[0]&&!server_.authenticate(login_.user,login_.password)){
    server_.requestAuthentication(BASIC_AUTH,"Galaxy OS");return false;
  }
  if(write){
    String host=server_.hostHeader();host.toLowerCase();
    if(host.endsWith(":80"))host.remove(host.length()-3);
    const bool local=host=="galaxy-os.local"||host=="galaxyos.local"||
      (connected()&&host==WiFi.localIP().toString())||(apActive_&&host==WiFi.softAPIP().toString());
    const String origin=server_.header("Origin");
    if(!local||(origin.length()&&origin!=String("http://")+server_.hostHeader())){
      server_.send(403,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::LocalAddress)+"\"}");return false;
    }
  }
  return true;
}
void WifiClient::handleRoot(){
  if(!webGuard())return;
  if(!webReceiver_||!webReceiver_->radio()||!webReceiver_->radio()->isReady()){server_.sendHeader("Location","/config");server_.send(303);return;}
  if(!GalaxyWeb::start(server_,GalaxyWebPages::pageStatusTitle,"/"))return;
  const auto radio=webReceiver_->radio();
  const auto st=webReceiver_->snapshot();const bool fm=st.modulation==RadioModulation::FM;
  const uint32_t hz=webReceiver_->actualHz();
  const auto fmBounds=VfoRecord::fmBounds(radio->fmRegion());
  char timeText[64];snprintf(timeText,sizeof(timeText),"%s",GalaxyLocale::WebText::NotSynced);time_t now=time(nullptr);struct tm t{};
  if(now>1700000000&&localtime_r(&now,&t))strftime(timeText,sizeof(timeText),"%Y-%m-%d %H:%M:%S",&t);
  uint32_t adc=0;for(uint8_t n=0;n<10;++n)adc+=analogRead(4);
  const String volts=adc?String(adc/10.0f*1.702f/1000.f,2):String("--");
  GalaxyWeb::render(server_,GalaxyWebPages::pageStatus,{
    {"connection",connected()?GalaxyLocale::WebText::Connected:GalaxyLocale::WebText::LocalAp},
    {"navigation",GalaxyWeb::navigation("/"),true},
    {"led_frequency",GalaxyWeb::led(hz,fm),true},{"band",st.bandName},{"mode",WebReceiver::modeName(st.modulation)},
    {"stereo",fm&&st.stereo?"<SPAN CLASS=\"STEREO\">STEREO</SPAN>":"",true},
    {"frequency_hz",String(hz)},{"volume",String(radio->volume())},
    {"fm_min",String(fmBounds.low/1000.f,1)},{"fm_max",String(fmBounds.high/1000.f,1)},
    {"fm_min_hz",String(fmBounds.low*1000UL)},{"fm_max_hz",String(fmBounds.high*1000UL)},
    {"rssi",st.rssi<0?"—":String(st.rssi)},{"snr",st.snr<0?"—":String(st.snr)},
    {"battery",volts},{"time",timeText},{"ssid",networkName()},{"ip",ipAddress()},
    {"mac",WiFi.macAddress()},{"version",String(esp_app_get_description()->version)}
  });
  GalaxyWeb::flash(server_,GalaxyWeb::ledScript);
  GalaxyWeb::end(server_);
}
void WifiClient::handleConfig(){
  if(!webGuard()||!GalaxyWeb::start(server_,GalaxyWebPages::pageConfigTitle,"/config"))return;
  const auto* clock=webReceiver_?webReceiver_->clock():nullptr;
  const auto* display=webReceiver_?webReceiver_->display():nullptr;
  const uint8_t zone=clock?clock->localZoneCode():0,theme=display?display->themeIndex():0;
  char utc[64];snprintf(utc,sizeof(utc),"%s",GalaxyLocale::WebText::NotSynced);struct tm t{};
  if(clock&&clock->getUtc(t))strftime(utc,sizeof(utc),"%Y-%m-%d %H:%M:%S",&t);
  String zones,themes;zones.reserve(3400);themes.reserve(800);
  zones=String("<OPTION VALUE=\"0\"")+(zone==0?" SELECTED":"")+">"+GalaxyWeb::escape(GalaxyLocale::ProgramText::ZoneAutomatic)+"</OPTION>";
  for(const int8_t q:ClockZoneOptions::kFixedQuarters){
    const uint8_t code=q+ClockZoneOptions::kBias;const int n=q<0?-q:q;char option[112];
    snprintf(option,sizeof(option),"<OPTION VALUE=\"%u\" DATA-MINUTES=\"%d\"%s>UTC%s%d:%02d</OPTION>",static_cast<unsigned>(code),static_cast<int>(q)*15,code==zone?" SELECTED":"",q<0?"-":"+",n/4,n%4*15);
    zones+=option;
  }
  for(uint8_t n=0;n<ThemeManager::count();++n){
    themes+="<OPTION VALUE=\""+String(n)+"\""+(n==theme?" SELECTED":"")+">"+GalaxyWeb::escape(ThemeManager::at(n).name)+"</OPTION>";
  }
  GalaxyWeb::render(server_,GalaxyWebPages::pageConfig,{
    {"title",GalaxyWebPages::pageConfigTitle},{"navigation",GalaxyWeb::navigation("/config"),true},
    {"ssid1",ssid_[0]},{"ssid2",ssid_[1]},{"ssid3",ssid_[2]},
    {"username",login_.user},{"weather_postal",weatherService_?weatherService_->postalCode():String("")},
    {"weather_input_label",GalaxyLocale::ProgramText::WeatherInput},{"weather_input_help",GalaxyLocale::ProgramText::WeatherHelp},
    {"scan_hidden",wifiScanHidden_?"checked":""},{"tcp_on",tcpRemoteEnabled_?"checked":""},
    {"utc_time",utc},{"utc_options",zones,true},{"theme_options",themes,true},
    {"zone_label",GalaxyLocale::ProgramText::ZoneLabel},{"zone_browser_label",GalaxyLocale::ProgramText::ZoneBrowserLabel},
    {"zone_browser_button",GalaxyLocale::ProgramText::ZoneBrowserButton},{"zone_explanation",GalaxyLocale::ProgramText::ZoneHint},
    {"zone_browser_selected",GalaxyLocale::ProgramText::ZoneBrowserSelected},{"zone_browser_missing",GalaxyLocale::ProgramText::ZoneBrowserMissing},
    {"splash",webReceiver_&&webReceiver_->splashLength()?String("<IMG SRC=\"/splash.png\" ALT=\"")+GalaxyWeb::escape(GalaxyLocale::WebText::CurrentSplashAlt)+"\" STYLE=\"max-width:100%;height:auto;\">":String(GalaxyLocale::WebText::NoImage),true}
  });
  GalaxyWeb::render(server_,"<SECTION CLASS=\"STAT\"><SPAN CLASS=\"LABEL\">{{web:SetupWifi}}</SPAN><SPAN CLASS=\"VALUE\">GALAXY-OS-WEB · 10.1.1.1</SPAN><P><A HREF=\"http://galaxy-os.local\">galaxy-os.local</A></P><DIV ID=\"wifiState\">{{web:Loading}}</DIV></SECTION><SCRIPT>async function wifiState(){try{const r=await fetch('/wifi/status',{cache:'no-store'});const j=await r.json();document.getElementById('wifiState').textContent=j.connected?{{webjs:Router}}+j.ssid+' · '+j.sta_ip:(j.ap_active?{{webjs:SetupWifi}}+' · '+j.ap_ip:{{webjs:NotConnected}})}catch(_){}}wifiState();setInterval(wifiState,3000)</SCRIPT>",{});
  GalaxyWeb::end(server_);
}
void WifiClient::handleDisplayConfigSave(){
  if(!webGuard(true))return;
  if(!webReceiver_||!webReceiver_->canQueue()){server_.send(409,"text/plain; charset=utf-8",GalaxyLocale::WebText::ReceiverBusy);return;}
  uint32_t theme=0,zone=0;
  if(!GalaxyWeb::number(server_.arg("theme"),theme)||theme>=ThemeManager::count()||
     !GalaxyWeb::number(server_.arg("zone"),zone)||zone>255||!ClockZoneOptions::valid(zone)){
    server_.send(400,"text/plain; charset=utf-8",GalaxyLocale::WebText::InvalidThemeZone);return;
  }
  if(!webReceiver_->presentation(theme,zone)){server_.send(500,"text/plain; charset=utf-8",GalaxyLocale::WebText::CannotSaveSettings);return;}
  if(server_.arg("ajax")=="1"){server_.send(200,"text/plain; charset=utf-8",GalaxyLocale::WebText::SettingsSaved);return;}
  server_.sendHeader("Location","/config");server_.send(303);
}
void WifiClient::handleSplashPreview(){
  if(!webGuard())return;
  if(!webReceiver_||!webReceiver_->splash()||!webReceiver_->splashLength()){server_.send(404,"text/plain; charset=utf-8",GalaxyLocale::WebText::NoSplash);return;}
  if(!webReceiver_->canQueue()){server_.send(409,"text/plain; charset=utf-8",GalaxyLocale::WebText::ReceiverBusyShort);return;}
  const auto* data=reinterpret_cast<const char*>(webReceiver_->splash());
  size_t remaining=webReceiver_->splashLength();
  server_.setContentLength(remaining);server_.sendHeader("Cache-Control","no-store");server_.send(200,"image/png","");
  GalaxyWeb::flash(server_,data,remaining);
}
void WifiClient::handlePatchSave(){
  if(!webGuard(true))return;
  if(!webReceiver_||!webReceiver_->canQueue()){server_.send(409,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::ReceiverBusy)+"\"}");return;}
  uint32_t n=0;
  if(!GalaxyWeb::number(server_.arg("profile"),n)||n>2||!webReceiver_->patch(n)){
    server_.send(422,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::InvalidProfile)+"\"}");return;
  }
  server_.send(202,"application/json",String("{\"request_id\":")+webReceiver_->requestId()+"}");
}
void WifiClient::handleConfigSave(){
  if(!webGuard(true))return;
  if(webReceiver_&&webReceiver_->busy()){server_.send(409,"text/plain; charset=utf-8",GalaxyLocale::WebText::RadioBusy);return;}
  if(!preferencesReady_){server_.send(503,"text/plain; charset=utf-8",GalaxyLocale::WebText::SettingsUnavailable);return;}
  for(uint8_t i=1;i<=NETWORK_COUNT;++i)if(server_.arg(String("ssid")+String(i)).length()>32||server_.arg(String("pass")+String(i)).length()>63){server_.send(400,"text/plain; charset=utf-8",GalaxyLocale::WebText::InvalidWifi);return;}
  const String user=server_.arg("username"),pass=server_.arg("password"),postal=server_.arg("postal");
  if(user.length()>32||pass.length()>63||user.indexOf(':')>=0){server_.send(400,"text/plain; charset=utf-8",GalaxyLocale::WebText::InvalidLogin);return;}
  Login next=login_;
  if(server_.hasArg("clearlogin"))next=Login{};
  else{
    user.toCharArray(next.user,sizeof(next.user));if(pass.length())pass.toCharArray(next.password,sizeof(next.password));
    if((!next.user[0])!=(!next.password[0])){server_.send(400,"text/plain; charset=utf-8",GalaxyLocale::WebText::NeedCredentials);return;}
  }
  if(postal.length()){
    if(!weatherService_||!weatherService_->setPostalCode(postal.c_str())){
      server_.send(400,"text/plain",GalaxyLocale::ProgramText::WeatherInvalid);return;
    }
    weatherService_->requestRefresh();
  }
  if(memcmp(&login_,&next,sizeof(login_))&&preferences_.putBytes("web_auth",&next,sizeof(next))!=sizeof(next)){
    server_.send(500,"text/plain; charset=utf-8",GalaxyLocale::WebText::CannotSaveLogin);return;
  }
  login_=next;
  handleSave();
}
void WifiClient::handleWebRds(){
  if(!webGuard())return;if(!webReceiver_||!webReceiver_->radio()){server_.send(503);return;}
  const auto& st=webReceiver_->snapshot();
  String station=st.stationName,text=st.radioText,pty="";
  if(st.modulation==RadioModulation::FM&&st.rdsAvailable)pty=RdsViewOptions::programType(st.pty,false);
  if(station.isEmpty()&&webReceiver_->memories()){
    for(uint8_t n=0;n<MemoryService::kSlotCount;++n){const auto& m=webReceiver_->memories()->entry(n);
      if(m.frequencyKHz==st.frequencyKHz&&m.modulation==static_cast<uint8_t>(st.modulation)){station=m.name;break;}}
  }
  if(st.modulation!=RadioModulation::FM){text="";pty="";}
  server_.sendHeader("Cache-Control","no-store");
  // Reuse the existing two-second RDS poll for small live receiver fields.
  char live[160];
  snprintf(live,sizeof(live),",\"actual_hz\":%lu,\"actual_mode\":%u,\"stereo\":%s,\"rssi\":%d,\"snr\":%d,\"volume\":%u}",
    (unsigned long)webReceiver_->actualHz(),WebReceiver::atsMode(st.modulation),st.modulation==RadioModulation::FM&&st.stereo?"true":"false",
    static_cast<int>(st.rssi),static_cast<int>(st.snr),static_cast<unsigned>(webReceiver_->radio()->volume()));
  server_.send(200,"application/json",String("{\"station\":\"")+GalaxyWeb::json(station)+"\",\"text\":\""+GalaxyWeb::json(text)+"\",\"pty\":\""+GalaxyWeb::json(pty)+"\",\"band\":\""+GalaxyWeb::json(st.bandName)+"\""+live);
}
void WifiClient::handleWebMemories(){
  if(!webGuard())return;if(!webReceiver_||!webReceiver_->memories()){server_.send(503);return;}
  server_.sendHeader("Cache-Control","no-store");server_.setContentLength(CONTENT_LENGTH_UNKNOWN);server_.send(200,"application/json","");
  server_.sendContent("{\"memories\":[");bool first=true;
  for(uint8_t n=0;n<MemoryService::kSlotCount&&server_.client().connected();++n){
    const auto& m=webReceiver_->memories()->entry(n);if(!m.frequencyKHz||!m.name[0]||m.modulation>3)continue;
    const auto mode=static_cast<RadioModulation>(m.modulation);const bool fm=mode==RadioModulation::FM;
    String row=first?"{":",{";
    row+="\"slot\":"+String(n)+",\"name\":\""+GalaxyWeb::json(m.name)+"\",\"freq\":"+String(m.frequencyKHz*1000UL)+",\"mode\":\""+WebReceiver::modeName(mode)+"\",\"displayFrequency\":\""+(fm?String(m.frequencyKHz/1000.f,2)+" MHz":String(m.frequencyKHz)+" kHz")+"\"}";
    server_.sendContent(row);first=false;delay(1);
  }
  server_.sendContent("]}");server_.sendContent("",0);
}
void WifiClient::handleWebTuneStatus(){
  if(!webGuard())return;if(!webReceiver_||!webReceiver_->radio()){server_.send(503);return;}
  auto& r=*webReceiver_;char json[300];
  snprintf(json,sizeof(json),"{\"request_id\":%lu,\"completed_id\":%lu,\"result\":%d,\"target_hz\":%lu,\"actual_hz\":%lu,\"target_mode\":%u,\"actual_mode\":%u,\"phase\":%u,\"actual_patch\":%u,\"target_patch\":%u}",(unsigned long)r.requestId(),(unsigned long)r.completedId(),r.result(),(unsigned long)r.targetHz(),(unsigned long)r.actualHz(),r.targetMode(),WebReceiver::atsMode(r.snapshot().modulation),r.phase(),r.radio()->patchProfile(),r.targetPatch());
  server_.sendHeader("Cache-Control","no-store");server_.send(200,"application/json",json);
}
void WifiClient::handleWebCommand(uint8_t kind){
  if(!webGuard(true))return;
  if(!webReceiver_||!webReceiver_->canQueue()){server_.send(409,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::ReceiverBusy)+"\"}");return;}
  auto& r=*webReceiver_;bool ok=false;uint32_t n=0;
  if(kind==0){
    const bool provided=server_.hasArg("mode");const String m=server_.arg("mode");
    auto mode=r.snapshot().modulation;
    if(provided){if(m=="FM")mode=RadioModulation::FM;else if(m=="AM")mode=RadioModulation::AM;else if(m=="USB")mode=RadioModulation::USB;else if(m=="LSB")mode=RadioModulation::LSB;else{server_.send(422,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::UnsupportedModulation)+"\"}");return;}}
    ok=GalaxyWeb::number(server_.arg("freq"),n)&&r.tune(n,mode,provided);
  }else if(kind==1){const String dir=server_.arg("direction");ok=(dir=="up"||dir=="down")&&r.step(dir=="up"?1:-1);}
  else if(kind==2)ok=GalaxyWeb::number(server_.arg("volume"),n)&&n<=63&&r.volume(n);
  if(!ok){server_.send(422,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::InvalidRadioCommand)+"\"}");return;}
  server_.send(202,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::CommandQueued)+"\",\"request_id\":"+r.requestId()+"}");
}
void WifiClient::handleWebSweep(bool fm,bool start){
  if(!webGuard(start))return;
  if(!webReceiver_){server_.send(503);return;}
  auto& r=*webReceiver_;
  if(start){
    if(!r.canQueue()){server_.send(409,"application/json",String("{\"error\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::ReceiverBusyShort)+"\"}");return;}
    uint32_t first=0,last=0,step=0;const String mode=server_.arg("mode");
    bool valid=GalaxyWeb::number(server_.arg(fm?"start_hz":"start_khz"),first)&&GalaxyWeb::number(server_.arg(fm?"end_hz":"end_khz"),last)&&GalaxyWeb::number(server_.arg(fm?"step_hz":"step_khz"),step);
    const auto modulation=mode=="FM"?RadioModulation::FM:mode=="AM"?RadioModulation::AM:mode=="USB"?RadioModulation::USB:RadioModulation::LSB;
    valid=valid&&(fm?mode=="FM":mode=="AM"||mode=="USB"||mode=="LSB");
    if(fm){valid=valid&&first%100000==0&&last%100000==0&&step==100000;first/=1000;last/=1000;step/=1000;}
    if(!valid||step>1000||!r.scan(fm,first,last,step,modulation)){server_.send(422,"application/json",String("{\"error\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::SweepBadRange)+"\"}");return;}
    server_.send(202,"application/json","{\"ready\":false}");return;
  }
  const auto& sweep=r.sweep(fm);server_.sendHeader("Cache-Control","no-store");
  if(sweep.error){server_.send(409,"application/json",String("{\"ready\":false,\"error\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::SweepCancelled)+"\"}");return;}
  if(!sweep.ready||!sweep.points){server_.send(200,"application/json","{\"ready\":false}");return;}
  server_.setContentLength(CONTENT_LENGTH_UNKNOWN);server_.send(200,"application/json","");
  server_.sendContent(String("{\"ready\":true,\"fm\":")+(fm?"true":"false")+",\"mode\":\""+WebReceiver::modeName(sweep.mode)+"\",\"samples\":[");
  bool first=true;
  char row[85];
  for(uint16_t i=0;i<sweep.count&&server_.client().connected();++i){const auto& p=sweep.points[i];if(p.rssi==255)continue;
    snprintf(row,sizeof(row),"%s{\"f\":%lu,\"r\":%u,\"s\":%u}",first?"":",",(unsigned long)(fm?p.frequency/10:p.frequency),static_cast<unsigned>(p.rssi),static_cast<unsigned>(p.snr));server_.sendContent(row);first=false;delay(1);}
  server_.sendContent("]}");server_.sendContent("",0);
}
void WifiClient::handleMemoryData(){
  if(!webGuard())return;if(!webReceiver_||!webReceiver_->memories()){server_.send(503);return;}
  auto& memory=*webReceiver_->memories();
  server_.sendHeader("Cache-Control","no-store");server_.setContentLength(CONTENT_LENGTH_UNKNOWN);server_.send(200,"application/json","");
  server_.sendContent(String("{\"revision\":")+memory.revision()+",\"bands\":[");
  char row[220];
  for(uint8_t i=0;i<BandManager::count()&&server_.client().connected();++i){
    const auto& b=BandManager::at(i);
    snprintf(row,sizeof(row),"%s{\"id\":%u,\"name\":\"%s\",\"label\":\"%s %lu–%lu\",\"min\":%lu,\"max\":%lu,\"fm\":%s}",i?",":"",static_cast<unsigned>(i),b.name,b.name,(unsigned long)b.minimumKHz,(unsigned long)b.maximumKHz,(unsigned long)b.minimumKHz,(unsigned long)b.maximumKHz,b.type==RadioBandType::FM?"true":"false");
    server_.sendContent(row);delay(1);
  }
  server_.sendContent("],\"memories\":[");
  for(uint8_t n=0;n<MemoryService::kSlotCount&&server_.client().connected();++n){
    const auto& e=memory.entry(n);
    String row=n?",{":"{";
    row+="\"freq\":"+String(e.frequencyKHz*1000UL)+",\"bandIndex\":"+String(e.frequencyKHz?e.bandIndex:255)+",\"mode\":\""+(e.frequencyKHz&&e.modulation<4?WebReceiver::modeName(static_cast<RadioModulation>(e.modulation)):"")+"\",\"name\":\""+GalaxyWeb::json(e.name)+"\"}";
    server_.sendContent(row);delay(1);
  }
  server_.sendContent("]}");server_.sendContent("",0);
}
namespace {
bool spanNumber(const char* a,const char* b,uint32_t& result){
  if(!a||!b||a>=b||b-a>10)return false;result=0;
  while(a<b){const unsigned char c=*a++;if(c<'0'||c>'9'||result>(UINT32_MAX-(c-'0'))/10)return false;result=result*10+c-'0';}
  return true;
}
bool spanEquals(const char* a,const char* b,const char* value){return b-a==strlen(value)&&!strncmp(a,value,b-a);}
bool isFtxLogName(const String& name){
  if(name=="FTX_session.log")return true;
  if(name.length()!=23||!name.startsWith("FTX_")||!name.endsWith(".log")||name[12]!='_')return false;
  for(uint8_t i=4;i<19;++i)if(i!=12&&(name[i]<'0'||name[i]>'9'))return false;
  return true;
}
}
void WifiClient::handleMemorySave(){
  if(!webGuard(true))return;
  if(!webReceiver_||!webReceiver_->canQueue()||!webReceiver_->memories()){server_.send(409,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::ReceiverBusy)+"\"}");return;}
  uint32_t revision=0;
  const String rows=server_.arg("rows");
  if(rows.length()>6000||!GalaxyWeb::number(server_.arg("revision"),revision)){server_.send(400,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::InvalidMemoryPayload)+"\"}");return;}
  auto& memory=*webReceiver_->memories();
  if(revision!=memory.revision()){server_.send(409,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::MemoryRevisionChanged)+"\"}");return;}
  const size_t bytes=MemoryService::kSlotCount*sizeof(MemoryService::Entry);
  auto* candidate=static_cast<MemoryService::Entry*>(MemoryManager::allocate(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"WebMemoryEdit"));
  if(!candidate){server_.send(503,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::MemoryInsufficient)+"\"}");return;}
  for(uint8_t n=0;n<MemoryService::kSlotCount;++n)new(candidate+n)MemoryService::Entry{};
  const char* at=rows.c_str();uint8_t slot=0;
  for(;slot<MemoryService::kSlotCount;++slot){
    const char* end=strchr(at,'\n');if(!end)end=at+strlen(at);
    const char* t1=static_cast<const char*>(memchr(at,'\t',end-at));if(!t1)break;
    const char* t2=static_cast<const char*>(memchr(t1+1,'\t',end-t1-1));if(!t2)break;
    const char* t3=static_cast<const char*>(memchr(t2+1,'\t',end-t2-1));if(!t3)break;
    uint32_t band=0,hz=0;
    if(!spanNumber(at,t1,band)||!spanNumber(t1+1,t2,hz)||hz>108000000||hz%1000||end-t3-1>=sizeof(candidate[slot].name))break;
    bool clean=true;for(const char* c=t3+1;c<end;++c)if(static_cast<unsigned char>(*c)<32||static_cast<unsigned char>(*c)>126){clean=false;break;}
    if(!clean)break;
    auto& e=candidate[slot];
    if(hz){
      uint8_t mode=255;
      if(spanEquals(t2+1,t3,"FM"))mode=0;else if(spanEquals(t2+1,t3,"AM"))mode=1;else if(spanEquals(t2+1,t3,"LSB"))mode=2;else if(spanEquals(t2+1,t3,"USB"))mode=3;
      if(mode>3||band>=BandManager::count())break;
      e.frequencyKHz=hz/1000;e.modulation=mode;e.bandIndex=static_cast<uint8_t>(band);memcpy(e.name,t3+1,end-t3-1);
    }
    if(slot+1<MemoryService::kSlotCount){if(!*end)break;at=end+1;}
    else if(*end)break;
  }
  if(slot!=MemoryService::kSlotCount){MemoryManager::deallocate(candidate);server_.send(400,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::InvalidSlotPrefix)+static_cast<unsigned>(slot+1)+GalaxyWeb::json(GalaxyLocale::WebText::NothingSavedSuffix)+"\"}");return;}
  const auto result=memory.replaceAll(candidate,MemoryService::kSlotCount,revision);
  MemoryManager::deallocate(candidate);
  using Result=MemoryService::ReplaceResult;
  if(result==Result::Ok){server_.send(200,"application/json",String("{\"revision\":")+memory.revision()+"}");return;}
  if(result==Result::Conflict){server_.send(409,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::MemoryConflict)+"\"}");return;}
  if(result==Result::Invalid){server_.send(422,"application/json",String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::MemoryInvalid)+"\"}");return;}
  server_.send(500,"application/json",result==Result::RollbackFailed?String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::MemoryRollbackFailed)+"\"}":String("{\"message\":\"")+GalaxyWeb::json(GalaxyLocale::WebText::MemoryWriteFailed)+"\"}");
}
void WifiClient::handleFtxLogs(bool download){
  if(!webGuard())return;
  if(!webReceiver_||!webReceiver_->canQueue()){server_.send(409,"text/plain; charset=utf-8",GalaxyLocale::WebText::LogBusy);return;}
  if(!StorageDiscovery::ready()){server_.send(503,"text/plain; charset=utf-8",GalaxyLocale::WebText::LogStorage);return;}
  if(download){
    const String name=server_.arg("name");if(!isFtxLogName(name)){server_.send(400,"text/plain; charset=utf-8",GalaxyLocale::WebText::LogInvalid);return;}
    File f=LittleFS.open(String("/FTX/")+name,"r");if(!f||f.isDirectory()){if(f)f.close();server_.send(404,"text/plain; charset=utf-8",GalaxyLocale::WebText::LogMissing);return;}
    constexpr size_t maxPart=65536;
    const size_t length=f.size();size_t first=0,last=length?length-1:0;const String range=server_.header("Range");bool partial=false;
    if(range.length()){
      const int dash=range.indexOf('-');uint32_t a=0,b=0;
      if(!range.startsWith("bytes=")||dash<6||!GalaxyWeb::number(range.substring(6,dash),a)||!GalaxyWeb::number(range.substring(dash+1),b)||!length||a>=length||b<a||b-a>=maxPart){
        f.close();server_.sendHeader("Content-Range",String("bytes */")+length);server_.send(416,"text/plain; charset=utf-8",GalaxyLocale::WebText::LogRange);return;
      }
      first=a;last=b>=length?length-1:b;partial=true;
      if(!f.seek(first,SeekSet)){f.close();server_.send(500,"text/plain; charset=utf-8",GalaxyLocale::WebText::LogSeekFailed);return;}
    }else if(length>maxPart){f.close();server_.send(413,"text/plain; charset=utf-8",GalaxyLocale::WebText::LogLarge);return;}
    const size_t part=length?last-first+1:0;
    server_.sendHeader("Cache-Control","no-store");server_.sendHeader("Content-Disposition",String("attachment; filename=")+name);
    server_.sendHeader("Accept-Ranges","bytes");
    if(partial)server_.sendHeader("Content-Range",String("bytes ")+first+"-"+last+"/"+length);
    server_.setContentLength(part);server_.send(partial?206:200,"text/plain; charset=utf-8","");
    char buf[768];size_t remaining=part;
    while(remaining&&server_.client().connected()){
      const size_t n=f.read(reinterpret_cast<uint8_t*>(buf),remaining<sizeof(buf)?remaining:sizeof(buf));
      if(!n)break;server_.sendContent(buf,n);remaining-=n;delay(1);
    }
    f.close();return;
  }
  if(!GalaxyWeb::start(server_,GalaxyLocale::WebText::TitleRxLogs,"/log"))return;
  server_.sendContent(GalaxyWeb::navigation("/log"));GalaxyWeb::render(server_,"<SECTION CLASS=\"STAT\"><H2>{{web:RxLogs}}</H2><UL>",{});
  uint32_t offset=0;if(!GalaxyWeb::number(server_.arg("offset"),offset)||offset>1000)offset=0;
  uint32_t seen=0,shown=0;bool more=false;
  File dir=LittleFS.open("/FTX","r");
  if(dir&&dir.isDirectory()){
    File f=dir.openNextFile();
    while(f&&server_.client().connected()){
      String name=f.name();const int slash=name.lastIndexOf('/');if(slash>=0)name=name.substring(slash+1);
      const bool valid=!f.isDirectory()&&isFtxLogName(name);
      const size_t size=f.size();f.close();
      if(valid&&seen++>=offset){
        if(shown>=40){more=true;break;}
        server_.sendContent(String("<LI><A CLASS=\"ftx-download\" DATA-SIZE=\"")+size+"\" DATA-NAME=\""+name+"\" HREF=\"/radio/ft8-log?name="+name+"\">"+name+"</A> ("+size+" bytes)</LI>");++shown;
      }
      delay(1);f=dir.openNextFile();
    }
  }
  if(dir)dir.close();
  if(!shown)GalaxyWeb::render(server_,"<LI>{{web:NoRxLogs}}</LI>",{});
  GalaxyWeb::flash(server_,"</UL>");
  if(offset)server_.sendContent(String("<A HREF=\"/radio/ft8-logs?offset=")+(offset>=40?offset-40:0)+"\">"+GalaxyWeb::escape(GalaxyLocale::WebText::Previous)+"</A> ");
  if(more&&offset<1000)server_.sendContent(String("<A HREF=\"/radio/ft8-logs?offset=")+(offset+40)+"\">"+GalaxyWeb::escape(GalaxyLocale::WebText::Next)+"</A>");
  GalaxyWeb::render(server_,R"HTML(<P ID="downloadStatus" CLASS="LABEL"></P><P><A HREF="/log">{{web:BackToLog}}</A></P></SECTION><SCRIPT>(()=>{const status=document.getElementById('downloadStatus');let busy=false;document.querySelectorAll('.ftx-download').forEach(a=>a.addEventListener('click',async e=>{e.preventDefault();if(busy)return;busy=true;const size=Number(a.dataset.size),chunks=[];status.textContent={{webjs:Downloading}};try{for(let p=0;p<size;p+=32768){const end=Math.min(p+32767,size-1),r=await fetch(a.href,{headers:{Range:'bytes='+p+'-'+end},cache:'no-store'});if(r.status!==206)throw Error({{webjs:ReceiverFileBusy}});const data=await r.arrayBuffer();if(data.byteLength!==end-p+1)throw Error({{webjs:IncompleteFile}});chunks.push(data);status.textContent=Math.floor((end+1)*100/size)+'%';}const url=URL.createObjectURL(new Blob(chunks,{type:'text/plain'})),d=document.createElement('a');d.href=url;d.download=a.dataset.name;d.click();setTimeout(()=>URL.revokeObjectURL(url),2000);status.textContent={{webjs:DownloadReady}}}catch(e){status.textContent=e.message;}finally{busy=false}}))})();</SCRIPT>)HTML",{});GalaxyWeb::end(server_);
}
void WifiClient::handleWebSection(const char* path){
  const char* title=!strcmp(path,"/memory")?GalaxyWebPages::pageMemoryTitle:!strcmp(path,"/patches")?GalaxyWebPages::pagePatchTitle:!strcmp(path,"/update")?GalaxyWebPages::pageUpdateTitle:GalaxyLocale::WebText::TitleLog;
  if(!webGuard()||!GalaxyWeb::start(server_,title,path))return;
  if(!strcmp(path,"/memory")){
    GalaxyWeb::render(server_,GalaxyWebPages::pageMemory,{{"title",GalaxyWebPages::pageMemoryTitle},{"navigation",GalaxyWeb::navigation("/memory"),true}});
    GalaxyWeb::end(server_);return;
  }
  if(!strcmp(path,"/update")){
    GalaxyWeb::render(server_,GalaxyWebPages::pageUpdate,{{"title",title},{"navigation",GalaxyWeb::navigation(path),true},{"version",String(esp_app_get_description()->version)}});GalaxyWeb::end(server_);return;
  }
  if(!strcmp(path,"/patches")){
    const uint8_t current=webReceiver_&&webReceiver_->radio()?webReceiver_->radio()->patchProfile():0;
    const char* const names[]={GalaxyLocale::WebText::Standard,GalaxyLocale::WebText::Experimental1,GalaxyLocale::WebText::Experimental2};String options;
    for(uint8_t n=0;n<3;++n)options+="<OPTION VALUE=\""+String(n)+"\""+(current==n?" SELECTED":"")+">"+names[n]+"</OPTION>";
    GalaxyWeb::render(server_,GalaxyWebPages::pagePatch,{{"title",title},{"navigation",GalaxyWeb::navigation(path),true},{"options",options,true},{"current",names[current<3?current:0]}});GalaxyWeb::end(server_);return;
  }
  server_.sendContent(GalaxyWeb::navigation(path));
  GalaxyWeb::render(server_,"<SECTION CLASS=\"STAT\"><H2>{{web:WebControlLog}}</H2><P>{{web:BrowserLogHelp}}</P><P><A HREF=\"/radio/ft8-logs\">{{web:RxLogs}}</A> · {{web:UsbDiagnostic}}</P><TEXTAREA ID=\"log\" STYLE=\"width:100%;min-height:50vh\" READONLY></TEXTAREA><P><BUTTON ID=\"refresh\">{{web:Refresh}}</BUTTON> <BUTTON ID=\"export\">{{web:ExportCopy}}</BUTTON> <BUTTON ID=\"clear\">{{web:ClearLog}}</BUTTON></P></SECTION><SCRIPT>(()=>{const key='galaxyControlDebugLog',o=document.getElementById('log');function read(){try{return JSON.parse(localStorage.getItem(key)||'[]')}catch(_){return []}}function render(){o.value=read().map(e=>e.time+' | '+e.type+' | '+e.message).join('\\n')}document.getElementById('refresh').onclick=render;document.getElementById('export').onclick=()=>{o.value=JSON.stringify(read(),null,2);o.focus();o.select();try{document.execCommand('copy')}catch(_){}};document.getElementById('clear').onclick=()=>{if(confirm({{webjs:ConfirmClear}})){localStorage.removeItem(key);render()}};render()})();</SCRIPT>",{});
  GalaxyWeb::end(server_);
}
void WifiClient::handleSave() {
  if(webReceiver_&&webReceiver_->busy()){server_.send(409,"text/plain; charset=utf-8",GalaxyLocale::WebText::RadioBusy);return;}
  for (uint8_t i = 0; i < NETWORK_COUNT; ++i) {
    const String ssidArg = server_.arg(String("ssid") + String(i + 1));
    const String passArg = server_.arg(String("pass") + String(i + 1));
    if (server_.hasArg(String("ssid") + String(i + 1))) {
      ssidArg.toCharArray(ssid_[i], sizeof(ssid_[i]));
    }
    // An empty password field deliberately preserves the previously saved secret.
    if (passArg.length()) passArg.toCharArray(password_[i], sizeof(password_[i]));
    if (!ssid_[i][0]) password_[i][0] = '\0';
  }
  if (!saveNetworks()) {
    server_.send(500, "text/plain; charset=utf-8",GalaxyLocale::WebText::NvsFailed);
    return;
  }
  wifiScanHidden_ = server_.hasArg("wifiscanhidden");
  if (preferences_.putBool("wifiscanhidden", wifiScanHidden_) != sizeof(bool)) {
    server_.send(500, "text/plain; charset=utf-8",GalaxyLocale::WebText::ScanSaveFailed);
    return;
  }
  if (!setTcpRemoteEnabled(server_.hasArg("tcpon"))) {
    server_.send(500, "text/plain; charset=utf-8",GalaxyLocale::WebText::TcpSaveFailed);
    return;
  }
  if(server_.arg("ajax")=="1")server_.send(200,"text/plain; charset=utf-8",GalaxyLocale::WebText::WifiSaved);
  else server_.send(200, "text/html; charset=utf-8",
    String("<meta charset='utf-8'><meta http-equiv='refresh' content='5;url=/config'><p>")+GalaxyWeb::escape(GalaxyLocale::WebText::WifiSavedReload)+"</p>");
  WiFi.disconnect(false, false);
  if (stationEnabled()) connectNextNetwork();
}


void WifiClient::handleWeatherSave() {
  if(webReceiver_&&webReceiver_->busy()){server_.send(409,"text/plain; charset=utf-8",GalaxyLocale::WebText::RadioBusy);return;}
  BootDiagnostics::write("[WEATHER] POST /weather/save received");
  if (!weatherService_) {
    BootDiagnostics::write("[WEATHER] ERROR: service pointer is null");
    server_.send(503, "text/plain; charset=utf-8", GalaxyLocale::ProgramText::WeatherServiceUnavailable);
    return;
  }
  const String postal = server_.arg("postal");
  BootDiagnostics::printf("[WEATHER] POST postal='%s' length=%u",
    postal.c_str(), static_cast<unsigned>(postal.length()));
  const bool saved = weatherService_->setPostalCode(postal.c_str());
  BootDiagnostics::printf("[WEATHER] POST save result=%s", saved ? "success" : "FAILED");
  if (!saved) {
    server_.send(400, "text/plain; charset=utf-8", GalaxyLocale::ProgramText::WeatherInvalid);
    return;
  }
  weatherService_->requestRefresh();
  server_.send(200, "text/html; charset=utf-8",
    String("<meta charset='utf-8'><meta http-equiv='refresh' content='2;url=/config'><p>")+GalaxyLocale::ProgramText::WeatherSaved+"</p>");
}

void WifiClient::handleStatus() {
  const bool isConnected = connected();
  const String ssid = networkName();
  const String ip = ipAddress();
  String escapedSsid;
  escapedSsid.reserve(ssid.length() + 8);
  for (size_t i = 0; i < ssid.length(); ++i) {
    const char c = ssid[i];
    if (c == '"' || c == '\\') { escapedSsid += '\\'; escapedSsid += c; }
    else if (c == '\n') escapedSsid += F("\\n");
    else if (c == '\r') escapedSsid += F("\\r");
    else if (static_cast<uint8_t>(c) >= 0x20) escapedSsid += c;
  }
  String json;
  json.reserve(192);
  json = "{\"connected\":";
  json += isConnected ? "true" : "false";
  json += ",\"ssid\":\"" + escapedSsid + "\",\"ip\":\"" + ip + "\"";
  json += ",\"mode\":" + String(static_cast<uint8_t>(mode_));
  json += ",\"rssi\":" + String(isConnected ? WiFi.RSSI() : 0);
  json += ",\"sta_ip\":\"" + (isConnected ? WiFi.localIP().toString() : String("")) + "\"";
  json += ",\"ap_ip\":\"" + (apActive_ ? WiFi.softAPIP().toString() : String("")) + "\"";
  json += ",\"ap_active\":" + String(apActive_ ? "true" : "false");
  json += ",\"ap_clients\":" + String(apActive_ ? WiFi.softAPgetStationNum() : 0);
  json += ",\"hidden_scan\":" + String(wifiScanHidden_ ? "true" : "false");
  json += ",\"mdns\":" + String(mdnsStarted_ ? "true" : "false") + "}";
  server_.send(200, "application/json", json);
}

void WifiClient::connectNextNetwork() {
  if (!stationEnabled()) return;
  scanner_.stop();
  connectCycleActive_ = false;
  attemptInProgress_ = false;
  hiddenProbeIndex_ = 0;
  hiddenProbeCompleted_ = false;
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);

  bool hasSavedNetwork = false;
  for (uint8_t i = 0; i < NETWORK_COUNT; ++i)
    hasSavedNetwork = hasSavedNetwork || ssid_[i][0] != '\0';
  if (!hasSavedNetwork) {
    lastAttemptMs_ = millis();
    BootDiagnostics::write("[WIFI] no saved router network; station remains idle");
    return;
  }

  connectCycleStartedMs_ = millis();
  connectCycleActive_ = true;
  startNetworkScan();
}

void WifiClient::startNetworkScan() {
  const char* saved[NETWORK_COUNT] = { ssid_[0], ssid_[1], ssid_[2] };
  if (!scanner_.begin(saved, NETWORK_COUNT, wifiScanHidden_)) {
    lastAttemptMs_ = millis();
    BootDiagnostics::write("[WIFI] asynchronous scan could not start");
    if (wifiScanHidden_) tryNextScannedNetwork();
    return;
  }
  attemptInProgress_ = false;
  lastAttemptMs_ = millis();
  BootDiagnostics::write("[WIFI] asynchronous network scan started");
}

void WifiClient::tryNextScannedNetwork() {
  WifiScanner::Candidate candidate;
  if (scanner_.next(candidate)) {
    activeNetwork_ = candidate.networkIndex;
    const char* password = candidate.open || !password_[activeNetwork_][0]
      ? nullptr : password_[activeNetwork_];
    WiFi.begin(ssid_[activeNetwork_], password, candidate.channel, candidate.bssid);
    lastAttemptMs_ = millis();
    attemptInProgress_ = true;
    Serial.printf("[WIFI] trying strongest candidate slot %u RSSI=%d dBm channel=%ld\\n",
      static_cast<unsigned>(activeNetwork_ + 1),
      static_cast<int>(candidate.rssi),
      static_cast<long>(candidate.channel));
    return;
  }

  // Hidden APs do not advertise their SSID in scan results. When the user
  // enables hidden-network search, probe each saved profile once per
  // connection cycle without a BSSID/channel restriction.
  if (wifiScanHidden_ && !hiddenProbeCompleted_) {
    while (hiddenProbeIndex_ < NETWORK_COUNT) {
      const uint8_t index = hiddenProbeIndex_++;
      if (!ssid_[index][0]) continue;
      activeNetwork_ = index;
      const char* password = password_[index][0] ? password_[index] : nullptr;
      WiFi.begin(ssid_[index], password);
      lastAttemptMs_ = millis();
      attemptInProgress_ = true;
      Serial.printf("[WIFI] probing hidden saved network slot %u\\n",
        static_cast<unsigned>(activeNetwork_ + 1));
      return;
    }
    hiddenProbeCompleted_ = true;
  }

  attemptInProgress_ = false;
  lastAttemptMs_ = millis();
}

void WifiClient::update(bool timeSynchronized) {
  if (suspendPending_) {
    if (networkWorkers_) networkWorkers_->update(false, false);
    if (!networkWorkers_ || networkWorkers_->allRetired()) finishSuspend();
    else return;
    return;
  }
  if (modeChangePending_) {
    if (networkWorkers_) networkWorkers_->update(false, false);
    if (!networkWorkers_ || networkWorkers_->allRetired()) {
      mode_ = requestedMode_;
      modeChangePending_ = false;
      syncOnlyConnectedAtMs_ = 0;
      syncOnlyStartedMs_ = mode_ == Mode::SYNC_ONLY ? (millis() ? millis() : 1) : 0;
      if ((mode_ == Mode::OFF || mode_ == Mode::SYNC_ONLY) && serverStarted_) {
        server_.stop();
        serverStarted_ = false;
      }
      applyMode();
      started_ = mode_ != Mode::OFF;
      if (mode_ == Mode::SYNC_ONLY) {
        syncOnlyStartPending_ = false;
      } else if (started_) {
        syncOnlyStartPending_ = false;
        startWebServer();
      }
      BootDiagnostics::printf("[WIFI] mode transition applied=%u", static_cast<unsigned>(mode_));
    } else {
      return;
    }
  }
  if (!started_) return;
  if (serverStarted_ && mode_ != Mode::SYNC_ONLY) server_.handleClient();

  const uint32_t now = millis();
  const wl_status_t status = WiFi.status();
  if (status != lastStatus_) {
    const wl_status_t previousStatus = lastStatus_;
    lastStatus_ = status;
    if (status == WL_CONNECTED) {
      connectCycleActive_ = false;
      attemptInProgress_ = false;
      scanner_.stop();
      WiFi.setAutoReconnect(true);
      if (mode_ == Mode::SYNC_ONLY && !syncOnlyConnectedAtMs_)
        syncOnlyConnectedAtMs_ = now ? now : 1;
      BootDiagnostics::printf("[WIFI] connected ssid='%s' ip=%s rssi=%d",
        WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
      Serial.printf("[WIFI] connected; IP=%s RSSI=%d dBm\\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
    } else {
      BootDiagnostics::printf("[WIFI] connection state changed status=%d", static_cast<int>(status));
      if (previousStatus == WL_CONNECTED && stationEnabled() && mode_ != Mode::SYNC_ONLY) {
        WiFi.setAutoReconnect(false);
        connectNextNetwork();
      }
      if (status == WL_NO_SSID_AVAIL || status == WL_CONNECT_FAILED)
        Serial.printf("[WIFI] association failed (status=%d)\\n", static_cast<int>(status));
      else if (status == WL_DISCONNECTED)
        Serial.println("[WIFI] disconnected; setup AP remains active");
    }
  }

  if (stationEnabled() && status != WL_CONNECTED && connectCycleActive_) {
    if (now - connectCycleStartedMs_ >= TOTAL_CONNECT_TIMEOUT_MS) {
      scanner_.stop();
      WiFi.disconnect(false, false);
      connectCycleActive_ = false;
      attemptInProgress_ = false;
      lastAttemptMs_ = now;
      BootDiagnostics::write("[WIFI] total connection timeout; setup AP remains available where enabled");
    } else if (scanner_.scanning()) {
      if (scanner_.update()) tryNextScannedNetwork();
    } else if (attemptInProgress_ && now - lastAttemptMs_ >= ATTEMPT_TIMEOUT_MS) {
      WiFi.disconnect(false, false);
      attemptInProgress_ = false;
      tryNextScannedNetwork();
    } else if (!attemptInProgress_ && now - lastAttemptMs_ >= RESCAN_DELAY_MS) {
      startNetworkScan();
    }
  }

  const bool hasSavedNetwork = ssid_[0][0] || ssid_[1][0] || ssid_[2][0];
  if (stationEnabled() && hasSavedNetwork && status != WL_CONNECTED &&
      !connectCycleActive_ && mode_ != Mode::SYNC_ONLY &&
      now - lastAttemptMs_ >= RECONNECT_DELAY_MS) {
    connectNextNetwork();
  }

  updateMdns();
  if (tcpRemoteService_) {
    const bool networkAvailable = apActive_ || status == WL_CONNECTED;
    tcpRemoteService_->update(networkAvailable, tcpRemoteEnabled_ && mode_ != Mode::SYNC_ONLY);
  }

  if (mode_ == Mode::SYNC_ONLY) {
    bool finishSync = false;
    if (status == WL_CONNECTED) {
      if (!syncOnlyConnectedAtMs_) syncOnlyConnectedAtMs_ = now ? now : 1;
      if (timeSynchronized) {
        BootDiagnostics::write("[WIFI][SYNC_ONLY] system clock synchronized; shutting down WLAN");
        finishSync = true;
      } else if (now - syncOnlyConnectedAtMs_ >= SYNC_TIME_TIMEOUT_MS) {
        BootDiagnostics::write("[WIFI][SYNC_ONLY] NTP synchronization timeout; shutting down WLAN");
        finishSync = true;
      }
    } else if (syncOnlyStartedMs_ && now - syncOnlyStartedMs_ >= TOTAL_CONNECT_TIMEOUT_MS) {
      BootDiagnostics::write("[WIFI][SYNC_ONLY] connection timeout; shutting down WLAN");
      finishSync = true;
    }
    if (finishSync) {
      suspend();
      return;
    }
  }

  if (status != WL_CONNECTED && now - lastLogMs_ >= 15000) {
    lastLogMs_ = now;
    Serial.printf("[WIFI] waiting for router; setup page http://10.1.1.1/ when AP mode is active (status=%d)\\n",
                  static_cast<int>(status));
  }
}

void WifiClient::startSavedModeAfterSplash() {
  if (!bootSavedModePending_) return;
  bootSavedModePending_ = false;
  if (mode_ != Mode::OFF) ensureStarted();
}

WifiClient::UiConnection WifiClient::uiConnection() const {
  // SYNC_ONLY can finish and request suspension in the same update which
  // first sees WL_CONNECTED; expose that terminal result for the notice.
  if (suspendPending_) {
    if(mode_==Mode::SYNC_ONLY && started_) return connected()?UiConnection::Connected:UiConnection::Failed;
    return UiConnection::Idle;
  }
  if (modeChangePending_) return requestedMode_ == Mode::OFF ? UiConnection::Idle : UiConnection::Connecting;
  if (!started_ || mode_ == Mode::OFF) return UiConnection::Idle;
  if (connected()) return UiConnection::Connected;
  if (stationEnabled()) {
    if (connectCycleActive_) return UiConnection::Connecting;
    if (!ssid_[0][0] && !ssid_[1][0] && !ssid_[2][0]) return UiConnection::NoProfile;
    return UiConnection::Failed;
  }
  return apActive_ ? UiConnection::Setup : UiConnection::Failed;
}

bool WifiClient::connected() const {
  return started_ && stationEnabled() && WiFi.status() == WL_CONNECTED;
}
