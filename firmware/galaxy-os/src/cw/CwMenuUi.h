#pragma once

#include <LovyanGFX.hpp>
#include <stdio.h>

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
                 const char* footerLeft = "TURN: SELECT",
                 const char* footerRight = "CLICK: OPEN",
                 const char* status = nullptr,
                 bool outlineSelection = false) {
  constexpr int x = 20, y = 8, w = 280, h = 154;
  c.fillRect(x, y, w, h, kBg);
  c.drawRect(x, y, w, h, kBlue);
  c.fillRect(x, y, 3, h, kCyan);

  c.setFont(&lgfx::fonts::Font2);
  c.setTextDatum(TL_DATUM);
  c.setTextColor(kCyan);
  c.drawString(title ? title : "DECODER", x + 12, y + 5);
  char counter[16];
  snprintf(counter, sizeof(counter), "%02u / %02u",
           static_cast<unsigned>(selected + 1), static_cast<unsigned>(count));
  c.setTextDatum(TR_DATUM);
  c.setTextColor(kCyan);
  c.drawString(counter, x + w - 12, y + 5);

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
    c.drawString(numbered, x + 14, rowY);
    c.setTextColor(active ? kWhite : kMuted);
    if (labels && labels[index]) c.drawString(labels[index], x + 36, rowY);
    if (values && values[index] && values[index][0]) {
      c.setTextDatum(TR_DATUM);
      c.setTextColor(active ? kCyan : kMuted);
      c.drawString(values[index], x + w - 25, rowY);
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
    c.drawString(status, x + w / 2, y + 117);
  }
  c.drawFastHLine(x + 10, y + 125, w - 20, kBlue);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextDatum(BL_DATUM);
  c.setTextColor(kMuted);
  if (footerLeft) c.drawString(footerLeft, x + 12, y + 149);
  c.setTextDatum(BR_DATUM);
  c.setTextColor(kCyan);
  if (footerRight) c.drawString(footerRight, x + w - 12, y + 149);
}
} // namespace CwMenuUi
