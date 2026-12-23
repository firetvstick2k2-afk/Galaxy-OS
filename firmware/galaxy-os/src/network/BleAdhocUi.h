#pragma once
#include "BleAdhocService.h"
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
  if(v.hidPending){
    text(c,"HID *",17,48,white,&lgfx::fonts::Font2);
    text(c,"HID ist noch nicht portiert.",17,78,grey);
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
