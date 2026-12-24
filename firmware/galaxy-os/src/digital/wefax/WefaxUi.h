#pragma once
#include "WefaxSession.h"
#include "../../cw/CwMenuUi.h"
namespace WefaxUi {
template<class Canvas> void draw(Canvas& c,const WefaxSession::View& v){
  using namespace WefaxSession;
  c.fillScreen(0);
  if(v.stage!=Stage::Active){
    c.drawRect(8,8,304,154,0x001F);c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    c.drawString(v.stage==Stage::Starting?"WEFAX DECODER STARTING":v.stage==Stage::Closing?"WEFAX DECODER STOPPING":"WEFAX DECODER ERROR",160,43);
    c.setTextColor(0xFFFF);c.drawString(v.stage==Stage::Error?v.error:v.stage==Stage::Starting?"Waiting for audio / PSRAM":"Restoring receiver and releasing audio",160,78);
    c.setTextColor(0x07FF);c.drawString(v.stage==Stage::Error?"CLICK: RETRY CLOSE":"LONG: EXIT",160,144);return;
  }
  if(v.presets){
    const uint8_t n=presetCount(),count=n+1;
    const char* labels[17]{};
    for(uint8_t i=0;i<n&&i<16;++i){const auto* p=presetAt(i);labels[i]=p?p->label:"";}
    if(n<=16)labels[n]="BACK";
    CwMenuUi::draw(c,"WEFAX FREQUENCIES",labels,nullptr,count>17?17:count,v.preset,"TURN: FREQUENCY","CLICK: APPLY",v.busy?"TUNING...":v.preset==n?"BACK":v.previewed?"TUNED":"READY");
    return;
  }
  if(v.actions){
    const char* labels[kActionCount]={"WEFAX FREQUENCIES","START FROM HERE","STOP RECEIVING","CLEAR IMAGE","SLANT CORRECTION","BACK","EXIT WEFAX"};
    char ppm[16],measured[40];
    snprintf(ppm,sizeof(ppm),"%+d ppm",static_cast<int>(v.status.ppm));
    if(v.status.hasMeasured)snprintf(measured,sizeof(measured),"MEASURED %+d ppm",static_cast<int>(v.status.measured));
    else measured[0]=0;
    const char* values[kActionCount]={nullptr,nullptr,nullptr,nullptr,ppm,nullptr,nullptr};
    CwMenuUi::draw(c,"WEFAX ACTIONS",labels,values,kActionCount,v.action,"TURN: SELECT",v.editing?"TURN: ADJUST":"CLICK: OPEN",v.error&&v.error[0]?v.error:measured);return;
  }
  c.setTextDatum(TL_DATUM);c.setTextColor(0xFFFF);c.setFont(&lgfx::fonts::Orbitron_Light_24);
  char frequency[24];
  const int32_t dialMilliKHz=static_cast<int32_t>(v.frequency)*1000+v.bfo;
  snprintf(frequency,sizeof(frequency),"%ld.%03ld",static_cast<long>(dialMilliKHz/1000),static_cast<long>(abs(dialMilliKHz%1000)));
  const int width=c.drawString(frequency,8,4);
  c.setFont(&lgfx::fonts::Font0);c.setTextColor(CwMenuUi::kCyan);c.drawString("kHz",12+width,16);
  const char* state=v.status.state==wefax::IMAGE?"RECEIVING IMAGE":v.status.state==wefax::PHASING?"PHASING":v.status.state==wefax::START?"START TONE":"WAITING";
  c.setFont(&lgfx::fonts::Font2);
  if(c.textWidth(state)>312-(12+width+24))c.setFont(&lgfx::fonts::Font0);
  c.setTextDatum(TR_DATUM);c.drawString(state,312,10);
  char detail[68];
  snprintf(detail,sizeof(detail),"ROWS %lu  OFFSET %+d Hz  SLANT %+d ppm",static_cast<unsigned long>(v.status.totalRows),static_cast<int>(v.status.offsetHz),static_cast<int>(v.status.ppm));
  c.setFont(&lgfx::fonts::Font0);c.setTextDatum(TL_DATUM);c.setTextColor(CwMenuUi::kMuted);c.drawString(detail,8,34);
  if(v.status.droppedRows){char lost[28];snprintf(lost,sizeof(lost),"MISSED ROWS %lu",static_cast<unsigned long>(v.status.droppedRows));c.setTextDatum(TR_DATUM);c.drawString(lost,312,43);}
  c.drawRect(19,51,kImageWidth+2,kImageHeight+2,CwMenuUi::kBlue);
  uint8_t row[wefax::WIDTH];uint16_t pixels[kImageWidth];
  const uint32_t available=v.status.totalRows-v.status.oldestRow;
  const uint32_t viewRows=available>v.viewOffset?available-v.viewOffset:0;
  const uint16_t shown=static_cast<uint16_t>(viewRows<kImageHeight?viewRows:kImageHeight);
  const uint32_t newest=shown?v.status.totalRows-1-v.viewOffset:0;
  const uint16_t top=kImageHeight-shown;
  for(uint16_t y=0;y<shown;++y){
    const uint32_t number=newest-(shown-1-y);
    if(!v.service||!v.service->copyRow(number,row,sizeof(row)))continue;
    for(uint16_t x=0;x<kImageWidth;++x){
      const uint8_t grey=row[(static_cast<uint32_t>(x)*wefax::WIDTH)/kImageWidth];
      pixels[x]=static_cast<uint16_t>(((grey>>3)<<11)|((grey>>2)<<5)|(grey>>3));
    }
    c.pushImage(20,52+top+y,kImageWidth,1,pixels);
  }
  c.setFont(&lgfx::fonts::Font0);c.setTextDatum(BC_DATUM);c.setTextColor(CwMenuUi::kMuted);
  c.drawString("CLICK: ACTIONS   TURN: SCROLL IMAGE   HOLD: EXIT",160,169);
}
}
