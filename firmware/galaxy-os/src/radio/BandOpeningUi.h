#pragma once
#include "BandOpeningService.h"
#include <LovyanGFX.hpp>
#include "../locale/ProgramText.h"
#include "../locale/LocaleFont.h"

namespace BandOpeningUi {
using Status=BandOpeningService::Status;
inline uint16_t color(Status s) {
  switch(s) {
    case Status::Good: return 0x07e0;
    case Status::Fair: return 0xffe0;
    case Status::Poor: return 0xf800;
    default: return 0x8410;
  }
}
inline const char* shortText(Status s) {
  switch(s){case Status::Poor:return GalaxyLocale::ProgramText::Weak;case Status::Fair:return GalaxyLocale::ProgramText::Fair;case Status::Good:return GalaxyLocale::ProgramText::Good;default:return "--";}
}
template<class C> void put(C& c,const char* s,int x,int y,uint16_t col=0xffff,bool right=false,const lgfx::IFont* font=&lgfx::fonts::Font0,int maxWidth=0) {
  c.setTextDatum(right?TR_DATUM:TL_DATUM);c.setTextColor(col,0);GalaxyLocale::Font::drawFit(c,s,x,y,maxWidth>0?maxWidth:(right?x-8:312-x),font);
}
template<class C> void draw(C& c,const BandOpeningService::Snapshot& snap,uint8_t page) {
  constexpr uint16_t cyan=0x07ff,blue=0x001f,grey=0x8410,yellow=0xffe0;
  c.fillScreen(0);
  c.drawRoundRect(3,3,314,164,5,blue);
  put(c,GalaxyLocale::ProgramText::HfMonitor,10,7,cyan,false,&lgfx::fonts::Font2);
  char t[96];
  if(page>=BandOpeningService::kPageCount)page=0;
  snprintf(t,sizeof(t),"%u / %u",page+1,BandOpeningService::kPageCount);
  put(c,t,310,10,cyan,true);
  c.drawFastHLine(8,27,304,blue);
  const uint8_t first=page*BandOpeningService::kBandsPerPage;
  for(uint8_t slot=0;slot<BandOpeningService::kBandsPerPage;++slot){
    const uint8_t index=first+slot;
    if(index>=BandOpeningService::kBandCount)break;
    const auto& band=BandOpeningService::band(index);
    const auto row=snap.rows[index];
    const int y=32+slot*54;
    Status overall=row.day;
    if(overall==Status::Unknown)overall=row.night;
    else if(row.night!=Status::Unknown&&static_cast<uint8_t>(row.night)<static_cast<uint8_t>(overall))overall=row.night;
    c.fillCircle(23,y+15,11,color(overall));
    c.drawCircle(23,y+15,12,0xffff);
    put(c,band.name,43,y,0xffff,false,&lgfx::fonts::Font2,177);
    const char* type=strcmp(band.type,"AFU")==0?GalaxyLocale::ProgramText::AmateurBand:strcmp(band.type,"DX-AKT")==0?GalaxyLocale::ProgramText::DxActivity:band.type;
    put(c,type,310,y+2,cyan,true,&lgfx::fonts::Font0,86);
    if(band.minimumKHz>=1000)
      snprintf(t,sizeof(t),"%.3f - %.3f MHz",band.minimumKHz/1000.f,band.maximumKHz/1000.f);
    else snprintf(t,sizeof(t),"%lu - %lu kHz",(unsigned long)band.minimumKHz,(unsigned long)band.maximumKHz);
    put(c,t,43,y+19,grey);
    if(index<=3||index>=26) {
      put(c,GalaxyLocale::ProgramText::Activity,43,y+34,cyan,false,&lgfx::fonts::Font0,75);
      put(c,shortText(overall),120,y+34,color(overall),false,&lgfx::fonts::Font0,88);
      const uint32_t rowStamp=index<=3?snap.wsprUpdatedAtMs:index==27?snap.vhf70cmUpdatedAtMs:snap.vhf2mUpdatedAtMs;
      if(rowStamp) {
        const uint32_t rowAge=(millis()-rowStamp)/60000;
        snprintf(t,sizeof(t),"%lu min%s",(unsigned long)rowAge,rowAge>=15?GalaxyLocale::ProgramText::Old:"");
        put(c,t,310,y+34,rowAge>=15?yellow:grey,true);
      }
    } else {
      put(c,GalaxyLocale::ProgramText::Day,43,y+34,cyan,false,&lgfx::fonts::Font0,34);put(c,shortText(row.day),79,y+34,color(row.day),false,&lgfx::fonts::Font0,86);
      put(c,GalaxyLocale::ProgramText::Night,170,y+34,cyan,false,&lgfx::fonts::Font0,45);put(c,shortText(row.night),217,y+34,color(row.night));
    }
    c.drawFastHLine(43,y+49,267,0x2104);
  }
  const bool wspr=first<=3, vhf=first>=26;
  if(wspr)snprintf(t,sizeof(t),"%s",GalaxyLocale::ProgramText::WsprEurope);
  else if(vhf)snprintf(t,sizeof(t),"%s",GalaxyLocale::ProgramText::SkedsActivity);
  else if(!snap.valid)snprintf(t,sizeof(t),"%s",GalaxyLocale::ProgramText::MapNoData);
  else snprintf(t,sizeof(t),"%.22s%s",snap.sourceUpdated,snap.stale?GalaxyLocale::ProgramText::Old:"");
  put(c,t,9,142,(snap.stale&&!wspr&&!vhf)?yellow:grey,false,&lgfx::fonts::Font0,204);
  const char* state=snap.waitingForWifi?GalaxyLocale::ProgramText::WifiMissing:snap.fetching?GalaxyLocale::ProgramText::Loading:(wspr?snap.wsprFailed:vhf?snap.vhfFailed:snap.hfFailed)?GalaxyLocale::ProgramText::Error:"";
  put(c,state,310,142,yellow,true,&lgfx::fonts::Font0,96);
  put(c,GalaxyLocale::ProgramText::PageUpdate,9,154,cyan,false,&lgfx::fonts::Font0,204);
  put(c,GalaxyLocale::ProgramText::HoldBack,310,154,cyan,true,&lgfx::fonts::Font0,96);
}
}
