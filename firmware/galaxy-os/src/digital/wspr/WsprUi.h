#pragma once
#include "WsprSession.h"
#include "../../cw/CwMenuUi.h"

namespace WsprUi {
inline void utcTime(char* out,size_t n,int64_t utc){
  if(utc<=0){snprintf(out,n,"--:-- UTC");return;}
  const unsigned minutes=static_cast<unsigned>((utc/60)%1440);
  snprintf(out,n,"%02u:%02u UTC",minutes/60,minutes%60);
}
template<class Canvas> void draw(Canvas& c,const WsprSession::View& v){
  using namespace WsprSession;
  using namespace GalaxyLocale::DecoderText;
  auto line=[&](const char* text,int y,uint16_t color){
    c.setTextColor(color);c.setTextDatum(MC_DATUM);
    GalaxyLocale::Font::drawFit(c,text,160,y,300,&lgfx::fonts::Font2);
  };
  auto small=[&](const char* text,int y,uint16_t color){
    c.setTextColor(color);c.setTextDatum(MC_DATUM);
    GalaxyLocale::Font::drawFit(c,text,160,y,300,&lgfx::fonts::Font0);
  };
  c.fillScreen(0);c.drawRect(6,5,308,160,0x001F);
  if(v.stage!=Stage::Active){
    char title[80];
    snprintf(title,sizeof(title),v.stage==Stage::Closing?PskStopping:v.stage==Stage::Error?PskError:PskStarting,"WSPR");
    line(title,38,0x07FF);
    line(v.stage==Stage::Error?v.error:v.stage==Stage::WaitingUtc?WsprWaitUtc:v.stage==Stage::Closing?RestoreReceiver:WaitAudioWifi,78,0xFFFF);
    line(v.stage==Stage::WaitingUtc?WsprAccurateUtc:v.stage==Stage::Error?RetryClose:LongExit,122,0x07FF);
    return;
  }
  const auto& s=v.status;char buf[96],slot[20],last[20];utcTime(slot,sizeof(slot),s.slotUtc);utcTime(last,sizeof(last),s.resultUtc);
  snprintf(buf,sizeof(buf),"WSPR | %.3f kHz | %s",v.frequency+v.bfo/1000.0,v.usb?"USB":"---");
  line(buf,18,0x07FF);
  const char* status=WsprWaiting;
  unsigned filled=0;
  if(!v.usb)status=PskTuneUsb;
  else if(s.stage==WsprStage::Receiving){snprintf(buf,sizeof(buf),WsprReceiving,static_cast<unsigned>(s.progress));status=buf;filled=std::min<unsigned>(120,s.progress);}
  else if(s.stage==WsprStage::Analysing){status=WsprAnalysis;filled=120;}
  else if(s.stage==WsprStage::Paused)status=WsprPaused;
  else if(s.stage==WsprStage::ClockInvalid)status=WsprNeedUtc;
  else {snprintf(buf,sizeof(buf),WsprCountdown,static_cast<unsigned long>(s.nextSeconds));status=s.slotUtc>0?buf:WsprWaiting;}
  line(status,39,0xFFFF);
  c.drawRect(18,49,284,7,0x07FF);if(filled)c.fillRect(19,50,282*filled/120,5,0x07E0);
  if(s.stage==WsprStage::Waiting||s.stage==WsprStage::Receiving||s.stage==WsprStage::Analysing)small(slot,66,0x07FF);
  const char* outcome=s.outcome==WsprOutcome::Decoded?WsprDecoded:s.outcome==WsprOutcome::NoDecode?WsprNoDecode:s.outcome==WsprOutcome::Gap?WsprGap:s.outcome==WsprOutcome::ClockChanged?WsprClockChanged:"";
  small(outcome,83,0xFFE0);
  if(s.hasResult){
    snprintf(buf,sizeof(buf),WsprLast,last);small(buf,96,0x07FF);
    snprintf(buf,sizeof(buf),"%s  %s  %u dBm",s.message.call,s.message.grid,static_cast<unsigned>(s.message.dbm));line(buf,114,0x07E0);
    snprintf(buf,sizeof(buf),"%.1f Hz | DT %.2f s | Q %.1f",s.message.audioHz,s.message.dt,s.message.quality);small(buf,132,0xFFFF);
  }else line(WsprNoResult,116,0x7BEF);
  snprintf(buf,sizeof(buf),WsprFooter,static_cast<int>(v.bfo),static_cast<unsigned long>(s.gaps),static_cast<unsigned long>(s.aborted));
  small(buf,148,0x07FF);small(WsprClickMenu,159,0xFFFF);
  if(!v.actions)return;
  char freqTitle[64],actionsTitle[64],exitTitle[64];
  snprintf(freqTitle,sizeof(freqTitle),PskFreq,"WSPR");
  snprintf(actionsTitle,sizeof(actionsTitle),PskActions,"WSPR");
  snprintf(exitTitle,sizeof(exitTitle),ExitPsk,"WSPR");
  if(v.presets){
    constexpr uint8_t capacity=kWsprPresetCount+1;
    const char* labels[capacity]{};char hz[capacity][18]{};const char* values[capacity]{};
    for(uint8_t i=0;i<kWsprPresetCount;++i){
      const auto* preset=presetAt(i);labels[i]=preset->label;
      snprintf(hz[i],sizeof(hz[i]),"%.3f kHz",preset->frequencyKHz+preset->bfoOffsetHz/1000.0);values[i]=hz[i];
    }
    labels[kWsprPresetCount]=Back;
    CwMenuUi::draw(c,freqTitle,labels,values,capacity,v.preset,TurnSelect,ClickApply,
      v.busy?Tuning:v.preset==kWsprPresetCount?Back:v.previewPending?Preview2:v.previewLive?LivePreview:Ready);
  }else{
    const char* labels[kActionCount]={freqTitle,AprsBfo,Volume,WsprClear,Reset,Back,exitTitle};
    char volume[16],bfo[16];snprintf(bfo,sizeof(bfo),"%+d Hz",static_cast<int>(v.bfo));snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,bfo,volume,nullptr,nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,actionsTitle,labels,values,kActionCount,v.action,
      v.editing?TurnChange:TurnSelect,v.editing?ClickDone:ClickOpen,
      v.error&&v.error[0]?v.error:v.usb?WsprAccurateUtc:PskTuneUsb,true);
  }
}
}
