#pragma once
#include "BleAdhocService.h"
#include "BleHidService.h"
#include <LovyanGFX.hpp>
namespace BleAdhocUi {
inline const char* stateText(BleAdhocService::State value) {
  using State=BleAdhocService::State;
  switch(value) {
    case State::Off:return "AUS";
    case State::Waiting:return "WARTET AUF FREIGABE";
    case State::Starting:return "BLUETOOTH STARTET";
    case State::Advertising:return "BEREIT ZUM KOPPELN";
    case State::Pairing:return "KOPPLUNG / PIN";
    case State::Connected:return "SICHER VERBUNDEN";
    case State::LowMemory:return "ZU WENIG FREIER SPEICHER";
    case State::Failed:return "FEHLER: BITTE NEU STARTEN";
    case State::Unpaired:return "ALLE BLE-BINDUNGEN ENTFERNT";
    case State::Timeout:return "START-TIMEOUT / RADIO AKTIV";
    default:return "?";
  }
}
inline const char* hidStateText(BleHidService::State value){
  using State=BleHidService::State;
  switch(value){
    case State::Off:return "HID AUS";
    case State::Waiting:return "HID WARTET";
    case State::Scanning:return "SUCHE BLE-FERNBEDIENUNG";
    case State::Connecting:return "VERBINDUNG WIRD HERGESTELLT";
    case State::Securing:return "SICHERE KOPPLUNG";
    case State::Discovering:return "HID-PROFILTEST";
    case State::Confirm:return "FERNBEDIENUNG VERBINDEN";
    case State::Ready:return "HID VERBUNDEN";
    case State::Stopping:return "VERBINDUNG WIRD BEENDET";
    case State::StopTimeout:return "HID STOP-TIMEOUT / NEUSTART";
    case State::Error:return "HID NICHT BEREIT";
    default:return "?";
  }
}
template<class Canvas> void text(Canvas& c,const char* s,int x,int y,uint16_t color,const lgfx::IFont* font=&lgfx::fonts::Font0,uint16_t bg=0){
  c.setTextDatum(TL_DATUM);c.setTextColor(color,bg);c.setFont(font);c.drawString(s,x,y);
}
template<class Canvas> void draw(Canvas& c,const BleAdhocService::View& v) {
  constexpr uint16_t cyan=0x07ff,blue=0x001f,grey=0x9cf3,white=0xffff;
  c.fillScreen(0);c.drawRoundRect(7,7,306,156,7,cyan);c.drawFastHLine(16,35,288,blue);
  text(c,"BLUETOOTH",17,13,cyan,&lgfx::fonts::Font2);
  if(v.unpairConfirm){
    text(c,"ALLE BLE-BINDUNGEN ENTFERNEN?",17,46,white,&lgfx::fonts::Font2);
    text(c,"Nur Bluetooth-Kopplungen.",17,69,grey);
    c.fillRoundRect(17,v.confirmSelected?115:88,286,23,3,blue);
    text(c,"BACK",24,94,white,&lgfx::fonts::Font0,v.confirmSelected?0:blue);
    text(c,"UNPAIR ALL",24,121,white,&lgfx::fonts::Font0,v.confirmSelected?blue:0);
    text(c,"DREHEN: WAHL | KLICK: OK",17,148,cyan);return;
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
      text(c,"BACK",24,113,white,&lgfx::fonts::Font0,v.confirmSelected?0:blue);
      text(c,"VERBINDEN",24,136,white,&lgfx::fonts::Font0,v.confirmSelected?blue:0);
      text(c,"DREHEN: WAHL | KLICK: OK",17,153,cyan);return;
    }
    if(state==BleHidService::State::Error)text(c,"HID erneut aktivieren.",17,106,grey);
  }else{
    text(c,stateText(v.state),17,48,white,&lgfx::fonts::Font2);
    if(v.state==BleAdhocService::State::Advertising||v.state==BleAdhocService::State::Pairing){
      text(c,"GERAET: Galaxy OS",17,80,grey);
      char pin[24];snprintf(pin,sizeof(pin),"PIN: %06lu",static_cast<unsigned long>(v.pin));
      text(c,pin,17,101,cyan,&lgfx::fonts::Font2);
    }else if(v.state==BleAdhocService::State::Connected){
      text(c,"AUTHENTIFIZIERT / NUS UART",17,80,grey);
    }
  }
  c.fillRoundRect(17,135,286,20,3,blue);
  text(c,"BACK | KLICK: OK",24,141,white,&lgfx::fonts::Font0,blue);
}
}
