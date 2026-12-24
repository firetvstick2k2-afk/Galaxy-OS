#pragma once
#include "BleAdhocService.h"
#include "BleHidService.h"
#include <LovyanGFX.hpp>
#include "../locale/ProgramText.h"
#include "../locale/LocaleFont.h"
namespace BleAdhocUi {
inline const char* stateText(BleAdhocService::State value) {
  using State=BleAdhocService::State;
  switch(value) {
    case State::Off:return GalaxyLocale::ProgramText::Aus;
    case State::Waiting:return GalaxyLocale::ProgramText::WaitApproval;
    case State::Starting:return GalaxyLocale::ProgramText::BtStarting;
    case State::Advertising:return GalaxyLocale::ProgramText::PairReady;
    case State::Pairing:return GalaxyLocale::ProgramText::PairPin;
    case State::Connected:return GalaxyLocale::ProgramText::SecureConnected;
    case State::LowMemory:return GalaxyLocale::ProgramText::LowMemory;
    case State::Failed:return GalaxyLocale::ProgramText::RestartError;
    case State::Unpaired:return GalaxyLocale::ProgramText::Unpaired;
    case State::Timeout:return GalaxyLocale::ProgramText::StartTimeout;
    default:return "?";
  }
}
inline const char* hidStateText(BleHidService::State value){
  using State=BleHidService::State;
  switch(value){
    case State::Off:return GalaxyLocale::ProgramText::HidOff;
    case State::Waiting:return GalaxyLocale::ProgramText::HidWaiting;
    case State::Scanning:return GalaxyLocale::ProgramText::HidScanning;
    case State::Connecting:return GalaxyLocale::ProgramText::HidConnecting;
    case State::Securing:return GalaxyLocale::ProgramText::HidSecuring;
    case State::Discovering:return GalaxyLocale::ProgramText::HidDiscover;
    case State::Confirm:return GalaxyLocale::ProgramText::HidConfirm;
    case State::Ready:return GalaxyLocale::ProgramText::HidReady;
    case State::Stopping:return GalaxyLocale::ProgramText::HidStopping;
    case State::StopTimeout:return GalaxyLocale::ProgramText::HidStopTimeout;
    case State::Error:return GalaxyLocale::ProgramText::HidError;
    default:return "?";
  }
}
template<class Canvas> void text(Canvas& c,const char* s,int x,int y,uint16_t color,const lgfx::IFont* font=&lgfx::fonts::Font0,uint16_t bg=0){
  c.setTextDatum(TL_DATUM);c.setTextColor(color,bg);GalaxyLocale::Font::drawFit(c,s,x,y,306-x,font);
}
template<class Canvas> void draw(Canvas& c,const BleAdhocService::View& v) {
  constexpr uint16_t cyan=0x07ff,blue=0x001f,grey=0x9cf3,white=0xffff;
  c.fillScreen(0);c.drawRoundRect(7,7,306,156,7,cyan);c.drawFastHLine(16,35,288,blue);
  text(c,"BLUETOOTH",17,13,cyan,&lgfx::fonts::Font2);
  if(v.unpairConfirm){
    text(c,GalaxyLocale::ProgramText::UnpairQuestion,17,46,white,&lgfx::fonts::Font2);
    text(c,GalaxyLocale::ProgramText::OnlyPairings,17,69,grey);
    c.fillRoundRect(17,v.confirmSelected?115:88,286,23,3,blue);
    text(c,GalaxyLocale::ProgramText::Back,24,94,white,&lgfx::fonts::Font0,v.confirmSelected?0:blue);
    text(c,GalaxyLocale::ProgramText::UnpairAll,24,121,white,&lgfx::fonts::Font0,v.confirmSelected?blue:0);
    text(c,GalaxyLocale::ProgramText::TurnSelect,17,148,cyan);return;
  }
  if(v.hidMode){
    const auto state=static_cast<BleHidService::State>(v.hidState);
    const auto model=static_cast<BleHidInput::Model>(v.hidModel);
    text(c,hidStateText(state),17,47,white,&lgfx::fonts::Font2);
    if(model!=BleHidInput::Model::None){
      text(c,model==BleHidInput::Model::MiniKeyboard?"MiniKeyboard":"Vol20",17,72,cyan,&lgfx::fonts::Font2);
      text(c,v.hidAddress,17,93,grey);
    }
    if(v.hidConfirm){
      c.fillRoundRect(17,v.confirmSelected?130:107,286,21,3,blue);
      text(c,GalaxyLocale::ProgramText::Back,24,113,white,&lgfx::fonts::Font0,v.confirmSelected?0:blue);
      text(c,GalaxyLocale::ProgramText::Connect,24,136,white,&lgfx::fonts::Font0,v.confirmSelected?blue:0);
      text(c,GalaxyLocale::ProgramText::TurnSelect,17,153,cyan);return;
    }
    if(state==BleHidService::State::Error)text(c,GalaxyLocale::ProgramText::HidRetry,17,106,grey);
  }else{
    text(c,stateText(v.state),17,48,white,&lgfx::fonts::Font2);
    if(v.state==BleAdhocService::State::Advertising||v.state==BleAdhocService::State::Pairing){
      text(c,GalaxyLocale::ProgramText::Device,17,80,grey);
      char pin[24];snprintf(pin,sizeof(pin),"PIN: %06lu",static_cast<unsigned long>(v.pin));
      text(c,pin,17,101,cyan,&lgfx::fonts::Font2);
    }else if(v.state==BleAdhocService::State::Connected){
      text(c,GalaxyLocale::ProgramText::Authenticated,17,80,grey);
    }
  }
  c.fillRoundRect(17,135,286,20,3,blue);
  text(c,GalaxyLocale::ProgramText::BackOk,24,141,white,&lgfx::fonts::Font0,blue);
}
}
