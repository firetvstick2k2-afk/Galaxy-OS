#pragma once
#include "NavtexService.h"
#include "../../programmes/ManualTuning.h"
#include "../../radio/DecoderFrequencyList.h"

namespace NavtexSession {
constexpr uint8_t kPage=83,kActionCount=5;
enum class Stage:uint8_t{Idle,Starting,Active,Closing,Error};
struct View {
  Stage stage=Stage::Idle;
  bool actions=false,presets=false,signal=false,synced=false,busy=false,mf=false,previewed=false;
  uint8_t action=0,preset=0;
  uint32_t frequency=0;
  navtex::Header header{};
  const char* text="";
  const char* error="";
};
inline uint8_t presetCount(){uint8_t n=0;for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i)if(kDecoderFrequencyPresets[i].decoder==DecoderKind::NAVTEX)++n;return n;}
inline const DecoderFrequencyPreset* presetAt(uint8_t wanted){
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i)if(kDecoderFrequencyPresets[i].decoder==DecoderKind::NAVTEX){if(!wanted)return &kDecoderFrequencyPresets[i];--wanted;}
  return nullptr;
}
inline int8_t indexForDial(uint32_t f){
  for(uint8_t i=0;i<presetCount();++i){const auto* p=presetAt(i);if(p&&p->frequencyKHz==f)return static_cast<int8_t>(i);}
  return -1;
}
class Controller {
public:
  bool active()const{return stage_!=Stage::Idle;}
  bool begin(RadioCore& radio,uint32_t now,int8_t initial=-1){
    if(active()||!ManualTuning::captureState(radio,lastNormal_))return false;
    sessionAudio_=lastNormal_.audio;audioSaved_=true;mf_=false;exitMfPending_=false;
    stage_=Stage::Starting;startAt_=now;initial_=initial;error_="";
    actions_=presets_=previewValid_=previewActive_=previewPending_=closing_=false;
    action_=preset_=0;kind_=ApplyKind::None;return true;
  }
  View view(const RadioCore& radio,const NavtexService& service)const{
    View v;v.stage=stage_;v.actions=actions_;v.presets=presets_;v.signal=service.signal();v.synced=service.synced();
    v.busy=kind_!=ApplyKind::None||previewPending_;v.mf=mf_;v.previewed=previewActive_;v.action=action_;v.preset=preset_;
    v.frequency=radio.snapshot().frequencyKHz;v.header=service.header();v.text=service.text();v.error=error_;
    return v;
  }
  void close(RadioCore& radio,NavtexService& service){
    if(!active())return;
    closing_=true;stage_=Stage::Closing;service.exit();previewPending_=false;
    if(previewValid_&&kind_==ApplyKind::None)restorePreview(radio,service);
  }
  bool tick(RadioCore& radio,NavtexService& service,bool ready,bool wifiOff,uint32_t now){
    if(stage_==Stage::Idle)return false;
    if(stage_==Stage::Starting){
      if(now-startAt_>=10000){fail("AUDIO / WLAN BUSY");return false;}
      if(!ready||!wifiOff)return false;
      if(!radio.setAudioOutputState(true,!(sessionAudio_.amplifierEnabled&&!sessionAudio_.muted))){fail("AUDIO OUTPUT FAILED");return false;}
      if(!service.enter(wifiOff)){radio.restoreAudioOutputState(sessionAudio_);fail("AUDIO INPUT UNAVAILABLE");return false;}
      stage_=Stage::Active;
      if(initial_>=0&&initial_<presetCount()){
        preset_=initial_;initial_=-1;
        if(capturePreview(radio))applyPreset(radio,service,true);
      }
      return false;
    }
    service.update(now);
    if(kind_!=ApplyKind::None){
      const auto outcome=apply_.tick(radio);
      if(outcome==ManualTuning::Apply::Result::Running)return false;
      const auto previous=kind_;kind_=ApplyKind::None;
      if(outcome!=ManualTuning::Apply::Result::Done){
        if(previous==ApplyKind::Restore||previous==ApplyKind::ExitMf){
          // Keep the receiver gate; close retries restore instead of
          // releasing a partly configured MF/SSB receiver.
          service.exit();fail("RADIO RESTORE FAILED");return false;
        }
        error_="NAVTEX PRESET FAILED";restorePreview(radio,service);return false;
      }
      mf_=false;
      if(previous==ApplyKind::ExitMf){exitMfPending_=false;}
      else if(previous==ApplyKind::Restore){
        if(!radio.restoreAudioOutputState(previewAudio_)){service.exit();fail("AUDIO RESTORE FAILED");return false;}
        finishRestore(service);
      }else if(closing_){restorePreview(radio,service);return false;}
      else finishTune(radio,service,previous==ApplyKind::Commit);
    }
    if(stage_==Stage::Closing){
      if(previewValid_){restorePreview(radio,service);return false;}
      if(!service.retire())return false;
      // The public normal radio remains restricted to SSB >=1.8 MHz;
      // after a committed MF-only NAVTEX session restore the last valid
      // normal radio setting before allowing a different owner.
      if(mf_||exitMfPending_){
        exitMfPending_=true;
        if(!radio.setAudioOutputState(false,true)||!radio.selectBand(lastNormal_.slot.band)){fail("MF EXIT RESTORE FAILED");return false;}
        apply_.begin(lastNormal_.slot,lastNormal_.bfo,lastNormal_.ssbBandwidth,lastNormal_.patch,true);
        kind_=ApplyKind::ExitMf;return false;
      }
      if(audioSaved_&&!radio.restoreAudioOutputState(sessionAudio_)){fail("AUDIO RESTORE FAILED");return false;}
      audioSaved_=false;stage_=Stage::Idle;return true;
    }
    if(stage_==Stage::Active&&presets_&&previewPending_&&now-previewAt_>=2000){previewPending_=false;applyPreset(radio,service,false);}
    return false;
  }
  void rotate(int16_t delta,RadioCore& radio,NavtexService& service,uint32_t now){
    if(stage_!=Stage::Active||!delta||kind_!=ApplyKind::None||!actions_)return;
    if(presets_){
      if(previewActive_&&!radio.setAudioOutputState(false,true)){error_="PREVIEW MUTE FAILED";restorePreview(radio,service);return;}
      preset_=wrap(preset_,delta>0?1:-1,presetCount()+1);
      previewPending_=preset_<presetCount();previewAt_=now;return;
    }
    action_=wrap(action_,delta,kActionCount);
  }
  void click(RadioCore& radio,NavtexService& service,uint32_t now){
    if(stage_==Stage::Error){close(radio,service);return;}
    if(stage_!=Stage::Active||kind_!=ApplyKind::None)return;
    if(!actions_){actions_=true;action_=0;return;}
    if(presets_){
      previewPending_=false;
      if(preset_>=presetCount()){restorePreview(radio,service);return;}
      if(previewActive_&&appliedPreset_==preset_){finishTune(radio,service,true);return;}
      applyPreset(radio,service,true);return;
    }
    switch(action_){
      case 0:
        if(!capturePreview(radio)){error_="RADIO STATE UNAVAILABLE";return;}
        presets_=true;preset_=0;previewPending_=true;previewAt_=now;break;
      case 1:service.clearText();break;
      case 2:service.resetDecoder();break;
      case 3:actions_=false;break;
      case 4:close(radio,service);break;
    }
  }
private:
  enum class ApplyKind:uint8_t{None,Preview,Commit,Restore,ExitMf};
  Stage stage_=Stage::Idle;ApplyKind kind_=ApplyKind::None;
  bool actions_=false,presets_=false,closing_=false,mf_=false,audioSaved_=false,exitMfPending_=false;
  bool previewValid_=false,previewActive_=false,previewPending_=false,previewWasMf_=false;
  uint8_t action_=0,preset_=0,appliedPreset_=0;int8_t initial_=-1;
  uint32_t startAt_=0,previewAt_=0,previewDial_=0;
  const char* error_="";
  ManualTuning::State lastNormal_{},previewNormal_{};
  TunerAudioOutputState sessionAudio_{},previewAudio_{};
  ManualTuning::Apply apply_;
  static uint8_t wrap(uint8_t index,int delta,int count){int n=(static_cast<int>(index)+delta)%count;return static_cast<uint8_t>(n<0?n+count:n);}
  void fail(const char* msg){error_=msg;stage_=Stage::Error;}
  bool capturePreview(RadioCore& radio){
    previewWasMf_=mf_;previewDial_=radio.snapshot().frequencyKHz;
    if(!radio.captureAudioOutputState(previewAudio_)||(!mf_&&!ManualTuning::captureState(radio,previewNormal_)))return false;
    previewValid_=true;previewActive_=previewPending_=false;return true;
  }
  void finishRestore(NavtexService& service){
    previewValid_=previewActive_=previewPending_=false;presets_=false;service.resetDecoder();
  }
  void restorePreview(RadioCore& radio,NavtexService& service){
    previewPending_=false;
    if(!previewValid_){presets_=false;return;}
    if(!previewActive_){
      if(!radio.restoreAudioOutputState(previewAudio_)){fail("AUDIO RESTORE FAILED");return;}
      finishRestore(service);return;
    }
    if(!radio.setAudioOutputState(false,true)){fail("RESTORE MUTE FAILED");return;}
    if(previewWasMf_){
      mf_=true;
      if(!radio.tuneNavtexMfUsb(previewDial_)||!radio.restoreAudioOutputState(previewAudio_)){service.exit();fail("MF PREVIEW RESTORE FAILED");return;}
      finishRestore(service);return;
    }
    if(mf_&&!radio.selectBand(previewNormal_.slot.band)){service.exit();fail("MF BAND RESTORE FAILED");return;}
    apply_.begin(previewNormal_.slot,previewNormal_.bfo,previewNormal_.ssbBandwidth,previewNormal_.patch,true);kind_=ApplyKind::Restore;
  }
  void finishTune(RadioCore& radio,NavtexService& service,bool commit){
    if(closing_){restorePreview(radio,service);return;}
    if(!radio.restoreAudioOutputState(previewAudio_)){error_="PREVIEW AUDIO FAILED";restorePreview(radio,service);return;}
    service.resetDecoder();
    if(commit){
      if(!radio.restoreAudioOutputState(previewAudio_)){error_="AUDIO RESTORE FAILED";restorePreview(radio,service);return;}
      if(!mf_){ManualTuning::State candidate;if(!ManualTuning::captureState(radio,candidate)){error_="RADIO STATE UNAVAILABLE";restorePreview(radio,service);return;}lastNormal_=candidate;}
      previewValid_=previewActive_=previewPending_=false;presets_=actions_=false;
    }
  }
  void applyPreset(RadioCore& radio,NavtexService& service,bool commit){
    const auto* p=presetAt(preset_);
    if(!p||!previewValid_){error_="NAVTEX PRESET INVALID";return;}
    if(!radio.setAudioOutputState(false,true)){error_="PREVIEW MUTE FAILED";restorePreview(radio,service);return;}
    previewActive_=true;appliedPreset_=preset_;
    if(p->frequencyKHz==489||p->frequencyKHz==517){
      mf_=true; // retain scoped recovery even if a partial tuner stage fails
      if(!radio.tuneNavtexMfUsb(p->frequencyKHz)){error_="MF USB TUNE FAILED";restorePreview(radio,service);return;}
      finishTune(radio,service,commit);return;
    }
    auto target=ManualTuning::broadbandPreset(radio,p->modulation,p->frequencyKHz);target.bandwidth=p->bandwidthChoice;target.step=0;
    if(!ManualTuning::valid(target,radio)||(mf_&&!radio.selectBand(target.band))){error_="NAVTEX PRESET INVALID";restorePreview(radio,service);return;}
    // For ordinary HF transition use the established staged apply. MF flag
    // remains until the apply has actually succeeded so rollback is safe.
    apply_.begin(target,p->bfoOffsetHz,previewWasMf_?lastNormal_.ssbBandwidth:previewNormal_.ssbBandwidth,
      previewWasMf_?lastNormal_.patch:previewNormal_.patch);
    kind_=commit?ApplyKind::Commit:ApplyKind::Preview;
  }
};
}
