#pragma once
#include "VfoService.h"
#include "DualRxService.h"
#include <LovyanGFX.hpp>
namespace ManualTuningUi {
constexpr uint16_t cyan=0x07ff,blue=0x001f,grey=0x9cf3,white=0xffff,red=0xf800,dark=0x0841;
template<class Canvas> void text(Canvas& c,const char* s,int x,int y,uint16_t color,const lgfx::IFont* font=&lgfx::fonts::Font0,uint16_t bg=0){
  c.setTextDatum(TL_DATUM);c.setTextColor(color,bg);c.setFont(font);c.drawString(s,x,y);
}
template<class Canvas> void frame(Canvas& c,const char* title){
  c.fillScreen(0);c.drawRoundRect(6,4,308,162,5,cyan);c.drawFastHLine(14,32,292,blue);
  text(c,title,15,12,cyan,&lgfx::fonts::Font2);
}
inline const char* modeName(RadioModulation m){
  return m==RadioModulation::FM?"FM":m==RadioModulation::AM?"AM":m==RadioModulation::USB?"USB":"LSB";
}
inline void freq(char* out,size_t n,uint32_t kHz,bool fm){
  if(fm)snprintf(out,n,"%lu.%03lu MHz",static_cast<unsigned long>(kHz/1000),static_cast<unsigned long>(kHz%1000));
  else snprintf(out,n,"%lu kHz",static_cast<unsigned long>(kHz));
}
template<class Canvas> void drawVfo(Canvas& c,const VfoAB::View& v){
  frame(c,"VFO A/B");
  char textBuffer[48],f[24];
  freq(f,sizeof(f),v.a.frequency,v.a.mode==0);snprintf(textBuffer,sizeof(textBuffer),"A  %s",f);text(c,textBuffer,17,45,v.active==0?cyan:white,&lgfx::fonts::Font2);
  freq(f,sizeof(f),v.b.frequency,v.b.mode==0);snprintf(textBuffer,sizeof(textBuffer),"B  %s",f);text(c,textBuffer,17,70,v.active==1?cyan:white,&lgfx::fonts::Font2);
  using Status=VfoAB::Status;
  const char* status=v.status==Status::Switching?"WECHSEL AKTIV":v.status==Status::Rollback?"STELLE EMPFANG WIEDER HER":
    v.status==Status::RestoreError?"RESTORE FEHLER":v.status==Status::Error?"WECHSEL FEHLER":"VFO BEREIT";
  // Compact text avoids overflow and does not change any radio layout.
  text(c,status,17,108,v.status==Status::Error||v.status==Status::RestoreError?red:cyan,&lgfx::fonts::Font0);
  text(c,v.status==Status::RestoreError?"KLICK: RESTORE WIEDERHOLEN":"BACK / KLICK: OK",17,145,cyan);
}
template<class Canvas> void drawDual(Canvas& c,const DualRx::View& v){
  using Stage=DualRx::Stage;
  if(v.stage==Stage::InputA||v.stage==Stage::InputB){
    frame(c,v.stage==Stage::InputA?"DUAL RX: A":"DUAL RX: B");
    const bool a=v.stage==Stage::InputA;
    char field[35];if(v.input.text[0])snprintf(field,sizeof(field),"%s %s",v.input.text,v.fm?"MHz":"kHz");
    else freq(field,sizeof(field),v.freq[a?0:1],v.fm);
    c.drawRoundRect(14,36,292,23,3,v.input.error?red:blue);
    text(c,field,20,40,v.input.error?red:cyan,&lgfx::fonts::Font2);
    for(int k=0;k<16;++k){if(k==14)continue;const int x=14+(k%4)*73,y=62+(k/4)*21;
      const bool selected=v.input.index==k;
      c.fillRoundRect(x,y,68,19,3,selected?cyan:dark);c.drawRoundRect(x,y,68,19,3,blue);
      c.setFont(&lgfx::fonts::Font2);c.setTextDatum(MC_DATUM);c.setTextColor(selected?0:cyan);
      c.drawString(k==13?(a?"MODE":modeName(v.mode)):FrequencyDigits::keys[k],x+34,y+10);
    }
    char hint[48];if(v.input.error)snprintf(hint,sizeof(hint),"FREQUENZ/ABSTAND FEHLER");else snprintf(hint,sizeof(hint),"GEMEINSAMER MODUS: %s",modeName(v.mode));
    text(c,hint,14,151,v.input.error?red:cyan);return;
  }
  frame(c,"DUAL RX");
  char f[24],line[56];
  if(v.stage==Stage::Error||v.stage==Stage::RestoreError){
    text(c,v.stage==Stage::RestoreError?"RESTORE FEHLER":"START FEHLER",17,57,red,&lgfx::fonts::Font2);
    text(c,v.stage==Stage::RestoreError?"KLICK: RESTORE WIEDERHOLEN":"BACK / KLICK: OK",17,140,cyan);return;
  }
  if(v.stage==Stage::Configuring||v.stage==Stage::Restoring){
    text(c,v.stage==Stage::Configuring?"MODUS WIRD EINGESTELLT":"STELLE EMPFANG WIEDER HER",17,52,cyan,&lgfx::fonts::Font2);
    text(c,"LANG: BACK",17,145,cyan);return;
  }
  for(uint8_t n=0;n<2;++n){
    const int y=38+42*n;freq(f,sizeof(f),v.freq[n],v.fm);
    bool selected=v.stage==Stage::Monitoring&&v.current==n;
    c.drawRoundRect(13,y,294,39,4,selected?cyan:blue);
    snprintf(line,sizeof(line),"%c  %s  %s",n?'B':'A',f,modeName(v.mode));
    text(c,line,20,y+4,selected?cyan:white,&lgfx::fonts::Font2);
    if(v.valid[n])snprintf(line,sizeof(line),"RSSI %d dBuV  SNR %d dB",v.rssi[n],v.snr[n]);
    else snprintf(line,sizeof(line),"RSSI --   SNR --");
    text(c,line,20,y+23,grey);
  }
  if(v.stage==Stage::Start){
    c.fillRoundRect(v.startSelected?166:14,129,140,22,3,cyan);
    text(c,"BACK",23,135,v.startSelected?cyan:0,&lgfx::fonts::Font0,v.startSelected?0:cyan);
    text(c,"START",175,135,v.startSelected?0:cyan,&lgfx::fonts::Font0,v.startSelected?cyan:0);
  }else text(c,v.hold?"SIGNAL HALTEN | KLICK: BACK":"A/B WECHSEL | KLICK: BACK",14,135,cyan,&lgfx::fonts::Font2);
  text(c,v.busy?"RADIO BELEGT - START ERNEUT":"1 TUNER | 560 ms MESSUNG",14,154,v.busy?red:grey);
}
}
