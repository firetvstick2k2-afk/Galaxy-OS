#pragma once
#include "Js8Session.h"
#include "../../cw/CwMenuUi.h"
#include "../../locale/DecoderText.h"
namespace Js8Ui {
inline const char* dictionaryText(Js8DictionaryStorage::State state){
  using S=Js8DictionaryStorage::State;
  switch(state){case S::Ready:return GalaxyLocale::DecoderText::JscReady;case S::LowSpace:return GalaxyLocale::DecoderText::JscSpace;case S::Invalid:return GalaxyLocale::DecoderText::JscInvalid;
  case S::Unavailable:return GalaxyLocale::DecoderText::LittlefsUnavailable;case S::Failed:return GalaxyLocale::DecoderText::JscFailed;case S::Cancelled:return GalaxyLocale::DecoderText::JscCancelled;default:return GalaxyLocale::DecoderText::JscMissing;}
}
template<class Canvas> void draw(Canvas& c,const Js8Session::View& v){
  using namespace Js8Session;
  c.fillScreen(0);
  if(v.stage!=Stage::Active&&!v.previewBusy){
    c.drawRect(8,8,304,154,0x001F);c.setTextDatum(MC_DATUM);c.setFont(&lgfx::fonts::Font2);c.setTextColor(0x07FF);
    char heading[24];snprintf(heading,sizeof(heading),"JS8 %s RX",Js8Mode::label(v.mode));c.drawString(heading,160,35);
    const char* msg=v.stage==Stage::Error?GalaxyLocale::DecoderText::error(v.error):v.stage==Stage::Preparing?GalaxyLocale::DecoderText::VerifyJsc:v.stage==Stage::Suspending?GalaxyLocale::DecoderText::WifiStopping:v.stage==Stage::Closing||v.stage==Stage::Restoring?GalaxyLocale::DecoderText::StopRestore:GalaxyLocale::DecoderText::WaitTune;
    c.setTextColor(0xFFFF);GalaxyLocale::Font::drawFit(c,msg,160,79,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::HoldExit,160,144,288,&lgfx::fonts::Font2);return;
  }
  if(v.presets){
    char values[Js8Presets::count][15]{};
    const char* labels[Js8Presets::count+1]{},*numbers[Js8Presets::count+1]{};
    for(size_t i=0;i<Js8Presets::count;++i){labels[i]=Js8Presets::entries[i].label;snprintf(values[i],sizeof(values[i]),"%lu kHz",static_cast<unsigned long>(Js8Presets::entries[i].kHz));numbers[i]=values[i];}
    labels[Js8Presets::count]=GalaxyLocale::DecoderText::Back;
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::Js8Freq,labels,numbers,Js8Presets::count+1,v.preset,GalaxyLocale::DecoderText::TurnFreq,GalaxyLocale::DecoderText::ClickApply,
      v.previewBusy?GalaxyLocale::DecoderText::Tuning:v.previewPending?GalaxyLocale::DecoderText::Preview2:v.previewed?GalaxyLocale::DecoderText::LivePreview:"USB RX");
    return;
  }
  if(v.modeMenu){
    const char* labels[]={"NORMAL","SLOW","FAST","TURBO","ULTRA (EXP)","AUTO",GalaxyLocale::DecoderText::Back};
    const char* values[]={"15 s","30 s","10 s","6 s","4 s","30 s",nullptr};
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::Js8Mode,labels,values,7,v.modeChoice,GalaxyLocale::DecoderText::TurnMode,GalaxyLocale::DecoderText::ClickApply,GalaxyLocale::DecoderText::RxOnly);return;
  }
  if(v.actions){
    const char* labels[kActions]={GalaxyLocale::DecoderText::Frequencies,GalaxyLocale::DecoderText::Speaker,GalaxyLocale::DecoderText::Volume,GalaxyLocale::DecoderText::Sync,GalaxyLocale::DecoderText::Mode,GalaxyLocale::DecoderText::ClearLog,GalaxyLocale::DecoderText::Back,GalaxyLocale::DecoderText::ExitJs8};
    char vol[8];snprintf(vol,sizeof(vol),"%u",unsigned(v.volume));
    const char* values[kActions]={nullptr,v.speaker?GalaxyLocale::DecoderText::On:GalaxyLocale::DecoderText::Off,vol,v.offline?GalaxyLocale::DecoderText::Offline:"AUTO",Js8Mode::label(v.mode),nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::Js8Actions,labels,values,kActions,v.action,GalaxyLocale::DecoderText::TurnSelect,v.volumeEdit?GalaxyLocale::DecoderText::ClickOk:GalaxyLocale::DecoderText::ClickOpen);
    return;
  }
  c.setTextDatum(TL_DATUM);c.setFont(&lgfx::fonts::Orbitron_Light_24);c.setTextColor(CwMenuUi::kWhite);
  char frequency[22];snprintf(frequency,sizeof(frequency),"%lu",static_cast<unsigned long>(v.frequency));
  const int width=c.drawString(frequency,8,3);
  c.setFont(&lgfx::fonts::Font0);c.setTextColor(CwMenuUi::kCyan);c.drawString("kHz",width+13,17);
  c.setTextDatum(TR_DATUM);c.setFont(&lgfx::fonts::Font2);char heading[22];snprintf(heading,sizeof(heading),"JS8 %s",Js8Mode::label(v.mode));c.drawString(heading,312,8);
  c.setTextDatum(TL_DATUM);c.setFont(&lgfx::fonts::Font0);
  if(!v.status)return;
  const auto& s=*v.status;
  char info[100];snprintf(info,sizeof(info),"%s  OK %lu  %s",s.utc?"UTC":s.offlineLocked?GalaxyLocale::DecoderText::OfflineLock:GalaxyLocale::DecoderText::OfflineSearch,static_cast<unsigned long>(s.frames),s.decoding?GalaxyLocale::DecoderText::Decoding:"RX");
  const char* dict=dictionaryText(s.dictionary);
  // Font0 uses top datums here: both status strings above the y=45 bar.
  // Keep the text clear even with long offline/error states.
  if(GalaxyLocale::Font::width(c,info,&lgfx::fonts::Font0)+GalaxyLocale::Font::width(c,dict,&lgfx::fonts::Font0)>290)
    snprintf(info,sizeof(info),"%s OK %lu %s",s.utc?"UTC":s.offlineLocked?GalaxyLocale::DecoderText::Lock:GalaxyLocale::DecoderText::Search,static_cast<unsigned long>(s.frames),s.decoding?GalaxyLocale::DecoderText::Dec:"RX");
  const int dictWidth=std::min(156,GalaxyLocale::Font::width(c,dict,&lgfx::fonts::Font0));
  GalaxyLocale::Font::drawFit(c,info,11,31,293-dictWidth,&lgfx::fonts::Font0);c.setTextDatum(TR_DATUM);GalaxyLocale::Font::drawFit(c,dict,312,31,dictWidth,&lgfx::fonts::Font0);
  c.drawRect(8,45,304,8,CwMenuUi::kBlue);c.fillRect(10,47,3*s.fillPercent,4,CwMenuUi::kCyan);
  c.drawFastHLine(8,56,304,CwMenuUi::kBlue);
  c.setFont(&lgfx::fonts::Font2);c.setTextDatum(TL_DATUM);c.setTextColor(CwMenuUi::kWhite);
  if(!s.count){GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::WaitJs8,8,75,304,&lgfx::fonts::Font2);}
  else{
    const auto& line=s.lines[s.count-1-v.history];
    char meta[42];if(Js8Mode::automatic(v.mode))snprintf(meta,sizeof(meta),"%s  %u Hz   %u/%u",Js8Mode::label(line.mode),unsigned(line.offsetHz),unsigned(s.count-v.history),unsigned(s.count));
    else snprintf(meta,sizeof(meta),"%u Hz   %u/%u",unsigned(line.offsetHz),unsigned(s.count-v.history),unsigned(s.count));
    c.setTextDatum(TR_DATUM);c.setTextColor(CwMenuUi::kCyan);c.drawString(meta,312,59);
    c.setTextDatum(TL_DATUM);c.setTextColor(CwMenuUi::kWhite);
    const char* p=line.text;
    for(int row=0;row<4&&*p;++row){
      char buf[56]{};size_t n=0;
      while(*p&&n+2<sizeof(buf)){
        const size_t glyph=(static_cast<uint8_t>(*p)&0xe0u)==0xc0u&&p[1]?2:1;
        for(size_t i=0;i<glyph;++i)buf[n++]=*p++;
        buf[n]=0;
        if(GalaxyLocale::Font::width(c,buf,&lgfx::fonts::Font2)>300){p-=glyph;n-=glyph;buf[n]=0;break;}
      }
      if(n)GalaxyLocale::Font::draw(c,buf,8,78+row*18,&lgfx::fonts::Font2);
      else break;
    }
  }
  c.setFont(&lgfx::fonts::Font0);c.setTextColor(CwMenuUi::kMuted);c.setTextDatum(BC_DATUM);
  GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::LogActionsExit,160,169,304,&lgfx::fonts::Font0);
}
}
