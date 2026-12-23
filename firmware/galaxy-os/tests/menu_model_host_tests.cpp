#include "../src/menus/MenuModelCatalog.h"
#include <assert.h>
#include <string.h>

using namespace MiniOsMenu;
int main() {
  const MenuDefinition* settings = findMenuDefinition(MenuId::Settings);
  assert(settings && settings->entryCount == 23);
  assert(menuEntryAt(MenuId::Settings, 0)->id == MenuEntryId::SettingsBack);
  assert(strcmp(menuEntryAt(MenuId::Settings, 0)->label, "BACK") == 0);
  assert(isMenuEntryRoutable(*menuEntryAt(MenuId::Settings, 0)));
  assert(menuEntryAt(MenuId::Settings, 0)->targetMenu == MenuId::Main);
  assert(menuEntryAt(MenuId::Settings, 1)->id == MenuEntryId::SettingsBrightness);
  assert(menuEntryAt(MenuId::Settings, 2)->id == MenuEntryId::SettingsDateTime);
  assert(menuEntryAt(MenuId::Settings, 23) == nullptr);
  assert(menuEntryAt(MenuId::Invalid, 0) == nullptr);
  assert(menuEntryAt(MenuId::Settings, menuEntryIndex(MenuId::Settings, MenuEntryId::SettingsWifi))->command == CommandId::OpenWifiSettings);
  const auto* about = findMenuEntry(MenuId::Settings, MenuEntryId::SettingsAbout);
  assert(about && isMenuEntryRoutable(*about));
  assert(about->view == ViewKind::ProgramScreen);
  const auto* usb = findMenuEntry(MenuId::Settings, MenuEntryId::SettingsUsbLogging);
  assert(usb && strcmp(usb->label, "USB-LOGGING") == 0 && isMenuEntryRoutable(*usb));
  for (size_t x = 0; x < settings->entryCount; ++x) {
    const auto* entry = menuEntryAt(MenuId::Settings, x);
    assert(entry && menuEntryIndex(MenuId::Settings, entry->id) == x);
    for (size_t y = 0; y < x; ++y) assert(entry->id != menuEntryAt(MenuId::Settings, y)->id);
    assert(strstr(entry->label, "BOOT") == nullptr);
    assert(strstr(entry->label, "DIAGNOSE-LOG") == nullptr);
  }
  assert(kWifiModeCount == 5 && kWifiInfoIndex == 5 && kWifiBackIndex == 6);
  assert(strcmp(kWifiMenuLabels[0], "Off") == 0);
  assert(strcmp(kWifiMenuLabels[1], "WEB CTRL") == 0);
  assert(strcmp(kWifiMenuLabels[2], "WEB+Conn") == 0);
  assert(strcmp(kWifiMenuLabels[3], "Connect") == 0);
  assert(strcmp(kWifiMenuLabels[4], "Sync Only") == 0);
  assert(strcmp(kWifiMenuLabels[kWifiInfoIndex], "WLAN-Info") == 0);
  assert(strcmp(kWifiMenuLabels[kWifiBackIndex], "BACK") == 0);
  assert(kAboutPage != kWifiInfoPage && kWifiInfoPage > 56);
  assert(findMenuDefinition(MenuId::Main)->entryCount == 22);
  assert(findMenuDefinition(MenuId::Decoder)->entryCount == 7);
  assert(!isMenuEntryRoutable(*findMenuEntry(MenuId::Decoder, MenuEntryId::DecoderCw)));
  assert(!isMenuEntryRoutable(*findMenuEntry(MenuId::Decoder, MenuEntryId::DecoderRtty)));
}
