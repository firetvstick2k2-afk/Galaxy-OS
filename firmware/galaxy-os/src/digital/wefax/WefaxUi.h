#pragma once
#include "WefaxSession.h"
#include "../../cw/CwMenuUi.h"
#include "../../locale/DecoderText.h"
#include "../../radio/DecoderFrequencyPresentation.h"
namespace WefaxUi {
template<class Canvas> void draw(Canvas& c,const WefaxSession::View& v){
  using namespace WefaxSession;
  c.fillScreen(0);
  if(v.stage!=Stage::Active){
    c.drawRect(8,8,304,154,0x001F);c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Starting?GalaxyLocale::DecoderText::FaxStarting:v.stage==Stage::Closing?GalaxyLocale::DecoderText::FaxStopping:GalaxyLocale::DecoderText::FaxError,160,43,288,&lgfx::fonts::Font2);
    c.setTextColor(0xFFFF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::error(v.error):v.stage==Stage::Starting?GalaxyLocale::DecoderText::WaitAudioPsram:GalaxyLocale::DecoderText::RestoreReceiver,160,78,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?GalaxyLocale::DecoderText::RetryClose:GalaxyLocale::DecoderText::LongExit,160,144,288,&lgfx::fonts::Font2);return;
  }
  if(v.presets){
    const uint8_t n=presetCount(),count=n+1;
    const char* labels[17]{};
    for(uint8_t i=0;i<n&&i<16;++i){const auto* p=presetAt(i);labels[i]=p?DecoderFrequencyPresentation::label(*p):"";}
    if(n<=16)labels[n]=GalaxyLocale::DecoderText::Back;
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::FaxFreq,labels,nullptr,count>17?17:count,v.preset,GalaxyLocale::DecoderText::TurnFreq,GalaxyLocale::DecoderText::ClickApply,v.busy?GalaxyLocale::DecoderText::Tuning:v.preset==n?GalaxyLocale::DecoderText::Back:v.previewed?GalaxyLocale::DecoderText::Tuned:GalaxyLocale::DecoderText::Ready);
    return;
  }
  if(v.actions){
    const char* labels[kActionCount]={GalaxyLocale::DecoderText::FaxFreq,GalaxyLocale::DecoderText::StartHere,GalaxyLocale::DecoderText::StopReceive,GalaxyLocale::DecoderText::ClearImage,GalaxyLocale::DecoderText::Slant,GalaxyLocale::DecoderText::Back,GalaxyLocale::DecoderText::ExitFax};
    char ppm[16],measured[40];
    snprintf(ppm,sizeof(ppm),"%+d ppm",static_cast<int>(v.status.ppm));
    if(v.status.hasMeasured)snprintf(measured,sizeof(measured),GalaxyLocale::DecoderText::MeasuredFmt,static_cast<int>(v.status.measured));
    else measured[0]=0;
    const char* values[kActionCount]={nullptr,nullptr,nullptr,nullptr,ppm,nullptr,nullptr};
    CwMenuUi::draw(c,GalaxyLocale::DecoderText::FaxActions,labels,values,kActionCount,v.action,GalaxyLocale::DecoderText::TurnSelect,v.editing?GalaxyLocale::DecoderText::TurnAdjust:GalaxyLocale::DecoderText::ClickOpen,v.error&&v.error[0]?GalaxyLocale::DecoderText::error(v.error):measured);return;
  }
  c.setTextDatum(TL_DATUM);c.setTextColor(0xFFFF);c.setFont(&lgfx::fonts::Orbitron_Light_24);
  char frequency[24];
  const int32_t dialMilliKHz=static_cast<int32_t>(v.frequency)*1000+v.bfo;
  snprintf(frequency,sizeof(frequency),"%ld.%03ld",static_cast<long>(dialMilliKHz/1000),static_cast<long>(abs(dialMilliKHz%1000)));
  const int width=c.drawString(frequency,8,4);
  c.setFont(&lgfx::fonts::Font0);c.setTextColor(CwMenuUi::kCyan);c.drawString("kHz",12+width,16);
  const char* state=v.status.state==wefax::IMAGE?GalaxyLocale::DecoderText::ReceiveImage:v.status.state==wefax::PHASING?GalaxyLocale::DecoderText::Phasing:v.status.state==wefax::START?GalaxyLocale::DecoderText::StartTone:GalaxyLocale::DecoderText::Waiting;
  c.setFont(&lgfx::fonts::Font2);
  c.setTextDatum(TR_DATUM);GalaxyLocale::Font::drawFit(c,state,312,10,312-(12+width+24),&lgfx::fonts::Font2);
  char detail[112];
  snprintf(detail,sizeof(detail),GalaxyLocale::DecoderText::RowsFmt,static_cast<unsigned long>(v.status.totalRows),static_cast<int>(v.status.offsetHz),static_cast<int>(v.status.ppm));
  c.setFont(&lgfx::fonts::Font0);c.setTextDatum(TL_DATUM);c.setTextColor(CwMenuUi::kMuted);GalaxyLocale::Font::drawFit(c,detail,8,34,304,&lgfx::fonts::Font0);
  if(v.status.droppedRows){char lost[48];snprintf(lost,sizeof(lost),GalaxyLocale::DecoderText::MissedFmt,static_cast<unsigned long>(v.status.droppedRows));c.setTextDatum(TR_DATUM);GalaxyLocale::Font::drawFit(c,lost,312,43,304,&lgfx::fonts::Font0);}
  c.drawRect(19,51,kImageWidth+2,kImageHeight+2,CwMenuUi::kBlue);
  uint8_t row[wefax::WIDTH];uint16_t pixels[kImageWidth];
  const uint32_t available=v.status.totalRows-v.status.oldestRow;
  const uint32_t viewRows=available>v.viewOffset?available-v.viewOffset:0;
  const uint16_t shown=static_cast<uint16_t>(viewRows<kImageHeight?viewRows:kImageHeight);
  const uint32_t newest=shown?v.status.totalRows-1-v.viewOffset:0;
  const uint16_t top=kImageHeight-shown;
  for(uint16_t y=0;y<shown;++y){
    const uint32_t number=newest-(shown-1-y);
    if(!v.service||!v.service->copyRow(number,row,sizeof(row)))continue;
    for(uint16_t x=0;x<kImageWidth;++x){
      const uint8_t grey=row[(static_cast<uint32_t>(x)*wefax::WIDTH)/kImageWidth];
      pixels[x]=static_cast<uint16_t>(((grey>>3)<<11)|((grey>>2)<<5)|(grey>>3));
    }
    c.pushImage(20,52+top+y,kImageWidth,1,pixels);
  }
  c.setFont(&lgfx::fonts::Font0);c.setTextDatum(BC_DATUM);c.setTextColor(CwMenuUi::kMuted);
  GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FaxFooter,160,169,304,&lgfx::fonts::Font0);
}
}
