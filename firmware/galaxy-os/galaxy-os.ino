#include <Arduino.h>
#include <esp_system.h>
#include <LovyanGFX.hpp>
#include <LittleFS.h>
#include <time.h>
#include <math.h>
#include "src/radio/RadioCore.h"
#include "src/programmes/ProgrammeMonitors.h"
#include "src/programmes/CwTrainer.h"
#include "src/radio/BandManager.h"
#include "src/radio/DecoderFrequencyList.h"
#include "src/radio/MemoryService.h"
#include "src/radio/ScanService.h"
#include "src/radio/SeekService.h"
#include "src/system/PerformanceManager.h"
#include "src/system/BootDiagnostics.h"
#include "src/system/MemoryManager.h"
#include "src/system/ClockService.h"
#include "src/system/UtcDateTimeEditor.h"
#include "src/display/RdsViewOptions.h"
#include "src/locale/ProgramText.h"
#include "src/system/MoonCalendar.h"
#include "src/eibi/EiBiService.h"
#include "src/eibi/EiBiOnAir.h"
#include "src/radio/BandOpeningService.h"
#include "src/programmes/RfSweepMonitor.h"
#include "src/display/DisplayDriver.h"
#include "src/display/ats/AtsLayoutCatalog.h"
#include "src/display/ats/AtsLayoutState.h"
#include "src/display/GalaxyOsBootImage.h"
#include "src/input/EncoderInput.h"
#include "src/input/FrequencyKeypad.h"
#include "src/network/WifiClient.h"
#include "src/network/NetworkWorkerCoordinator.h"
#include "src/network/TcpRemoteService.h"
#include "src/network/WebReceiver.h"
#include "src/network/BleAdhocService.h"
#include "src/network/BleHidService.h"
#include "src/programmes/VfoService.h"
#include "src/programmes/DualRxService.h"
#include "src/programmes/NativeSpectrumService.h"
#include "src/weather/WeatherService.h"
#include "src/logo/StationLogoClient.h"
#include "src/system/PartitionDiagnostics.h"
#include "src/storage/StorageDiscovery.h"
#include "src/storage/FileManager.h"
#include "src/settings/SettingsStore.h"
#include "src/menus/MenuSSB.h"
#include "src/menus/MenuModelCatalog.h"
#include "src/tuner/SsbPatchManager.h"
#include "src/audio/AudioCaptureService.h"
#include "src/cw/CwDecoderService.h"
#include "src/cw/CwSession.h"
#include "src/digital/rtty/RttySession.h"
#include "src/digital/navtex/NavtexSession.h"
#include "src/digital/wefax/WefaxSession.h"
#include "src/digital/js8/Js8Session.h"
#include "src/digital/psk/Psk31Session.h"
#include "src/digital/aprs/HfAprsSession.h"
#include "src/digital/sstv/SstvSession.h"
#include "src/digital/olivia/OliviaSession.h"
#include "src/digital/wspr/WsprSession.h"
#include "src/digital/hell/FeldHellSession.h"
#include "src/digital/ftx/FtxDecoderService.h"
#include "src/digital/ftx/FtxLogService.h"

namespace {
constexpr uint32_t SERIAL_BAUD = 115200;
static_assert(static_cast<uint8_t>(WifiClient::Mode::OFF) == 0 &&
  static_cast<uint8_t>(WifiClient::Mode::AP_ONLY) == 1 &&
  static_cast<uint8_t>(WifiClient::Mode::AP_CONNECT) == 2 &&
  static_cast<uint8_t>(WifiClient::Mode::CONNECT) == 3 &&
  static_cast<uint8_t>(WifiClient::Mode::SYNC_ONLY) == 4,
  "ATS Wi-Fi selector must preserve the existing WifiClient mode IDs");


constexpr uint32_t DEFAULT_FM_FREQUENCY_KHZ = 95400;
PerformanceManager performance;
ClockService systemClock;
EiBiService eibi;
EiBiOnAir::Service eibiOnAirUiService;
BandOpeningService bandMonitor;
uint8_t bandMonitorPage=0;
RadioCore radio;
ProgrammeMonitors::Service programmeMonitors;
RfSweep::Service rfSweep;
CwTrainer::Service cwTrainer;
MemoryService memories;
ScanService scanner;
SeekService seeker;
uint8_t selectedMemorySlot = 0;
bool scanBackSelected = false;
bool squelchMenuSnr = false;
bool memoryEditActive = false;
uint8_t memoryEditCursor = 0;
char memoryEditName[16] = {};
DisplayDriver display;
bool bootSplashActive = false;
SettingsStore settingsStore;
bool brightnessSavePending = false;
bool themeSavePending = false;
EncoderInput encoder;
FrequencyKeypad frequencyKeypad;
AudioCaptureService audioCapture;
CwDecoderService cwDecoder;
CwSession::Controller cwSession;
RttyService rttyDecoder;
RttySession::Controller rttySession;
NavtexService navtexDecoder;
NavtexSession::Controller navtexSession;
WefaxService wefaxDecoder;
WefaxSession::Controller wefaxSession;
Js8RxService js8Decoder;
Js8Session::Controller js8Session;
Psk31Service pskDecoder;
Psk31Session::Controller pskSession;
HfAprsService hfAprsDecoder;
HfAprsSession::Controller hfAprsSession;
SstvService sstvDecoder;
SstvSession::Controller sstvSession;
OliviaService oliviaDecoder;
OliviaSession::Controller oliviaSession;
WsprService wsprDecoder;
WsprSession::Controller wsprSession;
FeldHellService feldHellDecoder;
FeldHellSession::Controller feldHellSession;
FtxDecoderService ftxDecoder;
FtxLogService ftxLog;
FtxUiState ftxUiState;
FmAudioFftService fmAudioFft;
WifiClient wifi;
TcpRemoteService tcpRemote;
WebReceiver webReceiver;
bool usbRemoteEnabled = false;
VfoAB::Service vfoAB;
DualRx::Service dualRx;
NativeSpectrum::Service nativeSpectrum;
bool vfoLoaded=false;
BleAdhocService bleAdhoc;
BleHidService bleHid;
uint8_t bleMode=0;
bool bleModePending=false,bleUnpairConfirm=false,bleUnpairPending=false;
bool chooseBleMode(uint8_t mode){
  if(!settingsStore.saveBleMode(mode))return false;
  if(mode!=bleMode||mode==0){bleHid.request(false);bleAdhoc.request(false);}
  bleMode=mode;bleModePending=true;bleUnpairPending=false;return true;
}
bool wifiPausedForDecoder = false;
TunerAudioOutputState ftxAudioOutputBefore{};
bool ftxAudioOutputSnapshotValid = false;
bool eibiDownloadPending = false;
uint32_t eibiDownloadRequestedAtMs = 0;
uint32_t eibiNoticeResultAtMs=0;
uint8_t eibiNoticeResult=0;
const char* eibiNoticeError=nullptr;
WeatherService weatherService;
StationLogoClient stationLogoClient;
NetworkWorkerCoordinator networkWorkers;
uint32_t lastStatusMs = 0;
uint32_t lastFtxLogUpdateMs = 0;
uint32_t lastObservedFmFrequencyKHz = DEFAULT_FM_FREQUENCY_KHZ;
uint32_t fmFrequencyChangedAtMs = 0;
bool fmFrequencySavePending = false;
int32_t pendingTuneDelta = 0;
uint32_t pendingTuneChangedAtMs = 0;
constexpr uint32_t kEncoderTuneSettleMs = 2000;
constexpr uint32_t kLiveTuneMinIntervalMs=80; // single coalesced tune per interval
uint32_t lastLiveTuneAtMs=0;
uint8_t lastObservedVolume = 32;
uint32_t volumeChangedAtMs = 0;
bool volumeSavePending = false;
uint32_t encoderEventCount = 0;
const char* lastEncoderEvent = "WAIT";
bool menuOpen = false;
bool quickMenuActive = false;
uint8_t physSelectedArea=0;
bool physDigitEditing=false;
uint8_t quickMenuSelection = 0;
bool quickWaterfallSpeedActive = false;
bool sliderAdjustmentActive = false;
bool bfoAdjustmentActive = false;
bool bfoSavePending = false;
bool frequencyCursorActive = false;
uint8_t frequencyCursorPos = 0;
uint8_t cursorBandIndex = 0xFF;
RadioModulation cursorModulation = static_cast<RadioModulation>(0xFF);
uint16_t cursorStepKHz = 0;
uint8_t rdsViewMode=RdsViewOptions::kDefault;
UtcDateTimeEditor::State dateTimeEditor;
uint8_t menuPage = 0;
uint8_t menuSelection = 0;
void closeBandMonitor(){bandMonitor.requestStop();menuPage=46;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,MiniOsMenu::MenuEntryId::ProgrammeHfBandMonitor);}
void closeEibiOnAir(){eibiOnAirUiService.close();menuPage=46;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,MiniOsMenu::MenuEntryId::ProgrammeEibiOnAir);}
void closeCwTrainer(){cwTrainer.close();menuPage=46;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,MiniOsMenu::MenuEntryId::ProgrammeCwTrainer);}
uint8_t atsSettingsReturnPage = 0;
uint8_t atsSettingsReturnSelection = 0;
bool atsSettingsReturnActive = false;
void setAtsSettingsReturn(uint8_t page, uint8_t selection) {
  atsSettingsReturnPage = page;
  atsSettingsReturnSelection = selection;
  atsSettingsReturnActive = true;
}
void returnFromAtsSettingsChild(uint8_t fallbackPage, uint8_t fallbackSelection) {
  if (atsSettingsReturnActive) {
    menuPage = atsSettingsReturnPage;
    menuSelection = atsSettingsReturnSelection;
    if (menuPage == 0 || menuPage == 49) atsSettingsReturnActive = false;
  } else {
    menuPage = fallbackPage;
    menuSelection = fallbackSelection;
  }
}
int16_t lastDecoderPreviewSelection = -1;
int16_t pendingDecoderPreview = -1;
uint32_t pendingDecoderPreviewChangedAtMs = 0;
struct DecoderPresetRadioSnapshot { uint8_t bandIndex=0; RadioModulation modulation=RadioModulation::AM; uint32_t frequencyKHz=0; int16_t bfoOffsetHz=0; uint8_t bandwidthChoice=0; uint8_t stepChoice=0; };
DecoderPresetRadioSnapshot decoderPresetOriginalRadio;
bool decoderPresetSnapshotValid=false;
bool captureDecoderPresetRadioState() {
  if(decoderPresetSnapshotValid || !radio.isReady()) return decoderPresetSnapshotValid;
  const RadioSnapshot& state=radio.snapshot();
  decoderPresetOriginalRadio.bandIndex=radio.currentBandIndex();
  decoderPresetOriginalRadio.modulation=state.modulation;
  decoderPresetOriginalRadio.frequencyKHz=state.frequencyKHz;
  decoderPresetOriginalRadio.bfoOffsetHz=radio.bfoOffsetHz();
  decoderPresetOriginalRadio.bandwidthChoice=radio.bandwidthChoice();
  decoderPresetOriginalRadio.stepChoice=radio.stepChoice();
  decoderPresetSnapshotValid=true;
  return true;
}
bool restoreDecoderPresetRadioState() {
  if(!decoderPresetSnapshotValid) return true;
  bool restored=radio.selectBand(decoderPresetOriginalRadio.bandIndex);
  if(restored && radio.snapshot().modulation!=decoderPresetOriginalRadio.modulation)
    restored=radio.setModulation(decoderPresetOriginalRadio.modulation);
  if(restored) restored=radio.tune(decoderPresetOriginalRadio.frequencyKHz);
  if(restored) restored=radio.setBandwidthChoice(decoderPresetOriginalRadio.bandwidthChoice);
  if(restored) restored=radio.setStepChoice(decoderPresetOriginalRadio.stepChoice);
  if(restored) restored=radio.setBfoOffsetHz(decoderPresetOriginalRadio.bfoOffsetHz);
  if(restored) {
    decoderPresetSnapshotValid=false;
    display.notifyTuning();
    BootDiagnostics::write("[DECODER PREVIEW] original radio state restored");
  } else BootDiagnostics::write("[DECODER PREVIEW] restore failed; snapshot retained");
  return restored;
}
void commitDecoderPresetRadioState(){decoderPresetSnapshotValid=false;}

struct FtxPresetRadioSnapshot {
  uint8_t bandIndex = 0;
  RadioModulation modulation = RadioModulation::AM;
  uint32_t frequencyKHz = 0;
  int16_t bfoOffsetHz = 0;
  uint8_t bandwidthChoice = 0;
  uint8_t stepChoice = 0;
};
FtxPresetRadioSnapshot ftxPresetOriginalRadio;
bool ftxPresetSnapshotValid = false;
bool ftxPresetPreviewActive = false;
int16_t ftxPresetPreviewedIndex = -1;
uint32_t ftxPresetPreviewChangedAtMs = 0;

struct PendingFtxStartRequest {
  bool active = false;
  FtxMode mode = FtxMode::FT8;
  bool offlineSignalSync = false;
  FtxEngine engine = FtxEngine::Original;
  bool commitPresetPreview = false;
  bool showDecoderUi = true;
  int16_t presetIndex = -1;
  bool replacingActiveSession = false;
  bool networkActivationRequested = false;
  uint32_t generation = 0;
  uint32_t requestedAtMs = 0;
};
PendingFtxStartRequest pendingFtxStart;
// New monitors only use radio when existing owners are idle; no decoder changes.
bool programmeMonitorAllowed(){return radio.isReady()&&!ftxDecoder.active()&&!cwSession.active()&&!rttySession.active()&&!navtexSession.active()&&!wefaxSession.active()&&!js8Session.active()&&!pskSession.active()&&!pskDecoder.running()&&!hfAprsSession.active()&&!hfAprsDecoder.running()&&!sstvSession.active()&&!sstvDecoder.running()&&!oliviaSession.active()&&!wsprSession.active()&&!feldHellSession.active()&&!oliviaDecoder.running()&&!wsprDecoder.running()&&!feldHellDecoder.running()&&!pendingFtxStart.active&&scanner.state()!=ScanService::State::Running&&seeker.state()!=SeekService::State::Running;}
bool manualRadioOwned(){return vfoAB.ownsRadio()||dualRx.ownsRadio()||nativeSpectrum.ownsRadio();}
bool nativeSpectrumPage(){return menuOpen&&(menuPage==NativeSpectrum::kVhfPage||menuPage==NativeSpectrum::kAllPage);}
bool manualProgramAllowed(){return programmeMonitorAllowed()&&!rfSweep.ownsRadio()&&!cwTrainer.active()&&
  pendingTuneDelta==0&&!decoderPresetSnapshotValid&&!ftxPresetPreviewActive&&!ftxPresetSnapshotValid;}
uint32_t manualOriginalFrequency(){return vfoAB.ownsRadio()?vfoAB.originalFrequency():dualRx.ownsRadio()?dualRx.originalFrequency():nativeSpectrum.originalFrequency();}
bool rfSweepPage(){return menuOpen&&(menuPage==RfSweep::kWaterfallPage||menuPage==RfSweep::kBandPage);}
void returnRfSweepMenu(){
  tcpRemote.setLocalSweepActive(false);
  menuOpen=true;menuPage=48;
  menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::RfMonitor,
    rfSweep.tool()==RfSweep::Tool::Band?MiniOsMenu::MenuEntryId::RfBandMonitor:MiniOsMenu::MenuEntryId::RfWaterfall);
  display.notifyTuning();
}
void closeRfSweep() {
  if(rfSweep.ownsRadio()&&!programmeMonitorAllowed())return;
  if(rfSweep.close(radio))returnRfSweepMenu();
}
uint32_t ftxStartRequestGeneration = 0;

bool dateTimeMayChangeUtc() {
  // A deliberate offline radio setting, not a way to override SNTP or
  // an active or pending digital decoder session.
  return wifi.isOff() && !wifi.modeTransitionPending() && !wifi.syncOnlyStartPending() &&
    !ftxDecoder.active() && !pendingFtxStart.active && !js8Session.active() && !pskSession.active() && !hfAprsSession.active() && !sstvSession.active() && !oliviaSession.active()&&!wsprSession.active()&&!feldHellSession.active();
}

void openDateTimeEditor() {
  dateTimeEditor=UtcDateTimeEditor::State{};
  struct tm utc{};
  if(systemClock.getUtc(utc) && utc.tm_year+1900>=UtcDateTimeEditor::kMinYear &&
      utc.tm_year+1900<=UtcDateTimeEditor::kMaxYear) {
    dateTimeEditor.year=static_cast<uint16_t>(utc.tm_year+1900);
    dateTimeEditor.month=static_cast<uint8_t>(utc.tm_mon+1);
    dateTimeEditor.day=static_cast<uint8_t>(utc.tm_mday);
    dateTimeEditor.hour=static_cast<uint8_t>(utc.tm_hour);
    dateTimeEditor.minute=static_cast<uint8_t>(utc.tm_min);
    dateTimeEditor.second=static_cast<uint8_t>(utc.tm_sec);
  }
  dateTimeEditor.blocked=!dateTimeMayChangeUtc();
  menuPage=MiniOsMenu::kDateTimePage;
  menuSelection=0;
}

// Prevent frequency-category screens from shadowing receiver/settings pages.
static_assert(decoderFrequencyCategoryForPage(MiniOsMenu::kWifiInfoPage)<0&&
              decoderFrequencyCategoryForPage(MiniOsMenu::kFmStereoPage)<0&&
              decoderFrequencyCategoryForPage(MiniOsMenu::kFmRegionPage)<0&&
              decoderFrequencyCategoryForPage(Psk31Session::kPage)<0&&
              decoderFrequencyCategoryForPage(HfAprsSession::kPage)<0&&
              decoderFrequencyCategoryForPage(SstvSession::kPage)<0&&
              decoderFrequencyCategoryForPage(OliviaSession::kPage)<0&&
              decoderFrequencyCategoryForPage(WsprSession::kPage)<0&&
              decoderFrequencyCategoryForPage(FeldHellSession::kPage)<0&&
              decoderFrequencyCategoryForPage(Js8Session::kPage)<0,
              "Frequency category page overlaps receiver/settings UI");
static int8_t decoderCategoryForPage(uint8_t page) {
  return decoderFrequencyCategoryForPage(page);
}

FileManager::Entry* fmEntries = nullptr;
char fmPath[96] = "/";
const char* fmMessage = GalaxyLocale::ProgramText::FmReady;
char fmSelectedPath[96] = "";
char fmSelectedName[48] = "";
uint8_t fmCount = 0, fmSelection = 0, fmActionSelection = 0, fmMode = 0;
uint8_t fmPendingAction = 0, fmEditCursor = 0;
char fmEditName[48] = "";
void updateLastFmFrequencyPersistence() {
  if (!radio.isReady()) return;
  const RadioSnapshot& state = radio.snapshot();
  if (state.modulation != RadioModulation::FM) {
    fmFrequencySavePending = false;
    return;
  }

  if (state.frequencyKHz != lastObservedFmFrequencyKHz) {
    lastObservedFmFrequencyKHz = state.frequencyKHz;
    fmFrequencyChangedAtMs = millis();
    fmFrequencySavePending = true;
  }

  // Debounce encoder tuning so NVS is written once after the user stops tuning.
  if (fmFrequencySavePending && millis() - fmFrequencyChangedAtMs >= 1000) {
    const bool saved = settingsStore.saveLastFmFrequencyKHz(lastObservedFmFrequencyKHz);
    Serial.printf("[SETTINGS] last FM frequency %.2f MHz %s\n",
      lastObservedFmFrequencyKHz / 1000.0f, saved ? "saved" : "save failed");
    fmFrequencySavePending = false;
  }
}

void updateVolumePersistence() {
  if (!radio.isReady()) return;
  const uint8_t currentVolume = radio.volume();
  if (currentVolume != lastObservedVolume) {
    lastObservedVolume = currentVolume;
    volumeChangedAtMs = millis();
    volumeSavePending = true;
  }
  if (volumeSavePending && millis() - volumeChangedAtMs >= 1000) {
    const bool saved = settingsStore.saveVolume(lastObservedVolume);
    Serial.printf("[SETTINGS] radio volume=%u/63 %s\n",
      static_cast<unsigned>(lastObservedVolume), saved ? "saved" : "save failed");
    volumeSavePending = false;
  }
}

void saveBrightnessIfPending() {
  if (!brightnessSavePending) return;
  if (settingsStore.saveDisplayBrightness(display.brightness())) {
    Serial.printf("[SETTINGS] display brightness saved: %u/255\n",
      static_cast<unsigned>(display.brightness()));
  } else {
    Serial.println("[SETTINGS] display brightness save failed; current session remains active.");
  }
  brightnessSavePending = false;
}
void saveThemeIfPending() {
  if (!themeSavePending) return;
  if (settingsStore.saveDisplayTheme(display.themeIndex())) {
    Serial.printf("[SETTINGS] display theme saved: %s\n", ThemeManager::at(display.themeIndex()).name);
  } else {
    Serial.println("[SETTINGS] display theme save failed; current session remains active.");
  }
  themeSavePending = false;
}
void closeMenuToRadio(const char* reason) {
  saveBrightnessIfPending();
  saveThemeIfPending();
  menuOpen = false;
  sliderAdjustmentActive = false;
  atsSettingsReturnActive = false;
  menuPage = 0;
  menuSelection = 0;
  Serial.printf("[MENU] returned to radio: %s\n", reason);
}

void queueEibiDownload() {
  if(eibi.downloading()||eibiDownloadPending)return;
  eibiDownloadPending=true;
  eibiDownloadRequestedAtMs=millis();
  eibiNoticeResult=0;eibiNoticeError=nullptr;
}
void requestEibiMenuDownload() {
  wifi.ensureStarted();
  queueEibiDownload();
  closeMenuToRadio("EiBi schedule download");
}
void finishEibiNotice(bool success) {
  eibiNoticeResult=success?WifiNoticeView::kEibiSuccess:WifiNoticeView::kEibiFailure;
  eibiNoticeResultAtMs=millis();
}

static_assert(static_cast<uint8_t>(RadioModulation::FM)==0 && static_cast<uint8_t>(RadioModulation::AM)==1 &&
  static_cast<uint8_t>(RadioModulation::LSB)==2 && static_cast<uint8_t>(RadioModulation::USB)==3, "radio menu mapping");
MiniOsMenu::ChoiceList currentRadioMenuChoices(uint8_t page) {
  const auto modulation = radio.snapshot().modulation;
  return MiniOsMenu::radioChoiceList(page, BandManager::current().type == RadioBandType::FM,
    modulation == RadioModulation::USB || modulation == RadioModulation::LSB,
    radio.canUseModulation(RadioModulation::USB));
}
bool quickWaterfallAvailable() {
  return AtsLayouts::effective(display.layout(),radio.snapshot().modulation==RadioModulation::FM)==AtsLayouts::LiveWaterfallTest;
}
void quickMenuOpen() {
  quickMenuActive = true;
  quickWaterfallSpeedActive = false;
  quickMenuSelection = 0;
  Serial.println("[QUICK MENU] opened");
}
void quickMenuClose() {
  quickMenuActive = false;
  quickWaterfallSpeedActive = false;
  Serial.println("[QUICK MENU] closed");
}
void quickMenuRotate(int16_t steps) {
  const int count=quickWaterfallSpeedActive?MiniOsMenu::kLiveWaterfallClockCount+1:MiniOsMenu::quickMenuItemCount(quickWaterfallAvailable());
  int next = (static_cast<int>(quickMenuSelection) + steps) % count;
  if (next < 0) next += count;
  quickMenuSelection = static_cast<uint8_t>(next);
}
void quickMenuSelect() {
  const bool live=quickWaterfallAvailable();
  if(quickWaterfallSpeedActive){
    if(!live){quickMenuClose();return;}
    if(quickMenuSelection>=MiniOsMenu::kLiveWaterfallClockCount){
      quickWaterfallSpeedActive=false;quickMenuSelection=MiniOsMenu::kQuickWaterfallIndex;return;
    }
    const uint8_t mhz=MiniOsMenu::kLiveWaterfallClockChoices[quickMenuSelection];
    if(performance.setFastWaterfallClock(mhz)){
      const bool saved=settingsStore.saveLiveWaterfallClock(mhz);
      Serial.printf("[SETTINGS] live waterfall CPU=%u MHz %s\n",static_cast<unsigned>(mhz),saved?"saved":"save failed");
    }
    quickMenuClose();return;
  }
  if(live&&quickMenuSelection==MiniOsMenu::kQuickWaterfallIndex){
    quickWaterfallSpeedActive=true;
    quickMenuSelection=MiniOsMenu::liveWaterfallClockIndex(performance.fastWaterfallClock());
    return;
  }
  // Exit leaves the radio screen untouched and opens no submenu.
  if (quickMenuSelection >= MiniOsMenu::quickMenuItemCount(live) - 1) {
    quickMenuClose();
    return;
  }
  quickMenuActive = false;
  menuOpen = true;
  sliderAdjustmentActive = false;
  atsSettingsReturnActive = false;
  switch (quickMenuSelection) {
    case 0: // Decoder submenu; first actionable ATS entry follows the Back row.
      menuPage = 47;
      menuSelection = 1;
      lastDecoderPreviewSelection = -1;
      break;
    case 1: // Volume
      menuPage = 1;
      menuSelection = 1;
      sliderAdjustmentActive = true;
      break;
    case 2: // Band
      menuPage = 8;
      menuSelection = static_cast<uint8_t>(radio.currentBandIndex() + 1);
      break;
    case 3: // Modulation
      menuPage = 16;
      menuSelection = MiniOsMenu::radioChoiceIndex(currentRadioMenuChoices(menuPage), static_cast<uint8_t>(radio.snapshot().modulation));
      break;
    case 4: // Keypad
      menuPage = 19;
      menuSelection = 0;
      frequencyKeypad.open(radio.snapshot());
      break;
    case 5: // Settings
      menuPage = 49;
      menuSelection = 0;
      break;
    default:
      menuOpen = false;
      break;
  }
  Serial.printf("[QUICK MENU] selected item=%u page=%u selection=%u\n",
    static_cast<unsigned>(quickMenuSelection), static_cast<unsigned>(menuPage),
    static_cast<unsigned>(menuSelection));
}
bool cancelPendingFtxStart(const char* reason);

