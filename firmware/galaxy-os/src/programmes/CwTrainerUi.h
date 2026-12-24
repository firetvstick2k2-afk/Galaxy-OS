#pragma once
#include "CwTrainer.h"
#include <LovyanGFX.hpp>
#include "../locale/ProgramText.h"
#include "../locale/LocaleFont.h"
#include <stdio.h>
namespace CwTrainer {
template<class Canvas> void text(Canvas& c,const char* s,int x,int y,uint16_t color,const lgfx::IFont* font=&lgfx::fonts::Font0,uint16_t bg=0){
  c.setTextDatum(TL_DATUM);c.setTextColor(color,bg);GalaxyLocale::Font::drawFit(c,s,x,y,306-x,font);
}
template<class Canvas> void draw(Canvas& c,const View& v,const char* ip){
  constexpr uint16_t cyan=0x07ff,blue=0x001f,grey=0x9cf3,green=0x07e0,yellow=0xffe0;
  c.fillScreen(0);c.drawRoundRect(7,7,306,156,7,cyan);c.drawFastHLine(16,35,288,blue);
  text(c,GalaxyLocale::ProgramText::CwTrainer,17,13,cyan,&lgfx::fonts::Font2);
  text(c,GalaxyLocale::ProgramText::LocalTraining,17,43,grey);
  const uint16_t bg=v.connected?0x0320:0x2104;
  c.fillRoundRect(17,58,286,30,4,bg);
  text(c,v.connected?GalaxyLocale::ProgramText::WebConnected:v.networkAvailable?GalaxyLocale::ProgramText::OpenWeb:GalaxyLocale::ProgramText::WifiFirst,26,69,v.connected?green:yellow,&lgfx::fonts::Font0,bg);
  if(v.networkAvailable&&ip&&*ip){
    char url[48];snprintf(url,sizeof(url),"http://%s/morse",ip);
    text(c,url,17,98,cyan,&lgfx::fonts::Font2);
    char key[48];snprintf(key,sizeof(key),GalaxyLocale::ProgramText::Code,v.key);
    text(c,key,17,119,grey,&lgfx::fonts::Font2);
  }else text(c,GalaxyLocale::ProgramText::SettingsWifi,17,103,grey);
  if(v.backSelected){
    c.fillRoundRect(17,140,286,17,3,blue);
    text(c,GalaxyLocale::ProgramText::BackExit,24,145,0xffff,&lgfx::fonts::Font0,blue);
  }else text(c,GalaxyLocale::ProgramText::MorseHint,17,145,cyan);
}
}
