#pragma once
#include "ManualTuning.h"
#include "FrequencyDigits.h"
namespace DualRx {
constexpr uint8_t kPage=79;
enum class Stage:uint8_t { Idle,InputA,InputB,Start,Monitoring,Error,RestoreError };
enum class Click:uint8_t { Stay,Start,Exit };
struct View {
  Stage stage=Stage::Idle;FrequencyDigits::Input input{};VfoRecord::Bounds bounds{};
  uint32_t freq[2]={},original=0;int16_t rssi[2]={-1,-1},snr[2]={-1,-1};
  bool valid[2]={false,false},startSelected=true,hold=false,fm=false,busy=false;
  uint8_t current=0;RadioModulation mode=RadioModulation::FM;
};
// Single SI4735, true alternating monitoring within the CURRENT band/mode.
// No rapid cross-mode DSP patch reloads, no second receiver claim.
class Service {
public:
  bool active()const{return v_.stage!=Stage::Idle;}
  bool ownsRadio()const{return owned_;}
  uint32_t originalFrequency()const{return v_.original;}
  View view()const{return v_;}
  void open(const RadioCore& radio){
    if(active())return;
    v_=View{};v_.stage=Stage::InputA;
    if(!radio.isReady()){v_.stage=Stage::Error;return;}
    band_=radio.currentBandIndex();v_.mode=radio.snapshot().modulation;v_.fm=v_.mode==RadioModulation::FM;
    v_.bounds=ManualTuning::bounds(band_,v_.mode,radio.fmRegion());
    v_.freq[0]=radio.snapshot().frequencyKHz;
    if(!VfoRecord::contains(v_.bounds,v_.freq[0])){v_.stage=Stage::Error;return;}
    uint32_t step=radio.snapshot().tuningStepKHz;
    if(!step||step%v_.bounds.quantum)step=v_.bounds.quantum;
    v_.freq[1]=step<=v_.bounds.high-v_.freq[0]?v_.freq[0]+step:
      step<=v_.freq[0]-v_.bounds.low?v_.freq[0]-step:v_.freq[0];
    v_.input.reset(v_.fm);v_.startSelected=true;
  }
  void rotate(int16_t delta){
    if(v_.stage==Stage::InputA||v_.stage==Stage::InputB)v_.input.rotate(delta);
    else if(v_.stage==Stage::Start&&delta)v_.startSelected=!v_.startSelected;
  }
  Click click(){
    if(v_.stage==Stage::InputA||v_.stage==Stage::InputB){
      const auto action=v_.input.click();
      if(action==FrequencyDigits::Input::Result::Back)return Click::Exit;
      if(action!=FrequencyDigits::Input::Result::Ok)return Click::Stay;
      const uint8_t slot=v_.stage==Stage::InputA?0:1;uint32_t f=v_.freq[slot];
      if((v_.input.text[0]&&!FrequencyDigits::parse(v_.input.text,v_.fm,f))||
        !VfoRecord::contains(v_.bounds,f)||(slot==1&&f==v_.freq[0])){
        v_.input.error=true;return Click::Stay;
      }
      v_.freq[slot]=f;
      if(!slot){v_.stage=Stage::InputB;v_.input.reset(v_.fm);}
      else{v_.stage=Stage::Start;v_.startSelected=true;}
      return Click::Stay;
    }
    if(v_.stage==Stage::Start)return v_.startSelected?Click::Start:Click::Exit;
    return Click::Exit;
  }
  bool start(RadioCore& radio,bool allowed){
    if(v_.stage!=Stage::Start)return false;
    if(!allowed){v_.busy=true;return false;}
    v_.busy=false;
    if(!matches(radio)||v_.freq[0]==v_.freq[1]||
      !VfoRecord::contains(v_.bounds,v_.freq[0])||!VfoRecord::contains(v_.bounds,v_.freq[1])||
      !radio.captureAudioOutputState(audio_)){
      v_.stage=Stage::Error;return false;
    }
    v_.original=radio.snapshot().frequencyKHz;
    if(!VfoRecord::contains(v_.bounds,v_.original)){v_.stage=Stage::Error;return false;}
    owned_=true;v_.stage=Stage::Monitoring;v_.current=0;waiting_=false;nextAt_=millis();
    return true;
  }
  void tick(RadioCore& radio,bool allowed,uint32_t now){
    if(v_.stage!=Stage::Monitoring||!owned_)return;
    if(!allowed||!matches(radio)){v_.stage=Stage::RestoreError;return;}
    if(static_cast<int32_t>(now-nextAt_)<0)return;
    const auto target=v_.freq[v_.current];
    if(!waiting_){
      if(!radio.setAudioOutputState(false,true)){fail(radio);return;}
      const bool tuned=radio.tune(target)&&radio.snapshot().frequencyKHz==target;
      const bool audioOk=radio.restoreAudioOutputState(audio_);
      if(!tuned||!audioOk){fail(radio);return;}
      waiting_=true;v_.hold=false;nextAt_=millis()+560;return;
    }
    const auto& s=radio.snapshot();
    if(s.frequencyKHz!=target){fail(radio);return;}
    v_.rssi[v_.current]=s.rssi;v_.snr[v_.current]=s.snr;
    v_.valid[v_.current]=s.rssi>=0;
    if(s.rssi>=25){v_.hold=true;nextAt_=now+1200;return;}
    v_.hold=false;v_.current^=1;waiting_=false;nextAt_=now;
  }
  bool close(RadioCore& radio,bool allowed){
    if(owned_){
      if(!allowed||!matches(radio)){v_.stage=Stage::RestoreError;return false;}
      const bool muteOk=radio.setAudioOutputState(false,true);
      const bool tuneOk=muteOk&&(radio.snapshot().frequencyKHz==v_.original||
        (radio.tune(v_.original)&&radio.snapshot().frequencyKHz==v_.original));
      const bool audioOk=radio.restoreAudioOutputState(audio_);
      if(!tuneOk||!audioOk){v_.stage=Stage::RestoreError;return false;}
    }
    owned_=false;v_.stage=Stage::Idle;return true;
  }
private:
  View v_{};uint8_t band_=0;bool owned_=false,waiting_=false;uint32_t nextAt_=0;TunerAudioOutputState audio_{};
  bool matches(const RadioCore& radio)const{
    const auto current=ManualTuning::bounds(band_,v_.mode,radio.fmRegion());
    return radio.isReady()&&radio.currentBandIndex()==band_&&radio.snapshot().modulation==v_.mode&&
      current.low==v_.bounds.low&&current.high==v_.bounds.high;
  }
  void fail(RadioCore& radio){
    if(close(radio,true))v_.stage=Stage::Error;
  }
};
}
