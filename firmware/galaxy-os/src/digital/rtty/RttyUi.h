#pragma once
#include "RttySession.h"
// Reuse the already imported ATS decoder-page geometry and menu renderer,
// read-only; CW and FTX implementations are not modified.
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"
#include "../../locale/DecoderText.h"
namespace RttyUi {
template<class Canvas> void draw(Canvas& c,const RttySession::View& v){
  using namespace RttySession;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Starting?GalaxyLocale::DecoderText::RttyStarting:v.stage==Stage::Closing?GalaxyLocale::DecoderText::RttyStopping:GalaxyLocale::DecoderText::RttyError,160,43,288,&lgfx::fonts::Font2);
    c.setTextColor(0xFFFF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::error(v.error):v.stage==Stage::Starting?GalaxyLocale::DecoderText::WaitAudioWifi:GalaxyLocale::DecoderText::RestoreReceiver,160,78,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::RetryClose:GalaxyLocale::DecoderText::LongExit,160,144,288,&lgfx::fonts::Font2);return;
  }
  char status[32];snprintf(status,sizeof(status),"%s  %.2f Bd",v.signal?"RTTY":GalaxyLocale::DecoderText::Search,v.baud);
  CwPageLayout::draw(c,v.frequency,status,v.text,GalaxyLocale::DecoderText::WaitRtty,v.signal?500:0,500,v.spectrum?v.bins:nullptr);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
  GalaxyLocale::Font::drawFit(c,v.bfoAuto?GalaxyLocale::DecoderText::ActionsExit:GalaxyLocale::DecoderText::BfoActionsExit,160,162,304,&lgfx::fonts::Font2);
  if(!v.actions)return;
  if(v.presets){
    // Ten ATS RTTY presets plus explicit BACK, retaining the requested
    // accessible cancellation path without exiting the whole decoder.
    const uint8_t n=presetCount(),count=n+1;
    char storage[11][40]{};const char* labels[11]{};
    for(uint8_t i=0;i<n&&i<10;++i){
      const auto* p=presetAt(i);if(!p)continue;
      const char* name=p->label;if(!strncmp(name,"RTTY ",5))name+=5;else if(!strncmp(name,"PINNEBERG ",10))name+=10;
      snprintf(storage[i],sizeof(storage[i]),"%s  %u.%03u %s",name,static_cast<unsigned>(p->frequencyKHz/1000),static_cast<unsigned>(p->frequencyKHz%1000),p->modulation==RadioModulation::USB?"USB":p->modulation==RadioModulation::LSB?"LSB":"AM");
      labels[i]=storage[i];
    }
    if(n<=10)labels[n]=GalaxyLocale::DecoderText::Back;
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::RttyFreq,labels,nullptr,count>11?11:count,v.preset,GalaxyLocale::DecoderText::TurnSelect,GalaxyLocale::DecoderText::ClickApply,v.busy?GalaxyLocale::DecoderText::Tuning:v.preset==n?GalaxyLocale::DecoderText::Back:GalaxyLocale::DecoderText::Ready);
  }else{
    const char* labels[kActionCount]={GalaxyLocale::DecoderText::RttyFreq,GalaxyLocale::DecoderText::BfoMode,GalaxyLocale::DecoderText::BaudRate,GalaxyLocale::DecoderText::Polarity,GalaxyLocale::DecoderText::Volume,GalaxyLocale::DecoderText::ClearText,GalaxyLocale::DecoderText::Reset,GalaxyLocale::DecoderText::Spectrum,GalaxyLocale::DecoderText::Back,GalaxyLocale::DecoderText::ExitRtty};
    char baud[16],volume[16],tone[32];
    snprintf(baud,sizeof(baud),"%.2f Bd",v.baud);snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    if(v.mark>0&&v.space>0)snprintf(tone,sizeof(tone),"M %.0f S %.0f Hz",v.mark,v.space);else snprintf(tone,sizeof(tone),GalaxyLocale::DecoderText::ToneSearch);
    const char* values[kActionCount]={nullptr,v.bfoAuto?"AUTO":GalaxyLocale::DecoderText::Manual,baud,v.polarity?GalaxyLocale::DecoderText::Reverse:"NORMAL",volume,nullptr,nullptr,v.spectrum?GalaxyLocale::DecoderText::On:GalaxyLocale::DecoderText::Off,nullptr,nullptr};
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::RttyActions,labels,values,kActionCount,v.action,v.editing?GalaxyLocale::DecoderText::TurnChange:GalaxyLocale::DecoderText::TurnSelect,v.editing?GalaxyLocale::DecoderText::ClickDone:GalaxyLocale::DecoderText::ClickOpen,v.error&&v.error[0]?GalaxyLocale::DecoderText::error(v.error):tone,true);
  }
}
}
