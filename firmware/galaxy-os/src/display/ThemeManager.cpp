#include "ThemeManager.h"
#include "ats/AtsThemes.h"
namespace {
constexpr ThemePalette fromAts(const AtsLayouts::ColorTheme& t) {
  return {t.name,t.bg,t.text,t.text_muted,t.smeter_bar,t.menu_border,t.text_warn,
    t.freq_text,t.funit_text,t.rds_text,t.mode_border,t.box_bg,t.box_border};
}
constexpr ThemePalette kThemes[]={
  fromAts(AtsLayouts::themes[0]),
  fromAts(AtsLayouts::themes[1]),
  fromAts(AtsLayouts::themes[2]),
  fromAts(AtsLayouts::themes[3]),
  fromAts(AtsLayouts::themes[4]),
  fromAts(AtsLayouts::themes[5]),
  fromAts(AtsLayouts::themes[6]),
  fromAts(AtsLayouts::themes[7]),
  fromAts(AtsLayouts::themes[8]),
  fromAts(AtsLayouts::themes[9]),
  fromAts(AtsLayouts::themes[10])
};
}
uint8_t ThemeManager::normalize(uint8_t index){return index<count()?index:0;}
const ThemePalette& ThemeManager::at(uint8_t index){return kThemes[normalize(index)];}
