#pragma once
#include <LovyanGFX.hpp>
#include <stdio.h>
#include <string.h>
#include "../locale/LocaleFont.h"
#include "../locale/DecoderText.h"

// Shared FT8-family receive page geometry for CW and RTTY.
namespace CwPageLayout {
template<class Canvas> inline void draw(Canvas& c,uint32_t frequencyKHz, const char* status,
                 const char* decoded, const char* waitingText,
                 uint16_t level, uint16_t levelMax, const uint8_t* spectrum=nullptr, bool scrollByLines=false, bool drawHeader=true) {
  constexpr uint16_t bg=0x0000, blue=0x001F, cyan=0x07FF;
  constexpr int meterSegments=37, yellowStart=25, redStart=32;
  c.fillScreen(bg);
  // The default header is unchanged for CW and RTTY. NAVTEX has its
  // own bounded, two-row header because its station/type text is longer.
  if(drawHeader){
  char frequencyText[24];
  snprintf(frequencyText,sizeof(frequencyText),"%lu.%03lu",
           static_cast<unsigned long>(frequencyKHz/1000),
           static_cast<unsigned long>(frequencyKHz%1000));
  c.setTextColor(0xFFFF);
  c.setTextDatum(TL_DATUM);
  const int frequencyWidth=c.drawString(frequencyText,8,5,&lgfx::fonts::Orbitron_Light_24);
  c.setTextDatum(ML_DATUM);
  c.setTextColor(cyan);
  c.drawString("kHz",8+frequencyWidth+7,19,&lgfx::fonts::Font2);

  c.setTextDatum(MC_DATUM);
  c.setTextColor(cyan);
  GalaxyLocale::Font::drawFit(c,status?status:"",185,19,108,&lgfx::fonts::Font2);
  char counter[16];
  snprintf(counter,sizeof(counter),"TXT %03u",
           static_cast<unsigned>(decoded ? strlen(decoded) : 0));
  c.setTextDatum(TR_DATUM);
  c.drawString(counter,311,10,&lgfx::fonts::Font2);
  }

  c.drawRect(8,34,304,12,blue);
  c.fillRect(9,35,302,10,bg);
  if(spectrum) {
    c.drawFastHLine(10,43,300,0x2104);
    for(uint8_t bin=0;bin<32;++bin) {
      const int x=11+static_cast<int>(bin)*9;
      const int height=spectrum[bin]>9?9:spectrum[bin];
      if(height) c.drawLine(x,43,x,43-height,0x07FF);
      if(bin>0) {
        const int previous=spectrum[bin-1]>9?9:spectrum[bin-1];
        c.drawLine(x-9,43-previous,x,43-height,0x07FF);
      }
    }
  } else {
    const int activeSegments=levelMax
      ? static_cast<int>((static_cast<uint32_t>(level>levelMax?levelMax:level)*meterSegments)/levelMax)
      : 0;
    for(int segment=0;segment<meterSegments;++segment) {
      const int x=10+segment*8;
      const uint16_t zoneColor=segment<yellowStart?0x07E0:(segment<redStart?0xFFE0:0xF800);
      c.fillRect(x,36,6,8,segment<activeSegments?zoneColor:0x2104);
    }
  }

  constexpr size_t charsPerLine=34;
  char lines[4][charsPerLine+1] = {};
  uint8_t lineCount=0;
  if(scrollByLines && decoded && decoded[0]) {
    char current[charsPerLine+1] = {};
    size_t currentLength=0;
    auto commitLine=[&]() {
      if(!currentLength) return;
      if(lineCount<4) ++lineCount;
      else {
        memmove(lines[0],lines[1],3*(charsPerLine+1));
      }
      strncpy(lines[lineCount-1],current,charsPerLine);
      lines[lineCount-1][charsPerLine]=0;
      currentLength=0;
      current[0]=0;
    };
    const char* p=decoded;
    while(*p) {
      while(*p==' ') ++p;
      if(!*p) break;
      const char* wordStart=p;
      while(*p && *p!=' ') ++p;
      size_t remaining=static_cast<size_t>(p-wordStart);
      while(remaining) {
        if(currentLength && currentLength+1+remaining>charsPerLine) commitLine();
        if(currentLength && currentLength<charsPerLine) current[currentLength++]=' ';
        const size_t available=charsPerLine-currentLength;
        const size_t take=remaining<available?remaining:available;
        memcpy(current+currentLength,wordStart,take);
        currentLength+=take;
        current[currentLength]=0;
        wordStart+=take;
        remaining-=take;
        if(remaining) commitLine();
      }
    }
    commitLine();
  } else if(!scrollByLines) {
    const size_t length=decoded?strlen(decoded):0;
    const size_t first=length>charsPerLine*4?length-charsPerLine*4:0;
    for(int row=0;row<4;++row) {
      const size_t offset=first+static_cast<size_t>(row)*charsPerLine;
      if(offset<length) {
        size_t count=length-offset;
        if(count>charsPerLine) count=charsPerLine;
        memcpy(lines[row],decoded+offset,count);
        lines[row][count]=0;
      }
    }
    lineCount=length?4:0;
  }
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.setTextDatum(TL_DATUM);
  c.setTextColor(0x07E0);
  for(uint8_t row=0;row<lineCount;++row) {
    if(lines[row][0]) c.drawString(lines[row],14,58+row*28);
  }
  if(!lineCount) {
    c.setTextDatum(ML_DATUM);
    c.setTextColor(cyan);
    GalaxyLocale::Font::drawFit(c,waitingText?waitingText:GalaxyLocale::DecoderText::Wait,14,65,292,&lgfx::fonts::FreeSansBold9pt7b);
  }
}
} // namespace DecoderPageLayout
