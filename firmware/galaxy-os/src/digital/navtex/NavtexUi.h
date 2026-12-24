#pragma once
#include "NavtexSession.h"
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"
namespace NavtexUi {
template<class Canvas> void draw(Canvas& c,const NavtexSession::View& v){
  using namespace NavtexSession;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    c.drawString(v.stage==Stage::Starting?"NAVTEX DECODER STARTING":v.stage==Stage::Closing?"NAVTEX DECODER STOPPING":"NAVTEX DECODER ERROR",160,43);
    c.setTextColor(0xFFFF);c.drawString(v.stage==Stage::Error?v.error:v.stage==Stage::Starting?"Waiting for audio / Wi-Fi":"Restoring receiver and releasing audio",160,78);
    c.setTextColor(0x07FF);c.drawString(v.stage==Stage::Error?"CLICK: RETRY CLOSE":"LONG: EXIT",160,144);return;
  }
  char status[64];
  if(v.header.station)snprintf(status,sizeof(status),"%s  STN %c  %s  %02u",v.synced?"SYNC":"SEARCH",v.header.station,navtex::typeName(v.header.type),static_cast<unsigned>(v.header.serial));
  else snprintf(status,sizeof(status),"%s  SITOR-B  100 Bd",v.synced?"SYNC":v.signal?"SIGNAL":"SEARCH");
  CwPageLayout::draw(c,v.frequency,status,v.text,"WAITING FOR NAVTEX SIGNAL...",v.signal?500:0,500,nullptr,true);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);c.drawString("CLICK: ACTIONS  LONG PRESS: EXIT",160,162);
  if(!v.actions)return;
  if(v.presets){
    // All three reference presets plus direct BACK cancellation.
    const uint8_t n=presetCount(),count=n+1;const char* labels[4]{};
    for(uint8_t i=0;i<n&&i<3;++i){const auto* p=presetAt(i);labels[i]=p?p->label:"";}
    if(n<=3)labels[n]="BACK";
    CwMenuUi::draw(c,"NAVTEX FREQUENCIES",labels,nullptr,count>4?4:count,v.preset,"TURN: SELECT","CLICK: APPLY",v.busy?"TUNING...":v.preset==n?"BACK":v.previewed?"TUNED":"READY");
  }else{
    const char* labels[kActionCount]={"NAVTEX FREQUENCIES","CLEAR TEXT","RESET DECODER","BACK","EXIT NAVTEX"};
    CwMenuUi::draw(c,"NAVTEX ACTIONS",labels,nullptr,kActionCount,v.action,"TURN: SELECT","CLICK: OPEN",v.error&&v.error[0]?v.error:"SITOR-B / CCIR 476",true);
  }
}
}
