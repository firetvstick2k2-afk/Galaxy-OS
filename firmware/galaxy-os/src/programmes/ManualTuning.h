#pragma once
#include "VfoRecord.h"
#include "../radio/RadioCore.h"
namespace ManualTuning {
using Slot=VfoRecord::Slot;
inline bool ssb(RadioModulation m){return m==RadioModulation::LSB||m==RadioModulation::USB;}
inline VfoRecord::Bounds bounds(uint8_t band,RadioModulation mode,uint8_t fmRegion){
  if(band>=BandManager::count())return {0,0,0};
  const auto& b=BandManager::at(band);
  if((b.type==RadioBandType::FM)!=(mode==RadioModulation::FM))return {0,0,0};
  if(mode==RadioModulation::FM)return VfoRecord::fmBounds(fmRegion);
  uint32_t low=b.minimumKHz,high=b.maximumKHz;
  if(ssb(mode)){if(low<1800)low=1800;if(high>30000)high=30000;}
  return {low,high,1};
}
inline uint8_t broadband(RadioModulation mode){
  for(uint8_t n=0;n<BandManager::count();++n){
    const auto type=BandManager::at(n).type;
    if((mode==RadioModulation::FM&&type==RadioBandType::FM)||(mode!=RadioModulation::FM&&type==RadioBandType::ALL))return n;
  }
  return 255;
}
inline Slot capture(const RadioCore& radio){
  Slot s;s.frequency=radio.snapshot().frequencyKHz;s.band=radio.currentBandIndex();
  s.mode=static_cast<uint8_t>(radio.snapshot().modulation);
  s.step=radio.stepChoice();s.bandwidth=ssb(radio.snapshot().modulation)?radio.ssbBandwidthChoice():radio.bandwidthChoice();
  return s;
}
inline bool valid(const Slot& p,const RadioCore& radio){
  return VfoRecord::validShape(p)&&VfoRecord::contains(bounds(p.band,static_cast<RadioModulation>(p.mode),radio.fmRegion()),p.frequency);
}
inline Slot broadbandPreset(const RadioCore& radio,RadioModulation mode,uint32_t frequency){
  auto p=capture(radio);p.frequency=frequency;p.band=broadband(mode);
  if(p.mode!=static_cast<uint8_t>(mode)){
    p.mode=static_cast<uint8_t>(mode);
    p.step=mode==RadioModulation::FM?(radio.fmRegion()==1?3:2):0;
    p.bandwidth=mode==RadioModulation::FM?0:ssb(mode)?radio.ssbBandwidthChoice():4;
  }
  return p;
}
struct State {
  Slot slot{};int16_t bfo=0;uint8_t ssbBandwidth=0,patch=0;
  TunerAudioOutputState audio{};
};
inline bool captureState(const RadioCore& radio,State& s){
  if(!radio.isReady())return false;
  s.slot=capture(radio);s.bfo=radio.bfoOffsetHz();s.ssbBandwidth=radio.ssbBandwidthChoice();s.patch=radio.patchProfile();
  return valid(s.slot,radio)&&radio.captureAudioOutputState(s.audio);
}
// All receiver operations use the existing public API. At most one tuner
// mutation per tick, with exact end-state validation. No raw DSP/tuner writes.
class Apply {
public:
  enum class Result:uint8_t { Idle,Running,Done,Failed };
  void begin(const Slot& p,int16_t bfo,uint8_t ssbBandwidth,uint8_t patch,bool rollback=false){
    target_=p;bfo_=bfo;ssbBandwidth_=ssbBandwidth;patch_=patch;rollback_=rollback;phase_=0;result_=Result::Running;
  }
  Result result()const{return result_;}
  Result tick(RadioCore& radio){
    if(result_!=Result::Running)return result_;
    if(!radio.isReady()||!valid(target_,radio))return result_=Result::Failed;
    const auto mode=static_cast<RadioModulation>(target_.mode);
    bool ok=true;
    if(phase_>0&&radio.patchProfile()!=patch_)return result_=Result::Failed;
    switch(phase_++){
      case 0:
        if(radio.patchProfile()!=patch_)ok=rollback_&&radio.setPatchProfile(patch_);
        break;
      case 1:
        if(radio.currentBandIndex()!=target_.band)ok=radio.selectBand(target_.band);
        break;
      case 2:
        if(radio.snapshot().modulation!=mode&&ssb(mode)&&!radio.canUseModulation(mode))
          ok=radio.tune(target_.frequency); // legal AM tune before entering SSB
        break;
      case 3:
        if(radio.snapshot().modulation!=mode)ok=radio.setModulation(mode);
        break;
      case 4:
        if(radio.snapshot().frequencyKHz!=target_.frequency)ok=radio.tune(target_.frequency);
        break;
      case 5:
        if(radio.stepChoice()!=target_.step)ok=radio.setStepChoice(target_.step);
        break;
      case 6:
        if((ssb(mode)?radio.ssbBandwidthChoice():radio.bandwidthChoice())!=target_.bandwidth)
          ok=radio.setBandwidthChoice(target_.bandwidth);
        break;
      case 7:
        if(!ssb(mode)&&radio.ssbBandwidthChoice()!=ssbBandwidth_)ok=radio.setSsbBandwidthChoice(ssbBandwidth_);
        break;
      case 8:
        if(radio.bfoOffsetHz()!=bfo_)ok=radio.setBfoOffsetHz(bfo_);
        break;
      default:
        return result_=VfoRecord::same(capture(radio),target_)&&radio.bfoOffsetHz()==bfo_&&
          radio.patchProfile()==patch_&&(ssb(mode)||radio.ssbBandwidthChoice()==ssbBandwidth_)?Result::Done:Result::Failed;
    }
    if(!ok)result_=Result::Failed;
    return result_;
  }
private:
  Slot target_{};int16_t bfo_=0;uint8_t ssbBandwidth_=0,patch_=0,phase_=0;
  bool rollback_=false;Result result_=Result::Idle;
};
}
