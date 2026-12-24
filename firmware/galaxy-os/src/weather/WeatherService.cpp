#include "WeatherService.h"
#include "../locale/LocaleConfig.h"
#include "../locale/ProgramText.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include "../system/BootDiagnostics.h"
#include <freertos/task.h>

namespace {
constexpr char kWeatherNamespace[] = "weather";
constexpr uint32_t kRefreshIntervalMs = 15UL * 60UL * 1000UL;
constexpr uint32_t kRetryIntervalMs = 60UL * 1000UL;

constexpr size_t kMaxJsonBytes = 16384; // only five geocoding results and current + five daily records

// HTTPClient::getString() buffers an entire response before the caller can
// enforce a size limit. This Stream accepts response bytes only while the
// accumulated body remains within the configured hard limit.
class BoundedStringStream final : public Stream {
public:
  BoundedStringStream(String& target, size_t limit) : target_(target), limit_(limit) {}

  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}

  size_t write(uint8_t value) override {
    return write(&value, 1);
  }

  size_t write(const uint8_t* data, size_t size) override {
    if (!data || size == 0) return 0;

    const size_t current = target_.length();
    if (current > limit_ || size > limit_ - current) return 0;

    const size_t required = current + size;
    if (required > reservedCapacity_) {
      size_t nextCapacity = reservedCapacity_ < 256 ? 256 : reservedCapacity_;
      while (nextCapacity < required) {
        const size_t doubled = nextCapacity * 2;
        nextCapacity = doubled > limit_ ? limit_ : doubled;
      }
      if (!target_.reserve(static_cast<unsigned int>(nextCapacity))) return 0;
      reservedCapacity_ = nextCapacity;
    }

    return target_.concat(data, static_cast<unsigned int>(size)) ? size : 0;
  }

private:
  String& target_;
  const size_t limit_;
  size_t reservedCapacity_ = 0;
};

int16_t roundedTemperature(JsonVariantConst value) {
  if(value.isNull()||(!value.is<float>()&&!value.is<int>()))return INT16_MIN;
  const float v=value.as<float>();
  return isfinite(v)&&v>=-150&&v<=100?static_cast<int16_t>(lroundf(v)):INT16_MIN;
}
uint8_t boundedPercent(JsonVariantConst value) {
  if(value.isNull()||(!value.is<float>()&&!value.is<int>()))return 255;
  const float v=value.as<float>();
  return isfinite(v)&&v>=0&&v<=100?static_cast<uint8_t>(lroundf(v)):255;
}
uint16_t boundedMetric(JsonVariantConst value,float maximum) {
  if(value.isNull()||(!value.is<float>()&&!value.is<int>()))return UINT16_MAX;
  const float v=value.as<float>();
  return isfinite(v)&&v>=0&&v<=maximum?static_cast<uint16_t>(lroundf(v)):UINT16_MAX;
}
uint8_t weatherCode(JsonVariantConst value) {
  if(value.isNull()||(!value.is<float>()&&!value.is<int>()))return 255;
  const int c=value.as<int>();
  switch(c){
    case 0:case 1:case 2:case 3:case 45:case 48:
    case 51:case 53:case 55:case 56:case 57:case 61:case 63:case 65:case 66:case 67:
    case 71:case 73:case 75:case 77:case 80:case 81:case 82:case 85:case 86:
    case 95:case 96:case 99:return static_cast<uint8_t>(c);
    default:return 255;
  }
}
String urlEncode(const String& input) {
  static const char hex[] = "0123456789ABCDEF";
  String encoded;
  encoded.reserve(input.length() * 3);
  for (size_t i = 0; i < input.length(); ++i) {
    const uint8_t c = static_cast<uint8_t>(input[i]);
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += static_cast<char>(c);
    } else {
      encoded += '%';
      encoded += hex[c >> 4];
      encoded += hex[c & 0x0F];
    }
  }
  return encoded;
}
const char* weatherDescription(uint8_t code) {
  using namespace GalaxyLocale::ProgramText;
  if(code==0)return WeatherClear;
  if(code==1)return WeatherMainlyClear;
  if(code==2)return WeatherCloudy;
  if(code==3)return WeatherOvercast;
  if(code==45||code==48)return WeatherFog;
  if(code>=51&&code<=57)return WeatherDrizzle;
  if(code>=61&&code<=67)return WeatherRain;
  if(code>=71&&code<=77)return WeatherSnow;
  if(code>=80&&code<=82)return WeatherRainShower;
  if(code==85||code==86)return WeatherSnowShower;
  if(code==95||code==96||code==99)return WeatherStorm;
  return WeatherUnknown;
}
const char* weekdayName(int day) {
  using namespace GalaxyLocale::ProgramText;
  const char* const names[]={WeekSun,WeekMon,WeekTue,WeekWed,WeekThu,WeekFri,WeekSat};
  return day>=0&&day<7?names[day]:"--";
}
// Return a compact display label; unsupported writing systems fall back to
// precise coordinates rather than a row of unsupported glyphs.
bool nameFitsFont(const char* name) {
  const auto* p=reinterpret_cast<const uint8_t*>(name);
  while(*p){
    if(*p<0x80){if(*p<0x20)return false;++p;continue;}
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
    return false;
#else
    if(*p<0xc2||*p>0xdf||!p[1]||(p[1]&0xc0)!=0x80)return false;
    const unsigned code=((*p&0x1f)<<6)|(p[1]&0x3f);
    if(!(code>=0xa0&&code<=0xff)
#if GALAXY_LOCALE == GALAXY_LOCALE_RU
      &&!(code==0x401||(code>=0x410&&code<=0x44f)||code==0x451)
#endif
      )return false;
    p+=2;
#endif
  }
  return *name!=0;
}
void copyUtf8(char* out,size_t cap,const char* in){
  if(!cap)return;
  size_t n=strlen(in);
  if(n>=cap){n=cap-1;while(n>0&&(static_cast<uint8_t>(in[n])&0xc0)==0x80)--n;}
  memcpy(out,in,n);out[n]=0;
}

}

