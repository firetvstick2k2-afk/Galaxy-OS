#pragma once
#include "Psk31Session.h"
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"

namespace Psk31Ui {
template<class Canvas> void draw(Canvas& c,const Psk31Session::View& v){
  using namespace Psk31Session;
  using namespace GalaxyLocale::DecoderText;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Starting?PskStarting:v.stage==Stage::Closing?PskStopping:PskError,160,43,288,&lgfx::fonts::Font2);
    c.setTextColor(0xFFFF);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?v.error:v.stage==Stage::Starting?WaitAudioWifi:RestoreReceiver,160,78,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?RetryClose:LongExit,160,144,288,&lgfx::fonts::Font2);
    return;
  }
  char status[40],footer[128];
  if(v.signal)snprintf(status,sizeof(status),"PSK31 %+.1f Hz",v.errorHz);
  else snprintf(status,sizeof(status),"PSK31");
  snprintf(footer,sizeof(footer),PskToneFooterFmt,static_cast<unsigned>(v.tone));
  CwPageLayout::draw(c,v.frequency,status,v.text,v.usb?WaitPsk:PskTuneUsb,v.level,500,nullptr,true);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
  GalaxyLocale::Font::drawFit(c,footer,160,162,304,&lgfx::fonts::Font2);
  if(!v.actions)return;
  if(v.presets){
    // Full appended category; the shared menu displays three scrollable rows.
    constexpr uint8_t capacity=kPsk31PresetCount+1;
    const uint8_t n=kPsk31PresetCount;
    const char* labels[capacity]{};
    char hz[capacity][18]{};
    const char* values[capacity]{};
    for(uint8_t i=0;i<n;++i){
      const auto* preset=presetAt(i);if(!preset)continue;
      labels[i]=preset->label;snprintf(hz[i],sizeof(hz[i]),"%u kHz",static_cast<unsigned>(preset->frequencyKHz));values[i]=hz[i];
    }
    labels[n]=Back;
    CwMenuUi::draw(c,PskFreq,labels,values,n+1,v.preset,TurnSelect,ClickApply,
      v.busy?Tuning:v.preset==n?Back:v.previewPending?Preview2:v.previewLive?LivePreview:Ready);
  }else{
    const char* labels[kActionCount]={PskFreq,PskTone,Volume,ClearText,Reset,Back,ExitPsk};
    char tone[24],volume[16];
    snprintf(tone,sizeof(tone),"%u Hz",static_cast<unsigned>(v.tone));
    snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,tone,volume,nullptr,nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,PskActions,labels,values,kActionCount,v.action,
      v.editing?TurnChange:TurnSelect,v.editing?ClickDone:ClickOpen,
      v.error&&v.error[0]?v.error:v.usb?Ready:PskTuneUsb,true);
  }
}
}
