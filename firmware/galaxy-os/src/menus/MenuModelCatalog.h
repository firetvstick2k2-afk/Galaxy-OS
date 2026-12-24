#ifndef ATS_MINI_OS_MENU_MODEL_CATALOG_H
#define ATS_MINI_OS_MENU_MODEL_CATALOG_H

#include "MenuModelDefinitions.h"
#include "../system/ClockZoneOptions.h"
#include "../display/RdsViewOptions.h"
#include "../display/ats/AtsLayoutCatalog.h"

namespace MiniOsMenu {

// Quick-menu positions 0..5 stay identical on every layout. The extra
// waterfall-only action precedes BACK, and all input/rendering uses this list.
constexpr uint8_t kQuickWaterfallIndex=6;
constexpr uint8_t kLiveWaterfallClockCount=3;
constexpr uint8_t kLiveWaterfallClockChoices[]={80,160,240};
constexpr uint8_t quickMenuItemCount(bool live){return live?8:7;}
inline const char* quickMenuLabel(bool live,uint8_t index){
  static const char* const base[]={GalaxyLocale::MenuText::Decoder,GalaxyLocale::MenuText::Volume,GalaxyLocale::MenuText::Band,GalaxyLocale::MenuText::Modulation,GalaxyLocale::MenuText::Keypad,GalaxyLocale::MenuText::Settings};
  if(index<6)return base[index];
  if(live&&index==kQuickWaterfallIndex)return GalaxyLocale::MenuText::Waterfall;
  return GalaxyLocale::MenuText::Back;
}
constexpr uint8_t liveWaterfallClockIndex(uint8_t mhz){return mhz==80?0:mhz==240?2:1;}
inline const char* liveWaterfallClockLabel(uint8_t index){
  static const char* const labels[]={"80 MHz ECO","160 MHz NORMAL","240 MHz TURBO",GalaxyLocale::MenuText::Back};
  return labels[index<4?index:3];
}

struct MenuDefinition {
  MenuId id;
  const MenuEntryDefinition *entries;
  size_t entryCount;
};

// Central catalog: stable MenuId -> declarative entry table.
// Visible array positions are intentionally not exposed as routing identifiers.
static const MenuDefinition kMenuCatalog[] = {
  {MenuId::Main, kMainMenuEntries, menuEntryCount(kMainMenuEntries)},
  {MenuId::Programmes, kProgrammesMenuEntries, menuEntryCount(kProgrammesMenuEntries)},
  {MenuId::Decoder, kDecoderMenuEntries, menuEntryCount(kDecoderMenuEntries)},
  {MenuId::RfMonitor, kRfMonitorMenuEntries, menuEntryCount(kRfMonitorMenuEntries)},
  {MenuId::Spectrum, kSpectrumMenuEntries, menuEntryCount(kSpectrumMenuEntries)},
  {MenuId::Settings, kSettingsMenuEntries, menuEntryCount(kSettingsMenuEntries)},
};

inline const MenuDefinition *findMenuDefinition(MenuId id) {
  for (size_t i = 0; i < menuEntryCount(kMenuCatalog); ++i) {
    if (kMenuCatalog[i].id == id) return &kMenuCatalog[i];
  }
  return nullptr;
}

inline const MenuEntryDefinition *findMenuEntry(MenuId parent, MenuEntryId id) {
  const MenuDefinition *menu = findMenuDefinition(parent);
  if (!menu || !menu->entries) return nullptr;

  for (size_t i = 0; i < menu->entryCount; ++i) {
    const MenuEntryDefinition &entry = menu->entries[i];
    if (entry.parent == parent && entry.id == id) return &entry;
  }
  return nullptr;
}

// The same ordered catalog drives drawing, rotation, click and return selection.
inline const MenuEntryDefinition *menuEntryAt(MenuId id, size_t index) {
  const MenuDefinition *menu = findMenuDefinition(id);
  return menu && index < menu->entryCount ? &menu->entries[index] : nullptr;
}

inline uint8_t menuEntryIndex(MenuId id, MenuEntryId entry) {
  const MenuDefinition *menu = findMenuDefinition(id);
  if (menu) {
    for (size_t i = 0; i < menu->entryCount; ++i) {
      if (menu->entries[i].id == entry) return static_cast<uint8_t>(i);
    }
  }
  return 0; // Settings and other parent menus safely fall back to their first entry.
}

// Shared ATS Wi-Fi menu indices: 0..4 are the unchanged WifiClient::Mode values;
// WLAN-Info does not change mode. BACK is a deliberate Galaxy UI requirement.
static const char* const kWifiMenuLabels[] = {
  GalaxyLocale::MenuText::Off, GalaxyLocale::MenuText::WebControl, GalaxyLocale::MenuText::WebConnect, GalaxyLocale::MenuText::Connect, GalaxyLocale::MenuText::SyncOnly, GalaxyLocale::MenuText::WifiInfo, GalaxyLocale::MenuText::Back
};
static constexpr uint8_t kWifiModeCount = 5;
static constexpr uint8_t kWifiInfoIndex = kWifiModeCount;
static constexpr uint8_t kWifiBackIndex = kWifiModeCount + 1;
static constexpr uint8_t kAboutPage = 54;
static constexpr uint8_t kWifiInfoPage = 57;
// Direct ATS value selectors: the displayed index is not a hardware value.
// All lists include an explicit BACK at index zero. Galaxy-specific options
// retain their existing IDs and may be selected without changing hardware on rotation.
static constexpr uint8_t kFmStereoPage = 58;
static constexpr uint8_t kFmRegionPage = 59;
// Page 60 reserved (former separate attenuation setting).
static constexpr uint8_t kDirectLayoutPage = 13;
static constexpr uint8_t kSquelchPage = 25;
static constexpr uint8_t kAgcPage = 11;
static constexpr uint8_t kBfoPage = 61;
static constexpr uint8_t kSoftMutePage = 62;
static constexpr uint8_t kFrequencyLinePage = 63;
static constexpr uint8_t kUtcOffsetPage = 64;
static constexpr uint8_t kTcpPortPage = 65;
static constexpr uint8_t kRdsTextPage = 66;
static constexpr uint8_t kDateTimePage = 67;
static constexpr uint8_t kUsbPortPage = 75;
static constexpr uint8_t kBluetoothPage = 76;

// Only one-value editors use the radio overlay. Real menus (including WLAN,
// information pages, file manager and all decoder pages) remain full-screen.
static constexpr uint8_t kQuickOverlayPage = 255;
inline uint8_t radioOverlayPage(bool menuOpen, uint8_t page, uint8_t selection,
                                bool sliderActive, bool quickActive) {
  if (!menuOpen) return quickActive ? kQuickOverlayPage : 0;
  if (page == 1 || page == 2) return sliderActive && selection == 1 ? page : 0;
  switch (page) {
    case 7: case 8: case 9: case 10: case 16: case 17: case 27:
    case kDirectLayoutPage: case kSquelchPage: case kAgcPage:
    case kBfoPage: case kSoftMutePage: case kFmStereoPage: case kFmRegionPage:
    case kFrequencyLinePage: case kUtcOffsetPage: case kTcpPortPage: case kRdsTextPage: case kUsbPortPage: case kBluetoothPage: return page;
    default: return 0;
  }
}
struct MenuChoice {
  const char* label;
  uint8_t value;
  bool alternate; // SNR vs RSSI, or AM/KW/MW/LW vs FM layout.
};
static const MenuChoice kStereoChoices[] = {
  {GalaxyLocale::MenuText::Back, 0, false}, {GalaxyLocale::MenuText::Auto, 0, false}, {GalaxyLocale::MenuText::Mono, 2, false},
  {GalaxyLocale::MenuText::StereoPriority, 1, false}
};
static const MenuChoice kRegionChoices[] = {
  {GalaxyLocale::MenuText::Back, 0, false}, {GalaxyLocale::MenuText::RegionEu, 0, false}, {GalaxyLocale::MenuText::RegionUs, 1, false},
  {GalaxyLocale::MenuText::Japan, 2, false}, {GalaxyLocale::MenuText::FullVhf, 3, false}
};
// AGC automatic/manual and attenuation use separate existing tuner settings.
// Encoded value: 0=automatic, 1+manual gain index. alternate=true is ATT.
static const MenuChoice kAgcChoices[] = {
  {GalaxyLocale::MenuText::Back, 0, false}, {GalaxyLocale::MenuText::AgcOn, 0, false}, {GalaxyLocale::MenuText::AgcManual00, 1, false},
  {GalaxyLocale::MenuText::AgcManual08, 9, false}, {GalaxyLocale::MenuText::AgcManual16, 17, false},
  {GalaxyLocale::MenuText::AgcManual24, 25, false}, {GalaxyLocale::MenuText::AttOff, 0, true}, {"ATT 4", 5, true},
  {"ATT 8", 9, true}, {"ATT 16", 17, true}, {"ATT 24", 25, true}
};
static const MenuChoice kSoftMuteChoices[] = {
  {GalaxyLocale::MenuText::Back, 0, false}, {"0 dB", 0, false}, {"4 dB", 4, false},
  {"8 dB", 8, false}, {"12 dB", 12, false}
};
// Existing Galaxy TunerDriver accepts 0..100, not the ATS reference's 127.
// Each mode has BACK plus all 101 values, including OFF. 203 total values fit uint8_t.
static constexpr uint8_t kSquelchLimit = 100;
static constexpr uint8_t kSquelchModeCount = kSquelchLimit + 1;
inline uint8_t squelchSelection(uint8_t threshold, bool snr) {
  return 1 + (threshold > kSquelchLimit ? kSquelchLimit : threshold) + (snr ? kSquelchModeCount : 0);
}
inline bool squelchSelectionSnr(uint8_t selection) { return selection > kSquelchModeCount; }
inline uint8_t squelchSelectionValue(uint8_t selection) {
  return selection ? static_cast<uint8_t>((selection - 1) % kSquelchModeCount) : 0;
}
inline uint8_t rotateSquelchSelection(uint8_t selection, int16_t delta, bool snr) {
  int next = ((selection ? squelchSelectionValue(selection) + 1 : 0) + delta) % (kSquelchModeCount + 1);
  if (next < 0) next += kSquelchModeCount + 1;
  return next ? squelchSelection(static_cast<uint8_t>(next - 1), snr) : 0;
}
static const MenuChoice kLayoutChoices[] = {{GalaxyLocale::MenuText::Back,255,false},
  {"Original",0,false},
  {"S-Meter",1,false},
  {"NewUI",2,false},
  {"Waterfall",3,false},
  {"Clean",4,false},
  {"TEF6686",5,false},
  {"TinyRadio",6,false},
  {"HJB",7,false},
  {"DAB",8,false},
  {"Neon Bars",9,false},
  {"phys1cs",10,false},
  {"Robo Rocky Waterfall",11,false}
};
static const MenuChoice kThemeChoices[] = {{GalaxyLocale::MenuText::Back,255,false},
  {"Default",0,false},
  {"Bluesky",1,false},
  {"eInk",2,false},
  {"Pager",3,false},
  {"Orange",4,false},
  {"Night",5,false},
  {"Phosphor",6,false},
  {"Space",7,false},
  {"Magenta",8,false},
  {"Light",9,false},
  {"Dark",10,false}
};
static const MenuChoice kUtcOffsetChoices[] = {
  {GalaxyLocale::MenuText::Back,255,false}, {"AUTO CET/CEST",ClockZoneOptions::kAutomatic,false},
  {"UTC-12",1,false},
  {"UTC-11",5,false},
  {"UTC-10",9,false},
  {"UTC-9:30",11,false},
  {"UTC-9",13,false},
  {"UTC-8",17,false},
  {"UTC-7",21,false},
  {"UTC-6",25,false},
  {"UTC-5",29,false},
  {"UTC-4",33,false},
  {"UTC-3:30",35,false},
  {"UTC-3",37,false},
  {"UTC-2:30",39,false},
  {"UTC-2",41,false},
  {"UTC-1",45,false},
  {"UTC+0",49,false},
  {"UTC+1",53,false},
  {"UTC+2",57,false},
  {"UTC+3",61,false},
  {"UTC+3:30",63,false},
  {"UTC+4",65,false},
  {"UTC+4:30",67,false},
  {"UTC+5",69,false},
  {"UTC+5:30",71,false},
  {"UTC+5:45",72,false},
  {"UTC+6",73,false},
  {"UTC+6:30",75,false},
  {"UTC+7",77,false},
  {"UTC+8",81,false},
  {"UTC+8:45",84,false},
  {"UTC+9",85,false},
  {"UTC+9:30",87,false},
  {"UTC+10",89,false},
  {"UTC+10:30",91,false},
  {"UTC+11",93,false},
  {"UTC+12",97,false},
  {"UTC+12:45",100,false},
  {"UTC+13",101,false},
  {"UTC+13:45",104,false},
  {"UTC+14",105,false}
};
static const MenuChoice kRdsTextChoices[] = {
  {GalaxyLocale::MenuText::Back,255,false},{GalaxyLocale::MenuText::DefaultRds,0,false},
  {"PS",1,false},{"PS+CT",2,false},{"PS+PI",3,false},{"PS+PI+CT",4,false},
  {GalaxyLocale::MenuText::AllCtEu,5,false},{GalaxyLocale::MenuText::AllCtUs,6,false},{GalaxyLocale::MenuText::AllEu,7,false},{GalaxyLocale::MenuText::AllUs,8,false}
};
static const MenuChoice kTcpPortChoices[] = {
  {GalaxyLocale::MenuText::Back,255,false}, {GalaxyLocale::MenuText::Off,0,false}, {"Ad hoc (60000)",1,false}
};
static const MenuChoice kUsbPortChoices[] = {
  {GalaxyLocale::MenuText::Back,255,false}, {GalaxyLocale::MenuText::Off,0,false}, {"Ad hoc",1,false}
};
static const MenuChoice kBluetoothChoices[] = {
  {GalaxyLocale::MenuText::Back,255,false}, {GalaxyLocale::MenuText::Off,0,false}, {"Ad hoc",1,false}, {"HID",2,false}, {GalaxyLocale::MenuText::Unpair,3,false}
};
struct ChoiceList { const char* title; const MenuChoice* choices; size_t count; bool settings; };
inline ChoiceList choiceList(uint8_t page) {
  switch (page) {
    case kFmStereoPage: return {GalaxyLocale::MenuText::FmStereo, kStereoChoices, menuEntryCount(kStereoChoices), true};
    case kFmRegionPage: return {GalaxyLocale::MenuText::FmRegion, kRegionChoices, menuEntryCount(kRegionChoices), true};
    case kAgcPage: return {GalaxyLocale::MenuText::Agc, kAgcChoices, menuEntryCount(kAgcChoices), false};
    case kSoftMutePage: return {GalaxyLocale::MenuText::SoftMute, kSoftMuteChoices, menuEntryCount(kSoftMuteChoices), false};
    case kDirectLayoutPage: return {GalaxyLocale::MenuText::Layouts, kLayoutChoices, menuEntryCount(kLayoutChoices), true};
    case 10: return {GalaxyLocale::MenuText::Themes, kThemeChoices, menuEntryCount(kThemeChoices), true};
    case kUtcOffsetPage: return {GalaxyLocale::MenuText::UtcOffset, kUtcOffsetChoices, menuEntryCount(kUtcOffsetChoices), true};
    case kBluetoothPage: return {"BLUETOOTH", kBluetoothChoices, menuEntryCount(kBluetoothChoices), true};
    case kUsbPortPage: return {GalaxyLocale::MenuText::UsbPort, kUsbPortChoices, menuEntryCount(kUsbPortChoices), true};
    case kTcpPortPage: return {GalaxyLocale::MenuText::TcpPort, kTcpPortChoices, menuEntryCount(kTcpPortChoices), true};
    case kRdsTextPage: return {GalaxyLocale::MenuText::RdsText, kRdsTextChoices, menuEntryCount(kRdsTextChoices), true};
    default: return {nullptr, nullptr, 0, false};
  }
}
// Dynamic radio options use exactly the current RadioCore/TunerDriver mapping.
static const MenuChoice kFmSteps[] = {{GalaxyLocale::MenuText::Back,0,false},{"10 kHz (DX)",0,false},{"50 kHz",1,false},{"100 kHz",2,false},{"200 kHz",3,false},{"1 MHz",4,false}};
static const MenuChoice kAmSteps[] = {{GalaxyLocale::MenuText::Back,0,false},{"1 kHz",0,false},{"5 kHz",1,false},{"9 kHz",2,false},{"10 kHz",3,false}};
static const MenuChoice kFmBandwidth[] = {{GalaxyLocale::MenuText::Back,0,false},{GalaxyLocale::MenuText::Auto,0,false},{"110 kHz",1,false},{"84 kHz",2,false},{"60 kHz",3,false},{"40 kHz",4,false}};
static const MenuChoice kAmBandwidth[] = {{GalaxyLocale::MenuText::Back,0,false},{"1.0 kHz",0,false},{"1.8 kHz",1,false},{"2.0 kHz",2,false},{"2.5 kHz",3,false},{"3.0 kHz",4,false},{"4.0 kHz",5,false},{"6.0 kHz",6,false}};
static const MenuChoice kSsbBandwidth[] = {{GalaxyLocale::MenuText::Back,0,false},{"0.5 kHz",0,false},{"1.0 kHz",1,false},{"1.2 kHz",2,false},{"2.2 kHz",3,false},{"3.0 kHz",4,false},{"4.0 kHz",5,false}};
// RadioModulation enum: FM=0, AM=1, LSB=2, USB=3. ATS order retained where available.
static const MenuChoice kFmMode[] = {{GalaxyLocale::MenuText::Back,0,false},{"FM",0,false}};
static const MenuChoice kAmMode[] = {{GalaxyLocale::MenuText::Back,0,false},{"AM",1,false}};
static const MenuChoice kSsbMode[] = {{GalaxyLocale::MenuText::Back,0,false},{"LSB",2,false},{"USB",3,false},{"AM",1,false}};
inline ChoiceList radioChoiceList(uint8_t page, bool fm, bool ssb, bool canSsb) {
  switch (page) {
    case 9: return fm ? ChoiceList{GalaxyLocale::MenuText::Steps,kFmSteps,menuEntryCount(kFmSteps),false} :
      ChoiceList{GalaxyLocale::MenuText::Steps,kAmSteps,menuEntryCount(kAmSteps),false};
    case 7: return fm ? ChoiceList{GalaxyLocale::MenuText::Bandwidth,kFmBandwidth,menuEntryCount(kFmBandwidth),false} :
      ssb ? ChoiceList{GalaxyLocale::MenuText::Bandwidth,kSsbBandwidth,menuEntryCount(kSsbBandwidth),false} :
      ChoiceList{GalaxyLocale::MenuText::Bandwidth,kAmBandwidth,menuEntryCount(kAmBandwidth),false};
    case 16: return fm ? ChoiceList{GalaxyLocale::MenuText::Modulation,kFmMode,menuEntryCount(kFmMode),false} :
      canSsb ? ChoiceList{GalaxyLocale::MenuText::Modulation,kSsbMode,menuEntryCount(kSsbMode),false} :
      ChoiceList{GalaxyLocale::MenuText::Modulation,kAmMode,menuEntryCount(kAmMode),false};
    default: return {nullptr,nullptr,0,false};
  }
}
inline uint8_t radioChoiceIndex(const ChoiceList& list, uint8_t value) {
  for (size_t i=1;i<list.count;++i) if(list.choices[i].value==value) return static_cast<uint8_t>(i);
  return 0;
}
inline uint32_t frequencyLineStep(uint8_t position, bool am) {
  const int offset = am ? 6 : 0;
  if (position < offset) return 1;
  uint32_t power = 1;
  for (int i=0;i<(position-offset)/2;++i) power*=10;
  return (position&1U)?5U*power:power;
}
// One stable routing table for the main-menu catalog, not a second index list.
inline uint8_t mainTargetPage(MenuEntryId id) {
  switch (id) {
    case MenuEntryId::MainVolume: return 1;
    case MenuEntryId::MainKeypad: return 19;
    case MenuEntryId::MainBand: return 8;
    case MenuEntryId::MainModulation: return 16;
    case MenuEntryId::MainBfo: return kBfoPage;
    case MenuEntryId::MainSteps: return 9;
    case MenuEntryId::MainSeek: return 24;
    case MenuEntryId::MainScan: return 23;
    case MenuEntryId::MainMemory: return 22;
    case MenuEntryId::MainSquelch: return kSquelchPage;
    case MenuEntryId::MainBandwidth: return 7;
    case MenuEntryId::MainFrequencyLine: return kFrequencyLinePage;
    case MenuEntryId::MainAgcAttenuation: return kAgcPage;
    case MenuEntryId::MainSoftMute: return kSoftMutePage;
    case MenuEntryId::MainUiLayouts: return kDirectLayoutPage;
    case MenuEntryId::MainVfoAB: return 78;
    case MenuEntryId::MainDualRx: return 79;
    case MenuEntryId::MainVhfSpectrum: return 80;
    case MenuEntryId::MainAllBandSpectrum: return 81;
    case MenuEntryId::MainProgrammes: return 46;
    case MenuEntryId::MainSettings: return 49;
    default: return 255;
  }
}
inline uint8_t currentChoiceIndex(uint8_t page, uint8_t value, bool alternate = false) {
  const auto list = choiceList(page);
  for (size_t i = 1; i < list.count; ++i) {
    if (list.choices[i].value == value && list.choices[i].alternate == alternate)
      return static_cast<uint8_t>(i);
  }
  return 0; // No false current value; BACK is safe when no exact option exists.
}

static_assert(sizeof(kWifiMenuLabels)/sizeof(kWifiMenuLabels[0]) == kWifiModeCount + 2,
  "Wi-Fi menu has five modes, information and explicit back");

inline bool isMenuEntryAvailable(const MenuEntryDefinition &entry) {
  return entry.availability == AvailabilityId::Always ||
    entry.availability == AvailabilityId::Implemented;
}

// PortPending and Conditional entries are deliberately not routable yet.
// Conditional needs a separately implemented runtime predicate before use.
inline bool isMenuEntryRoutable(const MenuEntryDefinition &entry) {
  if (entry.command == CommandId::None) return false;
  if (!isMenuEntryAvailable(entry)) return false;
  if (entry.kind == MenuEntryKind::PortPending) return false;
  if (entry.kind == MenuEntryKind::Back && entry.command != CommandId::Back) return false;
  return true;
}

} // namespace MiniOsMenu

#endif // ATS_MINI_OS_MENU_MODEL_CATALOG_H
