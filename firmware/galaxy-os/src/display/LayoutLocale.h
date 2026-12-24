#pragma once
#include "../locale/ProgramText.h"
#include "../locale/LocaleFont.h"
#include <cstring>

namespace LayoutLocale {
// Pure display mapping: preserve the identifier used by frequency hints.
inline const char* hint(const char* label) {
  if(!label)return "";
  if(std::strcmp(label,"WEATHER - RTTY")==0)return GalaxyLocale::ProgramText::LayoutWeatherRtty;
  if(std::strcmp(label,"WEATHER RADIO")==0)return GalaxyLocale::ProgramText::LayoutWeatherRadio;
  if(std::strcmp(label,"QSO - LSB NIGHT")==0)return GalaxyLocale::ProgramText::LayoutQsoLsbNight;
  if(std::strcmp(label,"QSO - USB DAY/NIGHT")==0)return GalaxyLocale::ProgramText::LayoutQsoUsbDayNight;
  if(std::strcmp(label,"QSO - LSB DAY/NIGHT")==0)return GalaxyLocale::ProgramText::LayoutQsoLsbDayNight;
  if(std::strcmp(label,"QSO - USB DAY")==0)return GalaxyLocale::ProgramText::LayoutQsoUsbDay;
  if(std::strcmp(label,"QSO - FM DAY")==0)return GalaxyLocale::ProgramText::LayoutQsoFmDay;
  if(std::strcmp(label,"SW-RADIO AM")==0)return GalaxyLocale::ProgramText::LayoutSwRadio;
  if(std::strcmp(label,"SW RADIO AM")==0)return GalaxyLocale::ProgramText::LayoutSwRadio;
  if(std::strcmp(label,"UTILITY - USB")==0)return GalaxyLocale::ProgramText::LayoutUtility;
  if(std::strcmp(label,"CB BAND")==0)return GalaxyLocale::ProgramText::LayoutCbBand;
  if(std::strcmp(label,"MIXED")==0)return GalaxyLocale::ProgramText::LayoutMixed;
  return label;
}
}
