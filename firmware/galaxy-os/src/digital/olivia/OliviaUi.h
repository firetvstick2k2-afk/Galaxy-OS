#pragma once
#include "OliviaSession.h"
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"

namespace OliviaUi {
template<class Canvas> void draw(Canvas& c,const OliviaSession::View& v){
  using namespace OliviaSession;
  using namespace GalaxyLocale::DecoderText;
  const char* modeName=olivia::modeLabel(v.mode);
  if(v.stage!=Stage::Active){
    char title[80];snprintf(title,sizeof(title),v.stage==Stage::Starting?PskStarting:v.stage==Stage::Closing?PskStopping:PskError,modeName);
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,title,160,43,288,&lgfx::fonts::Font2);
    c.setTextColor(0xFFFF);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?v.error:v.stage==Stage::Starting?WaitAudioWifi:RestoreReceiver,160,78,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?RetryClose:LongExit,160,144,288,&lgfx::fonts::Font2);
    return;
  }
  char status[64],footer[128],waiting[96],tail[385];
  snprintf(tail,sizeof(tail),"%s",v.text);
  for(char* p=tail;*p;++p)if(*p=='\n'||*p=='\r')*p=' ';
  if(v.signal)snprintf(status,sizeof(status),"%s %+.0f Hz",modeName,v.errorHz);
  else snprintf(status,sizeof(status),"%s",modeName);
  snprintf(waiting,sizeof(waiting),WaitPsk,modeName);
  snprintf(footer,sizeof(footer),OliviaFooter,v.quality,static_cast<int>(v.bfo),static_cast<unsigned>(v.tone),static_cast<unsigned long>(v.overflows));
  CwPageLayout::draw(c,v.frequency,status,tail,v.usb?waiting:PskTuneUsb,0,0,nullptr,true,false);
  char dial[32];snprintf(dial,sizeof(dial),"%.3f kHz",v.frequency+v.bfo/1000.0);c.setTextDatum(TL_DATUM);c.setTextColor(0xFFFF);c.drawString(dial,8,2,&lgfx::fonts::Font2);
  c.fillRect(8,34,304,12,0);
  c.setTextColor(0x07FF);c.setTextDatum(MC_DATUM);GalaxyLocale::Font::drawFit(c,status,160,24,304,&lgfx::fonts::Font2);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
  GalaxyLocale::Font::drawFit(c,footer,160,162,304,&lgfx::fonts::Font2);
  if(!v.actions)return;
  char freqTitle[64],actionsTitle[64],exitTitle[64];
  snprintf(freqTitle,sizeof(freqTitle),PskFreq,modeName);
  snprintf(actionsTitle,sizeof(actionsTitle),PskActions,modeName);
  snprintf(exitTitle,sizeof(exitTitle),ExitPsk,modeName);
  if(v.presets){
    // Full appended category; the shared menu displays three scrollable rows.
    constexpr uint8_t capacity=kOliviaPresetCount+1;
    const uint8_t n=std::min<uint8_t>(presetCount(v.mode),capacity-1);
    const char* labels[capacity]{};
    char hz[capacity][18]{};
    const char* values[capacity]{};
    for(uint8_t i=0;i<n;++i){
      const auto* preset=presetAt(i,v.mode);if(!preset)continue;
      labels[i]=preset->label;snprintf(hz[i],sizeof(hz[i]),"%.3f kHz",preset->frequencyKHz+preset->bfoOffsetHz/1000.0);values[i]=hz[i];
    }
    labels[n]=Back;
    CwMenuUi::draw(c,freqTitle,labels,values,n+1,v.preset,TurnSelect,ClickApply,
      v.busy?Tuning:v.preset==n?Back:v.previewPending?Preview2:v.previewLive?LivePreview:v.mode==olivia::Mode::Contestia?OliviaShared:Ready);
  }else{
    const char* labels[kActionCount]={freqTitle,Mode,PskTone,AprsBfo,Volume,ClearText,Reset,Back,exitTitle};
    char tone[24],volume[16],bfo[16];
    snprintf(bfo,sizeof(bfo),"%+d Hz",static_cast<int>(v.bfo));
    snprintf(tone,sizeof(tone),"%u Hz",static_cast<unsigned>(v.tone));
    snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,modeName,tone,bfo,volume,nullptr,nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,actionsTitle,labels,values,kActionCount,v.action,
      v.editing?TurnChange:TurnSelect,v.editing?ClickDone:ClickOpen,
      v.error&&v.error[0]?v.error:v.usb?Ready:PskTuneUsb,true);
  }
}
}
