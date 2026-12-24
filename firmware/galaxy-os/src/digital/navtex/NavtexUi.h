#pragma once
#include "NavtexSession.h"
#include "../../cw/CwPageLayout.h"
#include "../../cw/CwMenuUi.h"
#include "../../locale/DecoderText.h"
#include "../../radio/DecoderFrequencyPresentation.h"
namespace NavtexUi {
// Presentation only: keep the original message type byte and decoder untouched.
inline const char* localizedType(char type){
  using namespace GalaxyLocale::ProgramText;
  switch(type){
    case 'A':case 'L':return NavWarning;
    case 'B':return NavWeatherWarning;
    case 'C':return NavIce;
    case 'D':return NavRescue;
    case 'E':return NavWeatherForecast;
    case 'F':return NavPilot;
    case 'J':return NavSat;
    case 'K':return NavAid;
    case 'T':return NavTest;
    case 'V':case 'W':case 'X':case 'Y':return NavSpecial;
    case 'Z':return NavNoMessage;
    default:return navtex::typeName(type);
  }
}
template<class Canvas> void fitHeaderText(Canvas& c,const char* text,int x,int y,int width){
  c.setTextDatum(TL_DATUM);GalaxyLocale::Font::drawFit(c,text,x,y,width,&lgfx::fonts::Font2);
}
template<class Canvas> void drawHeader(Canvas& c,const NavtexSession::View& v){
  constexpr uint16_t bg=0x0000,cyan=0x07FF;
  char frequency[24],counter[16],top[32],bottom[64];
  snprintf(frequency,sizeof(frequency),"%lu.%03lu",static_cast<unsigned long>(v.frequency/1000),static_cast<unsigned long>(v.frequency%1000));
  c.setTextColor(0xFFFF,bg);c.setTextDatum(TL_DATUM);
  const int fw=c.drawString(frequency,8,5,&lgfx::fonts::Orbitron_Light_24);
  c.setTextColor(cyan,bg);c.setFont(&lgfx::fonts::Font0);c.setTextDatum(TL_DATUM);
  const int unitX=8+fw+4;const int unitW=c.textWidth("kHz");c.drawString("kHz",unitX,15);
  const int left=unitX+unitW+7;
  snprintf(counter,sizeof(counter),"TXT %03u",static_cast<unsigned>(v.text?strlen(v.text):0));
  c.setFont(&lgfx::fonts::Font2);
  if(311-c.textWidth(counter)-left<46)c.setFont(&lgfx::fonts::Font0);
  const int counterLeft=311-c.textWidth(counter);
  c.setTextDatum(TR_DATUM);c.drawString(counter,311,1);
  const char* state=v.synced?GalaxyLocale::ProgramText::NavSyncShort:v.signal?GalaxyLocale::ProgramText::NavSignalShort:"";
  if(v.header.station){
    snprintf(top,sizeof(top),"%sSTN %c",state,v.header.station);
    snprintf(bottom,sizeof(bottom),"%c%02u %s",v.header.type,static_cast<unsigned>(v.header.serial),localizedType(v.header.type));
  }else{
    snprintf(top,sizeof(top),"%sSITOR-B",state);snprintf(bottom,sizeof(bottom),"100 Bd");
  }
  fitHeaderText(c,top,left,1,counterLeft-left-6);
  fitHeaderText(c,bottom,left,17,311-left);
}
template<class Canvas> void draw(Canvas& c,const NavtexSession::View& v){
  using namespace NavtexSession;
  if(v.stage!=Stage::Active){
    c.fillScreen(0);c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Starting?GalaxyLocale::DecoderText::NavStarting:v.stage==Stage::Closing?GalaxyLocale::DecoderText::NavStopping:GalaxyLocale::DecoderText::NavError,160,43,288,&lgfx::fonts::Font2);
    c.setTextColor(0xFFFF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::error(v.error):v.stage==Stage::Starting?GalaxyLocale::DecoderText::WaitAudioWifi:GalaxyLocale::DecoderText::RestoreReceiver,160,78,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::RetryClose:GalaxyLocale::DecoderText::LongExit,160,144,288,&lgfx::fonts::Font2);return;
  }
  CwPageLayout::draw(c,v.frequency,"",v.text,GalaxyLocale::DecoderText::WaitNav,v.signal?500:0,500,nullptr,true,false);
  drawHeader(c,v);
  c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::ActionsExit,160,162,304,&lgfx::fonts::Font2);
  if(!v.actions)return;
  if(v.presets){
    // All three reference presets plus direct BACK cancellation.
    const uint8_t n=presetCount(),count=n+1;const char* labels[4]{};
    for(uint8_t i=0;i<n&&i<3;++i){const auto* p=presetAt(i);labels[i]=p?DecoderFrequencyPresentation::label(*p):"";}
    if(n<=3)labels[n]=GalaxyLocale::DecoderText::Back;
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::NavFreq,labels,nullptr,count>4?4:count,v.preset,GalaxyLocale::DecoderText::TurnSelect,GalaxyLocale::DecoderText::ClickApply,v.busy?GalaxyLocale::DecoderText::Tuning:v.preset==n?GalaxyLocale::DecoderText::Back:v.previewed?GalaxyLocale::DecoderText::Tuned:GalaxyLocale::DecoderText::Ready);
  }else{
    const char* labels[kActionCount]={GalaxyLocale::DecoderText::NavFreq,GalaxyLocale::DecoderText::ClearText,GalaxyLocale::DecoderText::Reset,GalaxyLocale::DecoderText::Back,GalaxyLocale::DecoderText::ExitNav};
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::NavActions,labels,nullptr,kActionCount,v.action,GalaxyLocale::DecoderText::TurnSelect,GalaxyLocale::DecoderText::ClickOpen,v.error&&v.error[0]?GalaxyLocale::DecoderText::error(v.error):"SITOR-B / CCIR 476",true);
  }
}
}
