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
  {MenuId::UiLayouts, kUiLayoutsMenuEntries, menuEntryCount(kUiLayoutsMenuEntries)},
  {MenuId::UiLayoutsFm, kUiLayoutsFmEntries, menuEntryCount(kUiLayoutsFmEntries)},
  {MenuId::UiLayoutsAmKwMwLw, kUiLayoutsAmKwMwLwEntries, menuEntryCount(kUiLayoutsAmKwMwLwEntries)},
  {MenuId::Settings, kSettingsMenuEntries, menuEntryCount(kSettingsMenuEntries)},
  {MenuId::SettingsStorage, kSettingsStorageEntries, menuEntryCount(kSettingsStorageEntries)},
  {MenuId::SettingsSystem, kSettingsSystemEntries, menuEntryCount(kSettingsSystemEntries)},
  {MenuId::SettingsConnection, kSettingsConnectionEntries, menuEntryCount(kSettingsConnectionEntries)},
  {MenuId::SettingsRadioReception, kSettingsRadioReceptionEntries, menuEntryCount(kSettingsRadioReceptionEntries)},
  {MenuId::SettingsDiagnostics, kSettingsDiagnosticsEntries, menuEntryCount(kSettingsDiagnosticsEntries)}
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
