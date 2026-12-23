#ifndef ATS_MINI_OS_MENU_MODEL_CATALOG_H
#define ATS_MINI_OS_MENU_MODEL_CATALOG_H

#include "MenuModelDefinitions.h"

namespace MiniOsMenu {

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
  "Off", "WEB CTRL", "WEB+Conn", "Connect", "Sync Only", "WLAN-Info", "BACK"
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
static constexpr uint8_t kAttenuationPage = 60;
static constexpr uint8_t kDirectLayoutPage = 13;
static constexpr uint8_t kSquelchPage = 25;
struct MenuChoice {
  const char* label;
  uint8_t value;
  bool alternate; // SNR vs RSSI, or AM/KW/MW/LW vs FM layout.
};
static const MenuChoice kStereoChoices[] = {
  {"BACK", 0, false}, {"Auto", 0, false}, {"Mono", 2, false},
  {"Stereo Priorität", 1, false}
};
static const MenuChoice kRegionChoices[] = {
  {"BACK", 0, false}, {"EU/AU", 0, false}, {"US", 1, false},
  {"Japan", 2, false}
};
static const MenuChoice kAttenuationChoices[] = {
  {"BACK", 0, false}, {"Auto", 0, false}, {"4", 5, false}, {"8", 9, false},
  {"16", 17, false}, {"24", 25, false}
};
static const MenuChoice kSquelchChoices[] = {
  {"BACK", 0, false}, {"OFF", 0, false}, {"RSSI 20", 20, false},
  {"RSSI 30", 30, false}, {"RSSI 40", 40, false}, {"SNR 10", 10, true},
  {"SNR 15", 15, true}, {"SNR 20", 20, true}
};
static const MenuChoice kLayoutChoices[] = {
  {"BACK", 0, false}, {"FM: DAB Style", 0, false},
  {"FM: TEF6686", 2, false}, {"FM: Decoder", 4, false},
  {"FM: Live FFT Waterfall", 5, false}, {"AM: HJB", 1, true},
  {"AM: Decoder/Wasserfall", 4, true}, {"AM: TinyRadio", 7, true},
  {"AM: TEF6686", 8, true}
};
struct ChoiceList { const char* title; const MenuChoice* choices; size_t count; bool settings; };
inline ChoiceList choiceList(uint8_t page) {
  switch (page) {
    case kFmStereoPage: return {"UKW STEREO", kStereoChoices, menuEntryCount(kStereoChoices), true};
    case kFmRegionPage: return {"UKW REGION", kRegionChoices, menuEntryCount(kRegionChoices), true};
    case kAttenuationPage: return {"DÄMPFUNG", kAttenuationChoices, menuEntryCount(kAttenuationChoices), true};
    case kSquelchPage: return {"RAUSCHSPERRE", kSquelchChoices, menuEntryCount(kSquelchChoices), false};
    case kDirectLayoutPage: return {"UI DESIGNS", kLayoutChoices, menuEntryCount(kLayoutChoices), true};
    default: return {nullptr, nullptr, 0, false};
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
