#pragma once
#include "CwDecoderService.h"
#include "../programmes/ManualTuning.h"
#include "../radio/DecoderFrequencyList.h"

namespace CwSession {
constexpr uint8_t kPage=21,kActionCount=7;
enum class Stage:uint8_t{Idle,Starting,Active,Closing,Error};
struct View {
  Stage stage=Stage::Idle;
  bool actions=false,editing=false,presets=false,spectrum=false,signal=false,busy=false;
  uint8_t action=0,preset=0,volume=0;
  uint32_t frequency=0;
  int bfo=0,wpm=0;
  uint16_t level=0;
  const char* text="";
  const uint8_t* bins=nullptr;
  const char* error="";
};
inline uint8_t presetCount(){uint8_t n=0;for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i)if(kDecoderFrequencyPresets[i].decoder==DecoderKind::CW)++n;return n;}
inline const DecoderFrequencyPreset* presetAt(uint8_t wanted){
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i)
    if(kDecoderFrequencyPresets[i].decoder==DecoderKind::CW){if(!wanted--)return &kDecoderFrequencyPresets[i];}
  return nullptr;
}
class Controller {
public:
  bool active()const{return stage_!=Stage::Idle;}
  bool spectrum()const{return stage_==Stage::Active&&decoderSpectrum_;}
  bool begin(RadioCore& radio,uint32_t now){
    if(active()||!radio.isReady())return false;
    stage_=Stage::Starting;startAt_=now;volumeBefore_=radio.volume();volumeChanged_=false;
    actions_=editing_=presets_=decoderSpectrum_=false;action_=preset_=0;
    previewValid_=previewPending_=previewActive_=false;applyKind_=ApplyKind::None;closing_=false;
    error_="";return true;
  }
  View view(const RadioCore& radio,const CwDecoderService& service)const{
    View v;v.stage=stage_;v.actions=actions_;v.editing=editing_;v.presets=presets_;
    v.spectrum=decoderSpectrum_;v.signal=service.signal();v.busy=applyKind_!=ApplyKind::None||previewPending_;
    v.action=action_;v.preset=preset_;v.volume=radio.volume();v.frequency=radio.snapshot().frequencyKHz;
    v.bfo=radio.bfoOffsetHz();v.wpm=service.wpm();v.level=service.audioLevel();v.text=service.text();v.bins=service.spectrumBins();v.error=error_;
    return v;
  }
  bool close(RadioCore& radio,CwDecoderService& service){
    if(!active())return true;
    closing_=true;stage_=Stage::Closing;service.exit();decoderSpectrum_=false;previewPending_=false;
    if(previewValid_&&applyKind_==ApplyKind::None)startRestore(radio);return false;
  }
  // Returns true only after worker retired, receiver/volume restored.
  bool tick(RadioCore& radio,CwDecoderService& service,bool resourcesReady,bool wifiOff,uint32_t now){
    if(stage_==Stage::Starting){
      if(now-startAt_>=10000){fail("AUDIO / WLAN BUSY");return false;}
      if(!resourcesReady||!wifiOff)return false;
      if(radio.volume()<50){if(!radio.setVolume(50)){fail("VOLUME FAILED");return false;}volumeChanged_=true;}
      if(!service.enter(wifiOff)){restoreVolume(radio);fail("AUDIO INPUT UNAVAILABLE");return false;}
      stage_=Stage::Active;return false;
    }
    if(stage_==Stage::Idle)return false;
    service.update(now);
    if(applyKind_!=ApplyKind::None){
      const auto outcome=apply_.tick(radio);
      if(outcome==ManualTuning::Apply::Result::Running)return false;
      const auto kind=applyKind_;applyKind_=ApplyKind::None;
      if(outcome!=ManualTuning::Apply::Result::Done){
        if(kind==ApplyKind::Restore){service.exit();fail("RADIO RESTORE FAILED");return false;}
        error_="CW PRESET FAILED";startRestore(radio);return false;
      }
      if(kind==ApplyKind::Restore){
        if(!radio.restoreAudioOutputState(original_.audio)){service.exit();fail("AUDIO RESTORE FAILED");return false;}
        previewValid_=previewActive_=previewPending_=false;presets_=false;service.resetDecoder();
      }else if(closing_){startRestore(radio);return false;}
      else if(kind==ApplyKind::Commit){
        if(!radio.restoreAudioOutputState(original_.audio)){error_="AUDIO RESTORE FAILED";startRestore(radio);return false;}
        previewValid_=previewActive_=previewPending_=false;presets_=false;service.resetDecoder();
      }else{
        previewActive_=true;
        if(!radio.setAudioOutputState(true,false)){error_="PREVIEW AUDIO FAILED";startRestore(radio);return false;}
        service.resetDecoder();
      }
    }
    if(stage_==Stage::Closing){
      if(previewValid_){startRestore(radio);return false;}
      if(!service.retire())return false;
      if(!restoreVolume(radio)){fail("VOLUME RESTORE FAILED");return false;}
      stage_=Stage::Idle;return true;
    }
    if(stage_==Stage::Active&&presets_&&previewPending_&&now-previewAt_>=2000){
      previewPending_=false;beginPreset(radio,false);
    }
    return false;
  }
  void rotate(int16_t delta,RadioCore& radio,CwDecoderService& service,uint32_t now){
    if(stage_!=Stage::Active||!delta||applyKind_!=ApplyKind::None)return;
    if(!actions_){
      if(ManualTuning::ssb(radio.snapshot().modulation)){
        const int32_t bfo=static_cast<int32_t>(radio.bfoOffsetHz())+static_cast<int32_t>(delta)*10;
        radio.setBfoOffsetHz(static_cast<int16_t>(constrain(bfo,-16000,16000)));
      }
      return;
    }
    if(presets_){
      if(previewActive_&&!radio.setAudioOutputState(false,true)){error_="PREVIEW MUTE FAILED";startRestore(radio);return;}
      preset_=wrap(preset_,delta>0?1:-1,presetCount()+1);
      previewPending_=preset_!=0;previewAt_=now;return;
    }
    if(editing_){const int next=constrain(static_cast<int>(radio.volume())+delta,0,63);if(radio.setVolume(next))volumeChanged_=true;return;}
    action_=wrap(action_,delta,kActionCount);
  }
  void click(RadioCore& radio,CwDecoderService& service){
    if(stage_==Stage::Error){close(radio,service);return;}
    if(stage_!=Stage::Active||applyKind_!=ApplyKind::None)return;
    if(!actions_){actions_=true;editing_=false;action_=0;return;}
    if(presets_){
      if(!preset_){previewPending_=false;startRestore(radio);}
      else{previewPending_=false;if(previewActive_&&appliedPreset_==preset_){
        if(!radio.restoreAudioOutputState(original_.audio)){error_="AUDIO RESTORE FAILED";startRestore(radio);return;}
        previewActive_=previewValid_=false;presets_=false;service.resetDecoder();
      }else beginPreset(radio,true);}
      return;
    }
    if(editing_){editing_=false;return;}
    switch(action_){
      case 0:
        if(!ManualTuning::captureState(radio,original_)){error_="RADIO STATE UNAVAILABLE";return;}
        previewValid_=true;previewPending_=previewActive_=false;presets_=true;preset_=0;break;
      case 1:editing_=true;break;
      case 2:service.clearText();break;
      case 3:service.resetDecoder();break;
      case 4:service.setSpectrum(!decoderSpectrum_);decoderSpectrum_=service.spectrumEnabled();break;
      case 5:actions_=false;break;
      case 6:close(radio,service);break;
    }
  }
private:
  enum class ApplyKind:uint8_t{None,Preview,Commit,Restore};
  Stage stage_=Stage::Idle;ApplyKind applyKind_=ApplyKind::None;
  bool actions_=false,editing_=false,presets_=false,decoderSpectrum_=false,closing_=false,volumeChanged_=false;
  bool previewValid_=false,previewPending_=false,previewActive_=false;
  uint8_t action_=0,preset_=0,appliedPreset_=0,volumeBefore_=0;
  uint32_t startAt_=0,previewAt_=0;
  const char* error_="";
  ManualTuning::State original_{};ManualTuning::Apply apply_;
  static uint8_t wrap(uint8_t index,int delta,int count){int n=(static_cast<int>(index)+delta)%count;return static_cast<uint8_t>(n<0?n+count:n);}
  void fail(const char* msg){error_=msg;stage_=Stage::Error;}
  bool restoreVolume(RadioCore& radio){if(!volumeChanged_)return true;if(!radio.setVolume(volumeBefore_))return false;volumeChanged_=false;return true;}
  void startRestore(RadioCore& radio){
    previewPending_=false;
    if(!previewValid_){presets_=false;return;}
    if(!previewActive_&&applyKind_==ApplyKind::None){
      if(!radio.restoreAudioOutputState(original_.audio)){fail("AUDIO RESTORE FAILED");return;}
      previewValid_=false;presets_=false;return;
    }
    if(!radio.setAudioOutputState(false,true)){fail("RESTORE MUTE FAILED");return;}
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);applyKind_=ApplyKind::Restore;
  }
  void beginPreset(RadioCore& radio,bool commit){
    const auto* preset=presetAt(preset_-1);
    if(!preset||!previewValid_){error_="CW PRESET INVALID";return;}
    auto target=ManualTuning::broadbandPreset(radio,preset->modulation,preset->frequencyKHz);
    // Galaxy's existing CW presets already map ATS hardware bandwidth
    // property 4 (500 Hz) to Galaxy choice 0. Do not edit FT8 presets.
    target.bandwidth=preset->bandwidthChoice;
    if(!ManualTuning::valid(target,radio)||!radio.setAudioOutputState(false,true)){error_="CW PRESET INVALID";startRestore(radio);return;}
    previewActive_=true;appliedPreset_=preset_;apply_.begin(target,preset->bfoOffsetHz,original_.ssbBandwidth,original_.patch);
    applyKind_=commit?ApplyKind::Commit:ApplyKind::Preview;
  }
};
}
