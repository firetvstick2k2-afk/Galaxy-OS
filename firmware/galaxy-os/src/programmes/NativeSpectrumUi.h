#pragma once
#include "NativeSpectrumService.h"
#include "ManualTuningUi.h"
#include <LovyanGFX.hpp>
namespace NativeSpectrumUi {
using ManualTuningUi::text;using ManualTuningUi::modeName;
using ManualTuningUi::cyan;using ManualTuningUi::blue;using ManualTuningUi::white;
using ManualTuningUi::red;using ManualTuningUi::dark;
constexpr uint16_t panel=0x0008,grid=0x000F,green=0x07E0,muted=0x4208;
template<class C>void center(C& c,const char* s,int x,int y,uint16_t color,const lgfx::IFont* font=&lgfx::fonts::FreeSansBold9pt7b,uint16_t bg=0){
  c.setTextDatum(TC_DATUM);c.setTextColor(color,bg);GalaxyLocale::Font::drawFit(c,s,x,y,300,font);
}
inline void frequency(char* out,size_t n,uint32_t kHz,bool fm,bool unit=true){
  if(fm)snprintf(out,n,"%lu.%02lu%s",static_cast<unsigned long>(kHz/1000),static_cast<unsigned long>((kHz%1000)/10),unit?" MHz":"");
  else snprintf(out,n,"%lu%s",static_cast<unsigned long>(kHz),unit?" kHz":"");
}
template<class Canvas> void draw(Canvas& c,const NativeSpectrum::View& v){
  using namespace NativeSpectrum;
  const char* title=v.vhf?GalaxyLocale::ProgramText::VhfSpectrum:GalaxyLocale::ProgramText::AllSpectrum;
  c.fillScreen(0);
  if(v.stage==Stage::InputStart||v.stage==Stage::InputEnd){
    c.fillRoundRect(6,2,308,166,4,0);c.drawRoundRect(6,2,308,166,4,blue);c.drawRoundRect(7,3,306,164,3,blue);
    center(c,v.stage==Stage::InputStart?(v.vhf?GalaxyLocale::ProgramText::StartFreq:GalaxyLocale::ProgramText::AllStart):(v.vhf?GalaxyLocale::ProgramText::EndFreq:GalaxyLocale::ProgramText::AllEnd),160,5,cyan);
    char field[38];if(v.input.text[0])snprintf(field,sizeof(field),"%s %s",v.input.text,v.vhf?"MHz":"kHz");
    else frequency(field,sizeof(field),v.stage==Stage::InputStart?v.first:v.last,v.vhf);
    c.drawRoundRect(14,28,210,23,2,v.input.error?red:blue);
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);c.setTextDatum(MC_DATUM);c.setTextColor(v.input.error?red:cyan);
    c.drawString(field,119,39);
    const bool modeSelected=!v.vhf&&v.input.index==16;
    c.fillRoundRect(230,28,76,23,2,modeSelected?cyan:dark);c.drawRoundRect(230,28,76,23,2,modeSelected?white:blue);
    c.setTextColor(modeSelected?0:cyan);c.drawString(modeName(v.mode),268,39);
    for(int k=0;k<16;++k){
      if(k==14)continue;const int x=14+(k%4)*73,y=53+(k/4)*23;
      const bool selected=v.input.index==k;
      c.fillRoundRect(x,y,68,21,3,selected?cyan:dark);c.drawRoundRect(x,y,68,21,3,selected?white:blue);
      if(!selected)c.drawRoundRect(x+1,y+1,66,19,2,blue);
      c.setFont(&lgfx::fonts::FreeSansBold9pt7b);c.setTextDatum(MC_DATUM);c.setTextColor(selected?0:cyan);
      GalaxyLocale::Font::drawFit(c,k==13?(v.vhf?"MHz":GalaxyLocale::ProgramText::Step):k==15?GalaxyLocale::ProgramText::Close:FrequencyDigits::keys[k],x+34,y+10,62,&lgfx::fonts::FreeSansBold9pt7b);
    }
    char hint[96];
    if(v.busy)snprintf(hint,sizeof(hint),"%s",GalaxyLocale::ProgramText::RadioBusyOk);
    else if(v.input.error)snprintf(hint,sizeof(hint),"%s",v.vhf?GalaxyLocale::ProgramText::VhfBounds:GalaxyLocale::ProgramText::HfBounds);
    else snprintf(hint,sizeof(hint),GalaxyLocale::ProgramText::StepKhz,v.step);
    center(c,hint,160,151,v.input.error||v.busy?red:cyan,&lgfx::fonts::Font0);return;
  }
  c.fillRoundRect(3,3,314,164,5,panel);c.drawRoundRect(3,3,314,164,5,blue);
  center(c,title,160,7,cyan,&lgfx::fonts::FreeSansBold9pt7b,panel);
  if(v.stage==Stage::Error||v.stage==Stage::RestoreError){
    center(c,v.stage==Stage::RestoreError?GalaxyLocale::ProgramText::RestoreError:GalaxyLocale::ProgramText::NoMeasure,160,56,red,&lgfx::fonts::Font2,panel);
    center(c,v.stage==Stage::RestoreError?GalaxyLocale::ProgramText::RetryRestore:GalaxyLocale::ProgramText::BackClick,160,140,cyan,&lgfx::fonts::Font0,panel);return;
  }
  if(v.stage==Stage::Configuring||v.stage==Stage::Sweeping||v.stage==Stage::RestoringExit||
     v.stage==Stage::RestoringGraph||v.stage==Stage::Accepting){
    const char* state=v.stage==Stage::Configuring?GalaxyLocale::ProgramText::SettingRx:v.stage==Stage::Sweeping?GalaxyLocale::ProgramText::MeasureSpectrum:
      v.stage==Stage::Accepting?GalaxyLocale::ProgramText::AcceptFreq:GalaxyLocale::ProgramText::Restoring;
    center(c,state,160,30,cyan,&lgfx::fonts::Font2,panel);
    char a[24],b[24],range[56];
    frequency(a,sizeof(a),v.plan.first,v.vhf,false);frequency(b,sizeof(b),v.plan.last,v.vhf);
    snprintf(range,sizeof(range),"%s - %s",a,b);
    center(c,range,160,59,green,&lgfx::fonts::FreeSansBold9pt7b,panel);
    char progress[80];snprintf(progress,sizeof(progress),GalaxyLocale::ProgramText::PointProgress,v.count,v.plan.count,modeName(v.mode));
    center(c,progress,160,87,white,&lgfx::fonts::Font2,panel);
    c.drawRoundRect(30,110,260,11,3,blue);
    if(v.plan.count&&v.count)c.fillRoundRect(32,112,256L*v.count/v.plan.count,7,3,cyan);
    center(c,v.stage==Stage::Sweeping?GalaxyLocale::ProgramText::PartialHint:GalaxyLocale::ProgramText::LongBack,160,146,cyan,&lgfx::fonts::Font0,panel);return;
  }
  // A peak preview changes only the receiver, not the page. Keep measured
  // points and the newly selected cursor visible during the staged tune.
  if((v.stage!=Stage::Graph&&v.stage!=Stage::Previewing)||!v.points||!v.count)return;
  char label[96],f[24];frequency(f,sizeof(f),v.plan.frequency(v.selected),v.vhf);
  if(v.vhf)snprintf(label,sizeof(label),"%s",f);else snprintf(label,sizeof(label),GalaxyLocale::ProgramText::FreqStep,f,modeName(v.mode),v.step);
  center(c,label,160,25,green,&lgfx::fonts::FreeSansBold9pt7b,panel);
  const int x0=12,y0=v.vhf?48:43,w=296,h=v.vhf?91:86;
  c.drawRect(x0,y0,w,h,blue);
  if(v.vhf){
    for(int i=1;i<5;++i){const int y=y0+h*i/5;for(int x=x0+2;x<x0+w;x+=5)c.drawPixel(x,y,grid);}
    for(int i=1;i<10;++i){const int x=x0+w*i/10;for(int y=y0+2;y<y0+h;y+=5)c.drawPixel(x,y,grid);}
  }
  uint8_t low=kMissing,high=0;
  for(uint16_t j=0;j<v.count;++j)if(v.points[j].rssi!=kMissing){
    if(v.points[j].rssi<low)low=v.points[j].rssi;if(v.points[j].rssi>high)high=v.points[j].rssi;
  }
  if(low!=kMissing){
    const int spread=high>low?high-low:1;bool previous=false;int px=0,py=0;
    auto xOf=[&](uint16_t j){return x0+1+(v.count>1?static_cast<long>(j)*(w-3)/(v.count-1):w/2);};
    auto yOf=[&](uint8_t a){return y0+h-2-(static_cast<int>(a)-low)*(h-5)/spread;};
    for(uint16_t j=0;j<v.count;++j){
      const auto a=v.points[j].rssi;
      if(a==kMissing){previous=false;continue;}
      const int x=xOf(j),y=yOf(a);
      if(previous)c.drawLine(px,py,x,y,cyan);else c.drawPixel(x,y,cyan);
      if(!v.vhf&&j==v.selected)c.fillCircle(x,constrain(y,y0+3,y0+h-4),3,red);
      px=x;py=y;previous=true;
    }
    if(v.vhf){
      const int threshold=low+(high-low)*12/100;
      for(uint16_t j=1;j+1<v.count;++j){
        const auto a=v.points[j].rssi,prev=v.points[j-1].rssi,next=v.points[j+1].rssi;
        if(a!=kMissing&&prev!=kMissing&&next!=kMissing&&a>=threshold&&a>=prev&&a>next){
          const int x=xOf(j),y=yOf(a);
          c.drawFastVLine(x,y,max(3,y0+h-2-y),cyan);
          c.fillCircle(x,constrain(y,y0+3,y0+h-4),3,red);
        }
      }
      const int x=xOf(v.selected);
      c.drawLine(x,y0+1,x,y0+h-1,green);c.fillTriangle(x-4,y0-1,x+4,y0-1,x,y0+5,green);
    }
  }else center(c,GalaxyLocale::ProgramText::NoMeasurements,160,83,muted,&lgfx::fonts::Font2,panel);
  if(v.vhf){
    char a[20],b[24],footer[128];frequency(a,sizeof(a),v.plan.first,true,false);frequency(b,sizeof(b),v.plan.frequency(v.count-1),true);
    c.setFont(&lgfx::fonts::Font0);c.setTextColor(white,panel);c.setTextDatum(TL_DATUM);c.drawString(a,x0,143);
    c.setTextDatum(TR_DATUM);c.drawString(b,x0+w,143);
    snprintf(footer,sizeof(footer),GalaxyLocale::ProgramText::SpectrumFooter,v.count,v.partial?GalaxyLocale::ProgramText::PartialScan:GalaxyLocale::ProgramText::TurnPeak);
    c.setTextDatum(BC_DATUM);c.setTextColor(muted,panel);GalaxyLocale::Font::drawFit(c,footer,160,162,296,&lgfx::fonts::Font0);
  }else{
    text(c,GalaxyLocale::ProgramText::PeakOk,12,136,cyan,&lgfx::fonts::Font0,panel);
    text(c,v.partial?GalaxyLocale::ProgramText::PartialBack:GalaxyLocale::ProgramText::MaxWidth,12,150,cyan,&lgfx::fonts::Font0,panel);
  }
  c.setTextDatum(TL_DATUM);
}
}
