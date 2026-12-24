#pragma once
#include "EiBiOnAir.h"
#include <LovyanGFX.hpp>
#include "../locale/ProgramText.h"
#include "../locale/LocaleFont.h"
namespace EiBiOnAir {
template<class C> void put(C& c,const char* s,int x,int y,uint16_t color=0xffff,bool right=false,const lgfx::IFont* font=&lgfx::fonts::Font0,uint16_t bg=0,int maxWidth=0){
  c.setTextDatum(right?TR_DATUM:TL_DATUM);c.setTextColor(color,bg);GalaxyLocale::Font::drawFit(c,s,x,y,maxWidth>0?maxWidth:(right?x-8:312-x),font);
}
template<class C> void render(C& c,const View& v){
  constexpr uint16_t cyan=0x07ff,blue=0x001f,grey=0x8410,yellow=0xffe0;
  c.fillScreen(0);
  put(c,"EiBi ON AIR",8,5,cyan,false,&lgfx::fonts::Font2);
  char t[128];
  if(v.clockReady)snprintf(t,sizeof(t),"UTC %02u:%02u",v.minute/60,v.minute%60);else strcpy(t,"UTC --:--");
  put(c,t,312,8,0xffff,true);c.drawFastHLine(8,25,304,blue);
  snprintf(t,sizeof(t),GalaxyLocale::ProgramText::EiBiBandLang,bands[v.band].label,v.language[0]?v.language:GalaxyLocale::ProgramText::All);
  put(c,t,9,30,cyan);
  if(!v.available){
    put(c,v.downloading?GalaxyLocale::ProgramText::EiBiDownload:GalaxyLocale::ProgramText::EiBiNoCsv,14,67,yellow,false,&lgfx::fonts::Font2);
    put(c,GalaxyLocale::ProgramText::EiBiSettings,14,92);
  }else if(!v.clockReady){
    put(c,GalaxyLocale::ProgramText::UtcMissing,14,67,yellow,false,&lgfx::fonts::Font2);put(c,GalaxyLocale::ProgramText::SyncTime,14,92);
  }else if(v.error){
    put(c,v.tooLarge?GalaxyLocale::ProgramText::ScheduleLarge:GalaxyLocale::ProgramText::CacheUnavailable,10,67,yellow);put(c,GalaxyLocale::ProgramText::RefreshExit,10,92);
  }else if(!v.rowCount){
    put(c,v.scanning?GalaxyLocale::ProgramText::CheckingSchedule:GalaxyLocale::ProgramText::NoBroadcasts,10,67,yellow);put(c,GalaxyLocale::ProgramText::ClickActions,10,93);
  }else{
    for(uint8_t i=0;i<v.rowCount;++i){
      const int y=43+i*32;const bool sel=i==v.selectedRow;const auto& e=v.rows[i];const uint16_t bg=sel?0x0016:0;
      if(sel){c.fillRoundRect(6,y-2,308,29,3,bg);c.fillRect(6,y-1,3,27,cyan);}
      snprintf(t,sizeof(t),"%u kHz",e.frequencyKHz);put(c,t,13,y,sel?cyan:0xffff,false,&lgfx::fonts::Font0,bg);
      char name[33];memcpy(name,e.name,32);name[32]=0;put(c,name,104,y,0xffff,false,&lgfx::fonts::Font0,bg);
      snprintf(t,sizeof(t),"%.3s  %.3s",e.itu,e.lang);put(c,t,104,y+14,grey,false,&lgfx::fonts::Font0,bg);
      snprintf(t,sizeof(t),"%02d:%02d-%02d:%02d",e.startHour,e.startMinute,e.endHour,e.endMinute);put(c,t,307,y+14,0xffff,true,&lgfx::fonts::Font0,bg);
    }
    snprintf(t,sizeof(t),"%lu / %lu%s",(unsigned long)(v.selected+1),(unsigned long)v.count,v.scanning?"+":"");put(c,t,312,145,cyan,true);
  }
  if(v.tuneFailed)put(c,GalaxyLocale::ProgramText::TuneFailed,8,145,yellow);
  else if(v.scanning)put(c,GalaxyLocale::ProgramText::IndexBuilding,8,145,yellow);
  c.drawFastHLine(8,155,304,blue);put(c,GalaxyLocale::ProgramText::TurnActions,8,158,cyan,false,&lgfx::fonts::Font0,0,205);put(c,GalaxyLocale::ProgramText::HoldBack,312,158,cyan,true,&lgfx::fonts::Font0,0,96);
  if(v.actions){
    const char* labels[]={GalaxyLocale::ProgramText::Tune,GalaxyLocale::ProgramText::BandChange,GalaxyLocale::ProgramText::Language,GalaxyLocale::ProgramText::Refresh,GalaxyLocale::ProgramText::Back,GalaxyLocale::ProgramText::Exit};
    c.fillRoundRect(30,25,260,125,5,0x0000);c.drawRoundRect(30,25,260,125,5,cyan);
    put(c,GalaxyLocale::ProgramText::EiBiActions,40,30,cyan,false,&lgfx::fonts::Font2);
    const int first=constrain(static_cast<int>(v.action)-1,0,3);
    for(int i=0;i<3;++i){
      const int k=first+i,y=54+i*27;if(k==v.action)c.drawRoundRect(38,y-2,244,24,3,cyan);
      put(c,labels[k],48,y+4,0xffff,false,&lgfx::fonts::Font2,0,225);
    }
    put(c,GalaxyLocale::ProgramText::TurnOk,40,138,cyan);
  }
}
}
