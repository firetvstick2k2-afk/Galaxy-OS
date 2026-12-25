#pragma once
#include "FeldHellSession.h"
#include "../../cw/CwMenuUi.h"

namespace FeldHellUi {
inline uint8_t shade(uint8_t ink){return ink<24?0:ink<80?1:ink<150?2:ink<220?3:4;}
template<class Canvas> void drawRaster(Canvas& c,const feldhell::Raster* raster){
  constexpr uint16_t colors[]={0x0000,0x4208,0x8410,0xBDF7,0xFFFF};
  constexpr int left=16,top=53,scale=2,width=feldhell::kRasterColumns*scale,height=28*scale;
  c.drawRect(left-1,top-1,width+2,height+2,0x07FF);
  if(!raster)return;
  const uint16_t count=raster->count();
  for(uint16_t i=0;i<count;++i){
    const auto* col=raster->at(i);if(!col)continue;
    const int x=left+(feldhell::kRasterColumns-count+i)*scale;
    if(col->discontinuity){c.fillRect(x,top,scale,height,0xFFE0);continue;}
    // Group equal shades into vertical runs. The exact same received
    // column is repeated above/below so an arbitrary raster phase remains
    // visually readable, without inventing character boundaries.
    for(int row=0;row<static_cast<int>(feldhell::kRows);){
      const uint8_t q=shade(col->pixels.ink[row]);int end=row+1;
      while(end<static_cast<int>(feldhell::kRows)&&shade(col->pixels.ink[end])==q)++end;
      if(q){
        const int y=top+(feldhell::kRows-end)*scale;
        c.fillRect(x,y,scale,(end-row)*scale,colors[q]);
        c.fillRect(x,y+14*scale,scale,(end-row)*scale,colors[q]);
      }
      row=end;
    }
  }
}
template<class Canvas> void draw(Canvas& c,const FeldHellSession::View& v){
  using namespace FeldHellSession;
  using namespace GalaxyLocale::DecoderText;
  auto line=[&](const char* text,int y,uint16_t color){
    c.setTextColor(color);c.setTextDatum(MC_DATUM);
    GalaxyLocale::Font::drawFit(c,text,160,y,300,&lgfx::fonts::Font2);
  };
  c.fillScreen(0);
  if(v.stage!=Stage::Active){
    char title[80];
    snprintf(title,sizeof(title),v.stage==Stage::Closing?PskStopping:v.stage==Stage::Error?PskError:PskStarting,"FELD-HELL");
    c.drawRect(6,5,308,160,0x001F);
    line(title,38,0x07FF);
    line(v.stage==Stage::Error?v.error:v.stage==Stage::Closing?RestoreReceiver:WaitAudioWifi,78,0xFFFF);
    line(v.stage==Stage::Error?RetryClose:LongExit,122,0x07FF);
    return;
  }
  if(!v.actions){
    char buf[96];
    snprintf(buf,sizeof(buf),"FELD-HELL | %.3f kHz | %s",v.frequency+v.bfo/1000.0,v.usb?"USB":"---");
    line(buf,15,0x07FF);
    line(!v.usb?PskTuneUsb:v.status.paused?FeldHellPaused:v.status.activity?FeldHellSignal:FeldHellListen,33,0xFFFF);
    drawRaster(c,v.raster);
    snprintf(buf,sizeof(buf),FeldHellFooter,static_cast<unsigned>(v.status.centerHz),static_cast<int>(v.bfo),static_cast<unsigned long>(v.status.gaps));
    line(buf,124,0x07FF);
    line(FeldHellRasterLabel,142,0xFFFF);
    c.setTextColor(0x07FF);c.setTextDatum(MC_DATUM);
    GalaxyLocale::Font::drawFit(c,FeldHellMenu,160,160,300,&lgfx::fonts::Font0);
    return;
  }
  char freqTitle[64],actionsTitle[64],exitTitle[64];
  snprintf(freqTitle,sizeof(freqTitle),PskFreq,"FELD-HELL");
  snprintf(actionsTitle,sizeof(actionsTitle),PskActions,"FELD-HELL");
  snprintf(exitTitle,sizeof(exitTitle),ExitPsk,"FELD-HELL");
  if(v.presets){
    constexpr uint8_t capacity=kFeldHellPresetCount+1;
    const char* labels[capacity]{};char hz[capacity][18]{};const char* values[capacity]{};
    for(uint8_t i=0;i<kFeldHellPresetCount;++i){
      const auto* preset=presetAt(i);labels[i]=preset->label;
      snprintf(hz[i],sizeof(hz[i]),"%.3f kHz",preset->frequencyKHz+preset->bfoOffsetHz/1000.0);values[i]=hz[i];
    }
    labels[kFeldHellPresetCount]=Back;
    CwMenuUi::draw(c,freqTitle,labels,values,capacity,v.preset,TurnSelect,ClickApply,
      v.busy?Tuning:v.preset==kFeldHellPresetCount?Back:v.previewPending?Preview2:v.previewLive?LivePreview:OliviaShared);
  }else{
    const char* labels[kActionCount]={freqTitle,PskTone,AprsBfo,Volume,FeldHellClear,Reset,Back,exitTitle};
    char tone[16],volume[16],bfo[16];snprintf(tone,sizeof(tone),"%u Hz",static_cast<unsigned>(v.status.centerHz));
    snprintf(bfo,sizeof(bfo),"%+d Hz",static_cast<int>(v.bfo));snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,tone,bfo,volume,nullptr,nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,actionsTitle,labels,values,kActionCount,v.action,
      v.editing?TurnChange:TurnSelect,v.editing?ClickDone:ClickOpen,
      v.error&&v.error[0]?v.error:v.usb?Ready:PskTuneUsb,true);
  }
}
}
