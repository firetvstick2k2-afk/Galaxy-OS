#pragma once
#include "NativeSpectrumService.h"
#include "ManualTuningUi.h"
#include <LovyanGFX.hpp>
namespace NativeSpectrumUi {
using ManualTuningUi::text;using ManualTuningUi::freq;using ManualTuningUi::modeName;
using ManualTuningUi::cyan;using ManualTuningUi::blue;using ManualTuningUi::grey;using ManualTuningUi::white;
using ManualTuningUi::red;using ManualTuningUi::dark;
template<class Canvas> void draw(Canvas& c,const NativeSpectrum::View& v){
  using namespace NativeSpectrum;
  const char* title=v.vhf?"VHF SPEKTRUM":"ALL BAND SPEKTRUM";
  if(v.stage==Stage::InputStart||v.stage==Stage::InputEnd){
    ManualTuningUi::frame(c,v.stage==Stage::InputStart?(v.vhf?"VHF: START (MHz)":"ALL BAND: START (kHz)"):(v.vhf?"VHF: ENDE (MHz)":"ALL BAND: ENDE (kHz)"));
    char field[38];if(v.input.text[0])snprintf(field,sizeof(field),"%s %s",v.input.text,v.vhf?"MHz":"kHz");
    else freq(field,sizeof(field),v.stage==Stage::InputStart?v.first:v.last,v.vhf);
    c.drawRoundRect(14,36,v.vhf?292:211,23,3,v.input.error?red:blue);
    text(c,field,20,40,v.input.error?red:cyan,&lgfx::fonts::Font2);
    if(!v.vhf){
      const bool selected=v.input.index==16;
      c.fillRoundRect(230,36,76,23,3,selected?cyan:dark);c.drawRoundRect(230,36,76,23,3,blue);
      text(c,modeName(v.mode),240,40,selected?0:cyan,&lgfx::fonts::Font2,selected?cyan:dark);
    }
    for(int k=0;k<16;++k){
      if(k==14)continue;const int x=14+(k%4)*73,y=62+(k/4)*21;
      const bool selected=v.input.index==k;
      c.fillRoundRect(x,y,68,19,3,selected?cyan:dark);c.drawRoundRect(x,y,68,19,3,blue);
      c.setFont(&lgfx::fonts::Font2);c.setTextDatum(MC_DATUM);c.setTextColor(selected?0:cyan);
      c.drawString(k==13?(v.vhf?"MHz":"STEP"):FrequencyDigits::keys[k],x+34,y+10);
    }
    char hint[48];
    if(v.busy)snprintf(hint,sizeof(hint),"RADIO BELEGT - OK ERNEUT");
    else if(v.input.error)snprintf(hint,sizeof(hint),v.vhf?"BEREICH / 100 kHz / MAX 201":"BEREICH / MAX 1000 kHz / STEP");
    else snprintf(hint,sizeof(hint),"STEP: %u kHz  MAX 201 PUNKTE",v.step);
    text(c,hint,14,151,v.input.error||v.busy?red:cyan);return;
  }
  ManualTuningUi::frame(c,title);
  if(v.stage==Stage::Error||v.stage==Stage::RestoreError){
    text(c,v.stage==Stage::RestoreError?"RESTORE FEHLER":"MESSUNG NICHT MOEGLICH",17,56,red,&lgfx::fonts::Font2);
    text(c,v.stage==Stage::RestoreError?"KLICK: RESTORE WIEDERHOLEN":"BACK / KLICK: OK",17,140,cyan);return;
  }
  if(v.stage==Stage::Configuring||v.stage==Stage::Sweeping||v.stage==Stage::RestoringExit||
     v.stage==Stage::RestoringGraph||v.stage==Stage::Accepting||v.stage==Stage::Previewing){
    const char* state=v.stage==Stage::Configuring?"EMPFANG WIRD EINGESTELLT":v.stage==Stage::Sweeping?"SPEKTRUM MESSEN":
      v.stage==Stage::Previewing?"FREQUENZ-VORSCHAU":v.stage==Stage::Accepting?"FREQUENZ UEBERNEHMEN":"STELLE EMPFANG WIEDER HER";
    text(c,state,17,48,cyan,&lgfx::fonts::Font2);
    char progress[45];snprintf(progress,sizeof(progress),"%u / %u PUNKTE | %s",v.count,v.plan.count,modeName(v.mode));
    text(c,progress,17,79,white,&lgfx::fonts::Font2);
    c.drawRoundRect(17,103,286,13,3,blue);
    if(v.plan.count&&v.count)c.fillRoundRect(19,105,282L*v.count/v.plan.count,9,3,cyan);
    text(c,v.stage==Stage::Sweeping?"KLICK: TEILERGEBNIS | LANG: BACK":"LANG: BACK",17,139,cyan);return;
  }
  if(v.stage!=Stage::Graph||!v.points||!v.count)return;
  char label[56],f[24];freq(f,sizeof(f),v.plan.frequency(v.selected),v.vhf);
  const auto point=v.points[v.selected];
  snprintf(label,sizeof(label),"%s %s  RSSI %u",f,modeName(v.mode),point.rssi);
  text(c,label,14,36,cyan,&lgfx::fonts::Font2);
  constexpr int x0=12,y0=57,w=296,h=76;
  c.drawRect(x0,y0,w,h,blue);
  uint8_t low=kMissing,high=0;
  for(uint16_t j=0;j<v.count;++j)if(v.points[j].rssi!=kMissing){
    if(v.points[j].rssi<low)low=v.points[j].rssi;if(v.points[j].rssi>high)high=v.points[j].rssi;
  }
  if(low!=kMissing){
    const int spread=high>low?high-low:1;bool previous=false;int px=0,py=0;
    for(uint16_t j=0;j<v.count;++j){
      const auto a=v.points[j].rssi;
      if(a==kMissing){previous=false;continue;}
      const int x=x0+1+(v.count>1?static_cast<long>(j)*(w-3)/(v.count-1):w/2);
      const int y=y0+h-2-(static_cast<int>(a)-low)*(h-4)/spread;
      if(previous)c.drawLine(px,py,x,y,cyan);else c.drawPixel(x,y,cyan);
      if(j==v.selected)c.fillCircle(x,y,3,red);
      px=x;py=y;previous=true;
    }
  }
  char info[57];
  if(point.snr!=kMissing)snprintf(info,sizeof(info),"SNR %u dB  STEP %u kHz  %u/%u",point.snr,v.step,v.count,v.plan.count);
  else snprintf(info,sizeof(info),"SNR --  STEP %u kHz  %u/%u",v.step,v.count,v.plan.count);
  text(c,info,14,136,grey);
  text(c,v.partial?"TEILERGEBNIS | PEAK / OK / BACK":"DREHEN: PEAK | KLICK: OK | LANG: BACK",14,151,cyan);
}
}
