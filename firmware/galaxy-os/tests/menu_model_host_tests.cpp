#include "../src/menus/MenuModelCatalog.h"
#include <assert.h>
#include <string.h>

using namespace MiniOsMenu;
int main() {
  const MenuDefinition* settings = findMenuDefinition(MenuId::Settings);
  assert(settings && settings->entryCount == 21);
  assert(menuEntryAt(MenuId::Settings, 0)->id == MenuEntryId::SettingsBack);
  assert(strcmp(menuEntryAt(MenuId::Settings, 0)->label, "BACK") == 0);
  assert(isMenuEntryRoutable(*menuEntryAt(MenuId::Settings, 0)));
  assert(menuEntryAt(MenuId::Settings, 0)->targetMenu == MenuId::Main);
  assert(menuEntryAt(MenuId::Settings, 1)->id == MenuEntryId::SettingsBrightness);
  assert(menuEntryAt(MenuId::Settings, 2)->id == MenuEntryId::SettingsDateTime);
  assert(menuEntryAt(MenuId::Settings, 21) == nullptr);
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
  // No invented category layer remains reachable; actual Galaxy features remain.
  assert(!findMenuDefinition(MenuId::SettingsStorage));
  assert(!findMenuDefinition(MenuId::SettingsSystem));
  assert(!findMenuDefinition(MenuId::SettingsConnection));
  assert(!findMenuDefinition(MenuId::SettingsRadioReception));
  assert(!findMenuEntry(MenuId::Settings, MenuEntryId::SettingsCategoryConnection));
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings, MenuEntryId::SettingsFileManager)));
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings, MenuEntryId::SettingsCpuProfile)));
  assert(!findMenuEntry(MenuId::Settings, MenuEntryId::SettingsAttenuation));
  assert(findMenuEntry(MenuId::Main, MenuEntryId::MainUiLayouts)->view == ViewKind::ParameterPopup);
  assert(findMenuEntry(MenuId::Settings, MenuEntryId::SettingsUiDesigns)->view == ViewKind::ParameterPopup);
  const uint8_t directPages[] = {kFmStereoPage, kFmRegionPage, kAgcPage, kDirectLayoutPage, kSoftMutePage};
  for (auto page : directPages) {
    const auto list = choiceList(page);
    assert(list.count > 1 && strcmp(list.choices[0].label, "BACK") == 0);
    for (size_t i = 1; i < list.count; ++i) {
      const auto& c = list.choices[i];
      assert(currentChoiceIndex(page, c.value, c.alternate) == i);
    }
    assert(currentChoiceIndex(page, 255) == 0);
  }
  assert(choiceList(kFmStereoPage).choices[2].value == 2); // Mono, not priority.
  assert(choiceList(kFmStereoPage).choices[3].value == 1); // Galaxy priority extension.
  assert(choiceList(kFmRegionPage).choices[3].value == 2); // Japan band remains selectable.
  assert(choiceList(kAgcPage).choices[10].value == 25 && choiceList(kAgcPage).choices[10].alternate);
  assert(currentChoiceIndex(kAgcPage, 25, true) != currentChoiceIndex(kAgcPage, 25, false));
  assert(choiceList(kSoftMutePage).count == 5 && choiceList(kSoftMutePage).choices[4].value == 12);
  assert(choiceList(kDirectLayoutPage).count == 9); // eight existing layouts, plus back.
  assert(currentChoiceIndex(kDirectLayoutPage, 4, false) != currentChoiceIndex(kDirectLayoutPage, 4, true));
  for (uint8_t v = 0; v <= kSquelchLimit; ++v) {
    for (int mode = 0; mode < 2; ++mode) {
      const bool snr = mode != 0;
      auto selection = squelchSelection(v, snr);
      assert(selection != 0 && squelchSelectionValue(selection) == v && squelchSelectionSnr(selection) == snr);
      if (v == 0) assert(rotateSquelchSelection(selection, -1, snr) == 0);
      if (v == kSquelchLimit) assert(rotateSquelchSelection(selection, 1, snr) == 0);
      assert(rotateSquelchSelection(0, 1, snr) == squelchSelection(0, snr));
      assert(rotateSquelchSelection(0, -1, snr) == squelchSelection(kSquelchLimit, snr));
    }
  }
  assert(kWifiModeCount == 5 && kWifiInfoIndex == 5 && kWifiBackIndex == 6);
  assert(strcmp(kWifiMenuLabels[0], "Off") == 0);
  assert(strcmp(kWifiMenuLabels[1], "WEB CTRL") == 0);
  assert(strcmp(kWifiMenuLabels[2], "WEB+Conn") == 0);
  assert(strcmp(kWifiMenuLabels[3], "Connect") == 0);
  assert(strcmp(kWifiMenuLabels[4], "Sync Only") == 0);
  assert(strcmp(kWifiMenuLabels[kWifiInfoIndex], "WLAN-Info") == 0);
  assert(strcmp(kWifiMenuLabels[kWifiBackIndex], "BACK") == 0);
  // Every implemented main entry has an actual target; pending entries never route.
  for (size_t i=0; i<findMenuDefinition(MenuId::Main)->entryCount; ++i) {
    const auto* entry = menuEntryAt(MenuId::Main,i);
    if (entry->kind == MenuEntryKind::Back) continue;
    assert((mainTargetPage(entry->id) != 255) == isMenuEntryRoutable(*entry));
  }
  assert(mainTargetPage(MenuEntryId::MainFrequencyLine)==kFrequencyLinePage);
  const auto fmSteps=radioChoiceList(9,true,false,false);
  assert(fmSteps.count==6 && fmSteps.choices[5].value==4 && strcmp(fmSteps.choices[5].label,"1 MHz")==0);
  assert(radioChoiceIndex(fmSteps,4)==5);
  assert(radioChoiceList(9,false,false,true).count==5);
  const auto ssbModes=radioChoiceList(16,false,true,true);
  assert(ssbModes.count==4 && ssbModes.choices[1].value==2 && ssbModes.choices[2].value==3 && ssbModes.choices[3].value==1);
  assert(radioChoiceIndex(ssbModes,1)==3);
  assert(radioChoiceList(16,true,false,false).count==2 && radioChoiceList(16,false,false,false).count==2);
  assert(radioChoiceList(7,true,false,false).count==6);
  assert(radioChoiceList(7,false,false,true).count==8);
  assert(radioChoiceList(7,false,true,true).count==7);
  assert(frequencyLineStep(0,false)==1 && frequencyLineStep(3,false)==50 && frequencyLineStep(6,true)==1 && frequencyLineStep(7,true)==5);
  // Overlay selection is independent of real menu/navigation paths.
  assert(radioOverlayPage(true,1,1,true,false)==1);
  assert(radioOverlayPage(true,2,1,true,false)==2);
  assert(radioOverlayPage(true,1,0,true,false)==0);
  assert(radioOverlayPage(true,1,1,false,false)==0);
  assert(radioOverlayPage(false,0,0,false,true)==kQuickOverlayPage);
  assert(radioOverlayPage(false,0,0,false,false)==0);
  const uint8_t overlayPages[]={7,8,9,10,16,17,27,kDirectLayoutPage,kSquelchPage,kAgcPage,kBfoPage,kSoftMutePage,kFmStereoPage,kFmRegionPage,kFrequencyLinePage};
  for(uint8_t page:overlayPages) assert(radioOverlayPage(true,page,0,false,false)==page);
  const uint8_t fullPages[]={0,4,6,18,19,20,21,22,23,24,26,28,41,42,43,44,45,46,47,48,49,kAboutPage,kWifiInfoPage};
  for(uint8_t page:fullPages) assert(radioOverlayPage(true,page,0,false,false)==0);
  assert(kAboutPage != kWifiInfoPage && kWifiInfoPage > 56);
  assert(findMenuDefinition(MenuId::Main)->entryCount == 22);
  assert(findMenuDefinition(MenuId::Decoder)->entryCount == 7);
  assert(!isMenuEntryRoutable(*findMenuEntry(MenuId::Decoder, MenuEntryId::DecoderCw)));
  assert(!isMenuEntryRoutable(*findMenuEntry(MenuId::Decoder, MenuEntryId::DecoderRtty)));
}
