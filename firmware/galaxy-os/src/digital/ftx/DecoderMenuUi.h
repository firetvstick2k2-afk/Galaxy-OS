#pragma once

#include <LovyanGFX.hpp>
#include <stdint.h>
#include <stdio.h>

// ATS Mini Dev decoder menu, adapted to an explicit canvas parameter so the
// Mini_OS renderer can use either its sprite or physical display without
// relying on the ATS global "spr" object.
namespace DecoderMenuUi {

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

template <typename Canvas>
void draw(Canvas& canvas,
          const char* title,
          const char* const* labels,
          const char* const* values,
          uint8_t count,
          uint8_t selected,
          const char* footerLeft = "DREHEN: WÄHLEN",
          const char* footerRight = "KLICK: ÖFFNEN",
          const char* status = nullptr,
          bool outlineSelection = false) {
  constexpr int x = 20, y = 8, w = 280, h = 154;
  if (selected >= count && count) selected = static_cast<uint8_t>(count - 1);

  canvas.fillRect(x, y, w, h, kBg);
  canvas.drawRect(x, y, w, h, kBlue);
  canvas.fillRect(x, y, 3, h, kCyan);

  canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(kCyan, kBg);
  canvas.drawString(title ? title : "DECODER", x + 12, y + 5);
  char counter[16];
  snprintf(counter, sizeof(counter), "%02u / %02u",
           static_cast<unsigned>(count ? selected + 1 : 0),
           static_cast<unsigned>(count));
  canvas.setTextDatum(TR_DATUM);
  canvas.setFont(&lgfx::fonts::Font0);
  canvas.setTextColor(kCyan, kBg);
  canvas.drawString(counter, x + w - 12, y + 5);

  const uint8_t first = firstVisible(selected, count);
  for (uint8_t row = 0; row < kVisibleRows; ++row) {
    const uint8_t index = static_cast<uint8_t>(first + row);
    if (index >= count) break;
    const int rowY = y + 29 + row * 27;
    const bool active = index == selected;
    if (active) {
      if (outlineSelection) {
        canvas.drawRoundRect(x + 7, rowY - 3, w - 22, 23, 3, kCyan);
      } else {
        canvas.fillRoundRect(x + 7, rowY - 3, w - 22, 23, 3, kBlue);
        canvas.fillRect(x + 7, rowY - 3, 3, 23, kCyan);
      }
    }
    char numbered[8];
    snprintf(numbered, sizeof(numbered), "%02u", static_cast<unsigned>(index + 1));
    canvas.setFont(&lgfx::fonts::Font0);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(active ? kCyan : kMuted, kBg);
    canvas.drawString(numbered, x + 14, rowY);
    // Match ATS Mini Dev's FONT_SMALL row typography instead of Font0.
    // Keep counters and footer compact, but make actionable entries readable.
    canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    canvas.setTextColor(active ? kWhite : kMuted, kBg);
    if (labels && labels[index]) canvas.drawString(labels[index], x + 36, rowY);
    if (values && values[index] && values[index][0]) {
      canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
      canvas.setTextDatum(TR_DATUM);
      canvas.setTextColor(active ? kCyan : kMuted, kBg);
      canvas.drawString(values[index], x + w - 25, rowY);
    }
  }

  if (count > kVisibleRows) {
    const int trackX = x + w - 10, trackY = y + 29, trackH = 78;
    canvas.drawFastVLine(trackX, trackY, trackH, kBlue);
    const int thumbH = trackH * kVisibleRows / count;
    const int maxFirst = count - kVisibleRows;
    const int thumbY = trackY + (trackH - thumbH) * first / maxFirst;
    canvas.fillRoundRect(trackX - 2, thumbY, 5, thumbH, 2, kCyan);
  }

  if (status && status[0]) {
    canvas.setFont(&lgfx::fonts::Font0);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(kMuted, kBg);
    canvas.drawString(status, x + w / 2, y + 117);
  }
  canvas.drawFastHLine(x + 10, y + 125, w - 20, kBlue);
  canvas.setFont(&lgfx::fonts::Font0);
  canvas.setTextDatum(BL_DATUM);
  canvas.setTextColor(kMuted, kBg);
  if (footerLeft) canvas.drawString(footerLeft, x + 12, y + 149);
  canvas.setTextDatum(BR_DATUM);
  canvas.setTextColor(kCyan, kBg);
  if (footerRight) canvas.drawString(footerRight, x + w - 12, y + 149);
  canvas.setTextDatum(TL_DATUM);
}

} // namespace DecoderMenuUi
