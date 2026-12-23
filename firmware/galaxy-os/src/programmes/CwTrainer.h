#pragma once
#include <Arduino.h>
#include <esp_random.h>
#include <string.h>

// Local CW trainer: all state lives on the existing sketch/WebServer main loop.
// No audio capture, decoder, network worker, mutex or dynamic allocation.
namespace CwTrainer {
constexpr uint8_t kPage=70;
struct View {
  const char* key="";
  bool active=false,connected=false,backSelected=false,networkAvailable=false;
};
class Service {
  bool active_=false,back_=false,pressed_=false,closeRequested_=false,seen_=false;
  uint32_t seenAt_=0,pressedAt_=0;
  char key_[9]={};
  uint16_t events_[8]={};
  uint8_t head_=0,tail_=0;
  void discardPaddle(){head_=tail_=0;pressed_=false;}
public:
  void open(bool networkAvailable) {
    close();active_=true;back_=!networkAvailable;
    snprintf(key_,sizeof(key_),"%08lX",static_cast<unsigned long>(esp_random()));
  }
  void close(){active_=false;back_=false;closeRequested_=false;seen_=false;key_[0]=0;discardPaddle();}
  bool active()const{return active_;}
  bool authenticated(const char* key)const{
    if(!active_||!key||strlen(key)!=8)return false;
    unsigned diff=0;for(uint8_t i=0;i<8;i++){const char ch=(key[i]>='a'&&key[i]<='f')?static_cast<char>(key[i]-'a'+'A'):key[i];diff|=static_cast<unsigned>(static_cast<uint8_t>(ch)^static_cast<uint8_t>(key_[i]));}
    return diff==0;
  }
  bool recent(uint32_t now)const{return active_&&seen_&&now-seenAt_<2500;}
  void poll(uint32_t now){
    if(!recent(now))discardPaddle();
    seen_=true;seenAt_=now;
  }
  uint16_t take(){if(head_==tail_)return 0;uint16_t out=events_[head_];head_=(head_+1)&7;return out;}
  void requestClose(){if(active_)closeRequested_=true;}
  bool closeRequested()const{return closeRequested_;}
  bool backSelected()const{return back_;}
  void toggleBack(){back_=!back_;discardPaddle();}
  void tick(bool button,bool networkAvailable,uint32_t now) {
    if(!active_)return;
    if(!networkAvailable||!recent(now)||back_){discardPaddle();if(!networkAvailable)seen_=false;return;}
    if(button&&!pressed_){pressed_=true;pressedAt_=now;}
    else if(!button&&pressed_){
      pressed_=false;
      const uint16_t duration=static_cast<uint16_t>(constrain(now-pressedAt_,35UL,2500UL));
      const uint8_t next=(tail_+1)&7;
      if(next!=head_){events_[tail_]=duration;tail_=next;}
    }
  }
  View view(bool networkAvailable,uint32_t now)const{return{key_,active_,networkAvailable&&recent(now),back_,networkAvailable};}
};
}
