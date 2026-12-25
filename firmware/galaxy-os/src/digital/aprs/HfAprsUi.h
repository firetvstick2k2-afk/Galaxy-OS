#pragma once
#include "HfAprsSession.h"
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"

namespace HfAprsUi {
template<class Canvas> void draw(Canvas& c,const HfAprsSession::View& v){
  using namespace HfAprsSession;
  using namespace GalaxyLocale::DecoderText;
  const char* modeName="HF APRS";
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
  char status[96],footer[128],waiting[96];
  c.fillScreen(0);c.setTextColor(0xFFFF);c.setTextDatum(TL_DATUM);
  char dial[40];snprintf(dial,sizeof(dial),"%lu kHz %+d Hz",static_cast<unsigned long>(v.frequency),static_cast<int>(v.bfo));
  GalaxyLocale::Font::drawFit(c,dial,8,2,304,&lgfx::fonts::Font2);
  snprintf(status,sizeof(status),"HF APRS %s  OK %lu  CRC %lu",v.signal?"+":"-",static_cast<unsigned long>(v.frames),static_cast<unsigned long>(v.crcErrors));
  c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,status,8,19,304,&lgfx::fonts::Font2);
  c.drawRect(8,38,304,10,0x001F);
  const uint32_t level=v.level>500?500:v.level;c.fillRect(10,40,static_cast<int>(300*level/500),6,0x07E0);
  if(v.text&&v.text[0]){
    const size_t n=std::strlen(v.text);
    for(uint8_t row=0;row<kPacketLines;++row){
      const size_t pos=static_cast<size_t>(v.packetPage)*kPacketCharsPerPage+row*kPacketCharsPerLine;
      if(pos>=n)break;
      char line[kPacketCharsPerLine+1]{};
      const size_t take=std::min(n-pos,kPacketCharsPerLine);
      std::memcpy(line,v.text+pos,take);
      c.setTextColor(0x07E0);GalaxyLocale::Font::drawFit(c,line,8,53+row*23,304,&lgfx::fonts::Font2);
    }
  }else{
    snprintf(waiting,sizeof(waiting),WaitPsk,modeName);c.setTextColor(0x07FF);
    GalaxyLocale::Font::drawFit(c,v.usb?waiting:PskTuneUsb,8,65,304,&lgfx::fonts::Font2);
  }
  snprintf(footer,sizeof(footer),AprsFooterFmt,static_cast<unsigned>(v.tone),static_cast<unsigned>(v.packetPage+1),static_cast<unsigned>(packetPages(v.text)));
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
  GalaxyLocale::Font::drawFit(c,footer,160,162,304,&lgfx::fonts::Font2);
  if(!v.actions)return;
  char freqTitle[64],actionsTitle[64],exitTitle[64];
  snprintf(freqTitle,sizeof(freqTitle),PskFreq,modeName);
  snprintf(actionsTitle,sizeof(actionsTitle),PskActions,modeName);
  snprintf(exitTitle,sizeof(exitTitle),ExitPsk,modeName);
  if(v.presets){
    // Full appended category; the shared menu displays three scrollable rows.
    constexpr uint8_t capacity=kHfAprsPresetCount+1;
    const uint8_t n=std::min<uint8_t>(presetCount(),capacity-1);
    const char* labels[capacity]{};
    char hz[capacity][18]{};
    const char* values[capacity]{};
    for(uint8_t i=0;i<n;++i){
      const auto* preset=presetAt(i);if(!preset)continue;
      labels[i]=preset->label;snprintf(hz[i],sizeof(hz[i]),"%u %+d",static_cast<unsigned>(preset->frequencyKHz),static_cast<int>(preset->bfoOffsetHz));values[i]=hz[i];
    }
    labels[n]=Back;
    CwMenuUi::draw(c,freqTitle,labels,values,n+1,v.preset,TurnSelect,ClickApply,
      v.busy?Tuning:v.preset==n?Back:v.previewPending?Preview2:v.previewLive?LivePreview:Ready);
  }else{
    const char* labels[kActionCount]={freqTitle,AprsBfo,PskTone,Volume,ClearText,Reset,Back,exitTitle};
    char tone[24],volume[16],bfo[24];
    snprintf(bfo,sizeof(bfo),"%+d Hz",static_cast<int>(v.bfo));
    snprintf(tone,sizeof(tone),"%u Hz",static_cast<unsigned>(v.tone));
    snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,bfo,tone,volume,nullptr,nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,actionsTitle,labels,values,kActionCount,v.action,
      v.editing?TurnChange:TurnSelect,v.editing?ClickDone:ClickOpen,
      v.error&&v.error[0]?v.error:v.usb?Ready:PskTuneUsb,true);
  }
}
}
