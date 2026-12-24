#pragma once
#include "LocaleConfig.h"
#include <LovyanGFX.hpp>
#if GALAXY_LOCALE == GALAXY_LOCALE_RU
#include "LocaleFontDataRussian.h"
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
#include "LocaleFontDataLatin.h"
#endif

namespace GalaxyLocale::Font {
// Preserve existing digital/numeric fonts for ASCII. Only the image that
// needs native Unicode includes the corresponding compact OFL glyph subset.
inline bool hasNonAscii(const char* text){
  while(text&&*text)if(static_cast<uint8_t>(*text++)>=0x80)return true;
  return false;
}
inline const lgfx::IFont* forText(const lgfx::IFont* normal,const char* text){
#if GALAXY_LOCALE == GALAXY_LOCALE_IT || GALAXY_LOCALE == GALAXY_LOCALE_RU
  if(hasNonAscii(text)){
    if(normal==&lgfx::fonts::Font0)return &FontData::Small;
    if(normal==&lgfx::fonts::Font4||normal==&lgfx::fonts::Orbitron_Light_24)return &FontData::Large;
    return &FontData::Medium;
  }
#else
  (void)text;
#endif
  return normal;
}
template<class Canvas> inline void draw(Canvas& c,const char* text,int x,int y,const lgfx::IFont* normal){
  c.setFont(forText(normal,text));
  c.drawString(text?text:"",x,y);
}
}
