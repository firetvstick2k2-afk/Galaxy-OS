#pragma once
#include "RttySession.h"
// Reuse the already imported ATS decoder-page geometry and menu renderer,
// read-only; CW and FTX implementations are not modified.
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"
namespace RttyUi {
template<class Canvas> void draw(Canvas& c,const RttySession::View& v){
  using namespace RttySession;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    c.drawString(v.stage==Stage::Starting?"RTTY DECODER STARTING":v.stage==Stage::Closing?"RTTY DECODER STOPPING":"RTTY DECODER ERROR",160,43);
    c.setTextColor(0xFFFF);c.drawString(v.stage==Stage::Error?v.error:v.stage==Stage::Starting?"Waiting for audio / Wi-Fi":"Restoring receiver and releasing audio",160,78);
    c.setTextColor(0x07FF);c.drawString(v.stage==Stage::Error?"CLICK: RETRY CLOSE":"LONG: EXIT",160,144);return;
  }
  char status[32];snprintf(status,sizeof(status),"%s  %.2f Bd",v.signal?"RTTY":"SEARCH",v.baud);
  CwPageLayout::draw(c,v.frequency,status,v.text,"WAITING FOR RTTY SIGNAL...",v.signal?500:0,500,v.spectrum?v.bins:nullptr);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
  c.drawString(v.bfoAuto?"CLICK: ACTIONS  LONG PRESS: EXIT":"ROTATE: BFO  CLICK: ACTIONS  LONG: EXIT",160,162);
  if(!v.actions)return;
  if(v.presets){
    // Ten ATS RTTY presets plus explicit BACK, retaining the requested
    // accessible cancellation path without exiting the whole decoder.
    const uint8_t n=presetCount(),count=n+1;
    char storage[11][40]{};const char* labels[11]{};
    for(uint8_t i=0;i<n&&i<10;++i){
      const auto* p=presetAt(i);if(!p)continue;
      const char* name=p->label;if(!strncmp(name,"RTTY ",5))name+=5;else if(!strncmp(name,"PINNEBERG ",10))name+=10;
      snprintf(storage[i],sizeof(storage[i]),"%s  %u.%03u %s",name,static_cast<unsigned>(p->frequencyKHz/1000),static_cast<unsigned>(p->frequencyKHz%1000),p->modulation==RadioModulation::USB?"USB":p->modulation==RadioModulation::LSB?"LSB":"AM");
      labels[i]=storage[i];
    }
    if(n<=10)labels[n]="BACK";
    CwMenuUi::draw(c,"RTTY FREQUENCIES",labels,nullptr,count>11?11:count,v.preset,"TURN: SELECT","CLICK: APPLY",v.busy?"TUNING...":v.preset==n?"BACK":"READY");
  }else{
    const char* labels[kActionCount]={"RTTY FREQUENCIES","BFO MODE","BAUD RATE","POLARITY","VOLUME","CLEAR TEXT","RESET DECODER","SPECTRUM","BACK","EXIT RTTY"};
    char baud[16],volume[16],tone[32];
    snprintf(baud,sizeof(baud),"%.2f Bd",v.baud);snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    if(v.mark>0&&v.space>0)snprintf(tone,sizeof(tone),"M %.0f S %.0f Hz",v.mark,v.space);else snprintf(tone,sizeof(tone),"TONE SEARCH");
    const char* values[kActionCount]={nullptr,v.bfoAuto?"AUTO":"MANUAL",baud,v.polarity?"REVERSE":"NORMAL",volume,nullptr,nullptr,v.spectrum?"ON":"OFF",nullptr,nullptr};
    CwMenuUi::draw(c,"RTTY ACTIONS",labels,values,kActionCount,v.action,v.editing?"TURN: CHANGE":"TURN: SELECT",v.editing?"CLICK: DONE":"CLICK: OPEN",v.error&&v.error[0]?v.error:tone,true);
  }
}
}
