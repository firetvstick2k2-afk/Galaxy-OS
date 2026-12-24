#pragma once
#include "ProgrammeMonitors.h"
#include <LovyanGFX.hpp>
#include "../locale/ProgramText.h"
#include "../locale/LocaleFont.h"
#include <stdio.h>
#include <string.h>

namespace ProgrammeMonitors {
template<class Canvas> void monitorText(Canvas& c,const char* s,int x,int y,uint16_t color=0xFFFF,
                                      const lgfx::IFont* font=&lgfx::fonts::Font0,bool right=false,int maxWidth=0) {
  c.setTextDatum(right?TR_DATUM:TL_DATUM);c.setTextColor(color,0);GalaxyLocale::Font::drawFit(c,s,x,y,maxWidth>0?maxWidth:(right?x-8:312-x),font);
}
template<class Canvas> void draw(Canvas& c,uint8_t page,const RadioSnapshot& s,const View& v) {
  constexpr uint16_t cyan=0x07FF,blue=0x001F,white=0xFFFF,grey=0x8410,green=0x07E0,yellow=0xFFE0,red=0xF800;
  c.fillScreen(0);
  bool dx=page==kFmDxPage;
  monitorText(c,dx?"FM DX MONITOR":GalaxyLocale::ProgramText::SignalHistory,8,5,cyan,&lgfx::fonts::Font2,false,210);
  monitorText(c,dx?(v.dxActive?"DX AUTO":GalaxyLocale::ProgramText::AutoPause):GalaxyLocale::ProgramText::Live,312,8,dx&&!v.dxActive?yellow:cyan,&lgfx::fonts::Font0,true,96);
  c.drawFastHLine(8,24,304,blue);
  char value[48];
  if(s.modulation==RadioModulation::FM)snprintf(value,sizeof(value),"%lu.%02lu MHz",(unsigned long)(s.frequencyKHz/1000),(unsigned long)((s.frequencyKHz%1000)/10));
  else snprintf(value,sizeof(value),"%lu kHz",(unsigned long)s.frequencyKHz);
  monitorText(c,value,8,28,white,&lgfx::fonts::Font2);
  if(dx) {
    if(s.modulation!=RadioModulation::FM){monitorText(c,GalaxyLocale::ProgramText::FmOnly,8,58,yellow,&lgfx::fonts::Font2);monitorText(c,GalaxyLocale::ProgramText::HoldBack,312,153,cyan,&lgfx::fonts::Font0,true);return;}
    const char* filters[]={"AUTO","110 kHz","84 kHz","60 kHz","40 kHz"};
    const char* filter=v.bandwidth<5?filters[v.bandwidth]:"--";
    monitorText(c,filter,312,29,cyan,&lgfx::fonts::Font2,true);
    monitorText(c,s.stereo?"STEREO":"MONO",312,48,s.stereo?green:grey,&lgfx::fonts::Font0,true);
    monitorText(c,GalaxyLocale::ProgramText::Station,8,49,grey,&lgfx::fonts::Font0,false,52);monitorText(c,s.stationName[0]?s.stationName:"--",64,49,white,&lgfx::fonts::Font0,false,99);
    if(s.rdsClockValid)snprintf(value,sizeof(value),"%02u:%02u",s.rdsClockHour,s.rdsClockMinute);else snprintf(value,sizeof(value),"--:--");
    monitorText(c,value,212,49,green,&lgfx::fonts::Font0,true);
    c.drawFastHLine(8,64,304,blue);
    monitorText(c,"RSSI",8,69,grey);
    const int filled=s.rssi<0?0:constrain((int(s.rssi)*20+50)/100,0,20);
    for(int i=0;i<20;++i){uint16_t color=i<7?red:i<14?yellow:green;if(i<filled)c.fillRect(44+i*8,68,6,9,color);else c.drawRect(44+i*8,68,6,9,grey);}
    if(s.snr>=0)snprintf(value,sizeof(value),"SNR %d dB",s.snr);else snprintf(value,sizeof(value),"SNR --");
    monitorText(c,value,312,69,white,&lgfx::fonts::Font0,true);
    c.drawFastHLine(8,84,304,blue);
    if(s.piCode)snprintf(value,sizeof(value),"PI %04X",s.piCode);else snprintf(value,sizeof(value),"PI --");
    monitorText(c,value,8,89,white);
    if(s.rdsAvailable)snprintf(value,sizeof(value),"PTY %u",s.pty);else snprintf(value,sizeof(value),"PTY --");
    monitorText(c,value,114,89,white);
    if(s.rssi>=0)snprintf(value,sizeof(value),"RSSI %d",s.rssi);else snprintf(value,sizeof(value),"RSSI --");
    monitorText(c,value,312,89,white,&lgfx::fonts::Font0,true);
    c.drawFastHLine(8,104,304,blue);monitorText(c,GalaxyLocale::ProgramText::RadioText,8,109,grey);
    char first[49]={},second[49]={};
    if(s.radioText[0]){size_t n=strnlen(s.radioText,sizeof(s.radioText));size_t part=n>48?48:n;memcpy(first,s.radioText,part);if(n>part)memcpy(second,s.radioText+part,n-part);}
    else strcpy(first,"--");
    monitorText(c,first,8,120);monitorText(c,second,8,130);
    c.drawFastHLine(8,143,304,blue);
    monitorText(c,v.dxError?GalaxyLocale::ProgramText::FilterError:GalaxyLocale::ProgramText::AutoPauseClick,8,151,v.dxError?red:cyan,&lgfx::fonts::Font0,false,204);
    monitorText(c,GalaxyLocale::ProgramText::HoldBack,312,151,cyan,&lgfx::fonts::Font0,true,96);
    return;
  }
  if(v.historyError){monitorText(c,GalaxyLocale::ProgramText::NoPsram,8,57,yellow,&lgfx::fonts::Font2);monitorText(c,GalaxyLocale::ProgramText::HoldBack,312,151,cyan,&lgfx::fonts::Font0,true);return;}
  if(s.rssi>=0&&s.snr>=0)snprintf(value,sizeof(value),"S %d / N %d",s.rssi,s.snr);else snprintf(value,sizeof(value),"S -- / N --");
  monitorText(c,value,312,30,white,&lgfx::fonts::Font2,true);
  monitorText(c,"RSSI 0-100 dBuV",10,49,green);monitorText(c,"SNR 0-50 dB",310,49,cyan,&lgfx::fonts::Font0,true);
  for(int i=0;i<=4;++i)c.drawFastHLine(10,65+i*16,300,blue);
  int px=-1,pr=0,pn=0;
  if(v.points) for(uint16_t i=0;i<v.count;++i){
    const auto& p=v.points[(v.head+kHistoryCapacity-v.count+i)%kHistoryCapacity];
    uint32_t age=v.now-p.time;if(age>60000)continue;
    int x=309-int(age/200),yr=129-constrain(int(p.rssi),0,100)*64/100,yn=129-constrain(int(p.snr),0,50)*64/50;
    if(px>=0&&x-px<=6){c.drawLine(px,pr,x,yr,green);c.drawLine(px,pn,x,yn,cyan);}else{c.drawPixel(x,yr,green);c.drawPixel(x,yn,cyan);}
    px=x;pr=yr;pn=yn;
  }
  monitorText(c,"-60s",10,133,grey);monitorText(c,GalaxyLocale::ProgramText::Now,310,133,grey,&lgfx::fonts::Font0,true);
  c.drawFastHLine(8,145,304,blue);
  monitorText(c,GalaxyLocale::ProgramText::TuneReset,8,152,cyan,&lgfx::fonts::Font0,false,204);
  monitorText(c,GalaxyLocale::ProgramText::HoldBack,312,152,cyan,&lgfx::fonts::Font0,true,96);
}
}
