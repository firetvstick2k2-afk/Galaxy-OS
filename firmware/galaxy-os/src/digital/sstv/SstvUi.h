#pragma once
#include "SstvSession.h"
#include "../../cw/CwMenuUi.h"

namespace SstvUi {
template<class Canvas> void draw(Canvas& c,const SstvSession::View& v){
  using namespace SstvSession;
  using namespace GalaxyLocale::DecoderText;
  const char* modeName=v.mode==SstvMode::Mode::Robot36?"SSTV R36":"SSTV M1";
  c.fillScreen(0);
  if(v.stage==Stage::Saving){
    using Save=SstvImageSaver::State;
    auto line=[&](const char* text,int y,uint16_t color){
      c.setTextColor(color);c.setTextDatum(MC_DATUM);
      GalaxyLocale::Font::drawFit(c,text,160,y,300,&lgfx::fonts::Font2);
    };
    c.drawRect(8,8,304,154,0x001F);
    line(SstvSaveImage,28,0x07FF);
    const bool waiting=v.saveState==Save::Idle;
    const bool running=v.saveState==Save::Writing||v.saveState==Save::Verifying;
    const char* status=waiting?SstvSavePreparing:v.saveState==Save::Writing?SstvSaveWriting:v.saveState==Save::Verifying?SstvSaveVerify:
      v.saveState==Save::Saved?SstvSaveDone:v.saveState==Save::NoImage?SstvSaveNoImage:v.saveState==Save::LowSpace?SstvSaveLowSpace:
      v.saveState==Save::Unavailable?SstvSaveUnavailable:SstvSaveFailed;
    line(status,61,v.saveState==Save::Saved?0x07E0:waiting||running?0xFFFF:0xFFE0);
    if(waiting||running){
      c.drawRect(20,88,280,12,0x07FF);
      if(v.savePercent)c.fillRect(22,90,276*v.savePercent/100,8,0x07E0);
      char percent[16];snprintf(percent,sizeof(percent),"%u %%",v.savePercent);line(percent,114,0xFFFF);
    }else if(v.saveState==Save::Saved)line(v.savePath,94,0xFFFF);
    line(waiting||running?LongExit:ClickDone,145,0x07FF);
    return;
  }
  if(v.stage!=Stage::Active){
    char title[80];snprintf(title,sizeof(title),(v.stage==Stage::Starting||v.stage==Stage::Switching)?PskStarting:v.stage==Stage::Closing?PskStopping:PskError,modeName);
    c.drawRect(8,8,304,154,0x001F);
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,title,160,43,288,&lgfx::fonts::Font2);
    c.setTextColor(0xFFFF);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?v.error:v.stage==Stage::Switching?SstvSwitching:v.stage==Stage::Starting?WaitAudioPsram:RestoreReceiver,160,78,288,&lgfx::fonts::Font2);
    c.setTextColor(0x07FF);
    GalaxyLocale::Font::drawFit(c,v.stage==Stage::Error?RetryClose:LongExit,160,144,288,&lgfx::fonts::Font2);
    return;
  }
  char freqTitle[64],actionsTitle[64],exitTitle[64];
  snprintf(freqTitle,sizeof(freqTitle),PskFreq,modeName);
  snprintf(actionsTitle,sizeof(actionsTitle),PskActions,modeName);
  snprintf(exitTitle,sizeof(exitTitle),ExitPsk,modeName);
  if(v.presets){
    constexpr uint8_t capacity=kSstvPresetCount+1;
    const uint8_t n=presetCount();
    const char* labels[capacity]{};
    char hz[capacity][18]{};
    const char* values[capacity]{};
    for(uint8_t i=0;i<n;++i){
      const auto* preset=presetAt(i);if(!preset)continue;
      labels[i]=preset->label;snprintf(hz[i],sizeof(hz[i]),"%u %s",static_cast<unsigned>(preset->frequencyKHz),preset->modulation==RadioModulation::LSB?"LSB":"USB");values[i]=hz[i];
    }
    labels[n]=Back;
    CwMenuUi::draw(c,freqTitle,labels,values,n+1,v.preset,TurnSelect,ClickApply,
      v.busy?Tuning:v.preset==n?Back:v.previewPending?Preview2:v.previewLive?LivePreview:Ready);
    return;
  }
  if(v.actions){
    const char* labels[kActionCount]={freqTitle,AprsBfo,Volume,v.manualPause?SstvResume:SstvPause,ClearImage,Reset,Mode,SstvSaveImage,Back,exitTitle};
    char volume[16],bfo[24];
    snprintf(bfo,sizeof(bfo),"%+d Hz",static_cast<int>(v.bfo));
    snprintf(volume,sizeof(volume),"%u / 63",static_cast<unsigned>(v.volume));
    const char* values[kActionCount]={nullptr,bfo,volume,nullptr,nullptr,nullptr,SstvMode::label(v.editing&&v.action==6?v.modeChoice:v.mode),nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,actionsTitle,labels,values,kActionCount,v.action,
      v.editing?TurnChange:TurnSelect,v.editing?ClickDone:ClickOpen,
      v.error&&v.error[0]?v.error:v.ssb?Ready:SstvChooseSsb,true);
    return;
  }
  // 320x256 -> 200x160 or 320x240 -> 200x150, exact aspect ratio. Only short row copies under
  // the image mutex; the LCD writes happen outside it. Generation checks
  // keep an old frame from being mixed with a newly acquired frame.
  constexpr uint16_t w=200;
  const uint16_t sourceHeight=SstvMode::height(v.mode),h=v.mode==SstvMode::Mode::Robot36?150:160;
  const uint16_t top=(170-h-2)/2;
  c.drawRect(5,top,w+2,h+2,0x001F);
  if(v.service&&v.status.mode==v.mode&&v.status.rows){
    uint16_t row[sstv::kWidth],pixels[w];
    for(uint16_t y=0;y<h;++y){
      const uint16_t source=static_cast<uint16_t>(static_cast<uint32_t>(y)*sourceHeight/h);
      if(source>=v.status.rows)break;
      if(!v.service->copyRow(source,v.status.generation,v.mode,row,sstv::kWidth))continue;
      for(uint16_t x=0;x<w;++x)pixels[x]=row[static_cast<uint32_t>(x)*sstv::kWidth/w];
      c.pushImage(6,top+1+y,w,1,pixels);
    }
  }else{
    c.setTextDatum(MC_DATUM);c.setTextColor(0x07FF);c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,v.ssb?SstvWaitVis:SstvChooseSsb,106,82,192,&lgfx::fonts::Font2);
  }
  c.setTextDatum(MC_DATUM);c.setFont(&lgfx::fonts::Font2);c.setTextColor(0x07FF);
  GalaxyLocale::Font::drawFit(c,SstvMode::label(v.mode),264,11,104,&lgfx::fonts::Font2);
  char line[48];
  snprintf(line,sizeof(line),"%lu kHz",static_cast<unsigned long>(v.frequency));
  c.setTextColor(0xFFFF);GalaxyLocale::Font::drawFit(c,line,264,31,104,&lgfx::fonts::Font2);
  snprintf(line,sizeof(line),"%s %+d Hz",v.modulation==RadioModulation::LSB?"LSB":v.modulation==RadioModulation::USB?"USB":"AM/FM",static_cast<int>(v.bfo));
  GalaxyLocale::Font::drawFit(c,line,264,48,104,&lgfx::fonts::Font2);
  const char* state=v.status.state==SstvImageState::Complete?SstvComplete:
    v.status.state==SstvImageState::Partial?SstvPartial:
    v.status.state==SstvImageState::Receiving?SstvReceiving:SstvWaitVis;
  c.setTextColor(v.status.state==SstvImageState::Complete?0x07E0:v.status.state==SstvImageState::Partial?0xFFE0:0x07FF);
  GalaxyLocale::Font::drawFit(c,state,264,68,104,&lgfx::fonts::Font2);
  snprintf(line,sizeof(line),"%u / %u",static_cast<unsigned>(v.status.rows),static_cast<unsigned>(sourceHeight));
  GalaxyLocale::Font::drawFit(c,line,264,86,104,&lgfx::fonts::Font2);
  c.drawRect(214,97,100,8,0x001F);
  const unsigned progress=96u*v.status.rows/sourceHeight;
  if(progress)c.fillRect(216,99,progress,4,0x07E0);
  snprintf(line,sizeof(line),"VIS %+d Hz",static_cast<int>(v.status.offsetHz));
  c.setTextColor(0xFFFF);GalaxyLocale::Font::drawFit(c,line,264,116,104,&lgfx::fonts::Font2);
  if(v.status.paused){c.setTextColor(0xFFE0);GalaxyLocale::Font::drawFit(c,SstvPaused,264,132,104,&lgfx::fonts::Font2);}
  else{c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,SstvBfoHint,264,132,104,&lgfx::fonts::Font2);}
  c.setTextColor(0x07FF);GalaxyLocale::Font::drawFit(c,SstvMenuHint,264,151,104,&lgfx::fonts::Font2);
}
}
