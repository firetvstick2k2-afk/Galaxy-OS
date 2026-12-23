#pragma once
#include <stdint.h>
#include <stddef.h>

namespace BleHidInput {
enum class Model : uint8_t { None, MiniKeyboard, Vol20 };
enum Press : uint8_t { Next=1,Prev=2,Up=4,Down=8,Play=16 };
inline Model identify(const uint8_t* b,size_t n) {
  if(!b||n!=7)return Model::None;
  constexpr uint8_t mini[]={0x02,0xac,0x05,0x2c,0x02,0x1b,0x01};
  constexpr uint8_t vol[]={0x01,0xd7,0x07,0x00,0x00,0x10,0x01};
  bool m=true,v=true;
  for(size_t i=0;i<7;++i){m=m&&b[i]==mini[i];v=v&&b[i]==vol[i];}
  return m?Model::MiniKeyboard:v?Model::Vol20:Model::None;
}
inline uint16_t reportHandle(Model m){return m==Model::MiniKeyboard?50:m==Model::Vol20?56:0;}
inline bool decode(Model m,uint16_t raw,size_t n,uint8_t& mask){
  mask=0;
  if(m==Model::MiniKeyboard){
    if(n!=2)return false;
    switch(raw){case 0x00b5:mask=Next;break;case 0x00b6:mask=Prev;break;
      case 0x00e9:mask=Up;break;case 0x00ea:mask=Down;break;case 0x00cd:mask=Play;break;default:break;}
    return true;
  }
  if(m==Model::Vol20){
    if(n<2||n>64)return false;
    if(raw&(1<<0))mask|=Down;if(raw&(1<<1))mask|=Up;
    if(raw&(1<<3))mask|=Prev;if(raw&(1<<4))mask|=Next;if(raw&(1<<5))mask|=Play;
    return true;
  }
  return false;
}
struct Event { int8_t delta=0; bool held=false,click=false,longPress=false; };
// Consumer-report mapper follows the two reference remotes. Each rising edge
// moves once; held scan keys and Play+volume are virtual pushed rotations.
class Mapper {
public:
  void reset(){pressed_=0;playAt_=0;pendingClickAt_=0;pendingClick_=false;ignoreRelease_=false;virtualPushUntil_=0;}
  Event feed(Model model,uint8_t mask,uint32_t now){
    Event e;
    const bool oldPlay=(pressed_&Play)!=0;
    const bool release=mask==0;
    if((mask&Play)&&!oldPlay){playAt_=now;ignoreRelease_=false;}
    if(oldPlay&&!release)mask|=Play;
    const uint8_t edges=mask&~pressed_;
    if(edges&(Up|Next))++e.delta;
    if(edges&(Down|Prev))--e.delta;
    if((edges&(Next|Prev))||(oldPlay&&(edges&(Up|Down))))virtualPushUntil_=now+150;
    e.held=e.delta&&((edges&(Next|Prev))||(oldPlay&&(edges&(Up|Down)))||(virtualPushUntil_&&static_cast<int32_t>(virtualPushUntil_-now)>0));
    if(oldPlay&&(edges&(Up|Down)))ignoreRelease_=true;
    if(release&&oldPlay){
      const uint32_t held=now-playAt_;
      if(ignoreRelease_){ignoreRelease_=false;pendingClick_=false;}
      else if(held>=500){e.longPress=true;pendingClick_=false;}
      else if(held>=50){e.click=true;pendingClick_=false;}
      else if(model==Model::MiniKeyboard&&pendingClick_&&now-pendingClickAt_<400){
        e.longPress=true;pendingClick_=false;
      }else if(model==Model::MiniKeyboard){pendingClick_=true;pendingClickAt_=now;}
      else e.click=true;
      playAt_=0;
    }
    pressed_=mask;return e;
  }
  Event tick(uint32_t now){
    Event e;if(pendingClick_&&now-pendingClickAt_>=400){pendingClick_=false;e.click=true;}return e;
  }
private:
  uint8_t pressed_=0;uint32_t playAt_=0,pendingClickAt_=0,virtualPushUntil_=0;
  bool pendingClick_=false,ignoreRelease_=false;
};
}
