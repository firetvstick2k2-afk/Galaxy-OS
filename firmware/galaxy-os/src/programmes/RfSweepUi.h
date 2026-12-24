/* Adapted RF span/point mapping and display concept from ATS MiniDev
 * ats-mini/RfMonitor.cpp, f018c5181657a5199d897a88bc505a9ba48509d3.
 * MIT License, Copyright (c) 2025 ESP32-SI4732 Radio.
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once
#include "RfSweepMonitor.h"
#include <LovyanGFX.hpp>
#include "../locale/ProgramText.h"
#include "../locale/LocaleFont.h"
#include <stdio.h>
namespace RfSweep {
inline uint16_t signalColor(uint8_t v){
  if(v==kEmpty)return 0;
  const int level=v>100?100:v;
  int r=0,g=0,b=0;
  // ATS color scale, dark blue through cyan/green/yellow to red.
  if(level<25)b=level*5;
  else if(level<50){g=(level-25)*10;b=125+(level-25)*5;}
  else if(level<75){r=(level-50)*10;g=250;b=250-(level-50)*10;}
  else {r=250;g=250-(level-75)*9;}
  return uint16_t(((r&0xf8)<<8)|((g&0xfc)<<3)|(b>>3));
}
inline void frequencyText(char* out,size_t size,uint32_t kHz,bool fm) {
  if(fm)snprintf(out,size,"%lu.%02lu MHz",(unsigned long)(kHz/1000),(unsigned long)((kHz%1000)/10));
  else snprintf(out,size,"%lu kHz",(unsigned long)kHz);
}
template<class C> void put(C& c,const char* s,int x,int y,uint16_t col=0xffff,bool right=false,const lgfx::IFont* font=&lgfx::fonts::Font0,int maxWidth=0) {
  c.setTextDatum(right?TR_DATUM:TL_DATUM);c.setTextColor(col,0);GalaxyLocale::Font::drawFit(c,s,x,y,maxWidth>0?maxWidth:(right?x-8:312-x),font);
}
inline const char* localizedSpeedName(uint8_t speed){
  const char* names[]={GalaxyLocale::ProgramText::SpeedDetail,GalaxyLocale::ProgramText::SpeedBalanced,GalaxyLocale::ProgramText::SpeedFast,GalaxyLocale::ProgramText::SpeedTurbo};
  return names[speed<4?speed:0];
}
inline uint8_t plotValue(const View& v,uint16_t x,uint16_t y) {
  if(!v.image)return kEmpty;
  if(v.tool==Tool::Waterfall) {
    if(y>=v.filled)return kEmpty;
    const uint16_t row=(v.head+kHeight-1-y)%kHeight;
    return v.image[size_t(row)*kWidth+x];
  }
  // Oldest to newest at right; empty time before first actual pass.
  const uint16_t age=kWidth-1-x;
  if(age>=v.filled)return kEmpty;
  const uint16_t col=(v.head+kWidth-1-age)%kWidth;
  return v.image[size_t(y)*kWidth+col];
}
template<class C> void draw(C& c,const View& v,bool coarse=false) {
  constexpr uint16_t cyan=0x07ff,blue=0x001f,grey=0x8410,yellow=0xffe0;
  const bool band=v.tool==Tool::Band;
  c.fillScreen(0);
  put(c,band?GalaxyLocale::ProgramText::BandMonitor:GalaxyLocale::ProgramText::RfWaterfall,8,5,cyan,false,&lgfx::fonts::Font2,210);
  put(c,v.error!=Error::None?GalaxyLocale::ProgramText::Stop:v.paused?GalaxyLocale::ProgramText::Pause:v.scanning?GalaxyLocale::ProgramText::Sweep:v.settings?GalaxyLocale::ProgramText::Menu:GalaxyLocale::ProgramText::Live,312,8,cyan,true,&lgfx::fonts::Font0,96);
  c.drawFastHLine(8,24,304,blue);
  if(v.error!=Error::None){
    const char* message=v.error==Error::Memory?GalaxyLocale::ProgramText::PsramUnavailable:
      v.error==Error::Bounds?GalaxyLocale::ProgramText::BandTooSmall:v.error==Error::Busy?GalaxyLocale::ProgramText::ReceiverBusy:
      v.error==Error::Restore?GalaxyLocale::ProgramText::ReturnError:GalaxyLocale::ProgramText::ReceiverError;
    put(c,message,12,65,yellow,false,&lgfx::fonts::Font2);
    put(c,v.error==Error::Restore?GalaxyLocale::ProgramText::RetryReturn:GalaxyLocale::ProgramText::ClickBack,12,97,cyan);
    put(c,GalaxyLocale::ProgramText::HoldBack,310,154,cyan,true);
    return;
  }
  char t[96],a[24],b[24];
  frequencyText(a,sizeof(a),v.original,v.fm);
  put(c,a,8,30,0xffff,false,&lgfx::fonts::Font2);
  snprintf(t,sizeof(t),"%s %u P",localizedSpeedName(v.speed),v.plan.count);
  put(c,t,310,32,grey,true);
  frequencyText(a,sizeof(a),v.plan.first,v.fm);frequencyText(b,sizeof(b),v.plan.last,v.fm);
  snprintf(t,sizeof(t),"%s - %s",a,b);
  put(c,t,10,49,grey);
  c.drawRect(9,59,302,72,blue);
  // Bound display work: horizontal runs in the normal sprite, and coarse
  // blocks on the direct LCD fallback rather than tens of thousands of writes.
  const int cellW=coarse?5:1,cellH=coarse?3:1;
  for(int sy=0;sy<70;sy+=cellH) {
    const uint16_t srcY=uint16_t(sy*(kHeight-1)/69);
    uint16_t last=signalColor(plotValue(v,0,srcY));int run=0;
    for(int x=cellW;x<300;x+=cellW) {
      const uint16_t current=signalColor(plotValue(v,uint16_t(x),srcY));
      if(current!=last) {
        if(last)c.fillRect(10+run,60+sy,x-run,sy+cellH>70?70-sy:cellH,last);
        run=x;last=current;
      }
    }
    if(last)c.fillRect(10+run,60+sy,300-run,sy+cellH>70?70-sy:cellH,last);
  }
  if(v.plan.count>1) {
    if(band) {
      const int y=60+69-int(v.cursor)*69/(v.plan.count-1);
      for(int x=10;x<310;x+=5)c.drawFastHLine(x,y,2,cyan);
    }else{
      const int x=10+int(v.cursor)*299/(v.plan.count-1);
      for(int y=60;y<130;y+=4)c.drawFastVLine(x,y,2,cyan);
    }
  }
  frequencyText(a,sizeof(a),v.plan.frequency(v.cursor),v.fm);
  snprintf(t,sizeof(t),"#%lu  %lu.%lus  %u/%u",(unsigned long)v.passes,
    (unsigned long)(v.lastSweepMs/1000),(unsigned long)((v.lastSweepMs%1000)/100),v.index,v.plan.count);
  put(c,t,10,134,grey);put(c,a,310,134,cyan,true);
  c.drawFastHLine(8,148,304,blue);
  put(c,GalaxyLocale::ProgramText::CursorMenu,8,154,cyan,false,&lgfx::fonts::Font0,204);put(c,GalaxyLocale::ProgramText::HoldBack,312,154,cyan,true,&lgfx::fonts::Font0,96);
  if(v.settings){
    const char* labels[]={GalaxyLocale::ProgramText::Back,GalaxyLocale::ProgramText::Speed,GalaxyLocale::ProgramText::Span,GalaxyLocale::ProgramText::PauseLive,GalaxyLocale::ProgramText::TuneExit,GalaxyLocale::ProgramText::Exit};
    c.fillRoundRect(22,28,276,121,5,0);
    c.drawRoundRect(22,28,276,121,5,cyan);
    put(c,GalaxyLocale::ProgramText::RfSettings,33,33,cyan);
    const int first=v.action<2?0:v.action>3?3:v.action-1;
    for(int i=0;i<3;++i){
      const int k=first+i,y=49+i*26;
      if(k==v.action)c.drawRoundRect(30,y-2,260,23,3,cyan);
      put(c,labels[k],38,y+3,0xffff,false,&lgfx::fonts::Font2,(k==1||k==2||k==3)?150:240);
      if(k==1){snprintf(t,sizeof(t),"%s %u",localizedSpeedName(v.speed),v.plan.count);put(c,t,284,y+6,cyan,true,&lgfx::fonts::Font0,91);}
      if(k==2){snprintf(t,sizeof(t),"%lu kHz",(unsigned long)spanFor(v.fm,v.span));put(c,t,284,y+6,cyan,true);}
      if(k==3)put(c,v.paused?GalaxyLocale::ProgramText::Live:GalaxyLocale::ProgramText::Pause,284,y+6,yellow,true,&lgfx::fonts::Font0,91);
    }
    put(c,GalaxyLocale::ProgramText::TurnOk,32,135,cyan);
  }
}
}
