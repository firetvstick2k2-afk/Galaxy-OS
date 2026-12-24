#pragma once
#include "LocaleConfig.h"
#include <LovyanGFX.hpp>
#include <cstring>
#if GALAXY_LOCALE == GALAXY_LOCALE_RU
#include "LocaleFontDataRussian.h"
#elif (GALAXY_LOCALE == GALAXY_LOCALE_IT || GALAXY_LOCALE == GALAXY_LOCALE_DE)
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
#if (GALAXY_LOCALE == GALAXY_LOCALE_IT || GALAXY_LOCALE == GALAXY_LOCALE_DE) || GALAXY_LOCALE == GALAXY_LOCALE_RU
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
// Keep the legacy German menu's hand-drawn umlauts unchanged.
inline const lgfx::IFont* forMenu(const lgfx::IFont* normal,const char* text){
#if GALAXY_LOCALE == GALAXY_LOCALE_DE
  (void)text;return normal;
#else
  return forText(normal,text);
#endif
}
template<class Canvas> inline int width(Canvas& c,const char* text,const lgfx::IFont* normal){
  c.setFont(forText(normal,text));return c.textWidth(text?text:"");
}
template<class Canvas> inline void draw(Canvas& c,const char* text,int x,int y,const lgfx::IFont* normal){
  c.setFont(forText(normal,text));
  c.drawString(text?text:"",x,y);
}
// Fits static UI text to the assigned pixel span; truncation never splits
// a UTF-8 character. Existing textDatum (left/center/right) is preserved.
template<class Canvas> inline void drawFit(Canvas& c,const char* text,int x,int y,int maxWidth,const lgfx::IFont* normal){
  if(!text||maxWidth<=0)return;
  if(width(c,text,normal)>maxWidth&&normal!=&lgfx::fonts::Font0)normal=&lgfx::fonts::Font0;
  if(width(c,text,normal)<=maxWidth){draw(c,text,x,y,normal);return;}
  char buf[128]{};size_t used=0;
  for(const char* p=text;*p;){
    const uint8_t c0=static_cast<uint8_t>(*p);size_t n=1;
    if(c0>=0xc2&&c0<=0xdf)n=2;else if(c0>=0xe0&&c0<=0xef)n=3;else if(c0>=0xf0&&c0<=0xf4)n=4;
    size_t i=1;while(i<n&&p[i]&&(static_cast<uint8_t>(p[i])&0xc0)==0x80)++i;n=i;
    if(used+n+4>sizeof(buf))break;
    std::memcpy(buf+used,p,n);std::memcpy(buf+used+n,"...",4);
    if(width(c,buf,normal)>maxWidth)break;
    used+=n;p+=n;
  }
  std::memcpy(buf+used,"...",4);
  if(width(c,buf,normal)<=maxWidth)draw(c,buf,x,y,normal);
}
}