bool WeatherService::begin() {
  BootDiagnostics::write("[WEATHER] begin entered");
  if (taskHandle_) {
    BootDiagnostics::write("[WEATHER] worker already running");
    return true;
  }
  portENTER_CRITICAL(&controlMux_);
  stopRequested_ = false;
  portEXIT_CRITICAL(&controlMux_);
  if (!settingsLoaded_) {
    loadSettings();
    settingsLoaded_ = true;
  }
  if (!hasConfiguredLocation()) {
    BootDiagnostics::write("[WEATHER] worker not started: no postal code configured");
    return false;
  }
  portENTER_CRITICAL(&lifecycleMux_);
  completionPending_ = false;
  portEXIT_CRITICAL(&lifecycleMux_);
  Snapshot initial;
  publish(initial);
  const BaseType_t created = xTaskCreatePinnedToCore(taskEntry, "WeatherWorker", 12288, this, 1, &taskHandle_, 0);
  BootDiagnostics::printf("[WEATHER] worker task %s; postal_code='%s'\n",
    created == pdPASS ? "created" : "creation failed", postalCode().c_str());
  if (created != pdPASS) {
    taskHandle_ = nullptr;
    return false;
  }
  return true;
}
void WeatherService::loadSettings() {
  Preferences preferences;
  const bool opened = preferences.begin(kWeatherNamespace, true, "settings");
  BootDiagnostics::printf("[WEATHER] load settings namespace='%s' opened=%s\n",
    kWeatherNamespace, opened ? "yes" : "no");
  if (!opened) return;
  String saved = preferences.getString("postal", "");
  saved.trim();
  WeatherLocation::Query parsed;
  if (WeatherLocation::parse(saved.c_str(),parsed)) {
    char savedCode[POSTAL_CODE_BYTES] = {};
    saved.toCharArray(savedCode, sizeof(savedCode));
    portENTER_CRITICAL(&controlMux_);
    memcpy(postalCode_, savedCode, sizeof(postalCode_));
    ++configGeneration_;
    portEXIT_CRITICAL(&controlMux_);
  }
  BootDiagnostics::printf("[WEATHER] stored postal='%s' length=%u valid=%s\n",
    saved.c_str(), static_cast<unsigned>(saved.length()),
    hasConfiguredLocation() ? "yes" : "no");
  preferences.end();
}
bool WeatherService::setPostalCode(const char* value) {
  BootDiagnostics::printf("[WEATHER] setPostalCode called value='%s'\n", value ? value : "(null)");
  if (!value) return false;
  String code(value); code.trim();
  WeatherLocation::Query parsed;
  if(!WeatherLocation::parse(code.c_str(),parsed)){
    BootDiagnostics::write("[WEATHER] rejected invalid location");
    return false;
  }
  if(code==postalCode())return true; // do not rewrite flash for an unchanged setting
  Preferences preferences;
  if (!preferences.begin(kWeatherNamespace, false, "settings")) {
    BootDiagnostics::write("[WEATHER] ERROR: Preferences.begin for write failed");
    return false;
  }
  const size_t written = preferences.putString("postal", code);
  const String readBack = preferences.getString("postal", "");
  preferences.end();
  BootDiagnostics::printf("[WEATHER] save postal='%s' bytes_written=%u read_back='%s'\n",
    code.c_str(), static_cast<unsigned>(written), readBack.c_str());
  if (written == 0 || readBack != code) {
    BootDiagnostics::write("[WEATHER] ERROR: postal persistence verification failed");
    return false;
  }
  char codeBuffer[POSTAL_CODE_BYTES] = {};
  code.toCharArray(codeBuffer, sizeof(codeBuffer));
  bool wifiConnected = false;
  portENTER_CRITICAL(&controlMux_);
  memcpy(postalCode_, codeBuffer, sizeof(postalCode_));
  ++configGeneration_;
  ++refreshGeneration_;
  wifiConnected = wifiConnected_;
  publish(Snapshot{}); // invalidate old-location weather atomically with configuration change
  portEXIT_CRITICAL(&controlMux_);
  BootDiagnostics::printf("[WEATHER] postal accepted; refresh requested; wifi_connected=%s\n",
    wifiConnected ? "yes" : "no");
  return true;
}
String WeatherService::postalCode() const {
  char copy[POSTAL_CODE_BYTES] = {};
  portENTER_CRITICAL(&controlMux_);
  memcpy(copy, postalCode_, sizeof(copy));
  portEXIT_CRITICAL(&controlMux_);
  return String(copy);
}
bool WeatherService::hasConfiguredLocation() const {
  char copy[POSTAL_CODE_BYTES] = {};
  portENTER_CRITICAL(&controlMux_);
  memcpy(copy, postalCode_, sizeof(copy));
  portEXIT_CRITICAL(&controlMux_);
  WeatherLocation::Query parsed;
  return WeatherLocation::parse(copy,parsed);
}
bool WeatherService::stopRequested() const {
  portENTER_CRITICAL(&controlMux_);
  const bool requested = stopRequested_;
  portEXIT_CRITICAL(&controlMux_);
  return requested;
}
bool WeatherService::isConfigGenerationCurrent(uint32_t generation) const {
  portENTER_CRITICAL(&controlMux_);
  const bool current = configGeneration_ == generation;
  portEXIT_CRITICAL(&controlMux_);
  return current;
}
WeatherService::Snapshot WeatherService::snapshot() const {
  Snapshot copy;
  portENTER_CRITICAL(&snapshotMux_); copy = snapshot_; portEXIT_CRITICAL(&snapshotMux_);
  return copy;
}
void WeatherService::publish(const Snapshot& value) {
  portENTER_CRITICAL(&snapshotMux_); snapshot_ = value; portEXIT_CRITICAL(&snapshotMux_);
}
bool WeatherService::publishForConfig(const Snapshot& value,uint32_t generation){
  portENTER_CRITICAL(&controlMux_);
  const bool current=configGeneration_==generation&&!stopRequested_;
  if(current)publish(value);
  portEXIT_CRITICAL(&controlMux_);
  return current;
}
void WeatherService::requestRefresh() {
  portENTER_CRITICAL(&controlMux_);
  ++refreshGeneration_;
  portEXIT_CRITICAL(&controlMux_);
}
void WeatherService::requestStop() {
  if (!taskHandle_) return;
  bool changed = false;
  portENTER_CRITICAL(&controlMux_);
  if (!stopRequested_) {
    wifiConnected_ = false;
    stopRequested_ = true;
    changed = true;
  }
  portEXIT_CRITICAL(&controlMux_);
  if (changed) BootDiagnostics::write("[WEATHER][TASK] cooperative stop requested");
}
bool WeatherService::pollLifecycle() {
  if (!taskHandle_) return true;
  portENTER_CRITICAL(&lifecycleMux_);
  const bool completed = completionPending_;
  portEXIT_CRITICAL(&lifecycleMux_);
  if (!completed || eTaskGetState(taskHandle_) != eSuspended) return false;

  // The worker has suspended itself after its final service access. Deleting a
  // non-running task from the loop context releases its TCB and stack here.
  TaskHandle_t retired = taskHandle_;
  vTaskDelete(retired);
  taskHandle_ = nullptr;
  portENTER_CRITICAL(&lifecycleMux_);
  completionPending_ = false;
  portEXIT_CRITICAL(&lifecycleMux_);
  portENTER_CRITICAL(&controlMux_);
  stopRequested_ = false;
  portEXIT_CRITICAL(&controlMux_);

  portENTER_CRITICAL(&snapshotMux_);
  snapshot_.fetching=false; snapshot_.stale=true;
  portEXIT_CRITICAL(&snapshotMux_);
  BootDiagnostics::write("[WEATHER][TASK] worker externally retired; task memory released");
  return true;
}
void WeatherService::waitForStop() {
  if (!taskHandle_) return;
  BootDiagnostics::write("[WEATHER][TASK] legacy blocking wait; polling external retire state");
  while (taskHandle_) {
    if (pollLifecycle()) break;
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}
void WeatherService::stop() {
  requestStop();
  waitForStop();
}
void WeatherService::update(bool wifiConnected) {
  static bool lastReported = false;
  static bool reportedOnce = false;
  portENTER_CRITICAL(&controlMux_);
  wifiConnected_ = wifiConnected;
  portEXIT_CRITICAL(&controlMux_);
  if (!reportedOnce || wifiConnected != lastReported) {
    reportedOnce = true;
    lastReported = wifiConnected;
    BootDiagnostics::printf("[WEATHER] data-service WiFi=%s postal_configured=%s\n",
      wifiConnected ? "connected" : "disconnected",
      hasConfiguredLocation() ? "yes" : "no");
  }
}
void WeatherService::taskEntry(void* context) {
  WeatherService* self = static_cast<WeatherService*>(context);
  self->taskLoop();

  // Publish completion before suspending. The loop owns task deletion and
  // therefore the only point at which the task stack is considered retired.
  portENTER_CRITICAL(&self->lifecycleMux_);
  self->completionPending_ = true;
  portEXIT_CRITICAL(&self->lifecycleMux_);
  vTaskSuspend(nullptr);
  // A suspended worker must never resume; its owner deletes it externally.
  for (;;) vTaskSuspend(nullptr);
}
void WeatherService::taskLoop() {
  BootDiagnostics::write("[WEATHER] worker task entered");
  BootDiagnostics::printf("[WEATHER][MEM] stage=worker_start free_heap=%u max_block=%u min_free=%u task_stack_high_water=%u",
    static_cast<unsigned>(ESP.getFreeHeap()),
    static_cast<unsigned>(ESP.getMaxAllocHeap()),
    static_cast<unsigned>(ESP.getMinFreeHeap()),
    static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  bool waitingLogged = false;
  uint32_t handledRefreshGeneration = 0;
  uint32_t handledConfigGeneration = 0;

  for (;;) {
    char postal[POSTAL_CODE_BYTES] = {};
    bool stop = false;
    bool wifiConnected = false;
    uint32_t refreshGeneration = 0;
    uint32_t configGeneration = 0;
    portENTER_CRITICAL(&controlMux_);
    memcpy(postal, postalCode_, sizeof(postal));
    stop = stopRequested_;
    wifiConnected = wifiConnected_;
    refreshGeneration = refreshGeneration_;
    configGeneration = configGeneration_;
    portEXIT_CRITICAL(&controlMux_);

    if (stop) {
      BootDiagnostics::printf("[WEATHER][STACK] stage=before_stop high_water_raw=%u",
        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
      portENTER_CRITICAL(&snapshotMux_);
      snapshot_.fetching=false; snapshot_.stale=true;
      portEXIT_CRITICAL(&snapshotMux_);
      BootDiagnostics::write("[WEATHER][TASK] stop requested; worker retiring");
      return;
    }

    const uint32_t now = millis();
    WeatherLocation::Query parsed;
    const bool configured = WeatherLocation::parse(postal,parsed);
    const bool refreshDue = refreshGeneration != handledRefreshGeneration;
    const bool configChanged = configGeneration != handledConfigGeneration;
    const bool intervalDue = !lastAttemptMs_ || now - lastAttemptMs_ >= kRefreshIntervalMs;
    const bool due = refreshDue || configChanged || intervalDue;

    if (!configured && !waitingLogged) {
      BootDiagnostics::write("[WEATHER] waiting: no valid postal code configured");
      waitingLogged = true;
    }
    if (configured) waitingLogged = false;
    if (!wifiConnected && configured && due) {
      static bool wifiWaitLogged = false;
      if (!wifiWaitLogged) {
        BootDiagnostics::write("[WEATHER] waiting: data-service WiFi is not connected");
        wifiWaitLogged = true;
      }
    }

    if (wifiConnected && due && configured) {
      BootDiagnostics::printf("[WEATHER] refresh starting postal='%s' requested=%s",
        postal, refreshDue || configChanged ? "yes" : "no");
      handledRefreshGeneration = refreshGeneration;
      handledConfigGeneration = configGeneration;
      lastAttemptMs_ = now;
      Snapshot current = snapshot();
      current.fetching = true;
      if(!publishForConfig(current,configGeneration))continue;

      Snapshot fresh;
      const bool refreshed = fetchWeather(postal, fresh);
      BootDiagnostics::printf("[WEATHER][STACK] stage=after_refresh high_water_raw=%u",
        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));

      if (stopRequested()) continue;
      if (!isConfigGenerationCurrent(configGeneration)) {
        BootDiagnostics::write("[WEATHER] discarded result: postal-code configuration changed during fetch");
        continue;
      }
      if (refreshed) {
        fresh.valid = true;
        fresh.stale = false;
        fresh.fetching = false;
        fresh.updatedAtMs = millis();
        if(!publishForConfig(fresh,configGeneration))continue;
        BootDiagnostics::printf("[WEATHER] updated location=%s temperature=%d C", fresh.location, fresh.temperatureC);
      } else {
        current = snapshot();
        current.fetching = false;
        current.stale = true;
        if(!publishForConfig(current,configGeneration))continue;
        BootDiagnostics::write("[WEATHER] update failed; keeping only same-location snapshot");
        lastAttemptMs_ = millis() - kRefreshIntervalMs + kRetryIntervalMs;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
bool WeatherService::fetchJson(const String& url, String& body) {
  if (stopRequested()) return false;
  const char* requestType = url.indexOf("openplzapi.org") >= 0 ? "postcode" :
    url.indexOf("geocoding-api.open-meteo.com") >= 0 ? "geocoding" :
    url.indexOf("current_weather") >= 0 ? "current" : "forecast";
  BootDiagnostics::printf("[WEATHER] HTTP request start type=%s\n", requestType);
  body.clear();

  WiFiClientSecure client; client.setTimeout(8000); client.useBuiltinCACertBundle();
  HTTPClient http; http.setConnectTimeout(5000); http.setTimeout(8000); http.setReuse(false);
  if (!http.begin(client, url)) {
    BootDiagnostics::printf("[WEATHER] HTTP begin failed type=%s\n", requestType);
    return false;
  }
  if (stopRequested()) {
    http.end();
    return false;
  }

  const int status = http.GET();
  if (stopRequested()) {
    http.end();
    return false;
  }
  BootDiagnostics::printf("[WEATHER] HTTP response type=%s status=%d\n", requestType, status);
  if (status != HTTP_CODE_OK) {
    BootDiagnostics::printf("[WEATHER] HTTP status=%d error=%s\n",
      status, http.errorToString(status).c_str());
    http.end();
    return false;
  }

  const int length = http.getSize();
  if (length > static_cast<int>(kMaxJsonBytes)) {
    BootDiagnostics::printf("[WEATHER] JSON too large: %d bytes\n", length);
    http.end();
    return false;
  }

  if (stopRequested()) {
    http.end();
    return false;
  }

  // This sink also limits chunked and unknown-length responses. A short
  // write makes HTTPClient abort instead of growing the String past the cap.
  BoundedStringStream boundedBody(body, kMaxJsonBytes);
  const int copiedBytes = http.writeToStream(&boundedBody);
  http.end();
  if (stopRequested()) {
    body.clear();
    return false;
  }

  if (copiedBytes < 0 || static_cast<size_t>(copiedBytes) != body.length()) {
    BootDiagnostics::printf(
      "[WEATHER] bounded HTTP body read failed type=%s result=%d bytes=%u limit=%u\n",
      requestType, copiedBytes, static_cast<unsigned>(body.length()),
      static_cast<unsigned>(kMaxJsonBytes));
    body.clear();
    return false;
  }

  BootDiagnostics::printf("[WEATHER] HTTP body type=%s bytes=%u\n",
    requestType, static_cast<unsigned>(body.length()));
  if (body.length() <= 16) {
    BootDiagnostics::printf("[WEATHER] invalid body size type=%s bytes=%u\n",
      requestType, static_cast<unsigned>(body.length()));
    body.clear();
    return false;
  }
  return true;
}

bool WeatherService::fetchWeather(const char* location, Snapshot& result) {
  WeatherLocation::Query query;
  if(!WeatherLocation::parse(location,query))return false;
  double latitude=query.latitude,longitude=query.longitude;
  if(query.coordinates){
    snprintf(result.location,sizeof(result.location),"%.4f, %.4f",latitude,longitude);
  }else{
    auto geocode=[&](const String& name)->bool{
      String body;
      String url=String("https://geocoding-api.open-meteo.com/v1/search?name=")+
        urlEncode(name)+"&count=5&language="+GalaxyLocale::code()+"&format=json";
      if(query.country[0])url+=String("&countryCode=")+query.country;
      if(stopRequested()||!fetchJson(url,body))return false;
      JsonDocument filter;
      filter["results"][0]["latitude"]=true;filter["results"][0]["longitude"]=true;
      filter["results"][0]["name"]=true;filter["results"][0]["country_code"]=true;
      filter["results"][0]["admin1"]=true;
      JsonDocument doc;
      if(deserializeJson(doc,body,DeserializationOption::Filter(filter)))return false;
      body=String();
      const JsonArrayConst matches=doc["results"].as<JsonArrayConst>();
      for(JsonObjectConst place:matches){
        if(place["latitude"].isNull()||place["longitude"].isNull())continue;
        const double lat=place["latitude"].as<double>(),lon=place["longitude"].as<double>();
        if(!isfinite(lat)||!isfinite(lon)||lat<-90||lat>90||lon<-180||lon>180)continue;
        const char* country=place["country_code"]|"";
        if(query.country[0]&&strcmp(country,query.country)!=0)continue;
        latitude=lat;longitude=lon;
        copyUtf8(result.country,sizeof(result.country),country);
        const char* city=place["name"]|"";
        const char* region=place["admin1"]|"";
        if(nameFitsFont(city)){
          char label[96]{};
          if(region[0]&&nameFitsFont(region)&&strcmp(city,region)!=0)
            snprintf(label,sizeof(label),"%s, %s",city,region);
          else snprintf(label,sizeof(label),"%s",city);
          copyUtf8(result.location,sizeof(result.location),label);
        }else snprintf(result.location,sizeof(result.location),"%.4f, %.4f",lat,lon);
        return true;
      }
      return false;
    };
    bool resolved=geocode(query.place);
    // Keep the existing German-postcode migration/fallback, without imposing
    // Germany on an explicitly selected foreign location.
    if(!resolved&&query.germanPostal&&!stopRequested()){
      String localityBody;
      if(fetchJson(String("https://openplzapi.org/de/Localities?postalCode=")+query.place+"&page=1&pageSize=5",localityBody)){
        String city;
        {
          JsonDocument doc;
          if(!deserializeJson(doc,localityBody)){
            JsonArrayConst localities=doc.as<JsonArrayConst>();
            JsonObjectConst first=localities[0];
            const char* municipality=first["municipality"]["name"]|"";
            city=municipality[0]?municipality:(first["name"]|"");
            city.trim();
            if(city.endsWith(", Stadt"))city.remove(city.length()-7);
          }
        }
        localityBody=String();
        if(city.length())resolved=geocode(city);
      }
    }
    if(!resolved)return false;
  }
  if(stopRequested())return false;
  // Open-Meteo automatically resolves the selected location's timezone for
  // daily boundaries. The station's clock/UTC decoder synchronization is untouched.
  const String forecastUrl=String("https://api.open-meteo.com/v1/forecast?latitude=")+String(latitude,4)+
    "&longitude="+String(longitude,4)+
    "&current=temperature_2m,apparent_temperature,relative_humidity_2m,pressure_msl,wind_speed_10m,weather_code"
    "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max,weather_code"
    "&forecast_days=5&timezone=auto&temperature_unit=celsius&wind_speed_unit=kmh";
  String body;
  if(!fetchJson(forecastUrl,body)||stopRequested())return false;
  JsonDocument filter;
  for(const char* field:{"temperature_2m","apparent_temperature","relative_humidity_2m","pressure_msl","wind_speed_10m","weather_code"})
    filter["current"][field]=true;
  for(const char* field:{"time","temperature_2m_max","temperature_2m_min","precipitation_probability_max","weather_code"})
    filter["daily"][field][0]=true;
  JsonDocument doc;
  if(deserializeJson(doc,body,DeserializationOption::Filter(filter)))return false;
  body=String();
  const JsonObjectConst current=doc["current"];
  const JsonObjectConst daily=doc["daily"];
  const JsonArrayConst dates=daily["time"].as<JsonArrayConst>();
  if(current.isNull()||dates.size()!=FORECAST_DAYS)return false;
  result.temperatureC=roundedTemperature(current["temperature_2m"]);
  if(result.temperatureC==INT16_MIN)return false;
  result.feelsLikeC=roundedTemperature(current["apparent_temperature"]);
  result.humidity=boundedPercent(current["relative_humidity_2m"]);
  result.pressureHpa=boundedMetric(current["pressure_msl"],1500);
  result.windKmh=boundedMetric(current["wind_speed_10m"],500);
  result.weatherCode=weatherCode(current["weather_code"]);
  copyUtf8(result.description,sizeof(result.description),weatherDescription(result.weatherCode));
  int previousDay=0;
  for(uint8_t i=0;i<FORECAST_DAYS;++i){
    const char* date=dates[i]|"";
    int year=0,month=0,day=0;
    if(strlen(date)!=10||date[4]!='-'||date[7]!='-'||sscanf(date,"%4d-%2d-%2d",&year,&month,&day)!=3||!WeatherLocation::validDate(year,month,day))return false;
    const int serial=WeatherLocation::civilDayNumber(year,unsigned(month),unsigned(day));
    if(i&&serial!=previousDay+1)return false;
    previousDay=serial;
    auto& d=result.days[i];
    d.maximumC=roundedTemperature(daily["temperature_2m_max"][i]);
    d.minimumC=roundedTemperature(daily["temperature_2m_min"][i]);
    d.precipitationChance=boundedPercent(daily["precipitation_probability_max"][i]);
    d.weatherCode=weatherCode(daily["weather_code"][i]);
    copyUtf8(result.weekdays[i],sizeof(result.weekdays[i]),i==0?GalaxyLocale::ProgramText::WeatherToday:weekdayName(WeatherLocation::weekday(year,month,day)));
  }
  result.precipitation=result.days[0].precipitationChance;
  BootDiagnostics::write("[WEATHER] Open-Meteo current + 5 local forecast days parsed");
  return true;
}
