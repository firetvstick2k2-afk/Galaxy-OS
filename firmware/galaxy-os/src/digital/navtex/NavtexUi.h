#pragma once
#include "NavtexSession.h"
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"
namespace NavtexUi {
template<class Canvas> void fitHeaderText(Canvas& c,const char* text,int x,int y,int width){
  if(width<=0||!text)return;
  char buf[64];snprintf(buf,sizeof(buf),"%s",text);
  c.setFont(&lgfx::fonts::Font2);
  if(c.textWidth(buf)>width)c.setFont(&lgfx::fonts::Font0);
  bool shortened=false;size_t len=strlen(buf);
  while(len&&c.textWidth(buf)>width){buf[--len]=0;shortened=true;}
  if(shortened&&len>=3){buf[len-3]='.';buf[len-2]='.';buf[len-1]='.';}
  if(len&&c.textWidth(buf)<=width){c.setTextDatum(TL_DATUM);c.drawString(buf,x,y);}
}
template<class Canvas> void drawHeader(Canvas& c,const NavtexSession::View& v){
  constexpr uint16_t bg=0x0000,cyan=0x07FF;
  char frequency[24],counter[16],top[32],bottom[64];
  snprintf(frequency,sizeof(frequency),"%lu.%03lu",static_cast<unsigned long>(v.frequency/1000),static_cast<unsigned long>(v.frequency%1000));
  c.setTextColor(0xFFFF,bg);c.setTextDatum(TL_DATUM);
  const int fw=c.drawString(frequency,8,5,&lgfx::fonts::Orbitron_Light_24);
  c.setTextColor(cyan,bg);c.setFont(&lgfx::fonts::Font0);c.setTextDatum(TL_DATUM);
  const int unitX=8+fw+4;const int unitW=c.textWidth("kHz");c.drawString("kHz",unitX,15);
  const int left=unitX+unitW+7;
  snprintf(counter,sizeof(counter),"TXT %03u",static_cast<unsigned>(v.text?strlen(v.text):0));
  c.setFont(&lgfx::fonts::Font2);
  if(311-c.textWidth(counter)-left<46)c.setFont(&lgfx::fonts::Font0);
  const int counterLeft=311-c.textWidth(counter);
  c.setTextDatum(TR_DATUM);c.drawString(counter,311,1);
  const char* state=v.synced?"SYNC ":v.signal?"SIGNAL ":"";
  if(v.header.station){
    snprintf(top,sizeof(top),"%sSTN %c",state,v.header.station);
    snprintf(bottom,sizeof(bottom),"%c%02u %s",v.header.type,static_cast<unsigned>(v.header.serial),navtex::typeName(v.header.type));
  }else{
    snprintf(top,sizeof(top),"%sSITOR-B",state);snprintf(bottom,sizeof(bottom),"100 Bd");
  }
  fitHeaderText(c,top,left,1,counterLeft-left-6);
  fitHeaderText(c,bottom,left,17,311-left);
}
template<class Canvas> void draw(Canvas& c,const NavtexSession::View& v){
  using namespace NavtexSession;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    c.drawString(v.stage==Stage::Starting?"NAVTEX DECODER STARTING":v.stage==Stage::Closing?"NAVTEX DECODER STOPPING":"NAVTEX DECODER ERROR",160,43);
    c.setTextColor(0xFFFF);c.drawString(v.stage==Stage::Error?v.error:v.stage==Stage::Starting?"Waiting for audio / Wi-Fi":"Restoring receiver and releasing audio",160,78);
    c.setTextColor(0x07FF);c.drawString(v.stage==Stage::Error?"CLICK: RETRY CLOSE":"LONG: EXIT",160,144);return;
  }
  CwPageLayout::draw(c,v.frequency,"",v.text,"WAITING FOR NAVTEX SIGNAL...",v.signal?500:0,500,nullptr,true,false);
  drawHeader(c,v);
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
