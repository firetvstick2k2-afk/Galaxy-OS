#pragma once
#include "ManualTuning.h"
#include "FrequencyDigits.h"
namespace DualRx {
constexpr uint8_t kPage=79;
enum class Stage:uint8_t { Idle,InputA,InputB,Start,Configuring,Monitoring,Restoring,Error,RestoreError };
enum class Click:uint8_t { Stay,Start,Exit };
struct View {
  Stage stage=Stage::Idle;FrequencyDigits::Input input{};VfoRecord::Bounds bounds{};
  uint32_t freq[2]={},original=0;int16_t rssi[2]={-1,-1},snr[2]={-1,-1};
  bool valid[2]={false,false},startSelected=true,hold=false,fm=false,busy=false;
  uint8_t current=0;RadioModulation mode=RadioModulation::FM;
};
// One shared modulation across its full hardware range. Configure the wide
// ALL/VHF receiver once at entry; from then on alternate ONLY frequencies.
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
    region_=radio.fmRegion();initial_=radio.snapshot().frequencyKHz;
    selectMode(radio.snapshot().modulation);
  }
  void rotate(int16_t delta){
    if(v_.stage==Stage::InputA||v_.stage==Stage::InputB)v_.input.rotate(delta);
    else if(v_.stage==Stage::Start&&delta)v_.startSelected=!v_.startSelected;
  }
  Click click(){
    if(v_.stage==Stage::InputA||v_.stage==Stage::InputB){
      // A stage chooses ONE common mode. B is locked to the same mode.
      if(v_.input.index==13&&v_.stage==Stage::InputA){
        selectMode(static_cast<RadioModulation>((static_cast<uint8_t>(v_.mode)+1)%4));v_.input.index=13;
        return Click::Stay;
      }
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
    const auto target=ManualTuning::broadbandPreset(radio,v_.mode,v_.freq[0]);
    const auto currentBounds=ManualTuning::bounds(target.band,v_.mode,radio.fmRegion());
    if(v_.freq[0]==v_.freq[1]||currentBounds.low!=v_.bounds.low||currentBounds.high!=v_.bounds.high||
      !ManualTuning::valid(target,radio)||!VfoRecord::contains(currentBounds,v_.freq[1])||
      !ManualTuning::captureState(radio,original_)){
      v_.stage=Stage::Error;return false;
    }
    if(!radio.setAudioOutputState(false,true)){v_.stage=Stage::Error;return false;}
    band_=target.band;v_.original=original_.slot.frequency;
    owned_=true;v_.stage=Stage::Configuring;v_.current=0;waiting_=false;
    apply_.begin(target,original_.bfo,original_.ssbBandwidth,original_.patch);
    return true;
  }
  // Returns true only after successful exit/restoration.
  bool tick(RadioCore& radio,bool allowed,uint32_t now){
    if(!owned_||v_.stage==Stage::RestoreError)return false;
    if(!allowed){v_.stage=Stage::RestoreError;return false;}
    if(v_.stage==Stage::Configuring||v_.stage==Stage::Restoring){
      const auto result=apply_.tick(radio);
      if(result==ManualTuning::Apply::Result::Running)return false;
      if(v_.stage==Stage::Configuring){
        if(result==ManualTuning::Apply::Result::Done&&radio.restoreAudioOutputState(original_.audio)){
          v_.stage=Stage::Monitoring;waiting_=true;nextAt_=millis()+560;return false;
        }
        beginRestore(radio,true);return false;
      }
      const bool audioOk=radio.restoreAudioOutputState(original_.audio);
      if(result==ManualTuning::Apply::Result::Done&&audioOk){
        owned_=false;v_.stage=restoreAfterError_?Stage::Error:Stage::Idle;return !restoreAfterError_;
      }
      v_.stage=Stage::RestoreError;return false;
    }
    if(v_.stage!=Stage::Monitoring)return false;
    if(!matches(radio)){v_.stage=Stage::RestoreError;return false;}
    if(static_cast<int32_t>(now-nextAt_)<0)return false;
    const auto target=v_.freq[v_.current];
    if(!waiting_){
      if(!radio.setAudioOutputState(false,true)){beginRestore(radio,true);return false;}
      const bool tuned=radio.tune(target)&&radio.snapshot().frequencyKHz==target;
      const bool audioOk=radio.restoreAudioOutputState(original_.audio);
      if(!tuned||!audioOk){beginRestore(radio,true);return false;}
      waiting_=true;v_.hold=false;nextAt_=millis()+560;return false;
    }
    const auto& s=radio.snapshot();
    if(s.frequencyKHz!=target){beginRestore(radio,true);return false;}
    v_.rssi[v_.current]=s.rssi;v_.snr[v_.current]=s.snr;
    v_.valid[v_.current]=s.rssi>=0;
    if(s.rssi>=25){v_.hold=true;nextAt_=now+1200;return false;}
    v_.hold=false;v_.current^=1;waiting_=false;nextAt_=now;return false;
  }
  bool close(RadioCore& radio,bool allowed){
    if(!owned_){v_.stage=Stage::Idle;return true;}
    if(!allowed){v_.stage=Stage::RestoreError;return false;}
    if(v_.stage!=Stage::Restoring)beginRestore(radio,false);
    return false;
  }
private:
  View v_{};uint8_t band_=0,region_=0;uint32_t initial_=0;
  bool owned_=false,waiting_=false,restoreAfterError_=false;
  uint32_t nextAt_=0;ManualTuning::State original_{};ManualTuning::Apply apply_;
  void selectMode(RadioModulation mode){
    v_.mode=mode;v_.fm=mode==RadioModulation::FM;band_=ManualTuning::broadband(mode);
    v_.bounds=ManualTuning::bounds(band_,mode,region_);
    if(!v_.bounds.quantum){v_.stage=Stage::Error;return;}
    v_.freq[0]=VfoRecord::contains(v_.bounds,initial_)?initial_:
      mode==RadioModulation::FM?(region_==2?90000:95400):mode==RadioModulation::AM?810:7100;
    v_.freq[1]=mode==RadioModulation::FM?
      (v_.freq[0]+100<=v_.bounds.high?v_.freq[0]+100:v_.freq[0]-100):
      mode==RadioModulation::AM?(v_.freq[0]==6100?810:6100):(v_.freq[0]==7105?7100:7105);
    v_.input.reset(v_.fm);v_.startSelected=true;
  }
  bool matches(const RadioCore& radio)const{
    const auto current=ManualTuning::bounds(band_,v_.mode,radio.fmRegion());
    return radio.isReady()&&radio.currentBandIndex()==band_&&radio.snapshot().modulation==v_.mode&&
      current.low==v_.bounds.low&&current.high==v_.bounds.high&&radio.patchProfile()==original_.patch;
  }
  void beginRestore(RadioCore& radio,bool failed){
    restoreAfterError_=failed;
    if(!radio.setAudioOutputState(false,true)){v_.stage=Stage::RestoreError;return;}
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);
    v_.stage=Stage::Restoring;
  }
};
}
