#pragma once

#include <LovyanGFX.hpp>
#include <stdio.h>
#include <algorithm>
#include "../locale/LocaleFont.h"
#include "../locale/MenuText.h"

// Shared compact decoder menu styled after the ATS Mini main menu.
// Three rows are visible at once; selection and scrolling are kept by each UI.
namespace CwMenuUi {
static constexpr uint16_t kBg = 0x0000;
static constexpr uint16_t kCyan = 0x07FF;
static constexpr uint16_t kBlue = 0x001F;
static constexpr uint16_t kWhite = 0xFFFF;
static constexpr uint16_t kMuted = 0x7BEF;
static constexpr uint8_t kVisibleRows = 3;

inline uint8_t firstVisible(uint8_t selected, uint8_t count) {
  if (count <= kVisibleRows) return 0;
  uint8_t first = selected > 1 ? selected - 1 : 0;
  const uint8_t maxFirst = count - kVisibleRows;
  return first > maxFirst ? maxFirst : first;
}

template<class Canvas> inline void draw(Canvas& c,const char* title,
                 const char* const* labels,
                 const char* const* values,
                 uint8_t count,
                 uint8_t selected,
                 const char* footerLeft = GalaxyLocale::MenuText::TurnSelectEn,
                 const char* footerRight = GalaxyLocale::MenuText::ClickOpenEn,
                 const char* status = nullptr,
                 bool outlineSelection = false) {
  constexpr int x = 20, y = 8, w = 280, h = 154;
  c.fillRect(x, y, w, h, kBg);
  c.drawRect(x, y, w, h, kBlue);
  c.fillRect(x, y, 3, h, kCyan);

  c.setFont(&lgfx::fonts::Font2);
  c.setTextDatum(TL_DATUM);
  c.setTextColor(kCyan);
  GalaxyLocale::Font::drawFit(c,title?title:GalaxyLocale::MenuText::Decoder,x+12,y+5,w-92,&lgfx::fonts::Font2);
  char counter[16];
  snprintf(counter, sizeof(counter), "%02u / %02u",
           static_cast<unsigned>(selected + 1), static_cast<unsigned>(count));
  c.setTextDatum(TR_DATUM);
  c.setTextColor(kCyan);
  GalaxyLocale::Font::draw(c,counter,x+w-12,y+5,&lgfx::fonts::Font2);

  const uint8_t first = firstVisible(selected, count);
  for (uint8_t row = 0; row < kVisibleRows; ++row) {
    const uint8_t index = first + row;
    if (index >= count) break;
    const int rowY = y + 29 + row * 27;
    const bool active = index == selected;
    if (active) {
      if (outlineSelection) {
        c.drawRoundRect(x + 7, rowY - 3, w - 22, 23, 3, kCyan);
      } else {
        c.fillRoundRect(x + 7, rowY - 3, w - 22, 23, 3, kBlue);
        c.fillRect(x + 7, rowY - 3, 3, 23, kCyan);
      }
    }
    char numbered[8];
    snprintf(numbered, sizeof(numbered), "%02u", static_cast<unsigned>(index + 1));
    c.setTextDatum(TL_DATUM);
    c.setTextColor(active ? kCyan : kMuted);
    GalaxyLocale::Font::draw(c,numbered,x+14,rowY,&lgfx::fonts::Font2);
    c.setTextColor(active ? kWhite : kMuted);
    const char* value=values?values[index]:nullptr;
    const int valueWidth=value&&*value?std::min(104,GalaxyLocale::Font::width(c,value,&lgfx::fonts::Font2)):0;
    if(labels&&labels[index])GalaxyLocale::Font::drawFit(c,labels[index],x+36,rowY,w-60-valueWidth-(valueWidth?5:0),&lgfx::fonts::Font2);
    if(value&&*value){
      c.setTextDatum(TR_DATUM);
      c.setTextColor(active ? kCyan : kMuted);
      GalaxyLocale::Font::drawFit(c,value,x+w-25,rowY,valueWidth,&lgfx::fonts::Font2);
    }
  }

  if (count > kVisibleRows) {
    const int trackX = x + w - 10, trackY = y + 29, trackH = 78;
    c.drawFastVLine(trackX, trackY, trackH, kBlue);
    const int thumbH = trackH * kVisibleRows / count;
    const int maxFirst = count - kVisibleRows;
    const int thumbY = trackY + (trackH - thumbH) * first / maxFirst;
    c.fillRoundRect(trackX - 2, thumbY, 5, thumbH, 2, kCyan);
  }

  if (status && status[0]) {
    c.setFont(&lgfx::fonts::Font0);
    c.setTextDatum(MC_DATUM);
    c.setTextColor(kMuted);
    GalaxyLocale::Font::drawFit(c,status,x+w/2,y+117,w-24,&lgfx::fonts::Font0);
  }
  c.drawFastHLine(x + 10, y + 125, w - 20, kBlue);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextDatum(BL_DATUM);
  c.setTextColor(kMuted);
  if(footerLeft)GalaxyLocale::Font::drawFit(c,footerLeft,x+12,y+149,w/2-16,&lgfx::fonts::Font0);
  c.setTextDatum(BR_DATUM);
  c.setTextColor(kCyan);
  if(footerRight)GalaxyLocale::Font::drawFit(c,footerRight,x+w-12,y+149,w/2-16,&lgfx::fonts::Font0);
}
} // namespace CwMenuUi