bool suspendWifiForDecoder(const char* reason) {
  // A different decoder owns the next action. Never leave an older FT8
  // request queued to start later after this decoder has taken the audio path.
  if (pendingFtxStart.active && !cancelPendingFtxStart(reason)) {
    BootDiagnostics::write("[FTX][PENDING] decoder switch blocked; pending preview rollback failed");
    return false;
  }
  if (!wifiPausedForDecoder && !wifi.isOff()) {
    wifiPausedForDecoder = true;
    wifi.suspendAndWait();
  }
  return true;
}
void restoreWifiAfterDecoder() {
  if (!wifiPausedForDecoder) return;
  wifiPausedForDecoder = false;
  wifi.ensureStarted();
}

void restoreFtxAudioOutputState() {
  if (!ftxAudioOutputSnapshotValid) return;
  if (radio.restoreAudioOutputState(ftxAudioOutputBefore)) {
    ftxAudioOutputSnapshotValid = false;
    BootDiagnostics::write("[FTX][AUDIO] original speaker/amplifier state restored");
  } else {
    BootDiagnostics::write("[FTX][AUDIO] output restore failed; snapshot retained for retry");
  }
}

bool enterFtxDecoderSession(FtxMode mode, bool offlineSignalSync, FtxEngine engine) {
  if(pskSession.active()||pskDecoder.running()||hfAprsSession.active()||hfAprsDecoder.running()||sstvSession.active()||sstvDecoder.running()||oliviaSession.active()||oliviaDecoder.running()||wsprSession.active()||wsprDecoder.running()||feldHellSession.active()||feldHellDecoder.running())return false;
  // FT8 keeps WLAN alive for NTP. Other existing FTX modes retain their
  // established Wi-Fi-off admission requirement.
  if (mode != FtxMode::FT8 && !suspendWifiForDecoder("superseded by FT4")) return false;
  const bool entered = ftxDecoder.enter(mode, wifi.isOff(),
    systemClock.synchronized(), offlineSignalSync, audioCapture, engine);
  if (!entered) {
    // enter() performs its own partial-start rollback; this extra call is
    // intentionally idempotent and protects alternate failure paths.
    ftxDecoder.exit();
    restoreFtxAudioOutputState();
    restoreWifiAfterDecoder();
    return false;
  }

  if (!ftxAudioOutputSnapshotValid) {
    if (!radio.captureAudioOutputState(ftxAudioOutputBefore)) {
      BootDiagnostics::write("[FTX][AUDIO] could not snapshot output state; aborting decoder start");
      ftxDecoder.exit();
      restoreWifiAfterDecoder();
      return false;
    }
    ftxAudioOutputSnapshotValid = true;
    const bool speakerWasEnabled =
      ftxAudioOutputBefore.amplifierEnabled && !ftxAudioOutputBefore.muted;
    // Keep the amplifier available during FTX while preserving whether the
    // user had audible output enabled before entering the decoder.
    if (!radio.setAudioOutputState(true, !speakerWasEnabled)) {
      BootDiagnostics::write("[FTX][AUDIO] output preparation failed; rolling back decoder start");
      ftxDecoder.exit();
      restoreFtxAudioOutputState();
      restoreWifiAfterDecoder();
      return false;
    }
    BootDiagnostics::printf("[FTX][AUDIO] session active; prior_amp=%u prior_mute=%u",
      ftxAudioOutputBefore.amplifierEnabled ? 1U : 0U,
      ftxAudioOutputBefore.muted ? 1U : 0U);
  }
  return true;
}

void stopFtxDecoderSession() {
  // exit() waits for the worker completion signal before releasing its queue,
  // mutexes and DSP resources. Restore external state only after that point.
  ftxDecoder.exit();
  ftxLog.stop();
  restoreFtxAudioOutputState();
  restoreWifiAfterDecoder();
}
bool failDecoderPresetTune(const char* stage) {
  const bool restored = restoreDecoderPresetRadioState();
  BootDiagnostics::printf("[DECODER PREVIEW] apply failed at %s; rollback=%s",
    stage, restored ? "ok" : "pending");
  return false;
}

bool tuneDecoderPreset(uint8_t presetIndex) {
  if (presetIndex >= kDecoderFrequencyPresetCount) return false;
  const DecoderFrequencyPreset& preset = kDecoderFrequencyPresets[presetIndex];
  // MF NAVTEX USB must only be entered by its dedicated receiver owner.
  if(preset.decoder==DecoderKind::NAVTEX&&preset.frequencyKHz<1800)return false;
  if (!captureDecoderPresetRadioState()) return false;
  // The ALL band spans the SI4735 AM/SSB range and lets these presets cross
  // amateur, maritime and CB allocations without inheriting an old band limit.
  // Any failed stage rolls back instead of leaving a partially changed receiver.
  if (!radio.selectBand(1)) return failDecoderPresetTune("ALL band");
  if (!radio.setModulation(preset.modulation)) return failDecoderPresetTune("modulation");
  if (!radio.setBfoOffsetHz(preset.bfoOffsetHz)) return failDecoderPresetTune("BFO");
  if (!radio.setBandwidthChoice(preset.bandwidthChoice)) return failDecoderPresetTune("bandwidth");
  if (!radio.tune(preset.frequencyKHz)) return failDecoderPresetTune("frequency");
  display.notifyTuning();
  Serial.printf("[DECODER FREQ] %s -> %lu kHz mode=%u\n",
    preset.label, static_cast<unsigned long>(preset.frequencyKHz),
    static_cast<unsigned>(preset.modulation));
  return true;
}
void resetFtxUiHistory() {
  memset(ftxUiState.recentMessages, 0, sizeof(ftxUiState.recentMessages));
  ftxUiState.recentWrite = 0;
  ftxUiState.recentCount = 0;
  ftxUiState.decodedMessageCount = 0;
  ftxUiState.lastProcessedSlot = 0;
  ftxUiState.haveProcessedSlot = false;
}

void updateFtxUiHistory() {
  if (!ftxDecoder.active()) return;
  FtxDecodedMessage messages[FtxDecoderService::kResultCapacity] = {};
  const size_t count = ftxDecoder.copyResults(messages, FtxDecoderService::kResultCapacity);
  if (!count) return;
  uint64_t newestSlot = 0;
  for (size_t i = 0; i < count; ++i)
    if (messages[i].slotId > newestSlot) newestSlot = messages[i].slotId;
  if (!newestSlot || (ftxUiState.haveProcessedSlot && newestSlot <= ftxUiState.lastProcessedSlot)) return;

  uint8_t added = 0;
  for (size_t i = 0; i < count; ++i) {
    if (messages[i].slotId != newestSlot || !messages[i].text[0]) continue;
    ftxUiState.recentMessages[ftxUiState.recentWrite] = messages[i];
    ftxUiState.recentWrite = static_cast<uint8_t>(
      (ftxUiState.recentWrite + 1) % FtxUiState::kRecentCapacity);
    if (ftxUiState.recentCount < FtxUiState::kRecentCapacity) ++ftxUiState.recentCount;
    ++ftxUiState.decodedMessageCount;
    ++added;
  }

  ftxUiState.lastProcessedSlot = newestSlot;
  ftxUiState.haveProcessedSlot = true;
}

bool captureFtxPresetRadioState() {
  if (!radio.isReady()) return false;
  const RadioSnapshot& state = radio.snapshot();
  ftxPresetOriginalRadio.bandIndex = radio.currentBandIndex();
  ftxPresetOriginalRadio.modulation = state.modulation;
  ftxPresetOriginalRadio.frequencyKHz = state.frequencyKHz;
  ftxPresetOriginalRadio.bfoOffsetHz = radio.bfoOffsetHz();
  ftxPresetOriginalRadio.bandwidthChoice = radio.bandwidthChoice();
  ftxPresetOriginalRadio.stepChoice = radio.stepChoice();
  ftxPresetSnapshotValid = true;
  ftxPresetPreviewActive = false;
  ftxPresetPreviewedIndex = -1;
  return true;
}

bool restoreFtxPresetRadioState() {
  if (!ftxPresetSnapshotValid) return true;
  bool restored = radio.selectBand(ftxPresetOriginalRadio.bandIndex);
  if (restored && radio.snapshot().modulation != ftxPresetOriginalRadio.modulation)
    restored = radio.setModulation(ftxPresetOriginalRadio.modulation);
  if (restored) restored = radio.tune(ftxPresetOriginalRadio.frequencyKHz);
  if (restored) restored = radio.setBandwidthChoice(ftxPresetOriginalRadio.bandwidthChoice);
  if (restored) restored = radio.setStepChoice(ftxPresetOriginalRadio.stepChoice);
  if (restored) restored = radio.setBfoOffsetHz(ftxPresetOriginalRadio.bfoOffsetHz);
  if (restored) {
    display.notifyTuning();
    BootDiagnostics::printf("[FTX PREVIEW] restored band=%u freq=%lu mode=%u bfo=%d",
      static_cast<unsigned>(ftxPresetOriginalRadio.bandIndex),
      static_cast<unsigned long>(ftxPresetOriginalRadio.frequencyKHz),
      static_cast<unsigned>(ftxPresetOriginalRadio.modulation),
      static_cast<int>(ftxPresetOriginalRadio.bfoOffsetHz));
  } else {
    BootDiagnostics::write("[FTX PREVIEW] original radio state restore failed; snapshot retained");
  }
  return restored;
}

bool applyFtxPresetPreview(uint8_t presetIndex) {
  if (!ftxPresetSnapshotValid || presetIndex >= kDecoderFrequencyPresetCount) return false;
  const DecoderFrequencyPreset& preset = kDecoderFrequencyPresets[presetIndex];
  int bestBand = -1;
  int allBand = -1;
  uint32_t bestSpan = UINT32_MAX;
  for (uint8_t i = 0; i < radio.bandCount(); ++i) {
    const RadioBandDefinition& band = BandManager::at(i);
    if (band.type == RadioBandType::FM) continue;
    if (band.type == RadioBandType::ALL) allBand = i;
    if (preset.frequencyKHz < band.minimumKHz || preset.frequencyKHz > band.maximumKHz) continue;
    const uint32_t span = band.maximumKHz - band.minimumKHz;
    if (span < bestSpan) {
      bestSpan = span;
      bestBand = i;
    }
  }
  if (bestBand < 0) bestBand = allBand;
  if (bestBand < 0 || !radio.selectBand(static_cast<uint8_t>(bestBand))) return false;
  if (!radio.setModulation(preset.modulation)) return false;
  if (!radio.setBfoOffsetHz(0)) return false;
  if (!radio.setBandwidthChoice(preset.bandwidthChoice)) return false;
  if (!radio.tune(preset.frequencyKHz)) return false;
  display.notifyTuning();
  BootDiagnostics::printf("[FTX PREVIEW] %s -> %lu kHz band=%u",
    preset.label, static_cast<unsigned long>(preset.frequencyKHz),
    static_cast<unsigned>(bestBand));
  return true;
}

void queueFtxPresetPreview() {
  if (!ftxPresetSnapshotValid && !captureFtxPresetRadioState()) {
    BootDiagnostics::write("[FTX PREVIEW] could not capture original radio state");
    return;
  }
  ftxUiState.presetPreviewPending = true;
  ftxPresetPreviewChangedAtMs = millis();
}

bool beginFtxPresetPreview() {
  if (!captureFtxPresetRadioState()) return false;
  ftxUiState.presetPreviewPending = true;
  ftxUiState.presetPreviewActive = false;
  ftxPresetPreviewChangedAtMs = millis();
  return true;
}

bool ensureFtxPresetPreviewSelection(uint8_t presetIndex) {
  if (!ftxPresetSnapshotValid || presetIndex >= kDecoderFrequencyPresetCount) return false;
  if (ftxPresetPreviewActive && !ftxUiState.presetPreviewPending &&
      ftxPresetPreviewedIndex == static_cast<int16_t>(presetIndex)) {
    lastDecoderPreviewSelection = static_cast<int16_t>(presetIndex + 1);
    return true;
  }
  if (ftxPresetPreviewActive && !restoreFtxPresetRadioState()) return false;
  if (!applyFtxPresetPreview(presetIndex)) {
    const bool restored = restoreFtxPresetRadioState();
    ftxPresetPreviewActive = !restored;
    ftxPresetPreviewedIndex = -1;
    ftxUiState.presetPreviewActive = !restored;
    ftxUiState.presetPreviewPending = false;
    lastDecoderPreviewSelection = -1;
    BootDiagnostics::printf("[FTX PREVIEW] apply failed index=%u restore=%s",
      static_cast<unsigned>(presetIndex), restored ? "ok" : "pending");
    return false;
  }
  ftxPresetPreviewActive = true;
  ftxPresetPreviewedIndex = static_cast<int16_t>(presetIndex);
  ftxUiState.presetPreviewActive = true;
  ftxUiState.presetPreviewPending = false;
  lastDecoderPreviewSelection = static_cast<int16_t>(presetIndex + 1);
  return true;
}

bool cancelFtxPresetPreview() {
  ftxUiState.presetPreviewPending = false;
  if (ftxPresetPreviewActive && !restoreFtxPresetRadioState()) return false;
  ftxPresetSnapshotValid = false;
  ftxPresetPreviewActive = false;
  ftxPresetPreviewedIndex = -1;
  ftxUiState.presetPreviewActive = false;
  lastDecoderPreviewSelection = -1;
  return true;
}

void commitFtxPresetPreview() {
  ftxPresetSnapshotValid = false;
  ftxPresetPreviewActive = false;
  ftxPresetPreviewedIndex = -1;
  ftxUiState.presetPreviewPending = false;
  ftxUiState.presetPreviewActive = false;
}

enum class FtxStartRequestResult : uint8_t { Started, Pending, Failed };

void activateFtxDecoderUi(bool showDecoderUi) {
  resetFtxUiHistory();
  lastDecoderPreviewSelection = -1;
  if (!showDecoderUi) return;
  menuOpen = true;
  menuPage = 41;
  menuSelection = 0;
  ftxUiState.viewSelection = 0;
}

bool requestFtxTimeSyncNetwork() {
  if (!wifi.isOff()) return true;
  if (wifi.mode() == WifiClient::Mode::SYNC_ONLY) {
    // A previous SYNC_ONLY attempt may already have consumed its one-shot
    // request. Re-selecting the same mode explicitly schedules a fresh pass.
    if (wifi.syncOnlyStartPending()) return wifi.ensureStarted();
    const bool requested = wifi.setMode(WifiClient::Mode::SYNC_ONLY);
    BootDiagnostics::printf("[FTX][PENDING] SYNC_ONLY retry requested=%u",
      requested ? 1U : 0U);
    return requested;
  }
  const bool started = wifi.ensureStarted();
  BootDiagnostics::printf("[FTX][PENDING] Wi-Fi activation requested=%u mode=%u",
    started ? 1U : 0U, static_cast<unsigned>(wifi.mode()));
  return started;
}

FtxStartRequestResult requestFtxDecoderSession(
    FtxMode mode, bool offlineSignalSync, FtxEngine engine,
    int16_t presetIndex = -1, bool commitPreviewOnSuccess = false,
    bool showDecoderUi = true) {
  if(pskSession.active()||pskDecoder.running()||hfAprsSession.active()||hfAprsDecoder.running()||sstvSession.active()||sstvDecoder.running()||oliviaSession.active()||oliviaDecoder.running()||wsprSession.active()||wsprDecoder.running()||feldHellSession.active()||feldHellDecoder.running())return FtxStartRequestResult::Failed;
  // If a different request supersedes a pending preview transaction, restore
  // the original radio state before dropping that transaction.
  if (pendingFtxStart.active && pendingFtxStart.commitPresetPreview &&
      !commitPreviewOnSuccess) {
    pendingFtxStart.active = false;
    if (!cancelFtxPresetPreview()) {
      BootDiagnostics::write("[FTX][PENDING] superseding request blocked; preview rollback failed");
      return FtxStartRequestResult::Failed;
    }
  }

  // FFT online requires a network connection; never silently arm it offline.
  if (engine == FtxEngine::Experimental && !offlineSignalSync && !wifi.connected()) {
    pendingFtxStart.active = false;
    BootDiagnostics::write("[FFT][START_BLOCKED] WLAN required for online mode");
    return FtxStartRequestResult::Failed;
  }
  const bool waitingForUtc = mode == FtxMode::FT8 &&
    !offlineSignalSync && !systemClock.synchronized();
  if (waitingForUtc) {
    pendingFtxStart.active = true;
    pendingFtxStart.mode = mode;
    pendingFtxStart.offlineSignalSync = offlineSignalSync;
    pendingFtxStart.engine = engine;
    pendingFtxStart.commitPresetPreview = commitPreviewOnSuccess;
    pendingFtxStart.showDecoderUi = showDecoderUi;
    pendingFtxStart.presetIndex = presetIndex;
    pendingFtxStart.replacingActiveSession = ftxDecoder.active();
    pendingFtxStart.networkActivationRequested = false;
    pendingFtxStart.generation = ++ftxStartRequestGeneration;
    pendingFtxStart.requestedAtMs = millis();

    // A pending FT8 request may need NTP. Retry a completed SYNC_ONLY
    // one-shot in the same configured mode, or activate the configured mode.
    pendingFtxStart.networkActivationRequested = requestFtxTimeSyncNetwork();
    BootDiagnostics::printf(
      "[FTX][PENDING] waiting for synchronized UTC generation=%lu engine=%u replace=%u preset=%d",
      static_cast<unsigned long>(pendingFtxStart.generation),
      static_cast<unsigned>(engine),
      pendingFtxStart.replacingActiveSession ? 1U : 0U,
      static_cast<int>(presetIndex));
    return FtxStartRequestResult::Pending;
  }

  pendingFtxStart.active = false;
  if (!enterFtxDecoderSession(mode, offlineSignalSync, engine))
    return FtxStartRequestResult::Failed;
  activateFtxDecoderUi(showDecoderUi);
  return FtxStartRequestResult::Started;
}

void updatePendingFtxStart() {
  if (!pendingFtxStart.active) return;
  if (pendingFtxStart.mode == FtxMode::FT8 &&
      !pendingFtxStart.offlineSignalSync && !systemClock.synchronized()) {
    if (!pendingFtxStart.networkActivationRequested)
      pendingFtxStart.networkActivationRequested = requestFtxTimeSyncNetwork();
    return;
  }

  const PendingFtxStartRequest request = pendingFtxStart;
  pendingFtxStart.active = false;
  if (!enterFtxDecoderSession(request.mode, request.offlineSignalSync,
                              request.engine)) {
    if (request.commitPresetPreview) cancelFtxPresetPreview();
    BootDiagnostics::printf("[FTX][PENDING][START_FAIL] generation=%lu preset=%d",
      static_cast<unsigned long>(request.generation),
      static_cast<int>(request.presetIndex));
    return;
  }

  // A preset preview becomes permanent only after the decoder really entered.
  if (request.commitPresetPreview) commitFtxPresetPreview();
  activateFtxDecoderUi(request.showDecoderUi);
  BootDiagnostics::printf("[FTX][PENDING][START_OK] generation=%lu waited_ms=%lu",
    static_cast<unsigned long>(request.generation),
    static_cast<unsigned long>(millis() - request.requestedAtMs));
}

bool cancelPendingFtxStart(const char* reason) {
  if (!pendingFtxStart.active) return false;
  const PendingFtxStartRequest request = pendingFtxStart;
  pendingFtxStart.active = false;
  ++ftxStartRequestGeneration;
  if (request.commitPresetPreview && !cancelFtxPresetPreview()) {
    BootDiagnostics::printf("[FTX][PENDING][CANCEL_BLOCKED] generation=%lu radio restore failed",
      static_cast<unsigned long>(request.generation));
    return false;
  }
  BootDiagnostics::printf("[FTX][PENDING][CANCEL] generation=%lu reason=%s",
    static_cast<unsigned long>(request.generation), reason ? reason : "unspecified");
  return true;
}

