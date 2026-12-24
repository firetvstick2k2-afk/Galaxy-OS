#pragma once
#include "CwSession.h"
#include "CwPageLayout.h"
#include "CwMenuUi.h"
#include "../locale/DecoderText.h"
namespace CwUi {
template<class Canvas> void draw(Canvas& c,const CwSession::View& v){
  using namespace CwSession;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Starting?GalaxyLocale::DecoderText::CwStarting:v.stage==Stage::Closing?GalaxyLocale::DecoderText::CwStopping:GalaxyLocale::DecoderText::CwError,160,43,288,&lgfx::fonts::Font2);
    c.setTextColor(0xFFFF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::error(v.error):v.stage==Stage::Starting?GalaxyLocale::DecoderText::WaitAudioWifi:GalaxyLocale::DecoderText::RestoreReceiver,160,78,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::RetryClose:GalaxyLocale::DecoderText::LongExit,160,144,288,&lgfx::fonts::Font2);return;
  }
  char status[32];snprintf(status,sizeof(status),"%s  %d WPM",v.signal?"CW":GalaxyLocale::DecoderText::Search,v.wpm);
  CwPageLayout::draw(c,v.frequency,status,v.text,GalaxyLocale::DecoderText::WaitCw,v.level>500?500:v.level,500,v.spectrum?v.bins:nullptr,true);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
  char tuneStatus[100];snprintf(tuneStatus,sizeof(tuneStatus),GalaxyLocale::DecoderText::TuneStatus,v.bfo);GalaxyLocale::Font::drawFit(c,tuneStatus,160,162,304,&lgfx::fonts::Font2);
  if(!v.actions)return;
  if(v.presets){
    const uint8_t count=presetCount()+1;
    // Exactly nine ATS CW presets, plus CURRENT; avoid a large all-decoder stack array.
    char storage[10][64]{};const char* labels[10]{};
    for(uint8_t i=0;i<count&&i<10;++i){
      if(!i)snprintf(storage[i],sizeof(storage[i]),GalaxyLocale::DecoderText::CurrentFmt,static_cast<unsigned long>(v.frequency/1000),static_cast<unsigned long>(v.frequency%1000));
      else{const auto* p=presetAt(i-1);if(!p)continue;const char* name=p->label;if(!strncmp(name,"CW ",3))name+=3;
        snprintf(storage[i],sizeof(storage[i]),"%s  %lu.%03lu %s",name,static_cast<unsigned long>(p->frequencyKHz/1000),static_cast<unsigned long>(p->frequencyKHz%1000),p->modulation==RadioModulation::USB?"USB":p->modulation==RadioModulation::LSB?"LSB":"AM");}
      labels[i]=storage[i];
    }
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::CwFreq,labels,nullptr,count>10?10:count,v.preset,GalaxyLocale::DecoderText::TurnSelect,GalaxyLocale::DecoderText::ClickTune,v.busy?GalaxyLocale::DecoderText::Tuning:v.preset==0?GalaxyLocale::DecoderText::Current:GalaxyLocale::DecoderText::Preset);
  }else{
    const char* labels[kActionCount]={GalaxyLocale::DecoderText::CwFreq,GalaxyLocale::DecoderText::Volume,GalaxyLocale::DecoderText::ClearText,GalaxyLocale::DecoderText::Reset,GalaxyLocale::DecoderText::Spectrum,GalaxyLocale::DecoderText::Back,GalaxyLocale::DecoderText::ExitCw};
    char volume[12];snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,volume,nullptr,nullptr,v.spectrum?GalaxyLocale::DecoderText::On:GalaxyLocale::DecoderText::Off,nullptr,nullptr};
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::CwActions,labels,values,kActionCount,v.action,v.editing?GalaxyLocale::DecoderText::TurnVolume:GalaxyLocale::DecoderText::TurnSelect,v.editing?GalaxyLocale::DecoderText::ClickDone:GalaxyLocale::DecoderText::ClickOpen,v.error&&v.error[0]?GalaxyLocale::DecoderText::error(v.error):nullptr,true);
  }
}
}
