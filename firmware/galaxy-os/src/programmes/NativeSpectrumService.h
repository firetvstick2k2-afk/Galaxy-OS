#pragma once
#include "SpectrumPlan.h"
#include "FrequencyDigits.h"
#include "ManualTuning.h"
#include "../system/MemoryManager.h"
#include <string.h>
#include <new>

namespace NativeSpectrum {
constexpr uint8_t kVhfPage=80,kAllPage=81;
enum class Stage:uint8_t { Idle,InputStart,InputEnd,Configuring,Sweeping,RestoringGraph,Graph,Previewing,Accepting,RestoringExit,Error,RestoreError };
enum class Click:uint8_t { Stay,Start,Exit,AbortSweep,Accept };
struct View {
  Stage stage=Stage::Idle;FrequencyDigits::Input input{};VfoRecord::Bounds bounds{};
  Plan plan{};const Point* points=nullptr;RadioModulation mode=RadioModulation::FM;
  bool vhf=true,busy=false,partial=false;
  uint16_t step=100,count=0,selected=0;
  uint32_t first=0,last=0,original=0;
};
// Isolated native spectrum (not RF Waterfall, scan service or a Web scanner).
// A sweep uses the ATS tune-complete approach through a scoped RadioCore API.
// One status poll per tick; missing/late samples remain gaps, never stale RSSI.
class Service {
public:
  bool active()const{return v_.stage!=Stage::Idle;}
  bool ownsRadio()const{return owned_;}
  bool sampling()const{return owned_&&v_.stage==Stage::Sweeping;}
  bool accepted()const{return accepted_;}
  uint32_t originalFrequency()const{return v_.original;}
  bool vhf()const{return v_.vhf;}
  View view()const{auto v=v_;v.points=points_;return v;}
  void open(bool vhf,const RadioCore& radio){
    if(active())return;
    v_=View{};v_.vhf=vhf;v_.stage=Stage::InputStart;accepted_=false;stepIndex_=0;
    region_=radio.fmRegion();
    v_.mode=vhf?RadioModulation::FM:RadioModulation::AM;
    updateBounds();
    v_.step=vhf?100:kAllSteps[0];
    if(vhf){
      v_.first=region_==0?88000:v_.bounds.low;
      v_.last=v_.bounds.high;
    }else{v_.first=7100;v_.last=7600;}
    v_.input.reset(vhf);
    if(!radio.isReady()||!v_.bounds.quantum)v_.stage=Stage::Error;
  }
  void rotate(int16_t delta,RadioCore& radio,bool allowed){
    if(!delta)return;
    if(v_.stage==Stage::InputStart||v_.stage==Stage::InputEnd){
      if(v_.vhf){v_.input.rotate(delta);return;}
      const int dir=delta>0?1:-1;int next=(v_.input.index+dir+17)%17;if(next==14)next=(next+dir+17)%17;
      v_.input.index=static_cast<uint8_t>(next);return;
    }
    if(v_.stage!=Stage::Graph||!allowed||!owned_)return;
    const auto next=peak(points_,v_.count,v_.selected,delta>0?1:-1);
    if(next==v_.selected)return;
    const Slot target=selectionSlot(next);
    if(!ManualTuning::valid(target,radio)||!radio.setAudioOutputState(false,true)){beginRestore(radio,true,false);return;}
    v_.selected=next;
    apply_.begin(target,0,original_.ssbBandwidth,original_.patch);
    v_.stage=Stage::Previewing;
  }
  Click click(){
    if(v_.stage==Stage::InputStart||v_.stage==Stage::InputEnd){
      if(!v_.vhf&&v_.input.index==16){
        v_.mode=v_.mode==RadioModulation::AM?RadioModulation::USB:
          v_.mode==RadioModulation::USB?RadioModulation::LSB:RadioModulation::AM;
        updateBounds();v_.first=7100;v_.last=7600;v_.stage=Stage::InputStart;v_.input.reset(false);v_.input.index=16;return Click::Stay;
      }
      if(!v_.vhf&&v_.input.index==13){stepIndex_=(stepIndex_+1)%8;v_.step=kAllSteps[stepIndex_];v_.input.error=false;return Click::Stay;}
      const auto action=v_.input.click();
      if(action==FrequencyDigits::Input::Result::Back)return Click::Exit;
      if(action!=FrequencyDigits::Input::Result::Ok)return Click::Stay;
      const bool first=v_.stage==Stage::InputStart;
      uint32_t f=first?v_.first:v_.last;
      if((v_.input.text[0]&&!FrequencyDigits::parse(v_.input.text,v_.vhf,f))||!VfoRecord::contains(v_.bounds,f)){
        v_.input.error=true;return Click::Stay;
      }
      if(first){v_.first=f;v_.stage=Stage::InputEnd;v_.input.reset(v_.vhf);return Click::Stay;}
      const auto requested=plan(v_.bounds,v_.first,f,v_.step,v_.vhf);
      if(!requested.count){v_.input.error=true;return Click::Stay;}
      v_.last=f;v_.plan=requested;return Click::Start;
    }
    if(v_.stage==Stage::Sweeping)return Click::AbortSweep;
    if(v_.stage==Stage::Graph)return Click::Accept;
    return Click::Exit;
  }
  bool start(RadioCore& radio,bool allowed){
    if(v_.stage!=Stage::InputEnd||!v_.plan.count)return false;
    if(!allowed){v_.busy=true;return false;}
    v_.busy=false;
    const auto target=ManualTuning::broadbandPreset(radio,v_.mode,v_.plan.first);
    const auto actualBounds=ManualTuning::bounds(target.band,v_.mode,radio.fmRegion());
    if(!ManualTuning::valid(target,radio)||!plan(actualBounds,v_.plan.first,v_.plan.last,v_.step,v_.vhf).count||
       !ManualTuning::captureState(radio,original_)){
      v_.stage=Stage::Error;return false;
    }
    points_=static_cast<Point*>(MemoryManager::allocate(sizeof(Point)*v_.plan.count,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"NativeSpectrum"));
    if(!points_){v_.stage=Stage::Error;return false;}
    for(uint16_t n=0;n<v_.plan.count;++n)new(points_+n)Point{};
    if(!radio.setAudioOutputState(false,true)){release();v_.stage=Stage::Error;return false;}
    target_=target;v_.original=original_.slot.frequency;owned_=true;v_.count=0;v_.selected=0;waiting_=false;
    v_.stage=Stage::Configuring;
    apply_.begin(target_,0,original_.ssbBandwidth,original_.patch);
    return true;
  }
  void abortSweep(RadioCore& radio,bool allowed){
    if(!allowed){v_.stage=Stage::RestoreError;return;}
    if(v_.stage==Stage::Sweeping){
      v_.partial=v_.count<v_.plan.count;finishSweep(radio);
    }
  }
  void accept(RadioCore& radio,bool allowed){
    if(!allowed){v_.stage=Stage::RestoreError;return;}
    if(v_.stage!=Stage::Graph||!points_||!v_.count||points_[v_.selected].rssi==kMissing)return;
    const Slot target=selectionSlot(v_.selected);
    if(!ManualTuning::valid(target,radio)||!radio.setAudioOutputState(false,true)){beginRestore(radio,true,false);return;}
    apply_.begin(target,0,original_.ssbBandwidth,original_.patch);v_.stage=Stage::Accepting;
  }
  bool close(RadioCore& radio,bool allowed){
    if(!owned_){release();v_.stage=Stage::Idle;return true;}
    if(!allowed){v_.stage=Stage::RestoreError;return false;}
    if(v_.stage!=Stage::RestoringExit)beginRestore(radio,false,false);
    return false;
  }
  // Returns true only after successful exit/accept with audio restored.
  bool tick(RadioCore& radio,bool allowed,uint32_t now){
    if(!owned_||v_.stage==Stage::RestoreError)return false;
    if(!allowed){release();v_.stage=Stage::RestoreError;return false;}
    if(v_.stage==Stage::Graph)return false;
    if(v_.stage==Stage::Sweeping){
      if(radio.currentBandIndex()!=target_.band||radio.snapshot().modulation!=v_.mode||
        radio.patchProfile()!=original_.patch){release();v_.stage=Stage::RestoreError;return false;}
      if(!waiting_){
        expected_=v_.plan.frequency(v_.count);
        if(!radio.beginSpectrumPoint(expected_)||radio.snapshot().frequencyKHz!=expected_){beginRestore(radio,true,false);return false;}
        tunedAt_=lastStatusAt_=millis();waiting_=true;return false;
      }
      if(now-lastStatusAt_<10)return false;
      lastStatusAt_=now;
      int16_t rssi=-1,snr=-1;
      const bool measured=radio.readSpectrumPoint(expected_,rssi,snr);
      if(!measured&&now-tunedAt_<350)return false;
      auto& point=points_[v_.count];
      if(measured){
        if(rssi>=0&&rssi<kMissing)point.rssi=static_cast<uint8_t>(rssi);
        if(snr>=0&&snr<kMissing)point.snr=static_cast<uint8_t>(snr);
      }
      waiting_=false;if(++v_.count>=v_.plan.count)finishSweep(radio);
      return false;
    }
    const auto result=apply_.tick(radio);
    if(result==ManualTuning::Apply::Result::Running)return false;
    const Stage stage=v_.stage;
    if(stage==Stage::Configuring){
      if(result==ManualTuning::Apply::Result::Done){v_.stage=Stage::Sweeping;waiting_=false;}
      else beginRestore(radio,true,false);
      return false;
    }
    const bool audioOk=radio.restoreAudioOutputState(original_.audio);
    if(stage==Stage::RestoringExit||stage==Stage::RestoringGraph){
      if(result!=ManualTuning::Apply::Result::Done||!audioOk){release();v_.stage=Stage::RestoreError;return false;}
      if(stage==Stage::RestoringGraph){v_.stage=Stage::Graph;return false;}
      release();owned_=false;v_.stage=restoreAfterError_?Stage::Error:Stage::Idle;
      return !restoreAfterError_;
    }
    if(stage==Stage::Previewing||stage==Stage::Accepting){
      if(result!=ManualTuning::Apply::Result::Done||!audioOk){beginRestore(radio,true,false);return false;}
      if(stage==Stage::Previewing){v_.stage=Stage::Graph;return false;}
      release();owned_=false;accepted_=true;v_.stage=Stage::Idle;return true;
    }
    return false;
  }
private:
  using Slot=VfoRecord::Slot;
  View v_{};Point* points_=nullptr;
  ManualTuning::State original_{};Slot target_{};ManualTuning::Apply apply_;
  uint8_t region_=0,stepIndex_=0;
  bool owned_=false,waiting_=false,restoreAfterError_=false,accepted_=false;
  uint32_t tunedAt_=0,lastStatusAt_=0,expected_=0;
  void updateBounds(){v_.bounds=ManualTuning::bounds(ManualTuning::broadband(v_.mode),v_.mode,region_);}
  void release(){if(points_){MemoryManager::deallocate(points_);points_=nullptr;}}
  Slot selectionSlot(uint16_t n)const{auto p=target_;p.frequency=v_.plan.frequency(n);return p;}
  void finishSweep(RadioCore& radio){
    bool valid=false;for(uint16_t n=0;n<v_.count;++n)if(points_[n].rssi!=kMissing){valid=true;break;}
    if(!valid){beginRestore(radio,true,false);return;}
    v_.selected=midpoint(points_,v_.count);beginRestore(radio,false,true);
  }
  void beginRestore(RadioCore& radio,bool failed,bool toGraph){
    waiting_=false;restoreAfterError_=failed;
    if(failed)release();
    if(!radio.setAudioOutputState(false,true)){release();v_.stage=Stage::RestoreError;return;}
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);
    v_.stage=toGraph?Stage::RestoringGraph:Stage::RestoringExit;
  }
};
}
