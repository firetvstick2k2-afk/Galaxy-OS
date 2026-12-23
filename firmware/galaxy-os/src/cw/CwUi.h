#pragma once
#include "CwSession.h"
#include "CwPageLayout.h"
#include "CwMenuUi.h"
namespace CwUi {
template<class Canvas> void draw(Canvas& c,const CwSession::View& v){
  using namespace CwSession;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    c.drawString(v.stage==Stage::Starting?"CW DECODER STARTING":v.stage==Stage::Closing?"CW DECODER STOPPING":"CW DECODER ERROR",160,43);
    c.setTextColor(0xFFFF);c.drawString(v.stage==Stage::Error?v.error:v.stage==Stage::Starting?"Waiting for audio / Wi-Fi":"Restoring receiver and releasing audio",160,78);
    c.setTextColor(0x07FF);c.drawString(v.stage==Stage::Error?"CLICK: RETRY CLOSE":"LONG: EXIT",160,144);return;
  }
  char status[32];snprintf(status,sizeof(status),"%s  %d WPM",v.signal?"CW":"SEARCH",v.wpm);
  CwPageLayout::draw(c,v.frequency,status,v.text,"WAITING FOR CW SIGNAL...",v.level>500?500:v.level,500,v.spectrum?v.bins:nullptr,true);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
  char tuneStatus[48];snprintf(tuneStatus,sizeof(tuneStatus),"TUNE %+d Hz   CLICK: ACTIONS   LONG: EXIT",v.bfo);c.drawString(tuneStatus,160,162);
  if(!v.actions)return;
  if(v.presets){
    const uint8_t count=presetCount()+1;
    // Exactly nine ATS CW presets, plus CURRENT; avoid a large all-decoder stack array.
    char storage[10][40]{};const char* labels[10]{};
    for(uint8_t i=0;i<count&&i<10;++i){
      if(!i)snprintf(storage[i],sizeof(storage[i]),"CURRENT  %lu.%03lu USB",static_cast<unsigned long>(v.frequency/1000),static_cast<unsigned long>(v.frequency%1000));
      else{const auto* p=presetAt(i-1);if(!p)continue;const char* name=p->label;if(!strncmp(name,"CW ",3))name+=3;
        snprintf(storage[i],sizeof(storage[i]),"%s  %lu.%03lu %s",name,static_cast<unsigned long>(p->frequencyKHz/1000),static_cast<unsigned long>(p->frequencyKHz%1000),p->modulation==RadioModulation::USB?"USB":p->modulation==RadioModulation::LSB?"LSB":"AM");}
      labels[i]=storage[i];
    }
    CwMenuUi::draw(c,"CW FREQUENCIES",labels,nullptr,count>10?10:count,v.preset,"TURN: SELECT","CLICK: TUNE",v.busy?"TUNING...":v.preset==0?"CURRENT":"PRESET");
  }else{
    const char* labels[kActionCount]={"CW FREQUENCIES","VOLUME","CLEAR TEXT","RESET DECODER","SPECTRUM","BACK","EXIT CW"};
    char volume[12];snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,volume,nullptr,nullptr,v.spectrum?"ON":"OFF",nullptr,nullptr};
    CwMenuUi::draw(c,"CW ACTIONS",labels,values,kActionCount,v.action,v.editing?"TURN: VOLUME":"TURN: SELECT",v.editing?"CLICK: DONE":"CLICK: OPEN",v.error&&v.error[0]?v.error:nullptr,true);
  }
}
}