uint8_t ftxPresetCount(uint8_t presetDecoder) {
  const DecoderKind wanted = presetDecoder ? DecoderKind::FT4 : DecoderKind::FT8;
  uint8_t count = 0;
  for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i)
    if (kDecoderFrequencyPresets[i].decoder == wanted) ++count;
  return count;
}
uint8_t ftxPresetIndexAt(uint8_t presetDecoder, uint8_t selection) {
  const DecoderKind wanted = presetDecoder ? DecoderKind::FT4 : DecoderKind::FT8;
  for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i) {
    if (kDecoderFrequencyPresets[i].decoder != wanted) continue;
    if (selection == 0) return i;
    --selection;
  }
  return 0xFF;
}
bool startCwSession(){
  // CW owns its separate 6 kHz capture only after the existing GPIO11
  // subscriber + network workers have retired. Never interrupt active FT8.
  if(pskSession.active()||pskDecoder.running()||hfAprsSession.active()||hfAprsDecoder.running()||sstvSession.active()||sstvDecoder.running()||oliviaSession.active()||oliviaDecoder.running()||wsprSession.active()||wsprDecoder.running()||feldHellSession.active()||feldHellDecoder.running()||js8Session.active()||cwSession.active()||rttySession.active()||navtexSession.active()||wefaxSession.active()||ftxDecoder.active()||webReceiver.busy()||manualRadioOwned()||rfSweep.ownsRadio()||cwTrainer.active()||scanner.state()==ScanService::State::Running||seeker.state()==SeekService::State::Running||!radio.isReady())return false;
  if(!suspendWifiForDecoder("CW start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  if(!cwSession.begin(radio,millis())){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=CwSession::kPage;menuSelection=0;return true;
}
bool startRttySession(float baud=45.45f){
  if(pskSession.active()||pskDecoder.running()||hfAprsSession.active()||hfAprsDecoder.running()||sstvSession.active()||sstvDecoder.running()||oliviaSession.active()||oliviaDecoder.running()||wsprSession.active()||wsprDecoder.running()||feldHellSession.active()||feldHellDecoder.running()||js8Session.active()||rttySession.active()||cwSession.active()||navtexSession.active()||wefaxSession.active()||ftxDecoder.active()||webReceiver.busy()||manualRadioOwned()||rfSweep.ownsRadio()||cwTrainer.active()||scanner.state()==ScanService::State::Running||seeker.state()==SeekService::State::Running||!radio.isReady())return false;
  if(!suspendWifiForDecoder("RTTY start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  if(!rttySession.begin(radio,millis(),baud)){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=RttySession::kPage;menuSelection=0;return true;
}
float currentRttyBaud(){
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){const auto& p=kDecoderFrequencyPresets[i];
    if(p.decoder==DecoderKind::RTTY&&p.frequencyKHz==radio.snapshot().frequencyKHz)return p.recommendedBaud;}
  return 45.45f;
}
bool startNavtexSession(int8_t initial=-1){
  if(pskSession.active()||pskDecoder.running()||hfAprsSession.active()||hfAprsDecoder.running()||sstvSession.active()||sstvDecoder.running()||oliviaSession.active()||oliviaDecoder.running()||wsprSession.active()||wsprDecoder.running()||feldHellSession.active()||feldHellDecoder.running()||js8Session.active()||navtexSession.active()||cwSession.active()||rttySession.active()||wefaxSession.active()||ftxDecoder.active()||webReceiver.busy()||manualRadioOwned()||rfSweep.ownsRadio()||cwTrainer.active()||scanner.state()==ScanService::State::Running||seeker.state()==SeekService::State::Running||!radio.isReady())return false;
  if(!suspendWifiForDecoder("NAVTEX start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  if(!navtexSession.begin(radio,millis(),initial)){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=NavtexSession::kPage;menuSelection=0;return true;
}
int8_t currentNavtexPreset(){
  uint32_t f=radio.snapshot().frequencyKHz;
  if(f==490||f==518)--f;
  return NavtexSession::indexForDial(f);
}
bool startWefaxSession(){
  if(pskSession.active()||pskDecoder.running()||hfAprsSession.active()||hfAprsDecoder.running()||sstvSession.active()||sstvDecoder.running()||oliviaSession.active()||oliviaDecoder.running()||wsprSession.active()||wsprDecoder.running()||feldHellSession.active()||feldHellDecoder.running()||js8Session.active()||wefaxSession.active()||cwSession.active()||rttySession.active()||navtexSession.active()||ftxDecoder.active()||webReceiver.busy()||manualRadioOwned()||rfSweep.ownsRadio()||cwTrainer.active()||scanner.state()==ScanService::State::Running||seeker.state()==SeekService::State::Running||!radio.isReady())return false;
  if(!suspendWifiForDecoder("WEFAX start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  if(!wefaxSession.begin(radio,millis())){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=WefaxSession::kPage;menuSelection=0;return true;
}
bool startJs8Session(){
  if(!programmeMonitorAllowed()||manualRadioOwned()||rfSweep.ownsRadio()||cwTrainer.active()||
     webReceiver.busy()||eibi.downloading()||eibiDownloadPending||!radio.isReady())return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  networkWorkers.requestStopAll();
  if(!js8Session.begin(radio,millis()))return false;
  menuOpen=true;menuPage=Js8Session::kPage;menuSelection=0;return true;
}
bool psk31StartAllowed(){
  return programmeMonitorAllowed()&&!pskDecoder.running()&&!manualRadioOwned()&&!rfSweep.ownsRadio()&&
    !cwTrainer.active()&&!webReceiver.busy()&&!eibi.downloading()&&!eibiDownloadPending&&pendingTuneDelta==0;
}
bool startPsk31Session(psk31::Mode mode){
  if(!psk31StartAllowed())return false;
  if(!suspendWifiForDecoder("PSK31 start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  networkWorkers.requestStopAll();
  if(!pskSession.begin(radio,millis(),mode)){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=Psk31Session::kPage;menuSelection=0;return true;
}
bool startHfAprsSession(){
  if(!psk31StartAllowed()||hfAprsDecoder.running())return false;
  if(!suspendWifiForDecoder("HF APRS start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  networkWorkers.requestStopAll();
  if(!hfAprsSession.begin(radio,millis())){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=HfAprsSession::kPage;menuSelection=0;return true;
}
bool startSstvSession(){
  if(!psk31StartAllowed()||sstvDecoder.running())return false;
  if(!suspendWifiForDecoder("SSTV start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  networkWorkers.requestStopAll();
  if(!sstvSession.begin(radio,millis())){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=SstvSession::kPage;menuSelection=0;return true;
}
bool startOliviaSession(olivia::Mode mode){
  if(!psk31StartAllowed()||oliviaDecoder.running())return false;
  if(!suspendWifiForDecoder("Olivia/Contestia start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  networkWorkers.requestStopAll();
  if(!oliviaSession.begin(radio,millis(),mode)){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=OliviaSession::kPage;menuSelection=0;return true;
}
bool startWsprSession(){
  if(!psk31StartAllowed()||wsprDecoder.running())return false;
  // Do not suspend Wi-Fi until the UTC epoch is valid. The clock service
  // continues SNTP while the waiting view is open.
  if(!wsprSession.begin(radio,millis()))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  networkWorkers.requestStopAll();
  menuOpen=true;menuPage=WsprSession::kPage;menuSelection=0;return true;
}
bool startFeldHellSession(){
  if(!psk31StartAllowed()||feldHellDecoder.running())return false;
  if(!suspendWifiForDecoder("Feld-Hell start"))return false;
  if(fmAudioFft.active())fmAudioFft.exit();
  networkWorkers.requestStopAll();
  if(!feldHellSession.begin(radio,millis())){restoreWifiAfterDecoder();return false;}
  menuOpen=true;menuPage=FeldHellSession::kPage;menuSelection=0;return true;
}
bool startDecoderPreset(uint8_t presetIndex, FtxEngine engine = FtxEngine::Original) {
  if(js8Session.active()||pskSession.active()||pskDecoder.running()||hfAprsSession.active()||hfAprsDecoder.running()||sstvSession.active()||sstvDecoder.running()||oliviaSession.active()||oliviaDecoder.running()||wsprSession.active()||wsprDecoder.running()||feldHellSession.active()||feldHellDecoder.running())return false;
  if (presetIndex >= kDecoderFrequencyPresetCount) return false;
  const DecoderFrequencyPreset& preset = kDecoderFrequencyPresets[presetIndex];
  if((isPskDecoderKind(preset.decoder)||preset.decoder==DecoderKind::HFAPRS||preset.decoder==DecoderKind::SSTV||isOliviaDecoderKind(preset.decoder)||preset.decoder==DecoderKind::WSPR||preset.decoder==DecoderKind::FELDHELL||preset.decoder==DecoderKind::JS8)&&!psk31StartAllowed()){
    restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;pendingDecoderPreview=-1;return false;
  }
  if((preset.decoder==DecoderKind::CW||preset.decoder==DecoderKind::RTTY||preset.decoder==DecoderKind::NAVTEX||preset.decoder==DecoderKind::WEFAX)&&(ftxDecoder.active()||cwSession.active()||rttySession.active()||navtexSession.active()||wefaxSession.active()||webReceiver.busy()))return false;
  if(preset.decoder==DecoderKind::NAVTEX){
    if(!restoreDecoderPresetRadioState())return false;
    lastDecoderPreviewSelection=-1;pendingDecoderPreview=-1;
    return startNavtexSession(NavtexSession::indexForDial(preset.frequencyKHz));
  }
  if (lastDecoderPreviewSelection != static_cast<int16_t>(presetIndex + 1) && !tuneDecoderPreset(presetIndex)) return false;
  if (preset.decoder == DecoderKind::CW) {
    if(!startCwSession()){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=CW queued",preset.label);
    return true;
  }
  if(preset.decoder==DecoderKind::RTTY){
    if(!startRttySession(preset.recommendedBaud)){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=RTTY queued",preset.label);return true;
  }
  if(preset.decoder==DecoderKind::WEFAX){
    if(!startWefaxSession()){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=WEFAX queued",preset.label);return true;
  }
  if(isPskDecoderKind(preset.decoder)){
    const auto pskMode=psk31::modeForBaud(preset.recommendedBaud);
    if(!startPsk31Session(pskMode)){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=%s queued",preset.label,psk31::modeLabel(pskMode));return true;
  }
  if(preset.decoder==DecoderKind::HFAPRS){
    if(!startHfAprsSession()){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=HF APRS queued",preset.label);return true;
  }
  if(preset.decoder==DecoderKind::SSTV){
    if(!startSstvSession()){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=SSTV queued",preset.label);return true;
  }
  if(preset.decoder==DecoderKind::JS8){
    if(js8Decoder.running()||!startJs8Session()){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;pendingDecoderPreview=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=JS8 queued",preset.label);return true;
  }
  if(preset.decoder==DecoderKind::FELDHELL){
    if(!startFeldHellSession()){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=FELD-HELL queued",preset.label);return true;
  }
  if(preset.decoder==DecoderKind::WSPR){
    if(!startWsprSession()){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=WSPR queued",preset.label);return true;
  }
  if(isOliviaDecoderKind(preset.decoder)){
    const auto mode=preset.decoder==DecoderKind::CONTESTIA?olivia::Mode::Contestia:olivia::Mode::Olivia;
    if(!startOliviaSession(mode)){restoreDecoderPresetRadioState();lastDecoderPreviewSelection=-1;return false;}
    lastDecoderPreviewSelection=-1;commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=%s queued",preset.label,olivia::modeLabel(mode));return true;
  }
  if (preset.decoder == DecoderKind::FT8) {
    const bool offlineSignalSync = engine == FtxEngine::Experimental ?
      settingsStore.fftOfflineSync() : settingsStore.ftxOfflineSync();
    const bool commitPreview = ftxPresetSnapshotValid && ftxPresetPreviewActive;
    const FtxStartRequestResult result = requestFtxDecoderSession(
      FtxMode::FT8, offlineSignalSync, engine, static_cast<int16_t>(presetIndex),
      commitPreview, true);
    if (result == FtxStartRequestResult::Failed) {
      lastDecoderPreviewSelection = -1;
      BootDiagnostics::printf("[DECODER] preset=%s kind=FT8 start failed",
        preset.label);
      return false;
    }
    if (result == FtxStartRequestResult::Pending) { commitDecoderPresetRadioState();
      lastDecoderPreviewSelection = -1;
      if (!menuOpen) {
        menuOpen = true;
        menuPage = 47;
        menuSelection = engine == FtxEngine::Experimental ? 5 : 4;
      }
      return true;
    }
    commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=FT8 active wifiOff=%u utc=%u",
      preset.label, wifi.isOff(), systemClock.synchronized());
    return true;
  }
  if (preset.decoder == DecoderKind::FT4) {
    const bool entered = enterFtxDecoderSession(
      FtxMode::FT4, false, engine);
    if (!entered) {
      lastDecoderPreviewSelection = -1;
      BootDiagnostics::printf("[DECODER] preset=%s kind=FT4 start failed; state rolled back",
        preset.label);
      return false;
    }
    menuOpen = true; menuPage = 41; menuSelection = 0;
    ftxUiState.viewSelection = 0;
    resetFtxUiHistory();
    lastDecoderPreviewSelection = -1;
    commitDecoderPresetRadioState();
    BootDiagnostics::printf("[DECODER] preset=%s kind=FT4 active wifiOff=%u utc=%u",
      preset.label, wifi.isOff(), systemClock.synchronized());
    return true;
  }
  commitDecoderPresetRadioState();
  closeMenuToRadio("listen-only decoder frequency selected");
  lastDecoderPreviewSelection = -1;
  return true;
}
uint32_t frequencyCursorStepKHz(uint8_t position, RadioModulation mode) {
  return MiniOsMenu::frequencyLineStep(position, mode == RadioModulation::AM);
}
void syncFrequencyCursor() {
  const RadioSnapshot& s=radio.snapshot();
  const uint8_t choice=radio.stepChoice();
  const uint16_t fmSteps[]={10,50,100,200,1000};
  const uint16_t amSteps[]={1,5,9,10};
  const uint8_t fmIndex=choice<5?choice:4;
  const uint8_t amIndex=choice<4?choice:3;
  const uint16_t step=s.modulation==RadioModulation::FM?fmSteps[fmIndex]:
    (s.modulation==RadioModulation::LSB||s.modulation==RadioModulation::USB?1000:amSteps[amIndex]);
  if(cursorBandIndex==radio.currentBandIndex()&&cursorModulation==s.modulation&&cursorStepKHz==step)return;
  cursorBandIndex=radio.currentBandIndex();cursorModulation=s.modulation;cursorStepKHz=step;
  frequencyCursorPos=static_cast<uint8_t>(max(0,static_cast<int>(log10f(step)*2.0f)+(s.modulation==RadioModulation::AM?6:0)));
  frequencyCursorActive=false;
}
uint8_t frequencyCursorMinimum() { return radio.snapshot().modulation==RadioModulation::FM ? 2 : 0; }
uint8_t frequencyCursorMaximum() {
  const RadioSnapshot& s=radio.snapshot();const int offset=s.modulation==RadioModulation::FM?-2:6;
  const uint32_t maximum=s.bandMaximumKHz?s.bandMaximumKHz:1;
  return static_cast<uint8_t>(max(0,static_cast<int>(log10f(maximum)*2.0f)+offset));
}
bool tuneFrequencyDigit(int16_t delta) {
  const RadioSnapshot& s=radio.snapshot();const uint32_t step=frequencyCursorStepKHz(frequencyCursorPos,s.modulation);
  if(s.modulation==RadioModulation::LSB||s.modulation==RadioModulation::USB){
    const int32_t hz=static_cast<int32_t>(step);
    const int32_t next=static_cast<int32_t>(radio.bfoOffsetHz())+static_cast<int32_t>(delta)*hz;
    if(!radio.setBfoOffsetHz(static_cast<int16_t>(constrain(next,-16000,16000))))return false;
    bfoSavePending=true;
  }else{
    const int64_t next=static_cast<int64_t>(s.frequencyKHz)+static_cast<int64_t>(delta)*step;
    const uint32_t target=static_cast<uint32_t>(constrain(next,static_cast<int64_t>(s.bandMinimumKHz),static_cast<int64_t>(s.bandMaximumKHz)));
    if(!radio.tune(target))return false;
  }
  display.notifyTuning();return true;
}
bool alignFrequencyCursor() {
  const RadioSnapshot& s=radio.snapshot();const uint32_t step=frequencyCursorStepKHz(frequencyCursorPos,s.modulation);
  if(s.modulation==RadioModulation::LSB||s.modulation==RadioModulation::USB){
    const int32_t hz=static_cast<int32_t>(step);
    const int32_t combined=static_cast<int32_t>(s.frequencyKHz*1000UL)+radio.bfoOffsetHz();
    const int32_t rem=((combined%hz)+hz)%hz;
    return radio.setBfoOffsetHz(static_cast<int16_t>(radio.bfoOffsetHz()-rem));
  }
  return radio.tune(constrain(s.frequencyKHz-s.frequencyKHz%step,s.bandMinimumKHz,s.bandMaximumKHz));
}
uint16_t nextSpectrumPeak(const ScanService& scan, uint16_t current, int8_t direction) {
  const uint16_t count=scan.count();
  if(count<3 || !direction) return current;
  uint8_t minR=255,maxR=0;
  for(uint16_t i=0;i<count;++i){const uint8_t v=scan.point(i).rssi;if(v<minR)minR=v;if(v>maxR)maxR=v;}
  const uint8_t threshold=static_cast<uint8_t>(minR+(static_cast<uint16_t>(maxR-minR)*5)/100);
  for(uint16_t offset=1;offset<count;++offset){
    int32_t candidate=static_cast<int32_t>(current)+static_cast<int32_t>(direction)*offset;
    while(candidate<0)candidate+=count;
    candidate%=count;
    if(candidate==0 || candidate==count-1) continue;
    const uint8_t v=scan.point(static_cast<uint16_t>(candidate)).rssi;
    if(v>=threshold && v>=scan.point(static_cast<uint16_t>(candidate-1)).rssi &&
       v>=scan.point(static_cast<uint16_t>(candidate+1)).rssi) return static_cast<uint16_t>(candidate);
  }
  uint16_t best=current;
  for(uint16_t offset=1;offset<count;++offset){
    int32_t candidate=static_cast<int32_t>(current)+static_cast<int32_t>(direction)*offset;
    while(candidate<0)candidate+=count;
    candidate%=count;
    if(scan.point(static_cast<uint16_t>(candidate)).rssi>scan.point(best).rssi) best=static_cast<uint16_t>(candidate);
  }
  return best;
}
void fmMessageSet(const char* m){ fmMessage=m?m:""; }
bool fmEnsureEntries(){
  if(fmEntries) return true;
  const size_t bytes = sizeof(FileManager::Entry) * FileManager::MAX_ENTRIES;
  fmEntries = static_cast<FileManager::Entry*>(
    MemoryManager::allocate(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, "FileManager"));
  if(!fmEntries){
    fmCount = 0;
    fmMessageSet(GalaxyLocale::ProgramText::FmNoRam);
    BootDiagnostics::printf("[FILE MANAGER][ALLOC_FAIL] entries=%u bytes=%u",
      static_cast<unsigned>(FileManager::MAX_ENTRIES), static_cast<unsigned>(bytes));
    return false;
  }
  BootDiagnostics::printf("[FILE MANAGER][ALLOC] entries=%u bytes=%u",
    static_cast<unsigned>(FileManager::MAX_ENTRIES), static_cast<unsigned>(bytes));
  return true;
}
void fmReleaseEntries(){
  if(!fmEntries) return;
  MemoryManager::deallocate(fmEntries);
  fmEntries = nullptr;
  fmCount = 0;
  fmSelection = 0;
  BootDiagnostics::write("[FILE MANAGER][RELEASE] entry table released");
}
void fmRefresh(){
  fmCount = 0;
  if(!fmEntries){ fmMessageSet(GalaxyLocale::ProgramText::FmNoRam); return; }
  if(!FileManager::list(fmPath,fmEntries,FileManager::MAX_ENTRIES,fmCount))
    fmMessageSet(GalaxyLocale::ProgramText::FmUnreadable);
}
void fmParent(){ if(strcmp(fmPath,"/")==0)return; char* p=strrchr(fmPath,47); if(p==fmPath)fmPath[1]=0; else if(p)*p=0; fmSelection=0; fmRefresh(); }
void fmAbortDestination() {
  // Cancel without copying/moving; return to directory of the selected source.
  strncpy(fmPath, fmSelectedPath, sizeof(fmPath)-1);
  fmPath[sizeof(fmPath)-1]=0;
  char* slash = strrchr(fmPath, '/');
  if (slash == fmPath) fmPath[1]=0;
  else if (slash) *slash=0;
  else { fmPath[0]='/'; fmPath[1]=0; }
  fmMode=1; fmSelection=0; fmActionSelection=0; fmRefresh(); fmMessageSet(GalaxyLocale::ProgramText::FmCanceled);
}
void fmOpen(){
  fmMode=0; fmSelection=0; fmActionSelection=0; fmMessageSet("");
  menuPage=6; menuSelection=0;
  if(fmEnsureEntries()) fmRefresh();
}
void fmChoose(uint8_t visual){ if(visual==0){ if(fmMode==3)return; fmParent(); return; } if(fmMode==0 && visual==fmCount+1){fmPendingAction=5;fmEditName[0]=0;fmEditCursor=0;fmMode=4;return;} if(fmMode==0 && visual==fmCount+2){if(atsSettingsReturnActive)returnFromAtsSettingsChild(0,21);else{menuOpen=false;menuPage=0;menuSelection=0;}fmMessageSet(GalaxyLocale::ProgramText::FmExit);return;} uint8_t i=visual-1; if(i>=fmCount)return; if(fmEntries[i].directory){strncpy(fmPath,fmEntries[i].path,sizeof(fmPath)-1);fmPath[sizeof(fmPath)-1]=0;fmSelection=0;fmRefresh();} else {strncpy(fmSelectedPath,fmEntries[i].path,sizeof(fmSelectedPath)-1);fmSelectedPath[sizeof(fmSelectedPath)-1]=0;strncpy(fmSelectedName,fmEntries[i].name,sizeof(fmSelectedName)-1);fmSelectedName[sizeof(fmSelectedName)-1]=0;fmMode=1;fmActionSelection=0;} }
}


void setup() {
  Serial.begin(SERIAL_BAUD); delay(250); performance.begin();
  // Audio capture and digital decoder workers are initialized only on demand.
  systemClock.begin();
  const bool storageReady = StorageDiscovery::begin();
  const bool settingsReady = settingsStore.begin();
  systemClock.setLocalZoneCode(settingsStore.localZoneCode());
  rdsViewMode=settingsStore.rdsViewMode();
  ftxUiState.qthConfigured = settingsStore.ftxQthLocator(ftxUiState.qthLocator, sizeof(ftxUiState.qthLocator));
  ftxUiState.offlineSync = settingsStore.ftxOfflineSync();
  ftxUiState.fftOfflineSync = settingsStore.fftOfflineSync();
  ftxUiState.fftEngine = ftxDecoder.engine() == FtxEngine::Experimental;
  BootDiagnostics::begin(settingsStore.usbLoggingEnabled(false));
  usbRemoteEnabled=settingsStore.usbRemoteEnabled(false);
  bleMode=settingsStore.bleMode();
  const auto resetReason=esp_reset_reason();
  if(bleMode&&(resetReason==ESP_RST_PANIC||resetReason==ESP_RST_INT_WDT||
     resetReason==ESP_RST_TASK_WDT||resetReason==ESP_RST_WDT||resetReason==ESP_RST_BROWNOUT)){
    // Do not repeatedly auto-start a new BLE stack after a fault/reset.
    bleMode=0;settingsStore.saveBleMode(0);
  }
  bleModePending=bleMode!=0;
  MemoryManager::begin();
  MemoryManager::logStage("STORAGE_AND_SETTINGS_READY");

  BootDiagnostics::printf("BOOT START reset_reason=%d free_heap=%u max_block=%u min_free=%u storage=%s partition=%s anchor=%s",
    static_cast<int>(esp_reset_reason()),
    static_cast<unsigned>(ESP.getFreeHeap()),
    static_cast<unsigned>(ESP.getMaxAllocHeap()),
    static_cast<unsigned>(ESP.getMinFreeHeap()),
    storageReady ? "READY" : "UNAVAILABLE",
    StorageDiscovery::partitionLabel(),
    StorageDiscovery::anchorPath());
  eibi.begin();
  FileManager::begin();

  encoder.begin();
  Serial.printf("[SETTINGS] dedicated NVS %s\n", settingsReady ? "ready" : "unavailable; using defaults");
  const uint8_t savedBrightness = settingsStore.displayBrightness(180);
  const uint8_t savedTheme = settingsStore.displayTheme(0);
  const uint8_t savedLayout=settingsStore.displayLayout();
  const uint8_t savedCpuProfile = settingsStore.cpuProfile(0);
  const uint8_t savedPatchProfile = settingsStore.patchProfile(0);
  performance.setProfile(static_cast<CpuProfile>(savedCpuProfile));
  performance.setFastWaterfallClock(settingsStore.liveWaterfallClock());
  if (display.begin(savedBrightness)) {
    display.setTheme(savedTheme);
    display.setLayout(savedLayout);
    display.setFmAudioFft(&fmAudioFft);
    Serial.printf("[DISPLAY] first UI initialized; brightness=%u/255\n",
      static_cast<unsigned>(display.brightness()));
  }
  MemoryManager::logStage("DISPLAY_INIT_DONE");
  const uint32_t startupFmFrequencyKHz =
    settingsStore.lastFmFrequencyKHz(DEFAULT_FM_FREQUENCY_KHZ);
  Serial.printf("[SETTINGS] startup FM frequency %.2f MHz (%s)\n",
    startupFmFrequencyKHz / 1000.0f,
    settingsStore.isReady() ? "restored/default" : "NVS unavailable; default");
  memories.begin();
  if (radio.begin(startupFmFrequencyKHz)) {
    lastObservedFmFrequencyKHz = radio.snapshot().frequencyKHz;
    radio.setPatchProfile(savedPatchProfile);
    if (radio.patchProfile() != savedPatchProfile) settingsStore.savePatchProfile(radio.patchProfile());
    Serial.printf("[PATCH] startup profile=%u (%s)\n", static_cast<unsigned>(radio.patchProfile()), SsbPatchManager::profileName(radio.patchProfile()));
    const uint8_t startupVolume = settingsStore.volume(32);
    if (radio.setVolume(startupVolume)) {
      lastObservedVolume = radio.volume();
      Serial.printf("[SETTINGS] startup volume=%u/63 (%s)\n",
        static_cast<unsigned>(lastObservedVolume),
        settingsStore.isReady() ? "restored/default" : "NVS unavailable; default");
    }
    const bool agcAuto = settingsStore.agcAutomatic(true);
    const uint8_t agcIndex = settingsStore.agcGainIndex(20);
    const uint8_t softMuteDb = settingsStore.softMuteAttenuationDb(8);
    // AVC remains available in the radio layer but is intentionally disabled in the UI for now.
    // const uint8_t avcGain = settingsStore.avcGain(90);
    const uint8_t attIndex = settingsStore.attenuationIndex(0);
    const uint8_t squelch = settingsStore.squelchThreshold(0);
    const bool squelchSnr = settingsStore.squelchUsesSnr(false);
    const uint8_t fmRegion = settingsStore.fmRegion(FmRegionOptions::kDefault);
    const uint8_t fmStereo = settingsStore.fmStereoMode(0);
    const uint8_t ssbBandwidth = settingsStore.ssbBandwidthChoice(4);
    const int16_t bfoOffset = settingsStore.bfoOffsetHz(0);
    if (agcAuto) radio.setAgcAutomatic(true);
    else radio.setAgcManualGain(agcIndex);
    radio.setSoftMuteAttenuation(softMuteDb);
    // radio.setAvcGain(avcGain); // Temporarily disabled; retain for possible future reactivation.
    radio.setAttenuationIndex(attIndex);
    radio.setSquelch(squelch, squelchSnr);
    radio.setFmRegion(fmRegion);
    radio.setFmStereoMode(fmStereo);
    radio.setSsbBandwidthChoice(ssbBandwidth);
    radio.setBfoOffsetHz(bfoOffset);
    Serial.printf("[SETTINGS] RX restored: AGC=%s/%u SoftMute=%u dB\n",
      agcAuto ? "AUTO" : "MANUAL", static_cast<unsigned>(agcIndex),
      static_cast<unsigned>(softMuteDb));
    Serial.printf("Radio ready: %.1f MHz\n",radio.snapshot().frequencyKHz/1000.0f);
  } else {
    Serial.println("[TUNER] init failed; check I2C, radio power and GPIO configuration.");
  }
  MemoryManager::logStage("RADIO_INIT_DONE");
  wifi.setWeatherService(&weatherService);
  wifi.setCwTrainer(&cwTrainer);
  networkWorkers.attach(&weatherService, &stationLogoClient, &bandMonitor);
  wifi.setNetworkWorkerCoordinator(&networkWorkers);
  tcpRemote.begin(&radio, &memories, &display, &settingsStore, &encoder);
  wifi.setTcpRemoteService(&tcpRemote);
  webReceiver.begin(radio,memories,display,settingsStore,systemClock);
  webReceiver.setSplash(GALAXY_OS_BOOT_PNG,GALAXY_OS_BOOT_PNG_LEN);
  wifi.setWebReceiver(&webReceiver);
  BootDiagnostics::printf("[BOOT][STAGE] before wifi.begin free_heap=%u max_block=%u", static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMaxAllocHeap()));
  wifi.begin();
  MemoryManager::logStage("WIFI_INIT_DONE");
  BootDiagnostics::printf("[BOOT][STAGE] after wifi.begin (deferred) free_heap=%u max_block=%u min_free=%u", static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMaxAllocHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()));
  // Layout-dependent networking is requested at the start of loop(), not during setup.
  BootDiagnostics::printf("[BOOT][STAGE] setup complete free_heap=%u max_block=%u min_free=%u loop_stack_high_water=%u", static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMaxAllocHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()), static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  Serial.printf("CPU profile: %s\n",performance.profileName());
  if (display.isReady()) {
    display.showBootSplash(GALAXY_OS_BOOT_PNG, GALAXY_OS_BOOT_PNG_LEN);
    bootSplashActive = true;
    BootDiagnostics::write("[BOOT] GALAXY OS splash shown; waiting for encoder short press");
  } else {
    BootDiagnostics::write("[BOOT] GALAXY OS splash skipped: display unavailable");
  }
}
void loop() {
  static bool firstLoopDiagnostics = true;
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] entered first loop");
  if (!bootSplashActive) wifi.startSavedModeAfterSplash();
  if (!bootSplashActive && wifi.syncOnlyStartPending() && wifi.mode() == WifiClient::Mode::SYNC_ONLY && wifi.isOff()) {
    BootDiagnostics::write("[LOOP][TRACE] explicit SYNC_ONLY mode requests Wi-Fi");
    wifi.ensureStarted();
  }
  MemoryManager::update();
  performance.update();
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] performance.update done");
  if(!vfoLoaded&&radio.isReady()){
    vfoLoaded=true;vfoAB.load(settingsStore,radio);
    const auto reset=esp_reset_reason();
    if(reset==ESP_RST_PANIC||reset==ESP_RST_TASK_WDT||reset==ESP_RST_INT_WDT||reset==ESP_RST_WDT||reset==ESP_RST_BROWNOUT)vfoAB.skipStartup();
  }
  if(!bootSplashActive&&!webReceiver.busy()&&vfoAB.startupPending()&&manualProgramAllowed()){
    tcpRemote.setLocalSweepActive(true);
    if(vfoAB.beginStartup(radio)){menuOpen=true;menuPage=VfoAB::kPage;menuSelection=0;}
    else tcpRemote.setLocalSweepActive(false);
  }
  bool remoteReceiverBusy=bootSplashActive||!programmeMonitorAllowed()||rfSweep.ownsRadio()||manualRadioOwned()||cwTrainer.active()||webReceiver.busy();
  tcpRemote.setReceiverBusy(remoteReceiverBusy);
  wifi.update(systemClock.synchronized());
  const bool webAllowed=!bootSplashActive&&!menuOpen&&!quickMenuActive&&manualProgramAllowed()&&!manualRadioOwned()&&!rfSweep.active()&&!eibi.downloading()&&!eibiDownloadPending;
  static bool webLock=false;
  if(webReceiver.busy()&&!webLock&&webAllowed){tcpRemote.setLocalSweepActive(true);webLock=true;}
  webReceiver.tick(webAllowed,wifi.cwTrainerNetworkAvailable(),!fmAudioFft.active()&&networkWorkers.allRetired());
  if(webLock&&!webReceiver.busy()){tcpRemote.setLocalSweepActive(false);webLock=false;}
  remoteReceiverBusy=bootSplashActive||!programmeMonitorAllowed()||rfSweep.ownsRadio()||manualRadioOwned()||cwTrainer.active()||webReceiver.busy();
  tcpRemote.setReceiverBusy(remoteReceiverBusy);
  tcpRemote.updateUsb(usbRemoteEnabled,remoteReceiverBusy);
  if(bleModePending&&!bootSplashActive){
    if(bleMode==1&&bleHid.retired()){bleAdhoc.request(true);bleModePending=false;}
    else if(bleMode==2&&bleAdhoc.peripheralIdle()){
      bleAdhoc.requestFramework();bleHid.request(true);bleModePending=false;
    }else if(bleMode==0&&bleHid.retired()){
      if(bleUnpairPending){bleAdhoc.requestUnpair();bleUnpairPending=false;}
      bleModePending=false;
    }
  }
  const bool bleCanStart=!remoteReceiverBusy&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
  bleAdhoc.tick(bleCanStart,remoteReceiverBusy);
  bleHid.tick(bleAdhoc.frameworkReady(),bleAdhoc.frameworkFailed(),bleCanStart&&bleAdhoc.peripheralIdle(),remoteReceiverBusy,encoder);
  tcpRemote.updateBle(bleAdhoc,remoteReceiverBusy);
  tcpRemote.servicePersistence(remoteReceiverBusy);
  // Give the display a frame for the preparing notification before HTTP GET.
  if (eibiDownloadPending && millis()-eibiDownloadRequestedAtMs>=150 && wifi.connected() && wifi.dataServicesAllowed() && bandMonitor.isIdle()) {
    const bool started = eibi.beginDownload(true);
    eibiDownloadPending = false;
    if(!started)finishEibiNotice(false);
    Serial.printf("[EIBI] deferred download %s after Wi-Fi connection\n", started ? "started" : "rejected");
  }
  if (eibiDownloadPending && millis() - eibiDownloadRequestedAtMs >= 60000) {
    eibiDownloadPending = false;
    finishEibiNotice(false);eibiNoticeError="WLAN-Verbindung fehlt";
    Serial.println("[EIBI] download cancelled: Wi-Fi connection timeout");
  }
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] wifi.update done");
  weatherService.update(wifi.connected() && wifi.dataServicesAllowed());
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] weatherService.update done");
  systemClock.update(wifi.connected());
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] systemClock.update done");
  updatePendingFtxStart();
  struct tm utcNow{};
  const bool utcValid = systemClock.getUtc(utcNow);
  const bool eibiWasDownloading=eibi.downloading();
  eibi.update(wifi.connected() && wifi.dataServicesAllowed(), utcValid, utcNow, webReceiver.owns()?webReceiver.originalFrequency():rfSweep.ownsRadio()?rfSweep.originalFrequency():manualRadioOwned()?manualOriginalFrequency():radio.snapshot().frequencyKHz);
  if(eibiWasDownloading&&!eibi.downloading())finishEibiNotice(eibi.progressPercent()==100&&eibi.onAirAvailable());
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] eibi.update done");
  // WifiClient owns and services the local setup/status web server.
  encoder.update();
  const bool cwTrainerNetwork=wifi.cwTrainerNetworkAvailable();
  const bool trainerPage=menuOpen&&menuPage==CwTrainer::kPage;
  bool trainerClosedThisLoop=false;
  if(trainerPage&&(cwTrainer.closeRequested()||!programmeMonitorAllowed())){
    closeCwTrainer();trainerClosedThisLoop=true;
  }else if(trainerPage)cwTrainer.tick(encoder.buttonPressed(),cwTrainerNetwork,millis());
  else if(cwTrainer.active())cwTrainer.close();
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] encoder.update done");
  EncoderEvent inputEvent;
  bool bootSplashReleasedThisLoop = false;
  while (encoder.poll(inputEvent)) {
    ++encoderEventCount;
    if(trainerClosedThisLoop)continue;
    if(webReceiver.busy()){if(inputEvent.type==EncoderEventType::LongPress)webReceiver.cancel();continue;}
    if (bootSplashActive || bootSplashReleasedThisLoop) {
      if (bootSplashActive && inputEvent.type == EncoderEventType::ShortPress) {
        bootSplashActive = false;
        bootSplashReleasedThisLoop = true;
        lastEncoderEvent = "START";
        BootDiagnostics::write("[BOOT] GALAXY OS splash dismissed by encoder short press");
        Serial.println("[BOOT] CLICK TO START acknowledged; entering main UI");
      }
      continue;
    }
    switch (inputEvent.type) {
      case EncoderEventType::RotateClockwise:
      case EncoderEventType::RotateCounterClockwise:
      {
        lastEncoderEvent = inputEvent.type == EncoderEventType::RotateClockwise ? "CW" : "CCW";
        // Acceleration is reserved for live frequency tuning. Menus and BFO
        // adjustment always move one logical step per encoder detent.
        const bool physLayout=AtsLayouts::effective(display.layout(),radio.snapshot().modulation==RadioModulation::FM)==AtsLayouts::Phys1cs;
        const int16_t rotationDelta = (menuOpen || quickMenuActive || bfoAdjustmentActive || frequencyCursorActive || physLayout) && !inputEvent.buttonHeld
          ? (inputEvent.delta > 0 ? 1 : -1) : inputEvent.delta;
        if(menuOpen&&menuPage==BleAdhocService::kStatusPage){
           if(bleUnpairConfirm||(bleMode==2&&bleHid.view().state==BleHidService::State::Confirm)) menuSelection=menuSelection?0:1;
           break;
         }
        if(nativeSpectrumPage()){nativeSpectrum.rotate(rotationDelta,radio,manualProgramAllowed());++menuSelection;break;}
        if(menuOpen&&menuPage==VfoAB::kPage)break;
        if(menuOpen&&menuPage==DualRx::kPage){dualRx.rotate(rotationDelta);++menuSelection;break;}
        if(rfSweepPage()){
          if(programmeMonitorAllowed())rfSweep.rotate(radio,rotationDelta);
          ++menuSelection;break;
        }
        if(menuOpen&&menuPage==BandOpeningService::kPage){
          constexpr int pages=BandOpeningService::kPageCount;
          int next=(static_cast<int>(bandMonitorPage)+rotationDelta)%pages;
          bandMonitorPage=static_cast<uint8_t>(next<0?next+pages:next);
          ++menuSelection;break;
        }
        if(menuOpen&&menuPage==EiBiOnAir::kPage){eibiOnAirUiService.rotate(rotationDelta);++menuSelection;break;}
        if(menuOpen&&menuPage==CwTrainer::kPage){
          cwTrainer.toggleBack();++menuSelection;break;
        }
        if(menuOpen&&menuPage==ProgrammeMonitors::kFmDxPage) break;
        if(menuOpen&&menuPage==ProgrammeMonitors::kHistoryPage){
          if(programmeMonitorAllowed()&&radio.nextChannel(rotationDelta)){display.notifyTuning();programmeMonitors.resetHistory(radio.snapshot(),millis());}
          break;
        }
        if (quickMenuActive) {
          quickMenuRotate(rotationDelta);
          break;
        }
        if(physLayout&&!menuOpen&&!bfoAdjustmentActive&&!frequencyCursorActive&&(physDigitEditing||!inputEvent.buttonHeld)) {
          if(physDigitEditing) {
            const auto& live=radio.snapshot();
            const uint32_t step=AtsLayouts::physStepKHz(physSelectedArea,live.modulation==RadioModulation::FM);
            const int64_t target=static_cast<int64_t>(live.frequencyKHz)+static_cast<int64_t>(rotationDelta)*step;
            if(step && target>=live.bandMinimumKHz && target<=live.bandMaximumKHz &&
               radio.tune(static_cast<uint32_t>(target)))display.notifyTuning();
          } else physSelectedArea=AtsLayouts::nextPhysArea(physSelectedArea,rotationDelta);
          break;
        }
        if(inputEvent.buttonHeld&&!menuOpen&&!bfoAdjustmentActive){syncFrequencyCursor();frequencyCursorPos=static_cast<uint8_t>(constrain(static_cast<int>(frequencyCursorPos)-rotationDelta,static_cast<int>(frequencyCursorMinimum()),static_cast<int>(frequencyCursorMaximum())));frequencyCursorActive=true;} else if (menuOpen) {
          if (menuPage == MiniOsMenu::kDateTimePage) {
            dateTimeEditor.blocked=!dateTimeMayChangeUtc();
            UtcDateTimeEditor::adjust(dateTimeEditor,rotationDelta);
            ++menuSelection; // dirty value; not an array index for this editor
          } else if (menuPage == MiniOsMenu::kFrequencyLinePage) {
            if (inputEvent.buttonHeld) {
              frequencyCursorPos = static_cast<uint8_t>(constrain(static_cast<int>(frequencyCursorPos)-rotationDelta,
                static_cast<int>(frequencyCursorMinimum()), static_cast<int>(frequencyCursorMaximum())));
              menuSelection = frequencyCursorPos;
            } else tuneFrequencyDigit(rotationDelta);
          } else if (menuPage == MiniOsMenu::kBfoPage) {
            const int16_t next = static_cast<int16_t>(constrain(static_cast<int32_t>(radio.bfoOffsetHz()) + rotationDelta * 10, -16000, 16000));
            if (radio.setBfoOffsetHz(next)) bfoSavePending = true;
          } else if (menuPage == MiniOsMenu::kSquelchPage) {
            menuSelection = MiniOsMenu::rotateSquelchSelection(menuSelection, rotationDelta, squelchMenuSnr);
          } else if (menuPage == 24) {
            menuSelection = menuSelection ? 0 : 1;
          } else if(menuPage==41) {
            int16_t next = (static_cast<int16_t>(menuSelection) + rotationDelta) % 4;
            if (next < 0) next += 4;
            menuSelection = static_cast<uint8_t>(next);
            ftxUiState.viewSelection = menuSelection;
          }
          else if(menuPage==42) {
            int16_t next = (static_cast<int16_t>(ftxUiState.actionSelection) + rotationDelta) % 11;
            if (next < 0) next += 11;
            ftxUiState.actionSelection = static_cast<uint8_t>(next);
            menuSelection = ftxUiState.actionSelection;
          }
          else if(menuPage==43) {
            const uint8_t count = ftxPresetCount(ftxUiState.presetDecoder);
            const int16_t total = count + 1; // final entry BACK, never a frequency
            int16_t next = (static_cast<int16_t>(ftxUiState.presetSelection) + rotationDelta) % total;
            if (next < 0) next += total;
            ftxUiState.presetSelection = static_cast<uint8_t>(next);
            menuSelection = ftxUiState.presetSelection;
            if (menuSelection < count) queueFtxPresetPreview();
            else ftxUiState.presetPreviewPending = false;
          }
          else if(menuPage==44) {
            const uint8_t nextVolume = static_cast<uint8_t>(constrain(
              static_cast<int>(radio.volume()) + rotationDelta, 0, 63));
            if (radio.setVolume(nextVolume)) {
              volumeSavePending = true;
              lastObservedVolume = radio.volume();
              volumeChangedAtMs = millis();
            }
          }
          else if(menuPage==45) {
            if (inputEvent.buttonHeld) { ftxUiState.qthCursor = 6; break; }
            if (ftxUiState.qthCursor == 6) { ftxUiState.qthCursor = 5; break; }
            const uint8_t pos = ftxUiState.qthCursor;
            const char* chars = pos < 2 ? "ABCDEFGHIJKLMNOPQR" :
              (pos < 4 ? "0123456789" : "ABCDEFGHIJKLMNOPQRSTUVWX");
            const int count = static_cast<int>(strlen(chars));
            const char* current = strchr(chars, ftxUiState.qthLocator[pos]);
            int index = current ? static_cast<int>(current - chars) : 0;
            index = (index + rotationDelta) % count;
            if (index < 0) index += count;
            ftxUiState.qthLocator[pos] = chars[index];
          }
          else if (menuPage == 23) {
            if (scanner.state() == ScanService::State::Running || scanner.count() == 0) {
              scanBackSelected = !scanBackSelected;
            } else if (scanBackSelected) {
              scanBackSelected = false;
              menuSelection = static_cast<uint8_t>(nextSpectrumPeak(scanner, menuSelection, rotationDelta > 0 ? 1 : -1));
            } else {
              const uint16_t selected = nextSpectrumPeak(scanner, static_cast<uint16_t>(menuSelection), rotationDelta > 0 ? 1 : -1);
              if ((rotationDelta > 0 && selected <= menuSelection) || (rotationDelta < 0 && selected >= menuSelection)) scanBackSelected = true;
              else menuSelection = static_cast<uint8_t>(selected);
            }
            if (!scanBackSelected && scanner.state() != ScanService::State::Running && menuSelection < scanner.count() &&
                scanner.point(menuSelection).frequencyKHz && radio.tune(scanner.point(menuSelection).frequencyKHz)) display.notifyTuning();
          }
          else if(menuPage==26) {
            int16_t next = (static_cast<int16_t>(menuSelection) + rotationDelta) % (kDecoderFrequencyCategoryCount + 1);
            if (next < 0) next += kDecoderFrequencyCategoryCount + 1;
            menuSelection = static_cast<uint8_t>(next);
          }
          else if(decoderCategoryForPage(menuPage) >= 0) {
            const uint8_t category = static_cast<uint8_t>(decoderCategoryForPage(menuPage));
            const uint8_t itemCount = static_cast<uint8_t>(kDecoderFrequencyCategories[category].presetCount + 1);
            int16_t next = (static_cast<int16_t>(menuSelection) + rotationDelta) % itemCount;
            if (next < 0) next += itemCount;
            menuSelection = static_cast<uint8_t>(next);
            // Queue a real radio preview after the encoder has been idle.
            // Scrolling remains display-only until the 2-second settle expires.
            if (menuSelection == 0) {
              pendingDecoderPreview = -1;
            } else {
              pendingDecoderPreview = static_cast<int16_t>(
                kDecoderFrequencyCategories[category].firstPreset + menuSelection - 1);
              pendingDecoderPreviewChangedAtMs = millis();
            }
            lastDecoderPreviewSelection = -1;
          }
          else if(menuPage==22){if(memoryEditActive){if (inputEvent.buttonHeld) { memoryEditCursor = sizeof(memoryEditName)-1; break; } if (memoryEditCursor == sizeof(memoryEditName)-1) { memoryEditCursor = static_cast<uint8_t>(min(strlen(memoryEditName), sizeof(memoryEditName)-2)); break; } const char* chars="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 _-.";const size_t n=strlen(chars);const char ch=memoryEditName[memoryEditCursor];const char* q=strchr(chars,ch?ch:'A');int pos=q?static_cast<int>(q-chars):0;pos=(pos+rotationDelta)%static_cast<int>(n);if(pos<0)pos+=static_cast<int>(n);memoryEditName[memoryEditCursor]=chars[pos];memoryEditName[memoryEditCursor+1]='\0';}else{int v=(int)selectedMemorySlot+rotationDelta;v%=(MemoryService::kSlotCount+1);if(v<0)v+=MemoryService::kSlotCount+1;selectedMemorySlot=(uint8_t)v;}}
          else if(menuPage==CwSession::kPage){cwSession.rotate(rotationDelta,radio,cwDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==RttySession::kPage){rttySession.rotate(rotationDelta,radio,rttyDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==NavtexSession::kPage){navtexSession.rotate(rotationDelta,radio,navtexDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==WefaxSession::kPage){wefaxSession.rotate(rotationDelta,radio,wefaxDecoder,millis());++menuSelection;}
          else if(menuPage==Js8Session::kPage){js8Session.rotate(rotationDelta,radio,js8Decoder,millis());++menuSelection;}
          else if(menuPage==Psk31Session::kPage){pskSession.rotate(rotationDelta,radio,pskDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==HfAprsSession::kPage){hfAprsSession.rotate(rotationDelta,radio,hfAprsDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==SstvSession::kPage){sstvSession.rotate(rotationDelta,radio,sstvDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==OliviaSession::kPage){oliviaSession.rotate(rotationDelta,radio,oliviaDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==WsprSession::kPage){wsprSession.rotate(rotationDelta,radio,wsprDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==FeldHellSession::kPage){feldHellSession.rotate(rotationDelta,radio,feldHellDecoder,millis());++menuSelection;display.notifyTuning();}
          else if(menuPage==19){ frequencyKeypad.rotate(rotationDelta); }
          else if (menuPage == 6) {
            if (fmMode == 1) {
              int v=(static_cast<int>(fmActionSelection)+rotationDelta)%6;
              if(v<0)v+=6; fmActionSelection=static_cast<uint8_t>(v);
            } else if (fmMode == 2) fmActionSelection=fmActionSelection?0:1;
            else if (fmMode == 4) {
              if (inputEvent.buttonHeld) fmEditCursor = sizeof(fmEditName)-1;
              else if (fmEditCursor == sizeof(fmEditName)-1) fmEditCursor = static_cast<uint8_t>(min(strlen(fmEditName), sizeof(fmEditName)-2));
              else {
                const char* chars="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 _-.";
                const int n=static_cast<int>(strlen(chars)); const char ch=fmEditName[fmEditCursor];
                const char* q=strchr(chars,ch?ch:'A'); int pos=q?static_cast<int>(q-chars):0;
                pos=(pos+rotationDelta)%n; if(pos<0)pos+=n;
                fmEditName[fmEditCursor]=chars[pos]; fmEditName[fmEditCursor+1]=0;
              }
            } else {
              const int n=fmCount+3;
              int v=(static_cast<int>(fmSelection)+rotationDelta)%n;
              if(v<0)v+=n; fmSelection=static_cast<uint8_t>(v);
            }
          }
          else if (sliderAdjustmentActive && ((menuPage == 2 && menuSelection == 1))) {
            const int16_t requested = static_cast<int16_t>(display.brightness()) + rotationDelta * 5;
            const uint8_t nextBrightness = static_cast<uint8_t>(constrain(requested, 10, 255));
            display.setBrightness(nextBrightness);
            brightnessSavePending = true;
            Serial.printf("[MENU] display brightness=%u/255 (pending save)\n",
              static_cast<unsigned>(display.brightness()));
          } else if (sliderAdjustmentActive && menuPage == 1 && menuSelection == 1) {
            const int16_t requested = static_cast<int16_t>(radio.volume()) + rotationDelta;
            const uint8_t nextVolume = static_cast<uint8_t>(constrain(requested, 0, 63));
            if (radio.setVolume(nextVolume)) {
              volumeSavePending = true;
              lastObservedVolume = radio.volume();
              volumeChangedAtMs = millis();
              Serial.printf("[MENU] volume=%u/63\n", static_cast<unsigned>(radio.volume()));
            }
          } else if (menuPage == MiniOsMenu::kAboutPage) {
            menuSelection = static_cast<uint8_t>(constrain(static_cast<int>(menuSelection) + rotationDelta, 0, 1));
          } else {
            const auto choices = MiniOsMenu::choiceList(menuPage);
            const auto radioChoices = currentRadioMenuChoices(menuPage);
            const int16_t itemCount = choices.count ? static_cast<int16_t>(choices.count) : radioChoices.count ? static_cast<int16_t>(radioChoices.count) : menuPage == 0 ? MiniOsMenu::menuEntryCount(MiniOsMenu::kMainMenuEntries) : menuPage == 49 ? MiniOsMenu::menuEntryCount(MiniOsMenu::kSettingsMenuEntries) : menuPage == 26 ? (kDecoderFrequencyCategoryCount + 1) : decoderCategoryForPage(menuPage) >= 0 ? (kDecoderFrequencyCategories[decoderCategoryForPage(menuPage)].presetCount + 1) : menuPage == 22 ? MemoryService::kSlotCount : menuPage == 18 ? 2 : menuPage == 20 ? 1 :
              menuPage == 2 ? 4 : menuPage == 4 ? MiniOsMenu::menuEntryCount(MiniOsMenu::kWifiMenuLabels) : menuPage == MiniOsMenu::kAboutPage ? 2 : menuPage == MiniOsMenu::kWifiInfoPage ? 1 : menuPage == 5 ? 10 : menuPage == 17 ? 5 :
              (menuPage == 11 ? 10 :
              menuPage == 3 ? 8 : menuPage == 28 ? 4 : menuPage == 41 ? 4 : menuPage == 46 ? MiniOsMenu::menuEntryCount(MiniOsMenu::kProgrammesMenuEntries) : menuPage == 47 ? MiniOsMenu::menuEntryCount(MiniOsMenu::kDecoderMenuEntries) : menuPage == 48 ? MiniOsMenu::menuEntryCount(MiniOsMenu::kRfMonitorMenuEntries) : menuPage == 27 ? 4 :
              menuPage == 12 ? 2 : menuPage == 8 ? radio.bandCount()+1 : 3);
            int16_t next = (static_cast<int16_t>(menuSelection) + rotationDelta) % itemCount;
            if (next < 0) next += itemCount;
            menuSelection = static_cast<uint8_t>(next);
          }
        } else if (bfoAdjustmentActive) {
          const int32_t requested = static_cast<int32_t>(radio.bfoOffsetHz()) + rotationDelta * 10;
          const int16_t nextBfo = static_cast<int16_t>(constrain(requested, -16000, 16000));
          if (radio.setBfoOffsetHz(nextBfo)) {
            bfoSavePending = true;
            Serial.printf("[BFO] offset=%d Hz\n", static_cast<int>(radio.bfoOffsetHz()));
          }
        } else if(frequencyCursorActive){if(tuneFrequencyDigit(rotationDelta))Serial.printf("[FREQ CURSOR] pos=%u step=%lu kHz\n",frequencyCursorPos,static_cast<unsigned long>(frequencyCursorStepKHz(frequencyCursorPos,radio.snapshot().modulation)));} else {
          pendingTuneDelta = constrain(pendingTuneDelta + rotationDelta, -32767, 32767);
          pendingTuneChangedAtMs = millis();
          if(display.layout()!=AtsLayouts::LiveWaterfallTest)
            Serial.printf("[INPUT] tune queued delta=%ld; waiting %lu ms\n",
              static_cast<long>(pendingTuneDelta), static_cast<unsigned long>(kEncoderTuneSettleMs));
        }
        break;
      }
      case EncoderEventType::ShortPress:
        lastEncoderEvent = "SHORT";
        if(nativeSpectrumPage()){
          const auto action=nativeSpectrum.click();
          if(action==NativeSpectrum::Click::Start){
            const bool allowed=manualProgramAllowed()&&!manualRadioOwned()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
            if(allowed)tcpRemote.setLocalSweepActive(true);
            if(!nativeSpectrum.start(radio,allowed)&&allowed)tcpRemote.setLocalSweepActive(false);
          }else if(action==NativeSpectrum::Click::AbortSweep)nativeSpectrum.abortSweep(radio,manualProgramAllowed());
          else if(action==NativeSpectrum::Click::Accept)nativeSpectrum.accept(radio,manualProgramAllowed());
          else if(action==NativeSpectrum::Click::Exit){
            if(nativeSpectrum.close(radio,manualProgramAllowed())){tcpRemote.setLocalSweepActive(false);closeMenuToRadio("spectrum closed");display.notifyTuning();}
          }
          ++menuSelection;break;
        }
        if(menuOpen&&menuPage==VfoAB::kPage){
          if(!vfoAB.ownsRadio()||manualProgramAllowed())vfoAB.cancelOrRetry(radio);
          if(!vfoAB.active()&&!vfoAB.ownsRadio()){tcpRemote.setLocalSweepActive(false);closeMenuToRadio("VFO status closed");}
          ++menuSelection;break;
        }
        if(menuOpen&&menuPage==DualRx::kPage){
          const auto action=dualRx.click();
          if(action==DualRx::Click::Start){
            const bool allowed=manualProgramAllowed()&&!manualRadioOwned()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
            if(allowed)tcpRemote.setLocalSweepActive(true);
            if(!dualRx.start(radio,allowed)&&allowed)tcpRemote.setLocalSweepActive(false);
          }else if(action==DualRx::Click::Exit){
            if(dualRx.close(radio,manualProgramAllowed())){tcpRemote.setLocalSweepActive(false);closeMenuToRadio("Dual RX closed");display.notifyTuning();}
          }
          ++menuSelection;break;
        }
        if(rfSweepPage()){
          if(!rfSweep.ownsRadio()||programmeMonitorAllowed()){
            if(rfSweep.click(radio))returnRfSweepMenu();else ++menuSelection;
          }
          break;
        }
        if(menuOpen&&menuPage==BandOpeningService::kPage){
          bandMonitor.requestRefresh();++menuSelection;
          break;
        }
        if(menuOpen&&menuPage==EiBiOnAir::kPage){
          const auto action=eibiOnAirUiService.click();
          if(action==EiBiOnAir::Click::Exit)closeEibiOnAir();
          else if(action==EiBiOnAir::Click::Tune){
            const auto* entry=eibiOnAirUiService.selected();
            if(entry&&programmeMonitorAllowed()&&EiBiOnAir::tune(radio,entry->frequencyKHz)){
              display.notifyTuning();eibiOnAirUiService.close();closeMenuToRadio("EiBi station selected");
            }else eibiOnAirUiService.tuneFailed();
          }
          ++menuSelection;break;
        }
        if(menuOpen&&menuPage==BleAdhocService::kStatusPage){
           if(bleUnpairConfirm&&menuSelection==1){
             if(!chooseBleMode(0))break;
             bleUnpairPending=true;
             bleUnpairConfirm=false;menuSelection=0;break;
           }
           if(bleMode==2&&bleHid.view().state==BleHidService::State::Confirm){
             if(menuSelection==1){bleHid.confirm();menuSelection=0;break;}
             if(!chooseBleMode(0))break;
           }
           bleUnpairConfirm=false;
           returnFromAtsSettingsChild(49,MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings,MiniOsMenu::MenuEntryId::SettingsBluetooth));
           break;
         }
        if(menuOpen&&menuPage==CwTrainer::kPage){
          if(cwTrainer.backSelected())closeCwTrainer();
          break;
        }
        if(menuOpen&&menuPage==ProgrammeMonitors::kFmDxPage){
          if(programmeMonitorAllowed()){
            if(programmeMonitors.dxActive())programmeMonitors.stopDx(radio);
            else programmeMonitors.startDx(radio,millis());
          }
          ++menuSelection;break;
        }
        if(menuOpen&&menuPage==ProgrammeMonitors::kHistoryPage){
          programmeMonitors.resetHistory(radio.snapshot(),millis());++menuSelection;break;
        }
        if (quickMenuActive) {
          quickMenuSelect();
          break;
        }
        if(!menuOpen&&!bfoAdjustmentActive&&!frequencyCursorActive&&
            AtsLayouts::effective(display.layout(),radio.snapshot().modulation==RadioModulation::FM)==AtsLayouts::Phys1cs){
          if(physDigitEditing){physDigitEditing=false;break;}
          if(physSelectedArea==0){menuOpen=true;sliderAdjustmentActive=false;menuPage=0;menuSelection=0;}
          else if(physSelectedArea==6){menuOpen=true;menuPage=24;menuSelection=0;}
          else physDigitEditing=true;
          break;
        }
        if (menuOpen && menuPage==MiniOsMenu::kDateTimePage) {
          using Field=UtcDateTimeEditor::Field;
          dateTimeEditor.blocked=!dateTimeMayChangeUtc();
          if(dateTimeEditor.blocked || dateTimeEditor.field==Field::Back) {
            returnFromAtsSettingsChild(49,MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings,MiniOsMenu::MenuEntryId::SettingsDateTime));
          } else if(dateTimeEditor.field==Field::Save) {
            int64_t epoch=0;
            const bool valid=UtcDateTimeEditor::epoch(dateTimeEditor,epoch) &&
              static_cast<int64_t>(static_cast<time_t>(epoch))==epoch;
            if(valid && dateTimeMayChangeUtc() && systemClock.setUtcEpoch(static_cast<time_t>(epoch))) {
              closeMenuToRadio("manual UTC date/time confirmed");
            } else { dateTimeEditor.error=true; ++menuSelection; }
          } else { UtcDateTimeEditor::next(dateTimeEditor); ++menuSelection; }
          break;
        }
        if (bfoAdjustmentActive) {
          bfoAdjustmentActive = false;
          if (bfoSavePending) {
            const bool saved = settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
            Serial.printf("[SETTINGS] BFO=%d Hz %s\n", static_cast<int>(radio.bfoOffsetHz()), saved ? "saved" : "save failed");
            bfoSavePending = false;
          }
          Serial.println("[BFO] adjustment finished; encoder returned to tuning");
        } else if(frequencyCursorActive){if(alignFrequencyCursor())display.notifyTuning();frequencyCursorActive=false;if(bfoSavePending){const bool saved=settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());Serial.printf("[SETTINGS] cursor BFO=%d Hz %s\n",static_cast<int>(radio.bfoOffsetHz()),saved?"saved":"save failed");bfoSavePending=false;}} else if (!menuOpen) {
          // A deliberate encoder click also commits an unfinished frequency selection.
          if (pendingTuneDelta != 0) {
            const int32_t commitDelta = pendingTuneDelta;
            pendingTuneDelta = 0;
            if (radio.nextChannel(static_cast<int16_t>(constrain(commitDelta, -32767, 32767))))
              display.notifyTuning();
          }
          int matchingPreset = -1;
          const RadioSnapshot& live = radio.snapshot();
          for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i) {
            const DecoderFrequencyPreset& preset = kDecoderFrequencyPresets[i];
            if (preset.decoder != DecoderKind::None &&
                preset.frequencyKHz == live.frequencyKHz) {
              matchingPreset = i;
              break;
            }
          }
          if (matchingPreset >= 0) {
            // Neon Bars relinquishes its existing independent subscriber
            // before a direct decoder launch; the decoder's own lifecycle is untouched.
            if(fmAudioFft.active())fmAudioFft.exit();
            if (!startDecoderPreset(static_cast<uint8_t>(matchingPreset)))
              BootDiagnostics::printf("[DECODER] direct launch failed at %lu kHz",
                static_cast<unsigned long>(live.frequencyKHz));
          } else {
            menuOpen = true;
            sliderAdjustmentActive = false;
            menuPage = 0;
            menuSelection = 0;
            Serial.println("[MENU] opened");
          }
        } else if (menuPage == 26) {
          if (menuSelection == 0) {
            lastDecoderPreviewSelection = -1; menuPage = 47; menuSelection = 1;
          } else {
            menuPage = kDecoderFrequencyCategoryPages[menuSelection - 1];
            menuSelection = 0;
            lastDecoderPreviewSelection = -1;
          }
        } else if (decoderCategoryForPage(menuPage) >= 0) {
          const uint8_t category = static_cast<uint8_t>(decoderCategoryForPage(menuPage));
          if (menuSelection == 0) {
            if (!restoreDecoderPresetRadioState()) break;
            menuPage = 26;
            menuSelection = static_cast<uint8_t>(category + 1);
            pendingDecoderPreview = -1;
            lastDecoderPreviewSelection = -1;
          } else {
            const uint8_t presetIndex = static_cast<uint8_t>(kDecoderFrequencyCategories[category].firstPreset + menuSelection - 1);
            pendingDecoderPreview = -1;
            if (!startDecoderPreset(presetIndex))
              BootDiagnostics::printf("[DECODER] preset start rejected index=%u", static_cast<unsigned>(presetIndex));
          }
        } else if (menuPage == 22) {
          if(memoryEditActive) {
            if (memoryEditCursor == sizeof(memoryEditName)-1) memoryEditActive = false;
            else if(memoryEditCursor < sizeof(memoryEditName)-2) {
              ++memoryEditCursor;
              if(memoryEditCursor >= strlen(memoryEditName)) { memoryEditName[memoryEditCursor]='A'; memoryEditName[memoryEditCursor+1]='\0'; }
            } else memoryEditCursor = sizeof(memoryEditName)-1;
          } else if (selectedMemorySlot == MemoryService::kSlotCount) {
            menuPage = 0; menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainMemory);
          } else if (memories.entry(selectedMemorySlot).frequencyKHz) {
            if(memories.recall(selectedMemorySlot,radio)){display.notifyTuning();closeMenuToRadio("memory recalled");}
          } else if(memories.save(selectedMemorySlot,radio.snapshot(),radio.currentBandIndex())) Serial.printf("[MEMORY] saved slot %u\n",static_cast<unsigned>(selectedMemorySlot+1));
        } else if (menuPage == 23) {
          if (scanBackSelected) {
            scanner.stop(radio); scanBackSelected = false;
            menuPage = 0; menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainScan);
          } else if(scanner.state()==ScanService::State::Running) scanner.stop(radio);
          else if(scanner.count()>0 && scanner.state()!=ScanService::State::Idle) {
            const uint16_t selected=static_cast<uint16_t>(menuSelection);
            if(selected<scanner.count() && radio.tune(scanner.point(selected).frequencyKHz)) {
              display.notifyTuning(); closeMenuToRadio("spectrum peak selected");
            }
          } else {
            menuSelection=0;
            scanner.start(radio);
          }
        } else if (menuPage == 24) {
          if (menuSelection == 1) {
            seeker.stop(); menuPage = 0;
            menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainSeek);
          } else if(seeker.state()==SeekService::State::Running) seeker.stop(); else seeker.start(radio,1,12);
         } else if (menuPage == 41) {
          ftxUiState.viewSelection = menuSelection;
          menuPage = 42;
          ftxUiState.actionSelection = 0;
          menuSelection = 0;
        } else if (menuPage == 42) {
          const uint8_t action = ftxUiState.actionSelection;
          if (action == 0) {
            menuPage = 28;
            menuSelection = ftxDecoder.mode() == FtxMode::FT4 ? 2 :
              (ftxDecoder.engine() == FtxEngine::Experimental ? 1 : 0);
          } else if (action == 1 || action == 2) {
            ftxUiState.presetDecoder = action == 2 ? 1 : 0;
            ftxUiState.presetSelection = 0;
            menuPage = 43;
            menuSelection = 0;
            if (!beginFtxPresetPreview()) {
              menuPage = 42;
              BootDiagnostics::write("[FTX PREVIEW] preset preview unavailable; radio snapshot failed");
            }
          } else if (action == 3 && ftxDecoder.mode() == FtxMode::FT8 && ftxDecoder.engine() == FtxEngine::Experimental) {
            const bool next = !settingsStore.fftOfflineSync();
            if (settingsStore.saveFftOfflineSync(next)) {
              ftxUiState.fftOfflineSync = next;
              // On disabling the test, do not leave the offline worker running.
              if (!next && (!wifi.connected() || !systemClock.synchronized())) {
                cancelPendingFtxStart("FFT offline disabled");
                stopFtxDecoderSession();
                menuPage = 47;
                menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Decoder,MiniOsMenu::MenuEntryId::DecoderFt8Amberwave);
              } else {
                const auto result = requestFtxDecoderSession(FtxMode::FT8,next,FtxEngine::Experimental,-1,false,false);
                if (result == FtxStartRequestResult::Failed) {
                  menuPage=47; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Decoder,MiniOsMenu::MenuEntryId::DecoderFt8Amberwave);
                  BootDiagnostics::write("[FFT][OFFLINE_TEST] restart failed");
                }
              }
            }
          } else if (action == 3) {
            const bool nextOfflineSync = !settingsStore.ftxOfflineSync();
            if (settingsStore.saveFtxOfflineSync(nextOfflineSync)) {
              ftxUiState.offlineSync = nextOfflineSync;
              if (ftxDecoder.active() && ftxDecoder.mode() == FtxMode::FT8 &&
                  ftxDecoder.engine() == FtxEngine::Original) {
                const FtxStartRequestResult result = requestFtxDecoderSession(
                  FtxMode::FT8, nextOfflineSync, FtxEngine::Original,
                  -1, false, false);
                if (result == FtxStartRequestResult::Failed)
                  BootDiagnostics::write("[FTX] Offline-Sync change could not restart the decoder");
              }
            }
          } else if (action == 4) {
            menuPage = 44;
          } else if (action == 5) {
            ftxUiState.qthCursor = 0;
            menuPage = 45;
          } else if (action == 6) {
            ftxDecoder.clearResults();
            resetFtxUiHistory();
          } else if (action == 7) {
            if (ftxLog.enabled()) ftxLog.stop();
            else if (!ftxLog.begin()) BootDiagnostics::write("[FTX][LOG] LittleFS unavailable; logging not started");
          } else if (action == 8) {
            ftxUiState.viewSelection = static_cast<uint8_t>((ftxUiState.viewSelection + 1) % 4);
            menuPage = 41;
            menuSelection = ftxUiState.viewSelection;
          } else if (action == 9) {
            menuPage = 41;
            menuSelection = ftxUiState.viewSelection;
          } else if (action == 10) {
            cancelPendingFtxStart("FTX exit");
            stopFtxDecoderSession();
            menuPage = 0;
            menuSelection = 19;
          }
        } else if (menuPage == 43) {
          const uint8_t presetIndex = ftxPresetIndexAt(ftxUiState.presetDecoder, ftxUiState.presetSelection);
          if (presetIndex == 0xFF) {
            if ((!pendingFtxStart.active || cancelPendingFtxStart("FTX preset BACK")) && cancelFtxPresetPreview()) {
              menuPage = 42; menuSelection = ftxUiState.actionSelection;
            }
          } else if (ensureFtxPresetPreviewSelection(presetIndex)) {
            FtxEngine engine = ftxDecoder.active() ? ftxDecoder.engine() : FtxEngine::Original;
            if (ftxUiState.presetDecoder) engine = FtxEngine::Original;
            if (startDecoderPreset(presetIndex, engine)) {
              if (!pendingFtxStart.active) commitFtxPresetPreview();
            } else {
              cancelFtxPresetPreview();
              BootDiagnostics::printf("[FTX] preset start failed index=%u", static_cast<unsigned>(presetIndex));
            }
          }
        } else if (menuPage == 44) {
          menuPage = 42;
        } else if (menuPage == 45) {
          if (ftxUiState.qthCursor == 6) {
            ftxUiState.qthConfigured = settingsStore.ftxQthLocator(ftxUiState.qthLocator, sizeof(ftxUiState.qthLocator));
            ftxUiState.qthCursor = 0; menuPage = 42; menuSelection = ftxUiState.actionSelection;
          } else if (ftxUiState.qthCursor < 5) {
            ++ftxUiState.qthCursor;
          } else if (settingsStore.saveFtxQthLocator(ftxUiState.qthLocator)) {
            ftxUiState.qthConfigured = true;
            ftxUiState.qthCursor = 0;
            menuPage = 42;
            BootDiagnostics::printf("[FTX] QTH locator saved: %s", ftxUiState.qthLocator);
          } else {
            BootDiagnostics::write("[FTX] QTH locator invalid or could not be saved");
          }
        } else if (menuPage == 28) {
          if (menuSelection == 3) {
            if (!pendingFtxStart.active || cancelPendingFtxStart("FTX selection BACK")) {
              if (ftxDecoder.active()) { menuPage=42; menuSelection=ftxUiState.actionSelection; }
              else { menuPage=47; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Decoder,MiniOsMenu::MenuEntryId::DecoderFt8Original); }
            }
            break;
          }
          const uint8_t selected = static_cast<uint8_t>(menuSelection % 3);
          const FtxMode selectedMode = selected == 2 ? FtxMode::FT4 : FtxMode::FT8;
          const FtxEngine selectedEngine = selected == 1
            ? FtxEngine::Experimental : FtxEngine::Original;
          const bool offlineSignalSync = selectedMode == FtxMode::FT8 &&
            (selectedEngine == FtxEngine::Experimental ? settingsStore.fftOfflineSync() : settingsStore.ftxOfflineSync());
          FtxStartRequestResult result = FtxStartRequestResult::Failed;
          if (selectedMode == FtxMode::FT8) {
            result = requestFtxDecoderSession(
              selectedMode, offlineSignalSync, selectedEngine, -1, false, true);
          } else if (enterFtxDecoderSession(
                       selectedMode, offlineSignalSync, selectedEngine)) {
            activateFtxDecoderUi(true);
            result = FtxStartRequestResult::Started;
          }
          Serial.printf("[FTX] %s engine=%s %s (Wi-Fi off=%d, UTC sync=%d)\\n",
            selectedMode == FtxMode::FT4 ? "FT4" : "FT8",
            selectedEngine == FtxEngine::Experimental ? "EXPERIMENTAL" : "ORIGINAL",
            result == FtxStartRequestResult::Started ? "active" :
              (result == FtxStartRequestResult::Pending ? "waiting for NTP" : "not started"),
            wifi.isOff(), systemClock.synchronized());
        } else if (menuPage == CwSession::kPage) {
          cwSession.click(radio,cwDecoder);++menuSelection;
        } else if (menuPage == RttySession::kPage) {
          rttySession.click(radio,rttyDecoder,millis());++menuSelection;
        } else if (menuPage == NavtexSession::kPage) {
          navtexSession.click(radio,navtexDecoder,millis());++menuSelection;
        } else if (menuPage == WefaxSession::kPage) {
          wefaxSession.click(radio,wefaxDecoder,millis());++menuSelection;
        } else if(menuPage==Js8Session::kPage){
          js8Session.click(radio,js8Decoder,millis());++menuSelection;
        } else if(menuPage==Psk31Session::kPage){
          pskSession.click(radio,pskDecoder,millis());++menuSelection;
        } else if(menuPage==HfAprsSession::kPage){
          hfAprsSession.click(radio,hfAprsDecoder,millis());++menuSelection;
        } else if(menuPage==SstvSession::kPage){
          sstvSession.click(radio,sstvDecoder,millis());++menuSelection;
        } else if(menuPage==FeldHellSession::kPage){
          feldHellSession.click(radio,feldHellDecoder,millis());++menuSelection;
        } else if(menuPage==WsprSession::kPage){
          wsprSession.click(radio,wsprDecoder,millis());++menuSelection;
        } else if(menuPage==OliviaSession::kPage){
          oliviaSession.click(radio,oliviaDecoder,millis());++menuSelection;
        } else if (menuPage == 19) {
          const bool back = frequencyKeypad.view().index == 15;
          if (!frequencyKeypad.press(radio)) {
            if (back) { menuPage = 0; menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainKeypad); }
            else closeMenuToRadio("frequency keypad finished");
          }
        } else if (menuPage == 6) {
          if (fmMode == 1) {
            if (fmActionSelection == 0) fmMode = 0;
            else if (fmActionSelection == 1 || fmActionSelection == 2) { fmPendingAction=fmActionSelection; fmMode=3; fmSelection=0; }
            else if (fmActionSelection == 4) { fmMode=2; fmActionSelection=0; }
            else {
              fmPendingAction=fmActionSelection==5?5:3;
              if(fmPendingAction==5) fmEditName[0]=0;
              else strncpy(fmEditName,fmSelectedName,sizeof(fmEditName)-1);
              fmEditName[sizeof(fmEditName)-1]=0; fmEditCursor=0; fmMode=4;
            }
          } else if (fmMode == 2) {
            if(fmActionSelection==1){bool ok=FileManager::removeFile(fmSelectedPath);fmMessageSet(ok?GalaxyLocale::ProgramText::FmDeleted:GalaxyLocale::ProgramText::FmDeleteFailed);fmRefresh();}
            fmMode=0;
          } else if (fmMode == 4) {
            if (fmEditCursor == sizeof(fmEditName)-1) { fmMode=0; fmMessageSet(GalaxyLocale::ProgramText::FmCanceled); }
            else if (fmEditCursor < sizeof(fmEditName)-2) {
              ++fmEditCursor;
              if(fmEditCursor>=strlen(fmEditName)){fmEditName[fmEditCursor]='A';fmEditName[fmEditCursor+1]=0;}
            } else fmEditCursor = sizeof(fmEditName)-1;
          } else if (fmMode == 3) {
            if (fmSelection == fmCount+2) fmAbortDestination();
            else if (fmSelection == fmCount+1) fmParent();
            else if (fmSelection == 0) {
              const char* b=strrchr(fmSelectedPath,'/'); b=b?b+1:fmSelectedPath; char dest[96];
              const int n=snprintf(dest,sizeof(dest),"%s%s%s",fmPath,strcmp(fmPath,"/")==0?"":"/",b);
              const bool ok=n>=0 && static_cast<size_t>(n)<sizeof(dest) && strcmp(dest,fmSelectedPath)!=0 &&
                (fmPendingAction==1?FileManager::copyFile(fmSelectedPath,dest):FileManager::moveFile(fmSelectedPath,dest));
              fmMessageSet(ok?GalaxyLocale::ProgramText::FmDone:GalaxyLocale::ProgramText::FmActionFailed);fmMode=0;fmRefresh();
            } else {
              const uint8_t idx=fmSelection-1;
              if(idx<fmCount&&fmEntries[idx].directory){strncpy(fmPath,fmEntries[idx].path,sizeof(fmPath)-1);fmPath[sizeof(fmPath)-1]=0;fmSelection=0;fmRefresh();}
            }
          } else fmChoose(fmSelection);
        } else if ((menuPage == 1 && menuSelection == 1) || (menuPage == 2 && menuSelection == 1)) {
          if (!sliderAdjustmentActive) {
            sliderAdjustmentActive = true;
            Serial.printf("[MENU] %s adjustment activated; turn to change, click to finish\n",
              menuPage == 1 ? "volume" : "brightness");
          } else {
            closeMenuToRadio("slider adjustment finished");
          }
        } else if ((menuPage==5 && menuSelection==4)) {fmOpen();
        } else if (menuPage == 49) {
          const MiniOsMenu::MenuEntryDefinition* entry =
            MiniOsMenu::menuEntryAt(MiniOsMenu::MenuId::Settings, menuSelection);
          if (!entry || !MiniOsMenu::isMenuEntryRoutable(*entry)) {
            Serial.printf("[MENU] SETTINGS entry %u is pending or conditional\n", static_cast<unsigned>(menuSelection));
          } else {
            switch (entry->id) {
              case MiniOsMenu::MenuEntryId::SettingsBack:
                menuPage = 0; menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainSettings);
                atsSettingsReturnActive = false; break;
              case MiniOsMenu::MenuEntryId::SettingsBrightness:
                menuPage = 2; menuSelection = 1;
                sliderAdjustmentActive = true; break;
              case MiniOsMenu::MenuEntryId::SettingsDateTime:
                setAtsSettingsReturn(49,menuSelection); openDateTimeEditor(); break;
              case MiniOsMenu::MenuEntryId::SettingsRdsText:
                setAtsSettingsReturn(49,menuSelection); menuPage=MiniOsMenu::kRdsTextPage;
                menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,rdsViewMode); break;
              case MiniOsMenu::MenuEntryId::SettingsUtcOffset:
                setAtsSettingsReturn(49,menuSelection); menuPage=MiniOsMenu::kUtcOffsetPage;
                menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,systemClock.localZoneCode()); break;
              case MiniOsMenu::MenuEntryId::SettingsBluetooth:
                 setAtsSettingsReturn(49,menuSelection);menuPage=MiniOsMenu::kBluetoothPage;
                 menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,bleMode);break;
              case MiniOsMenu::MenuEntryId::SettingsUsbPort:
                 setAtsSettingsReturn(49,menuSelection); menuPage=MiniOsMenu::kUsbPortPage;
                 menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,usbRemoteEnabled?1:0); break;
              case MiniOsMenu::MenuEntryId::SettingsTcpPort:
                setAtsSettingsReturn(49,menuSelection); menuPage=MiniOsMenu::kTcpPortPage;
                menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,wifi.tcpRemoteEnabled()?1:0); break;
              case MiniOsMenu::MenuEntryId::SettingsThemes:
                setAtsSettingsReturn(49, menuSelection); menuPage = 10; menuSelection = static_cast<uint8_t>(display.themeIndex()+1); break;
              case MiniOsMenu::MenuEntryId::SettingsUiDesigns:
                setAtsSettingsReturn(49, menuSelection);
                menuPage = MiniOsMenu::kDirectLayoutPage;
                menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,display.layout()); break;
              case MiniOsMenu::MenuEntryId::SettingsFmStereo:
                setAtsSettingsReturn(49, menuSelection); menuPage = MiniOsMenu::kFmStereoPage;
                menuSelection = MiniOsMenu::currentChoiceIndex(menuPage, radio.fmStereoMode()); break;
              case MiniOsMenu::MenuEntryId::SettingsFmRegion:
                setAtsSettingsReturn(49, menuSelection); menuPage = MiniOsMenu::kFmRegionPage;
                menuSelection = MiniOsMenu::currentChoiceIndex(menuPage, radio.fmRegion()); break;
              case MiniOsMenu::MenuEntryId::SettingsDspPatches:
                setAtsSettingsReturn(49, menuSelection); menuPage = 27; menuSelection = static_cast<uint8_t>(radio.patchProfile()+1); break;
              case MiniOsMenu::MenuEntryId::SettingsLoadEibi:
                requestEibiMenuDownload(); break;
              case MiniOsMenu::MenuEntryId::SettingsWifi:
                setAtsSettingsReturn(49, menuSelection); menuPage = 4; menuSelection = static_cast<uint8_t>(wifi.mode()); break;
              case MiniOsMenu::MenuEntryId::SettingsAbout:
                setAtsSettingsReturn(49, menuSelection); menuPage = MiniOsMenu::kAboutPage; menuSelection = 0; break;
              case MiniOsMenu::MenuEntryId::SettingsUsbLogging: {
                const bool nextEnabled = !BootDiagnostics::enabled();
                if (settingsStore.saveUsbLoggingEnabled(nextEnabled)) { BootDiagnostics::setEnabled(nextEnabled); Serial.printf("[SETTINGS] USB-LOGGING %s\n", nextEnabled ? "EIN" : "AUS"); }
                else Serial.println("[SETTINGS] USB-LOGGING konnte nicht gespeichert werden");
                break;
              }
              case MiniOsMenu::MenuEntryId::SettingsFileManager:
                setAtsSettingsReturn(49, menuSelection); fmOpen(); break;
              case MiniOsMenu::MenuEntryId::SettingsCpuProfile:
                setAtsSettingsReturn(49, menuSelection); menuPage = 17;
                menuSelection = static_cast<uint8_t>(performance.profile())+1; break;
              default: Serial.printf("[MENU] SETTINGS command %u has no verified runtime adapter\n", static_cast<unsigned>(entry->command)); break;
            }
          }
        } else if (menuPage == 46) {
          const auto* entry = MiniOsMenu::menuEntryAt(MiniOsMenu::MenuId::Programmes, menuSelection);
          if (!entry || !MiniOsMenu::isMenuEntryRoutable(*entry)) Serial.println("[MENU] PROGRAMME PortPending");
          else switch (entry->id) {
            case MiniOsMenu::MenuEntryId::ProgrammeDecoder: menuPage=47; menuSelection=0; break;
            case MiniOsMenu::MenuEntryId::ProgrammeRfMonitor: menuPage=48; menuSelection=0; break;
            case MiniOsMenu::MenuEntryId::ProgrammeCwTrainer:
              if(programmeMonitorAllowed()){
                cwTrainer.open(wifi.cwTrainerNetworkAvailable());menuPage=CwTrainer::kPage;menuSelection=0;
              }
              break;
            case MiniOsMenu::MenuEntryId::ProgrammeHfBandMonitor:
              if(programmeMonitorAllowed()&&!eibi.downloading()&&!eibiDownloadPending){
                bandMonitorPage=0;menuPage=BandOpeningService::kPage;menuSelection=0;
              }
              break;
            case MiniOsMenu::MenuEntryId::ProgrammeEibiOnAir:
              if(programmeMonitorAllowed()){
                eibiOnAirUiService.open();menuPage=EiBiOnAir::kPage;menuSelection=0;
                if(!eibi.onAirAvailable()&&wifi.connected()&&wifi.dataServicesAllowed())queueEibiDownload();
              }
              break;
            case MiniOsMenu::MenuEntryId::ProgrammeFmDx:
              if(programmeMonitorAllowed()){menuPage=ProgrammeMonitors::kFmDxPage;menuSelection=0;programmeMonitors.startDx(radio,millis());}
              break;
            case MiniOsMenu::MenuEntryId::ProgrammeWeather: menuPage=18; menuSelection=0; wifi.ensureStarted(); break;
            case MiniOsMenu::MenuEntryId::ProgrammeMoonCalendar: menuPage=20; menuSelection=0; break;
            case MiniOsMenu::MenuEntryId::ProgrammesBack:
              menuPage=0; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main,MiniOsMenu::MenuEntryId::MainProgrammes); break;
            default: break;
          }
        } else if (menuPage == 47) {
          const auto* entry=MiniOsMenu::menuEntryAt(MiniOsMenu::MenuId::Decoder,menuSelection);
          const bool ft8=entry && (entry->id==MiniOsMenu::MenuEntryId::DecoderFt8Original || entry->id==MiniOsMenu::MenuEntryId::DecoderFt8Amberwave);
          if (pendingFtxStart.active && !ft8 && !cancelPendingFtxStart("decoder menu navigation")) break;
          if (!entry || !MiniOsMenu::isMenuEntryRoutable(*entry)) Serial.println("[MENU] DECODER PortPending");
          else if (entry->id==MiniOsMenu::MenuEntryId::DecoderBack) {
            menuPage=46; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,MiniOsMenu::MenuEntryId::ProgrammeDecoder);
          } else if (entry->id==MiniOsMenu::MenuEntryId::DecoderFrequencies) { menuPage=26; menuSelection=0; }
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderCw){startCwSession();}
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderRtty){startRttySession(currentRttyBaud());}
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderNavtex){startNavtexSession(currentNavtexPreset());}
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderWefax){startWefaxSession();}
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderJs8){startJs8Session();}
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderPsk31){startPsk31Session(psk31::Mode::Bpsk31);}
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderHfAprs){startHfAprsSession();}
          else if(entry->id==MiniOsMenu::MenuEntryId::DecoderSstv){startSstvSession();}
           else if(entry->id==MiniOsMenu::MenuEntryId::DecoderOlivia){startOliviaSession(olivia::Mode::Olivia);}
           else if(entry->id==MiniOsMenu::MenuEntryId::DecoderWspr){startWsprSession();}
           else if(entry->id==MiniOsMenu::MenuEntryId::DecoderFeldHell){startFeldHellSession();}
          else if (ft8) {
            // Existing two FT8 start paths remain unchanged.
            const FtxEngine selectedEngine=entry->id==MiniOsMenu::MenuEntryId::DecoderFt8Original?FtxEngine::Original:FtxEngine::Experimental;
            const bool offlineSignalSync=selectedEngine==FtxEngine::Experimental ? settingsStore.fftOfflineSync() : settingsStore.ftxOfflineSync();
            const FtxStartRequestResult result=requestFtxDecoderSession(FtxMode::FT8, offlineSignalSync, selectedEngine, -1, false, true);
            BootDiagnostics::printf("[FTX] direct programme launch engine=%s result=%s",
              selectedEngine==FtxEngine::Original?"ORIGINAL":"EMBERWAVE",
              result==FtxStartRequestResult::Started?"active":(result==FtxStartRequestResult::Pending?"waiting for NTP":"failed"));
          }
        } else if (menuPage == 48) {
          const auto* entry=MiniOsMenu::menuEntryAt(MiniOsMenu::MenuId::RfMonitor,menuSelection);
          if (entry && MiniOsMenu::isMenuEntryRoutable(*entry) && entry->id==MiniOsMenu::MenuEntryId::RfMonitorBack) {
            menuPage=46; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,MiniOsMenu::MenuEntryId::ProgrammeRfMonitor);
          } else if(entry&&MiniOsMenu::isMenuEntryRoutable(*entry)&&
                    (entry->id==MiniOsMenu::MenuEntryId::RfWaterfall||entry->id==MiniOsMenu::MenuEntryId::RfBandMonitor)){
            const bool band=entry->id==MiniOsMenu::MenuEntryId::RfBandMonitor;
            rfSweep.open(radio,band?RfSweep::Tool::Band:RfSweep::Tool::Waterfall,
              programmeMonitorAllowed()&&pendingTuneDelta==0&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending);
            tcpRemote.setLocalSweepActive(rfSweep.ownsRadio());
            menuPage=band?RfSweep::kBandPage:RfSweep::kWaterfallPage;menuSelection=0;
          } else if(entry&&MiniOsMenu::isMenuEntryRoutable(*entry)&&entry->id==MiniOsMenu::MenuEntryId::RfSignalHistory&&programmeMonitorAllowed()){
            programmeMonitors.openHistory(radio.snapshot(),millis());menuPage=ProgrammeMonitors::kHistoryPage;menuSelection=0;
          } else Serial.println("[MENU] RF-MONITOR PortPending or radio busy");
        } else if (menuPage == 0) {
            const uint8_t selectedMainItem=menuSelection;
            const auto* entry=MiniOsMenu::menuEntryAt(MiniOsMenu::MenuId::Main,selectedMainItem);
            if (!entry || !MiniOsMenu::isMenuEntryRoutable(*entry)) { Serial.println("[MENU] MAIN PortPending"); break; }
            const uint8_t targetPage=MiniOsMenu::mainTargetPage(entry->id);
            if (entry->id==MiniOsMenu::MenuEntryId::MainBack) {
              const MiniOsMenu::MenuEntryDefinition* backEntry =
                MiniOsMenu::findMenuEntry(
                  MiniOsMenu::MenuId::Main,
                  MiniOsMenu::MenuEntryId::MainBack);
              if (backEntry && MiniOsMenu::isMenuEntryRoutable(*backEntry) &&
                  backEntry->kind == MiniOsMenu::MenuEntryKind::Back &&
                  backEntry->command == MiniOsMenu::CommandId::Back) {
                closeMenuToRadio("main menu back (typed adapter)");
              } else {
                Serial.println("[MENU][ADAPTER] MainBack lookup/validation failed; legacy state left unchanged");
              }
            } else if(entry->id==MiniOsMenu::MenuEntryId::MainVfoAB){
              if(manualProgramAllowed()){
                tcpRemote.setLocalSweepActive(true);
                if(!vfoAB.switchSlot(radio))tcpRemote.setLocalSweepActive(false);
              }else vfoAB.showError();
              menuPage=VfoAB::kPage;menuSelection=0;
            } else if(entry->id==MiniOsMenu::MenuEntryId::MainDualRx){
              dualRx.open(radio);menuPage=DualRx::kPage;menuSelection=0;
            } else if(entry->id==MiniOsMenu::MenuEntryId::MainVhfSpectrum||entry->id==MiniOsMenu::MenuEntryId::MainAllBandSpectrum){
              const bool vhf=entry->id==MiniOsMenu::MenuEntryId::MainVhfSpectrum;
              nativeSpectrum.open(vhf,radio);menuPage=vhf?NativeSpectrum::kVhfPage:NativeSpectrum::kAllPage;menuSelection=0;
            } else if (targetPage == 255) {
              Serial.printf("[MENU] '%u' is not implemented yet\n",
                static_cast<unsigned>(selectedMainItem));
            } else {
              menuPage = targetPage;
              if (menuPage == 18) { wifi.ensureStarted(); }
              if (entry->id == MiniOsMenu::MenuEntryId::MainVolume) {
                // Keep this inside the exclusive dispatch chain: the final
                // default must not reset selection 1 back to AUDIO/BACK.
                menuSelection = 1;
                sliderAdjustmentActive = true;
              } else if (menuPage == 19) frequencyKeypad.open(radio.snapshot());
              else if (menuPage == CwSession::kPage) {
                if(!startCwSession()){menuPage=47;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Decoder,MiniOsMenu::MenuEntryId::DecoderCw);}
              }
              else if (menuPage == 8) menuSelection = static_cast<uint8_t>(radio.currentBandIndex() + 1);
              else if (menuPage == 7) menuSelection = MiniOsMenu::radioChoiceIndex(currentRadioMenuChoices(menuPage), radio.bandwidthChoice());
              else if (menuPage == 9) menuSelection = MiniOsMenu::radioChoiceIndex(currentRadioMenuChoices(menuPage), radio.stepChoice());
              else if (menuPage == MiniOsMenu::kFrequencyLinePage) {
                syncFrequencyCursor(); frequencyCursorActive = false;
                frequencyCursorPos = static_cast<uint8_t>(constrain(static_cast<int>(frequencyCursorPos), static_cast<int>(frequencyCursorMinimum()), static_cast<int>(frequencyCursorMaximum())));
                menuSelection = frequencyCursorPos; bfoSavePending = false;
              }
              else if (menuPage == MiniOsMenu::kDirectLayoutPage) {
                setAtsSettingsReturn(0, selectedMainItem);
                menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,display.layout());
              } else if (menuPage == MiniOsMenu::kSquelchPage) {
                setAtsSettingsReturn(0, selectedMainItem);
                squelchMenuSnr = radio.squelchUsesSnr();
                menuSelection = MiniOsMenu::squelchSelection(radio.squelchThreshold(), squelchMenuSnr);
              } else if (menuPage == 16) {
                menuSelection = MiniOsMenu::radioChoiceIndex(currentRadioMenuChoices(menuPage), static_cast<uint8_t>(radio.snapshot().modulation));
              } else if (menuPage == MiniOsMenu::kAgcPage) {
                setAtsSettingsReturn(0, selectedMainItem);
                const uint8_t att = radio.attenuationIndex();
                menuSelection = att ? MiniOsMenu::currentChoiceIndex(menuPage, att, true) :
                  MiniOsMenu::currentChoiceIndex(menuPage, radio.agcAutomatic() ? 0 : radio.agcGainIndex()+1);
              } else if (menuPage == MiniOsMenu::kSoftMutePage) {
                setAtsSettingsReturn(0, selectedMainItem);
                menuSelection = MiniOsMenu::currentChoiceIndex(menuPage, radio.softMuteAttenuationDb());
              } else if (menuPage == MiniOsMenu::kBfoPage) { bfoSavePending = false; menuSelection = 0; }
              else if (menuPage == 23) { scanBackSelected = false; menuSelection = 0; }
              else menuSelection = 0;
              Serial.printf("[MENU] opened selection page %u\n", static_cast<unsigned>(menuPage));
            }
        } else if (menuPage == 18) {
          menuPage = 46;
          menuSelection = 6;
          Serial.println("[WEATHER] report closed");
        } else if (menuPage == 20) {
          menuPage = 46;
          menuSelection = 7;
          Serial.println("[MOON] calendar closed");
        } else if (menuPage == MiniOsMenu::kFrequencyLinePage) {
          if (alignFrequencyCursor()) { display.notifyTuning(); if (radio.snapshot().modulation == RadioModulation::USB || radio.snapshot().modulation == RadioModulation::LSB) bfoSavePending = true; }
          if (bfoSavePending) settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
          bfoSavePending = false;
          closeMenuToRadio("frequency line finished");
        } else if (menuPage == MiniOsMenu::kBfoPage) {
          if (bfoSavePending) settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
          bfoSavePending = false;
          closeMenuToRadio("BFO parameter finished");
        } else if (menuPage == MiniOsMenu::kSquelchPage) {
          if (menuSelection == 0) returnFromAtsSettingsChild(0, 9);
          else {
            const auto threshold = MiniOsMenu::squelchSelectionValue(menuSelection);
            const bool snr = MiniOsMenu::squelchSelectionSnr(menuSelection);
            if (radio.setSquelch(threshold, snr)) {
              const bool thresholdSaved = settingsStore.saveSquelchThreshold(threshold);
              const bool modeSaved = settingsStore.saveSquelchUsesSnr(snr);
              Serial.printf("[SETTINGS] Squelch=%u %s %s\n", threshold, snr ? "SNR" : "RSSI", thresholdSaved && modeSaved ? "saved" : "save failed");
              closeMenuToRadio("squelch selected");
            }
          }
        } else if(menuPage==MiniOsMenu::kBluetoothPage) {
           const auto list=MiniOsMenu::choiceList(menuPage);
           if(!menuSelection) returnFromAtsSettingsChild(49,MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings,MiniOsMenu::MenuEntryId::SettingsBluetooth));
           else if(menuSelection<list.count){
             const uint8_t mode=list.choices[menuSelection].value;
             bleUnpairConfirm=mode==3;
             if(mode<=2&&!chooseBleMode(mode))break;
             menuPage=BleAdhocService::kStatusPage;menuSelection=0;
           }
         } else if (MiniOsMenu::choiceList(menuPage).count) {
          const auto list = MiniOsMenu::choiceList(menuPage);
          if (menuSelection == 0) {
            returnFromAtsSettingsChild(0, menuPage == MiniOsMenu::kAgcPage ? 12 : (menuPage == MiniOsMenu::kSoftMutePage ? 13 : 18));
          } else if (menuSelection < list.count) {
            const auto& choice = list.choices[menuSelection];
            bool applied = false;
            bool saved = false;
            switch (menuPage) {
              case MiniOsMenu::kRdsTextPage:
                saved=settingsStore.saveRdsViewMode(choice.value);
                if(saved) {rdsViewMode=choice.value; applied=true;}
                break;
              case MiniOsMenu::kUtcOffsetPage:
                applied=systemClock.setLocalZoneCode(choice.value);
                if(applied) saved=settingsStore.saveLocalZoneCode(choice.value);
                break;
              case MiniOsMenu::kUsbPortPage:
                 saved=settingsStore.saveUsbRemoteEnabled(choice.value!=0);
                 if(saved){usbRemoteEnabled=choice.value!=0;applied=true;}
                 break;
              case MiniOsMenu::kTcpPortPage:
                applied=wifi.setTcpRemoteEnabled(choice.value!=0);
                saved=applied;
                break;
              case MiniOsMenu::kDirectLayoutPage:
                saved=settingsStore.saveDisplayLayout(choice.value);
                if(saved){display.setLayout(choice.value);physDigitEditing=false;applied=true;}
                break;
              case 10:
                saved=settingsStore.saveDisplayTheme(choice.value);
                if(saved){display.setTheme(choice.value);applied=true;}
                break;
              case MiniOsMenu::kFmStereoPage:
                applied = radio.setFmStereoMode(choice.value);
                if (applied) saved = settingsStore.saveFmStereoMode(choice.value);
                break;
              case MiniOsMenu::kFmRegionPage:
                applied = radio.setFmRegion(choice.value);
                if (applied) saved = settingsStore.saveFmRegion(choice.value);
                break;
              case MiniOsMenu::kAgcPage:
                if (choice.alternate) {
                  applied = radio.setAttenuationIndex(choice.value);
                  if (applied) saved = settingsStore.saveAttenuationIndex(choice.value);
                } else {
                  // Explicit AGC selection clears the existing ATT override.
                  applied = radio.setAttenuationIndex(0);
                  if (applied) {
                    const bool attSaved = settingsStore.saveAttenuationIndex(0);
                    applied = choice.value == 0 ? radio.setAgcAutomatic(true) :
                      radio.setAgcManualGain(static_cast<uint8_t>(choice.value - 1));
                    if (applied) {
                      const bool modeSaved = settingsStore.saveAgcAutomatic(choice.value == 0);
                      const bool gainSaved = choice.value == 0 || settingsStore.saveAgcGainIndex(choice.value - 1);
                      saved = attSaved && modeSaved && gainSaved;
                    }
                  }
                }
                break;
              case MiniOsMenu::kSoftMutePage:
                applied = radio.setSoftMuteAttenuation(choice.value);
                if (applied) saved = settingsStore.saveSoftMuteAttenuationDb(choice.value);
                break;
              default: break;
            }
            Serial.printf("[MENU] %s: %s (%s)\n", list.title, choice.label,
              applied ? (saved ? "saved" : "save failed") : "rejected");
            if (applied) closeMenuToRadio("parameter selected");
          }
        } else if (menuPage == 5 && menuSelection == 9) {
          setAtsSettingsReturn(5, 9);
          menuPage = 4;
          menuSelection = static_cast<uint8_t>(wifi.mode());
        } else if (menuPage == MiniOsMenu::kAboutPage) {
          returnFromAtsSettingsChild(49, MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings, MiniOsMenu::MenuEntryId::SettingsAbout));
        } else if (menuPage == MiniOsMenu::kWifiInfoPage) {
          menuPage = 4; menuSelection = MiniOsMenu::kWifiInfoIndex;
        } else if (menuPage == 4) {
          if (menuSelection == MiniOsMenu::kWifiInfoIndex) {
            menuPage = MiniOsMenu::kWifiInfoPage; menuSelection = 0;
          } else if (menuSelection == MiniOsMenu::kWifiBackIndex) {
            returnFromAtsSettingsChild(49, MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings, MiniOsMenu::MenuEntryId::SettingsWifi));
          } else if (menuSelection < MiniOsMenu::kWifiModeCount) {
            const WifiClient::Mode selectedMode = static_cast<WifiClient::Mode>(menuSelection);
            if (wifi.setMode(selectedMode)) {
              Serial.printf("[WIFI] operating mode change requested: %u (active=%u)\n", static_cast<unsigned>(selectedMode), static_cast<unsigned>(wifi.mode()));
              closeMenuToRadio("Wi-Fi mode selected");
            } else {
              Serial.println("[WIFI] operating mode could not be saved");
            }
          }
        } else if (menuPage == 5 && menuSelection == 8) {
          requestEibiMenuDownload();
        } else if (menuPage == 5 && menuSelection == 2) {
          menuPage = 17;
          menuSelection = static_cast<uint8_t>(performance.profile()) + 1;
        } else if (menuPage == 17 && menuSelection == 0) {
          returnFromAtsSettingsChild(5, 2);
        } else if (menuPage == 17 && menuSelection > 0) {
          const CpuProfile selected = static_cast<CpuProfile>(menuSelection - 1);
          if (performance.setProfile(selected)) {
            const bool saved = settingsStore.saveCpuProfile(menuSelection - 1);
            Serial.printf("[SETTINGS] CPU profile=%s %s\n", performance.profileName(), saved ? "saved" : "save failed");
            closeMenuToRadio("CPU profile selected");
          }
        } else if (menuPage == 5 && menuSelection == 1) {
          menuPage = 2;
          menuSelection = 0;
        } else if (menuPage==5 && menuSelection==6) {
          setAtsSettingsReturn(5,menuSelection);menuPage=MiniOsMenu::kDirectLayoutPage;
          menuSelection=MiniOsMenu::currentChoiceIndex(menuPage,display.layout());
        } else if (menuPage==5 && menuSelection==7) {
          returnFromAtsSettingsChild(0,MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main,MiniOsMenu::MenuEntryId::MainSettings));
        } else if (menuPage == 2 && menuSelection == 0) {
          menuPage = 5;
          menuSelection = 1;
        } else if (menuPage == 2 && menuSelection == 3) {
          menuPage = 10;
          menuSelection = static_cast<uint8_t>(display.themeIndex() + 1);
        } else if (menuPage == 12 && menuSelection == 0) {
          menuPage = 0;
          menuSelection = 4;
        } else if (menuPage == 27 && menuSelection == 0) {
          returnFromAtsSettingsChild(3, 7);
        } else if (menuPage == 27 && menuSelection > 0 && menuSelection <= 3) {
          const uint8_t profile = static_cast<uint8_t>(menuSelection - 1);
          if (radio.setPatchProfile(profile)) {
            const uint8_t appliedProfile = radio.patchProfile();
            const bool saved = settingsStore.savePatchProfile(appliedProfile);
            Serial.printf("[PATCH] selected %s %s\n", SsbPatchManager::profileName(appliedProfile), saved ? "saved" : "save failed");
            closeMenuToRadio("DSP patch profile selected");
          } else Serial.println("[PATCH] profile selection rejected");
        } else if (menuPage == 12 && menuSelection == 1) {
          menuOpen = false;
          bfoAdjustmentActive = true;
          bfoSavePending = false;
          menuPage = 0;
          menuSelection = 0;
          Serial.printf("[BFO] adjustment active at %d Hz; rotate to change, click to finish\n", static_cast<int>(radio.bfoOffsetHz()));
        } else if (menuPage == MenuSSB::kPage && menuSelection == 0) {
          menuPage = 0;
          menuSelection = 6;
        } else if (menuPage == MenuSSB::kPage && menuSelection > 0) {
          if (MenuSSB::apply(radio, menuSelection)) {
            const bool saved = settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
            Serial.printf("[SETTINGS] BFO=%d Hz %s\n", static_cast<int>(radio.bfoOffsetHz()), saved ? "saved" : "save failed");
          } else Serial.println("[MENU] BFO change rejected (limit +/-16000 Hz)");
        } else if (menuPage == 3 && menuSelection == 6) {
          menuPage = 12; menuSelection = 0;
        } else if (menuPage == 3 && menuSelection == 7) {
          menuPage = 27; menuSelection = static_cast<uint8_t>(radio.patchProfile() + 1);
        } else if (menuPage == 3 && menuSelection == 5) {
          menuPage = 11;
          menuSelection = 0;
        }
        else if (currentRadioMenuChoices(menuPage).count) {
          const auto list = currentRadioMenuChoices(menuPage);
          if (menuSelection == 0) {
            menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, menuPage == 16 ? MiniOsMenu::MenuEntryId::MainModulation :
              (menuPage == 7 ? MiniOsMenu::MenuEntryId::MainBandwidth : MiniOsMenu::MenuEntryId::MainSteps));
            menuPage = 0;
          } else if (menuSelection < list.count) {
            const uint8_t value = list.choices[menuSelection].value;
            bool applied = false;
            if (menuPage == 16) {
              applied = radio.setModulation(static_cast<RadioModulation>(value));
              if (applied) display.notifyTuning();
            } else if (menuPage == 9) applied = radio.setStepChoice(value);
            else if (menuPage == 7) {
              applied = radio.setBandwidthChoice(value);
              if (applied && (radio.snapshot().modulation == RadioModulation::LSB || radio.snapshot().modulation == RadioModulation::USB))
                settingsStore.saveSsbBandwidthChoice(value);
            }
            if (applied) closeMenuToRadio("radio parameter selected");
          }
        } else if (menuPage == 3 && menuSelection == 2) {
          menuPage = 8;
          menuSelection = static_cast<uint8_t>(radio.currentBandIndex() + 1);
        } else if (menuPage == 8 && menuSelection == 0) {
          menuPage = 0;
          menuSelection = 2;
        } else if (menuPage == 8 && menuSelection > 0) {
          if (radio.selectBand(static_cast<uint8_t>(menuSelection - 1))) {
            display.notifyTuning();
            Serial.printf("[MENU] band=%s freq=%lu kHz\n", radio.snapshot().bandName,
              static_cast<unsigned long>(radio.snapshot().frequencyKHz));
            closeMenuToRadio("band selected");
          }
        } else if (menuPage == 3 && menuSelection == 4) {
          menuPage = 9;
          menuSelection = MiniOsMenu::radioChoiceIndex(currentRadioMenuChoices(menuPage), radio.stepChoice());
        } else if (menuPage == 3 && menuSelection == 3) {
          menuPage = 7;
          menuSelection = MiniOsMenu::radioChoiceIndex(currentRadioMenuChoices(menuPage), radio.bandwidthChoice());
        } else if (menuPage == 2 && menuSelection == 0) {
          if (atsSettingsReturnActive) returnFromAtsSettingsChild(0, 21);
          else closeMenuToRadio("display settings finished");
        } else if (menuSelection == 0) {
          menuPage = 0;
          menuSelection = 0;
        } else if (menuPage == 1 && menuSelection == 1) {
          menuPage = 0;
          menuSelection = 1;
        }
        break;
      case EncoderEventType::LongPress:
        lastEncoderEvent = "LONG";
        if(nativeSpectrumPage()){
          if(nativeSpectrum.close(radio,manualProgramAllowed())){tcpRemote.setLocalSweepActive(false);closeMenuToRadio("spectrum closed");display.notifyTuning();}
          break;
        }
        if(menuOpen&&menuPage==0){
          const auto* mainEntry=MiniOsMenu::menuEntryAt(MiniOsMenu::MenuId::Main,menuSelection);
          if(mainEntry&&mainEntry->id==MiniOsMenu::MenuEntryId::MainVfoAB){
            if(manualProgramAllowed()&&vfoAB.copySlot(radio,settingsStore))closeMenuToRadio("VFO copied");
            else {vfoAB.showError();menuPage=VfoAB::kPage;menuSelection=0;}
            break;
          }
        }
        if(menuOpen&&menuPage==VfoAB::kPage){
          if(!vfoAB.ownsRadio()||manualProgramAllowed())vfoAB.cancelOrRetry(radio);
          if(!vfoAB.active()&&!vfoAB.ownsRadio()){tcpRemote.setLocalSweepActive(false);closeMenuToRadio("VFO status closed");}
          ++menuSelection;break;
        }
        if(menuOpen&&menuPage==DualRx::kPage){
          if(dualRx.close(radio,manualProgramAllowed())){tcpRemote.setLocalSweepActive(false);closeMenuToRadio("Dual RX closed");display.notifyTuning();}
          break;
        }
        if(menuOpen&&menuPage==BleAdhocService::kStatusPage){
          if(bleMode==2&&bleHid.view().state==BleHidService::State::Confirm&&!chooseBleMode(0))break;
          bleUnpairConfirm=false;
          returnFromAtsSettingsChild(49,MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings,MiniOsMenu::MenuEntryId::SettingsBluetooth));
          break;
        }
        if(rfSweepPage()){closeRfSweep();break;}
        if(menuOpen&&menuPage==BandOpeningService::kPage){closeBandMonitor();break;}
        if(menuOpen&&menuPage==EiBiOnAir::kPage){closeEibiOnAir();break;}
        // Long holds are dashes, not menu exit. Turn to explicit BACK, then click.
        if(menuOpen&&menuPage==CwTrainer::kPage)break;
        if(menuOpen&&menuPage==ProgrammeMonitors::kFmDxPage){
          if(programmeMonitorAllowed())programmeMonitors.stopDx(radio);
          menuPage=46;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,MiniOsMenu::MenuEntryId::ProgrammeFmDx);break;
        }
        if(menuOpen&&menuPage==ProgrammeMonitors::kHistoryPage){
          programmeMonitors.closeHistory();
          menuPage=48;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::RfMonitor,MiniOsMenu::MenuEntryId::RfSignalHistory);break;
        }
        if(!menuOpen&&physDigitEditing){physDigitEditing=false;break;}
        if (menuOpen && menuPage==MiniOsMenu::kDateTimePage) {
          returnFromAtsSettingsChild(49,MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings,MiniOsMenu::MenuEntryId::SettingsDateTime));
          break;
        }
        if (pendingFtxStart.active)
          cancelPendingFtxStart("encoder long press");
        if (quickMenuActive) {
          quickMenuClose();
        } else if (bfoAdjustmentActive) {
          bfoAdjustmentActive = false;
          if (bfoSavePending) settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
          bfoSavePending = false;
          Serial.println("[BFO] adjustment finished with long press");
        } else if (menuOpen) {
          if (menuPage == 22) {
            if(memoryEditActive) {
              if (memoryEditCursor != sizeof(memoryEditName)-1) {
                const bool ok=memories.rename(selectedMemorySlot,memoryEditName);
                Serial.printf("[MEMORY] rename slot %u %s\n",static_cast<unsigned>(selectedMemorySlot+1),ok?"saved":"failed");
              }
              memoryEditActive=false;
            } else if (selectedMemorySlot == MemoryService::kSlotCount) {
              menuPage = 0; menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainMemory);
            } else if(memories.entry(selectedMemorySlot).frequencyKHz) {
              strncpy(memoryEditName,memories.entry(selectedMemorySlot).name,sizeof(memoryEditName)-1);
              memoryEditName[sizeof(memoryEditName)-1]='\0';
              if(!memoryEditName[0]) strncpy(memoryEditName,radio.snapshot().stationName[0]?radio.snapshot().stationName:radio.snapshot().bandName,sizeof(memoryEditName)-1);
              memoryEditCursor=0; memoryEditActive=true;
            } else if(memories.save(selectedMemorySlot,radio.snapshot(),radio.currentBandIndex())) Serial.printf("[MEMORY] saved slot %u\n",static_cast<unsigned>(selectedMemorySlot+1));
          }
          else if (menuPage == 23) { scanner.stop(radio); scanBackSelected = false; menuPage=0; menuSelection=7; }
          else if (menuPage == 24) { seeker.stop(); menuPage=0; menuSelection=6; }
          else if (menuPage == CwSession::kPage) {cwSession.close(radio,cwDecoder);++menuSelection;}
          else if (menuPage == RttySession::kPage) {rttySession.close(radio,rttyDecoder);++menuSelection;}
          else if (menuPage == NavtexSession::kPage) {navtexSession.close(radio,navtexDecoder);++menuSelection;}
          else if (menuPage == WefaxSession::kPage) {wefaxSession.close(radio,wefaxDecoder);++menuSelection;}
          else if(menuPage==Js8Session::kPage){js8Session.close(js8Decoder);++menuSelection;}
          else if(menuPage==Psk31Session::kPage){pskSession.close(radio,pskDecoder);++menuSelection;}
          else if(menuPage==HfAprsSession::kPage){hfAprsSession.close(radio,hfAprsDecoder);++menuSelection;}
          else if(menuPage==SstvSession::kPage){sstvSession.close(radio,sstvDecoder);++menuSelection;}
          else if(menuPage==OliviaSession::kPage){oliviaSession.close(radio,oliviaDecoder);++menuSelection;}
          else if(menuPage==WsprSession::kPage){wsprSession.close(radio,wsprDecoder);++menuSelection;}
          else if(menuPage==FeldHellSession::kPage){feldHellSession.close(radio,feldHellDecoder);++menuSelection;}
          else if (menuPage == 41) { stopFtxDecoderSession(); menuPage=0; menuSelection=19; }
          else if (menuPage == 42) { menuPage = 41; menuSelection = ftxUiState.viewSelection; }
          else if (menuPage == 43) {
            if (cancelFtxPresetPreview()) {
              menuPage = 42;
              menuSelection = ftxUiState.actionSelection;
            } else {
              BootDiagnostics::write("[FTX PREVIEW] cancel blocked because radio restore failed");
            }
          }
          else if (menuPage == 44 || menuPage == 45) { if (menuPage == 45) { ftxUiState.qthConfigured = settingsStore.ftxQthLocator(ftxUiState.qthLocator, sizeof(ftxUiState.qthLocator)); ftxUiState.qthCursor = 0; } menuPage = 42; menuSelection = ftxUiState.actionSelection; }
          else if (menuPage == 46) { menuPage=0; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main,MiniOsMenu::MenuEntryId::MainProgrammes); }
          else if (menuPage == 47 || menuPage == 48 || menuPage == 18 || menuPage == 20) {
            const auto back = menuPage==47 ? MiniOsMenu::MenuEntryId::ProgrammeDecoder :
              (menuPage==48?MiniOsMenu::MenuEntryId::ProgrammeRfMonitor:(menuPage==18?MiniOsMenu::MenuEntryId::ProgrammeWeather:MiniOsMenu::MenuEntryId::ProgrammeMoonCalendar));
            menuPage=46; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,back);
          }
          else if (menuPage == 26) { menuPage=47; menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Decoder,MiniOsMenu::MenuEntryId::DecoderFrequencies); }
          else if (menuPage == 49) { menuPage = 0; menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainSettings); atsSettingsReturnActive = false; }
          else if (menuPage == MiniOsMenu::kWifiInfoPage) { menuPage = 4; menuSelection = MiniOsMenu::kWifiInfoIndex; }
          else if (menuPage == MiniOsMenu::kFrequencyLinePage) {
            if (bfoSavePending) settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
            bfoSavePending = false; closeMenuToRadio("frequency line exit");
          }
          else if (menuPage == 19) {
            frequencyKeypad.cancel();
            menuPage = 0; menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, MiniOsMenu::MenuEntryId::MainKeypad);
          }
          else if (menuPage == 7 || menuPage == 8 || menuPage == 9 || menuPage == 16) {
            menuSelection = MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Main, menuPage == 7 ? MiniOsMenu::MenuEntryId::MainBandwidth :
              (menuPage == 8 ? MiniOsMenu::MenuEntryId::MainBand : (menuPage == 9 ? MiniOsMenu::MenuEntryId::MainSteps : MiniOsMenu::MenuEntryId::MainModulation)));
            menuPage = 0;
          }
          else if (menuPage == MiniOsMenu::kBfoPage) {
            if (bfoSavePending) settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
            bfoSavePending = false;
            closeMenuToRadio("BFO parameter finished");
          } else if (menuPage == MiniOsMenu::kSquelchPage) {
            if (menuSelection == 0) returnFromAtsSettingsChild(0, 9);
            else { squelchMenuSnr = !squelchMenuSnr; menuSelection = MiniOsMenu::squelchSelection(MiniOsMenu::squelchSelectionValue(menuSelection), squelchMenuSnr); }
          }
          else if (MiniOsMenu::choiceList(menuPage).count) {
             returnFromAtsSettingsChild(0, menuPage == MiniOsMenu::kAgcPage ? 12 : (menuPage == MiniOsMenu::kSoftMutePage ? 13 : 18));
           }
           else if (menuPage == 4 || menuPage == MiniOsMenu::kAboutPage) {
            returnFromAtsSettingsChild(49, MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Settings,
              menuPage == 4 ? MiniOsMenu::MenuEntryId::SettingsWifi : MiniOsMenu::MenuEntryId::SettingsAbout));
          }
          else if (menuPage == 28) {
            if (ftxDecoder.active()) { menuPage = 42; menuSelection = ftxUiState.actionSelection; }
            else { menuPage = 0; menuSelection = 19; }
          }
          else if (decoderCategoryForPage(menuPage) >= 0) { const uint8_t category=static_cast<uint8_t>(decoderCategoryForPage(menuPage)); if (restoreDecoderPresetRadioState()) { menuPage=26; menuSelection=category+1; lastDecoderPreviewSelection=-1; pendingDecoderPreview=-1; } }
          else if (sliderAdjustmentActive) {
            closeMenuToRadio("slider adjustment finished with long press");
          } else if (menuPage == 6 && fmMode == 4) {
            if (fmEditCursor == sizeof(fmEditName)-1) fmMessageSet(GalaxyLocale::ProgramText::FmCanceled);
            else if (fmEditName[0]) {
              char dest[96];
              const int n=snprintf(dest,sizeof(dest),"%s%s%s",fmPath,strcmp(fmPath,"/")==0?"":"/",fmEditName);
              bool ok = n>=0 && static_cast<size_t>(n)<sizeof(dest) &&
                (fmPendingAction == 5 ? FileManager::makeDirectory(dest) : FileManager::renamePath(fmSelectedPath,dest));
              fmMessageSet(ok ? GalaxyLocale::ProgramText::FmSaved : GalaxyLocale::ProgramText::FmTargetExists);
              fmRefresh();
            } else fmMessageSet(GalaxyLocale::ProgramText::FmNameMissing);
            fmMode = 0;
          } else if (menuPage == 6 && fmMode == 0) {
            if (atsSettingsReturnActive) returnFromAtsSettingsChild(0, 21);
            else { menuOpen = false; menuPage = 0; menuSelection = 0; }
            fmMessageSet(GalaxyLocale::ProgramText::FmExit);
          } else if (menuPage == 6 && fmMode == 3) {
            fmParent();
          } else if (menuPage == 6 && fmMode != 0) {
            fmMode = 0;
            fmMessageSet(GalaxyLocale::ProgramText::FmCanceled);
          } else {
            saveBrightnessIfPending();
            saveThemeIfPending();
            menuOpen = false;
            menuPage = 0;
            menuSelection = 0;
            atsSettingsReturnActive = false;
            Serial.println("[MENU] closed via long press");
          }
        } else if (!frequencyCursorActive) {
          // Commit queued tuning before opening the overlay to avoid a delayed tune.
          if (pendingTuneDelta != 0) {
            const int32_t commitDelta = pendingTuneDelta;
            pendingTuneDelta = 0;
            if (radio.nextChannel(static_cast<int16_t>(constrain(commitDelta, -32767, 32767))))
              display.notifyTuning();
          }
          quickMenuOpen();
        } else {
          Serial.println("[INPUT] long press (no action)");
        }
        break;
      case EncoderEventType::None:
      default:
        break;
    }
  }
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] before radio.update");
  // Native spectrum owns the tuner during point sampling; no competing regular RDS/RSQ polls.
  if(!nativeSpectrum.sampling()&&!webReceiver.sampling())radio.update();
  const bool liveEncoderTune=!menuOpen&&display.layout()==AtsLayouts::LiveWaterfallTest;
  const uint32_t tuneNow=millis();
  const bool tuneDue=liveEncoderTune?(!lastLiveTuneAtMs||tuneNow-lastLiveTuneAtMs>=kLiveTuneMinIntervalMs):
    tuneNow-pendingTuneChangedAtMs>=kEncoderTuneSettleMs;
  if (pendingTuneDelta != 0 && tuneDue) {
    const int32_t settledDelta = pendingTuneDelta;
    pendingTuneDelta = 0;
    const bool tuned=radio.nextChannel(static_cast<int16_t>(constrain(settledDelta,-32767,32767)));
    if(liveEncoderTune)lastLiveTuneAtMs=millis();
    if(tuned){
      display.notifyTuning();
      if(!liveEncoderTune)Serial.printf("[INPUT] settled tune delta=%ld -> %.1f MHz\n",
        static_cast<long>(settledDelta), radio.snapshot().frequencyKHz / 1000.0f);
    }
  }
  if (menuOpen && menuPage == 43 && pendingFtxStart.active &&
      pendingFtxStart.commitPresetPreview) {
    const uint8_t selectedPendingPreset = ftxPresetIndexAt(
      ftxUiState.presetDecoder, ftxUiState.presetSelection);
    if (selectedPendingPreset != pendingFtxStart.presetIndex) {
      cancelPendingFtxStart("preset selection changed");
      // The pending start owned the old preview transaction. Re-arm preview
      // for the newly selected preset after rolling the old one back.
      if (selectedPendingPreset != 0xFF) queueFtxPresetPreview();
      else ftxUiState.presetPreviewPending = false;
    }
  }
  if (menuOpen && menuPage == 43 && ftxUiState.presetPreviewPending &&
      millis() - ftxPresetPreviewChangedAtMs >= kEncoderTuneSettleMs) {
    const uint8_t presetIndex = ftxPresetIndexAt(
      ftxUiState.presetDecoder, ftxUiState.presetSelection);
    if (presetIndex != 0xFF) ensureFtxPresetPreviewSelection(presetIndex);
  }
  if (menuOpen && decoderCategoryForPage(menuPage) >= 0 &&
      pendingDecoderPreview >= 0 &&
      millis() - pendingDecoderPreviewChangedAtMs >= kEncoderTuneSettleMs) {
    const uint8_t presetIndex = static_cast<uint8_t>(pendingDecoderPreview);
    pendingDecoderPreview = -1;
    if (tuneDecoderPreset(presetIndex)) {
      lastDecoderPreviewSelection = static_cast<int16_t>(presetIndex + 1);
      Serial.printf("[DECODER PREVIEW] settled index=%u; decoder remains closed\n",
        static_cast<unsigned>(presetIndex));
    } else {
      lastDecoderPreviewSelection = -1;
      Serial.printf("[DECODER PREVIEW] tune failed index=%u\n",
        static_cast<unsigned>(presetIndex));
    }
  }
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] radio.update done");
  scanner.tick(radio);
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] scanner.tick done");
  seeker.tick(radio);
  const bool monitorAllowedNow=programmeMonitorAllowed();
  if(vfoAB.ownsRadio()){
    if(vfoAB.tick(radio,settingsStore,manualProgramAllowed())){
      tcpRemote.setLocalSweepActive(false);display.notifyTuning();closeMenuToRadio("VFO switched");
    }else if(!vfoAB.ownsRadio())tcpRemote.setLocalSweepActive(false);
  }
  if(dualRx.ownsRadio()){
    const bool exited=dualRx.tick(radio,manualProgramAllowed(),millis());
    if(!dualRx.ownsRadio()){
      tcpRemote.setLocalSweepActive(false);
      if(exited){closeMenuToRadio("Dual RX restored");display.notifyTuning();}
    }
  }
  if(nativeSpectrum.ownsRadio()){
    const bool exited=nativeSpectrum.tick(radio,manualProgramAllowed(),millis());
    if(!nativeSpectrum.ownsRadio()){
      tcpRemote.setLocalSweepActive(false);
      if(exited){
        if(nativeSpectrum.accepted())settingsStore.saveBfoOffsetHz(radio.bfoOffsetHz());
        display.notifyTuning();closeMenuToRadio("spectrum completed");
      }
    }
  }
  // Retain the owning screen until restoration; never silently permit another tuner owner.
  if(vfoAB.ownsRadio()){menuOpen=true;menuPage=VfoAB::kPage;}
  if(dualRx.ownsRadio()){menuOpen=true;menuPage=DualRx::kPage;}
  if(nativeSpectrum.ownsRadio()){menuOpen=true;menuPage=nativeSpectrum.vhf()?NativeSpectrum::kVhfPage:NativeSpectrum::kAllPage;}
  if(rfSweep.active()){
    if(rfSweepPage())rfSweep.tick(radio,monitorAllowedNow,millis());
    else if(!rfSweep.ownsRadio()||monitorAllowedNow) {
      if(rfSweep.close(radio))tcpRemote.setLocalSweepActive(false);
      else {menuOpen=true;menuPage=rfSweep.tool()==RfSweep::Tool::Band?RfSweep::kBandPage:RfSweep::kWaterfallPage;}
    } else {
      // Retain explicit RF error/restore screen until the other owner retires.
      menuOpen=true;menuPage=rfSweep.tool()==RfSweep::Tool::Band?RfSweep::kBandPage:RfSweep::kWaterfallPage;
      rfSweep.tick(radio,false,millis());
    }
  }
  if(menuOpen&&menuPage==BandOpeningService::kPage&&(!monitorAllowedNow||eibi.downloading()||eibiDownloadPending))closeBandMonitor();
  if(menuOpen&&menuPage==EiBiOnAir::kPage){if(monitorAllowedNow)eibiOnAirUiService.tick(eibi,utcValid,utcNow);else closeEibiOnAir();}
  else if(eibiOnAirUiService.active())eibiOnAirUiService.close();
  programmeMonitors.update(radio,menuOpen&&menuPage==ProgrammeMonitors::kFmDxPage,menuOpen&&menuPage==ProgrammeMonitors::kHistoryPage,monitorAllowedNow,millis());
  if(!monitorAllowedNow&&menuOpen&&menuPage==ProgrammeMonitors::kFmDxPage){menuPage=46;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::Programmes,MiniOsMenu::MenuEntryId::ProgrammeFmDx);}
  else if(!monitorAllowedNow&&menuOpen&&menuPage==ProgrammeMonitors::kHistoryPage){menuPage=48;menuSelection=MiniOsMenu::menuEntryIndex(MiniOsMenu::MenuId::RfMonitor,MiniOsMenu::MenuEntryId::RfSignalHistory);}
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] seeker.tick done");
  if(!js8Session.active()&&!pskSession.active()&&!hfAprsSession.active()&&!sstvSession.active()&&!oliviaSession.active()&&!wsprSession.active()&&!feldHellSession.active()&&!webReceiver.busy()&&!rfSweep.ownsRadio()&&!manualRadioOwned())updateLastFmFrequencyPersistence();
  vfoAB.persistLive(radio,settingsStore,!webReceiver.busy()&&!menuOpen&&!rfSweep.ownsRadio()&&!manualRadioOwned()&&manualProgramAllowed());
  // Explicit CW/RTTY action volume changes remain session-local; no automatic boost.
  if(cwSession.active()){
    if(cwSession.tick(radio,cwDecoder,!fmAudioFft.active()&&!audioCapture.running()&&!ftxDecoder.active()&&networkWorkers.allRetired(),wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("CW decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=CwSession::kPage;}
  }else if(rttySession.active()){
    if(rttySession.tick(radio,rttyDecoder,!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired(),wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("RTTY decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=RttySession::kPage;}
  }else if(navtexSession.active()){
    if(navtexSession.tick(radio,navtexDecoder,!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired(),wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("NAVTEX decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=NavtexSession::kPage;}
  }else if(wefaxSession.active()){
    if(wefaxSession.tick(radio,wefaxDecoder,!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired(),wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("WEFAX decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=WefaxSession::kPage;}
  }else if(js8Session.active()){
    if(js8Session.needsWifiOff()&&!wifi.isOff()&&!suspendWifiForDecoder("JS8 start"))
      js8Session.fail("WLAN SUSPEND FAILED",js8Decoder);
    const bool ready=!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!wefaxDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
    if(js8Session.tick(radio,js8Decoder,audioCapture,ready,wifi.connected()&&wifi.dataServicesAllowed(),wifi.isOff(),systemClock.synchronized(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("JS8 decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=Js8Session::kPage;}
  }else if(pskSession.active()){
    const bool ready=!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!wefaxDecoder.running()&&!js8Decoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
    if(pskSession.tick(radio,pskDecoder,ready,wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("PSK31 decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=Psk31Session::kPage;}
  }else if(hfAprsSession.active()){
    const bool ready=!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!wefaxDecoder.running()&&!js8Decoder.running()&&!pskDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
    if(hfAprsSession.tick(radio,hfAprsDecoder,ready,wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("HF APRS decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=HfAprsSession::kPage;}
  }else if(sstvSession.active()){
    const bool ready=!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!wefaxDecoder.running()&&!js8Decoder.running()&&!pskDecoder.running()&&!hfAprsDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
    if(sstvSession.tick(radio,sstvDecoder,ready,wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("SSTV decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=SstvSession::kPage;}
  }else if(oliviaSession.active()){
    const bool ready=!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!wefaxDecoder.running()&&!js8Decoder.running()&&!pskDecoder.running()&&!hfAprsDecoder.running()&&!sstvDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
    if(oliviaSession.tick(radio,oliviaDecoder,ready,wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("Olivia/Contestia decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=OliviaSession::kPage;}
  }else if(wsprSession.active()){
    if(wsprSession.needsWifiOff()&&!wifi.isOff()&&!suspendWifiForDecoder("WSPR start"))
      wsprSession.wifiFailed(wsprDecoder);
    const bool ready=!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!wefaxDecoder.running()&&!js8Decoder.running()&&!pskDecoder.running()&&!hfAprsDecoder.running()&&!sstvDecoder.running()&&!oliviaDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
    if(wsprSession.tick(radio,wsprDecoder,ready,wifi.isOff(),systemClock.synchronized(),!wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("WSPR decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=WsprSession::kPage;}
  }else if(feldHellSession.active()){
    const bool ready=!fmAudioFft.active()&&!audioCapture.running()&&!cwDecoder.running()&&!rttyDecoder.running()&&!navtexDecoder.running()&&!wefaxDecoder.running()&&!js8Decoder.running()&&!pskDecoder.running()&&!hfAprsDecoder.running()&&!sstvDecoder.running()&&!oliviaDecoder.running()&&!wsprDecoder.running()&&!ftxDecoder.active()&&networkWorkers.allRetired()&&!eibi.downloading()&&!eibiDownloadPending;
    if(feldHellSession.tick(radio,feldHellDecoder,ready,wifi.isOff(),millis())){
      restoreWifiAfterDecoder();closeMenuToRadio("Feld-Hell decoder retired");display.notifyTuning();
    }else{menuOpen=true;menuPage=FeldHellSession::kPage;}
  }else updateVolumePersistence();
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] cwDecoder.update done");
  static uint32_t lastFtxUiUpdateMs = 0;
  if (millis() - lastFtxUiUpdateMs >= 180) {
    lastFtxUiUpdateMs = millis();
    updateFtxUiHistory();
  }
  if (millis() - lastFtxLogUpdateMs >= 500) {
    lastFtxLogUpdateMs = millis();
    ftxLog.update(ftxDecoder);
  }
  const RadioSnapshot& currentSnapshot = radio.snapshot();
  const uint8_t effectiveLayout=AtsLayouts::effective(display.layout(),currentSnapshot.modulation==RadioModulation::FM);
  if(effectiveLayout!=AtsLayouts::Phys1cs)physDigitEditing=false;
  const bool decoderWaterfallSelected=effectiveLayout==AtsLayouts::Waterfall;
  // Independent visualization subscriber, never a decoder/menu. Live mode
  // owns its small PSRAM history only while selected and audio is available.
  const bool fastLiveSelected=effectiveLayout==AtsLayouts::LiveWaterfallTest;
  const bool fmAudioFftSelected=!webReceiver.busy()&&!menuOpen&&!ftxDecoder.active()&&!cwSession.active()&&!rttySession.active()&&!navtexSession.active()&&!wefaxSession.active()&&!js8Session.active()&&!pskSession.active()&&!hfAprsSession.active()&&!sstvSession.active()&&!oliviaSession.active()&&!wsprSession.active()&&!feldHellSession.active()&&!pendingFtxStart.active&&(effectiveLayout==AtsLayouts::NeonBars||fastLiveSelected);
  if (fmAudioFftSelected) {
    if(fmAudioFft.active()&&fmAudioFft.liveMode()!=fastLiveSelected)fmAudioFft.exit();
    if (!fmAudioFft.active()&&!fmAudioFft.startAttempted()&&!fmAudioFft.enter(audioCapture,fastLiveSelected))
      BootDiagnostics::write("[AUDIO FFT][START_FAIL] audio capture / PSRAM unavailable");
    // Prioritize actual tuning; ADC capture continues, but avoid the FFT
    // immediately following a tuner transaction. No backlog replay.
    if(!fastLiveSelected||!lastLiveTuneAtMs||millis()-lastLiveTuneAtMs>=25)
      fmAudioFft.update(currentSnapshot.rssi, currentSnapshot.frequencyKHz);
  } else {
    fmAudioFft.exit();
  }
  const bool waterfallVisible = !menuOpen && (decoderWaterfallSelected || fmAudioFftSelected);
  performance.setFastWaterfallActive(fmAudioFftSelected&&fastLiveSelected&&fmAudioFft.active());
  performance.setWaterfallActive(waterfallVisible||cwSession.spectrum()||rttySession.spectrum()||wefaxDecoder.active()||js8Session.active());
  static char logoCheckedKey[40] = {};
  static bool currentLogoIsLocal = false;
  static bool stationLogoLayoutActive = false;
  const bool keepStationLogo=effectiveLayout==AtsLayouts::DAB&&currentSnapshot.modulation==RadioModulation::FM;
  if (stationLogoLayoutActive != keepStationLogo) {
    if (stationLogoClient.setLayoutActive(keepStationLogo))
      stationLogoLayoutActive = keepStationLogo;
  }
  char currentLogoKey[40] = {};
  if (currentSnapshot.piCode && currentSnapshot.frequencyKHz) {
    snprintf(currentLogoKey, sizeof(currentLogoKey), "%04X_%lu",
      static_cast<unsigned>(currentSnapshot.piCode),
      static_cast<unsigned long>(currentSnapshot.frequencyKHz));
  }
  if (!webReceiver.busy()&&!rfSweep.ownsRadio()&&!manualRadioOwned() && strcmp(logoCheckedKey, currentLogoKey) != 0) {
    strncpy(logoCheckedKey, currentLogoKey, sizeof(logoCheckedKey) - 1);
    logoCheckedKey[sizeof(logoCheckedKey) - 1] = 0;
    currentLogoIsLocal = currentLogoKey[0] && stationLogoClient.hasLocalLogo(currentSnapshot);
    if (currentLogoKey[0]) {
      Serial.printf("[LOGO] local LittleFS %s for %s; Wi-Fi %s\n",
        currentLogoIsLocal ? "match" : "miss", currentLogoKey,
        currentLogoIsLocal ? "stays off" : "may be enabled");
    }
  }
  // Online station logos may use Wi-Fi only when the user has already enabled it.
  // A missing local logo must never activate the network by itself.
  networkWorkers.setWeatherDemand(menuOpen && menuPage == 18);
  networkWorkers.setBandDemand(menuOpen&&menuPage==BandOpeningService::kPage&&monitorAllowedNow&&!eibi.downloading()&&!eibiDownloadPending);
  if (stationLogoLayoutActive && !menuOpen && !webReceiver.busy() &&
      currentSnapshot.modulation == RadioModulation::FM && effectiveLayout==AtsLayouts::DAB) {
    networkWorkers.requestStationLogo(
      currentSnapshot, wifi.connected() && wifi.dataServicesAllowed());
  } else {
    networkWorkers.clearPendingLogoRequest();
  }
  networkWorkers.update(wifi.connected() && wifi.dataServicesAllowed(),
                        wifi.networkWorkerStartsAllowed()&&!js8Session.active()&&!pskSession.active()&&!hfAprsSession.active()&&!sstvSession.active()&&!oliviaSession.active()&&!wsprSession.active()&&!feldHellSession.active()&&bleAdhoc.allowsNetworkWorkers()&&(!bleHid.wantsBudget()||remoteReceiverBusy));
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] stationLogoClient.update done");
  const WeatherService::Snapshot currentWeather = weatherService.snapshot();
  static String currentWifiName;
  static String currentWifiIp;
  static uint32_t lastWifiDisplayRefreshMs = 0;
  using WifiUi = WifiClient::UiConnection;
  static WifiUi previousWifiUi = WifiUi::Idle;
  static WifiUi noticeWifiUi = WifiUi::Idle;
  static String noticeWifiName, noticeWifiIp;
  static bool noticeWifiMdns = false;
  static uint32_t wifiUiChangedAt = 0;
  const WifiUi wifiUi = wifi.uiConnection();
  const bool wifiUiChanged = wifiUi != previousWifiUi;
  if (wifiUiChanged) {
    previousWifiUi = wifiUi;
    // Keep a terminal SYNC_ONLY result briefly after the radio turns WLAN off.
    // Other transitions to Idle dismiss the notice immediately.
    if(wifiUi!=WifiUi::Idle || wifi.mode()!=WifiClient::Mode::SYNC_ONLY ||
       wifi.modeTransitionPending() || noticeWifiUi==WifiUi::Connecting) {
      noticeWifiUi=wifiUi;
      wifiUiChangedAt=millis();
    }
  }
  // The actual connector controls Connecting; terminal status is visible
  // for four seconds without delaying input or the radio service.
  const bool showWifiNotice = noticeWifiUi==WifiUi::Connecting ||
    (noticeWifiUi!=WifiUi::Idle && millis()-wifiUiChangedAt<4000);
  if ((showWifiNotice || (menuOpen && (menuPage == 4 || menuPage == MiniOsMenu::kWifiInfoPage || menuPage==CwTrainer::kPage))) &&
      (wifiUiChanged || !lastWifiDisplayRefreshMs || millis()-lastWifiDisplayRefreshMs>=1000)) {
    currentWifiName=wifi.networkName();
    currentWifiIp=wifi.ipAddress();
    lastWifiDisplayRefreshMs=millis();
    if(wifiUi!=WifiUi::Idle) {
      noticeWifiName=currentWifiName;
      noticeWifiIp=currentWifiIp;
      noticeWifiMdns=wifi.mdnsActive();
    }
  }
  syncFrequencyCursor();
  display.setFrequencyCursor(frequencyCursorActive?static_cast<uint8_t>(frequencyCursorPos|0x80U):100);
  const MoonCalendar::Snapshot currentMoon = MoonCalendar::calculate(time(nullptr));
  if (firstLoopDiagnostics) BootDiagnostics::write("[LOOP][TRACE] before display.render");
  RadioSnapshot displaySnapshot = webReceiver.owns()?webReceiver.snapshot():radio.snapshot();
  if (pendingTuneDelta != 0 && radio.isReady()) {
    const uint32_t step = BandManager::currentStepKHz() ? BandManager::currentStepKHz() : 1;
    uint32_t minimum = displaySnapshot.bandMinimumKHz;
    uint32_t maximum = displaySnapshot.bandMaximumKHz;
    if (displaySnapshot.modulation == RadioModulation::LSB || displaySnapshot.modulation == RadioModulation::USB) {
      if (minimum < 1800) minimum = 1800;
      if (maximum > 30000) maximum = 30000;
    }
    const int64_t span = static_cast<int64_t>(maximum) - minimum + step;
    int64_t offset = static_cast<int64_t>(displaySnapshot.frequencyKHz) - minimum;
    offset = (offset + static_cast<int64_t>(pendingTuneDelta) * step) % span;
    if (offset < 0) offset += span;
    displaySnapshot.frequencyKHz = minimum + static_cast<uint32_t>(offset);
    if(displaySnapshot.modulation==RadioModulation::FM&&displaySnapshot.frequencyKHz>maximum)
      displaySnapshot.frequencyKHz=pendingTuneDelta>0?minimum:maximum;
  }
  // The ATS layouts consume the actual separate PS/PI/PTY/RT/CT fields through
  // a read-only adapter. Raw radio state and all decoder services are unchanged.
  AtsLayouts::State layoutState;
  layoutState.fastTuneActive=fastLiveSelected&&(pendingTuneDelta!=0||(pendingTuneChangedAtMs&&millis()-pendingTuneChangedAtMs<180));
  layoutState.quickWaterfallAvailable=fastLiveSelected;
  layoutState.quickWaterfallSpeed=quickWaterfallSpeedActive&&fastLiveSelected;
  const auto stepChoices=currentRadioMenuChoices(9);
  const auto bwChoices=currentRadioMenuChoices(7);
  const uint8_t stepIndex=MiniOsMenu::radioChoiceIndex(stepChoices,radio.stepChoice());
  const uint8_t bwIndex=MiniOsMenu::radioChoiceIndex(bwChoices,radio.bandwidthChoice());
  if(stepIndex&&stepIndex<stepChoices.count)layoutState.stepLabel=stepChoices.choices[stepIndex].label;
  if(bwIndex&&bwIndex<bwChoices.count)layoutState.bandwidthLabel=bwChoices.choices[bwIndex].label;
  layoutState.volume=radio.volume();layoutState.agcAuto=radio.agcAutomatic();
  layoutState.agcGain=radio.agcGainIndex();layoutState.attenuation=radio.attenuationIndex();
  layoutState.softMute=radio.softMuteAttenuationDb();layoutState.avc=radio.avcGain();
  layoutState.fmStereoMode=radio.fmStereoMode();layoutState.wifiMode=static_cast<uint8_t>(wifi.mode());
  layoutState.wifiActive=!wifi.isOff();layoutState.wifiApActive=wifi.setupAccessPointActive();layoutState.rdsMode=rdsViewMode;
  layoutState.physArea=physSelectedArea;layoutState.physEditing=physDigitEditing;
  layoutState.savePending=volumeSavePending||brightnessSavePending||themeSavePending||bfoSavePending||fmFrequencySavePending;
  TunerAudioOutputState audioState{};
  if(radio.captureAudioOutputState(audioState))layoutState.muted=audioState.muted||!audioState.amplifierEnabled;
  if(displaySnapshot.modulation==RadioModulation::FM&&
     !(RdsViewOptions::flags(rdsViewMode)&RdsViewOptions::kCt))displaySnapshot.rdsClockValid=false;
  if(menuOpen && menuPage==MiniOsMenu::kDateTimePage) {
    const bool blocked=!dateTimeMayChangeUtc();
    if(blocked!=dateTimeEditor.blocked) {dateTimeEditor.blocked=blocked;++menuSelection;}
  }
  WifiNoticeView wifiNotice;
  if (showWifiNotice) {
    wifiNotice.kind = static_cast<uint8_t>(noticeWifiUi);
    wifiNotice.mdns = noticeWifiMdns && wifi.mdnsActive();
    wifiNotice.ssid = noticeWifiName.c_str();
    wifiNotice.ip = noticeWifiIp.c_str();
  }
  if(!menuOpen||menuPage==EiBiOnAir::kPage){
    if(eibiDownloadPending||eibi.downloading()||(eibiNoticeResult&&millis()-eibiNoticeResultAtMs<4000)){
      wifiNotice.kind=eibiDownloadPending?WifiNoticeView::kEibiWaiting:eibi.downloading()?WifiNoticeView::kEibiDownloading:eibiNoticeResult;
      wifiNotice.progress=eibi.progressPercent();
      wifiNotice.ip=eibiNoticeError?eibiNoticeError:eibi.statusText();
      wifiNotice.mdns=false;
    }
  }
  ftxUiState.offlineSync = settingsStore.ftxOfflineSync();
  ftxUiState.fftOfflineSync = settingsStore.fftOfflineSync();
  ftxUiState.fftEngine = ftxDecoder.engine() == FtxEngine::Experimental;
  ftxUiState.volume = radio.volume();
  ftxUiState.logging = ftxLog.enabled();
  const auto programmeMonitorView=programmeMonitors.view(radio,millis());
  const auto cwTrainerView=cwTrainer.view(wifi.cwTrainerNetworkAvailable(),millis());
  const auto cwView=cwSession.view(radio,cwDecoder);
  const auto rttyView=rttySession.view(radio,rttyDecoder);
  const auto navtexView=navtexSession.view(radio,navtexDecoder);
  const auto wefaxView=wefaxSession.view(radio,wefaxDecoder);
  const auto js8View=js8Session.active()?js8Session.view(radio,js8Decoder):Js8Session::View{};
  const auto pskView=pskSession.active()?pskSession.view(radio,pskDecoder):Psk31Session::View{};
  const auto hfAprsView=hfAprsSession.active()?hfAprsSession.view(radio,hfAprsDecoder):HfAprsSession::View{};
  const auto sstvView=sstvSession.active()?sstvSession.view(radio,sstvDecoder):SstvSession::View{};
  const auto oliviaView=oliviaSession.active()?oliviaSession.view(radio,oliviaDecoder):OliviaSession::View{};
  const auto wsprView=wsprSession.active()?wsprSession.view(radio,wsprDecoder):WsprSession::View{};
  const auto feldHellView=feldHellSession.active()?feldHellSession.view(radio,feldHellDecoder):FeldHellSession::View{};
  const auto bandMonitorView=menuOpen&&menuPage==BandOpeningService::kPage?bandMonitor.snapshot():BandOpeningService::Snapshot{};
  const auto rfSweepView=rfSweep.view();
  const auto vfoView=vfoAB.view();
  const auto dualView=dualRx.view();
  const auto spectrumView=nativeSpectrum.view();
  auto bleView=bleAdhoc.view();
  const auto hidView=bleHid.view();
  static auto previousHidState=BleHidService::State::Off;
  static auto previousBleState=BleAdhocService::State::Off;
  if(menuOpen&&menuPage==BleAdhocService::kStatusPage&&!bleUnpairConfirm){
    if(bleMode==2&&hidView.state!=previousHidState){
      if(hidView.state==BleHidService::State::Confirm)menuSelection=0;else ++menuSelection;
    }else if(bleMode!=2&&bleView.state!=previousBleState)++menuSelection;
  }
  previousBleState=bleView.state;previousHidState=hidView.state;
  bleView.unpairConfirm=bleUnpairConfirm;bleView.confirmSelected=menuSelection==1;
  bleView.hidMode=bleMode==2;bleView.hidConfirm=hidView.state==BleHidService::State::Confirm;
  bleView.hidState=static_cast<uint8_t>(bleModePending&&bleMode==2?BleHidService::State::Waiting:hidView.state);
  bleView.hidModel=static_cast<uint8_t>(hidView.model);
  memcpy(bleView.hidAddress,hidView.address,sizeof(bleView.hidAddress));
  if (!bootSplashActive) {
    display.render(displaySnapshot,radio.isReady(),wifi.connected(),lastEncoderEvent,encoderEventCount,&stationLogoClient,menuOpen,menuPage,menuSelection,radio.volume(),fmPath,fmEntries,fmCount,fmSelection,fmMode,(fmMode==4?fmEditCursor:fmActionSelection),(fmMode==4?fmEditName:fmSelectedName),fmMessage,sliderAdjustmentActive,eibi.stationName(),eibi.statusText(),eibi.available(),eibi.downloading(),static_cast<uint8_t>(wifi.mode()),currentWifiName.c_str(),currentWifiIp.c_str(),BootDiagnostics::enabled(),&currentWeather, menuPage == 19 ? &frequencyKeypad.view() : nullptr, &currentMoon, &cwView, selectedMemorySlot, memories.count(), scanner.count(), scanner.capacity(), static_cast<uint8_t>(scanner.state()), static_cast<uint8_t>(seeker.state()), scanner.data(), memoryEditActive, memoryEditName, memoryEditCursor, &ftxDecoder, wifi.isOff(), systemClock.synchronized(), &ftxUiState, quickMenuActive, quickMenuSelection, scanBackSelected, selectedMemorySlot < MemoryService::kSlotCount ? &memories.entry(selectedMemorySlot) : nullptr, &wifiNotice, menuPage==MiniOsMenu::kDateTimePage?&dateTimeEditor:nullptr,&layoutState,&programmeMonitorView,&cwTrainerView,&eibiOnAirUiService.view(),&bandMonitorView,bandMonitorPage,&rfSweepView,&bleView,&vfoView,&dualView,&spectrumView,&rttyView,&navtexView,&wefaxView,&js8View,&pskView,&hfAprsView,&sstvView,&oliviaView,&wsprView,&feldHellView);
  }
  if(!menuOpen || menuPage != 6) fmReleaseEntries();
  if (firstLoopDiagnostics) { BootDiagnostics::write("[LOOP][TRACE] display.render done; first loop complete"); firstLoopDiagnostics = false; }
  const uint32_t now=millis();
  if(now-lastStatusMs>=2000) {
    lastStatusMs=now; const RadioSnapshot& s=radio.snapshot();
    BootDiagnostics::printf("[BOOT][HEARTBEAT] uptime_ms=%lu free_heap=%u max_block=%u min_free=%u loop_stack_high_water=%u wifi=%d", static_cast<unsigned long>(now), static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMaxAllocHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()), static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)), static_cast<int>(WiFi.status()));
    Serial.printf("[RADIO] ready=%s freq=%.1f MHz RSSI=%d SNR=%d stereo=%s cpu=%u MHz\n",
      radio.isReady()?"yes":"no",s.frequencyKHz/1000.0f,s.rssi,s.snr,
      s.stereo?"yes":"no",static_cast<unsigned>(getCpuFrequencyMhz()));
    Serial.printf("[RDS] available=%s PI=%04X PTY=%u PS=\"%s\" RT=\"%s\"\n",
      s.rdsAvailable?"yes":"no",static_cast<unsigned>(s.piCode),
      static_cast<unsigned>(s.pty),s.stationName,s.radioText);
  }
  static uint32_t lastFtxDiagnosticMs = 0;
  if (ftxDecoder.active() && millis() - lastFtxDiagnosticMs >= 15000) {
    lastFtxDiagnosticMs = millis();
    BootDiagnostics::printf("[FTX][DIAG] mode=%s audio_blocks=%lu chunks=%lu dropped=%lu slots=%lu decoded_slots=%lu starts=%lu start_ok=%lu start_fail=%lu boundaries=%lu gaps=%lu collecting=%u wf_blocks=%lu/%lu frame_fill=%lu block_size=%lu last_chunk_start=%lld last_chunk_end=%lld last_delta=%lld next_boundary=%lld wifi_off=%u utc_sync=%u heap=%u",
      ftxDecoder.mode() == FtxMode::FT4 ? "FT4" : "FT8",
      static_cast<unsigned long>(ftxDecoder.receivedBlocks()), static_cast<unsigned long>(ftxDecoder.chunksProcessed()),
      static_cast<unsigned long>(ftxDecoder.droppedBlocks()), static_cast<unsigned long>(ftxDecoder.completedSlots()),
      static_cast<unsigned long>(ftxDecoder.decodedSlots()), static_cast<unsigned long>(ftxDecoder.slotStartAttempts()),
      static_cast<unsigned long>(ftxDecoder.slotStartSuccesses()), static_cast<unsigned long>(ftxDecoder.slotStartFailures()),
      static_cast<unsigned long>(ftxDecoder.boundaryHits()), static_cast<unsigned long>(ftxDecoder.timestampGaps()),
      ftxDecoder.decoderCollecting() ? 1U : 0U, static_cast<unsigned long>(ftxDecoder.decoderBlocks()),
      static_cast<unsigned long>(ftxDecoder.decoderMaxBlocks()), static_cast<unsigned long>(ftxDecoder.decoderFrameFill()),
      static_cast<unsigned long>(ftxDecoder.decoderBlockSize()), static_cast<long long>(ftxDecoder.lastChunkStartUs()),
      static_cast<long long>(ftxDecoder.lastChunkEndUs()), static_cast<long long>(ftxDecoder.lastChunkDeltaUs()),
      static_cast<long long>(ftxDecoder.lastBoundaryUs()), wifi.isOff(), systemClock.synchronized(),
      static_cast<unsigned>(ESP.getFreeHeap()));
  }
  delay(2);
}

// CI: rebuild unchanged firmware for menu navigation hardware validation (2026-12-23).
