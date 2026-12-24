#pragma once
#include "WefaxService.h"
#include "../../system/BootDiagnostics.h"
#include "../../programmes/ManualTuning.h"
#include "../../radio/DecoderFrequencyList.h"

namespace WefaxSession {
constexpr uint8_t kPage=84,kActionCount=7;
constexpr uint16_t kImageWidth=280,kImageHeight=104;
enum class Stage:uint8_t{Idle,Starting,Active,Closing,Error};
struct View {
  Stage stage=Stage::Idle;
  bool actions=false,editing=false,presets=false,busy=false,previewed=false;
  uint8_t action=0,preset=0;
  uint32_t frequency=0,viewOffset=0;
  int bfo=0;
  WefaxStatus status{};
  WefaxService* service=nullptr;
  const char* error="";
};
inline uint8_t presetCount(){uint8_t n=0;for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i)if(kDecoderFrequencyPresets[i].decoder==DecoderKind::WEFAX)++n;return n;}
inline const DecoderFrequencyPreset* presetAt(uint8_t wanted){
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i)if(kDecoderFrequencyPresets[i].decoder==DecoderKind::WEFAX){if(!wanted)return &kDecoderFrequencyPresets[i];--wanted;}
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
    if(active()||!radio.captureAudioOutputState(sessionAudio_))return false;
    audioSaved_=true;stage_=Stage::Starting;startAt_=now;initial_=initial;error_="";
    actions_=editing_=presets_=previewValid_=previewActive_=previewPending_=closing_=false;
    action_=preset_=0;kind_=ApplyKind::None;viewOffset_=0;return true;
  }
  View view(const RadioCore& radio,WefaxService& service){
    View v;v.stage=stage_;v.actions=actions_;v.editing=editing_;v.presets=presets_;
    v.busy=kind_!=ApplyKind::None||previewPending_;v.previewed=previewActive_;
    v.action=action_;v.preset=preset_;v.frequency=radio.snapshot().frequencyKHz;v.bfo=radio.bfoOffsetHz();
    v.status=service.status();v.service=&service;v.error=error_;
    const uint32_t available=v.status.totalRows-v.status.oldestRow;
    const uint32_t maxOffset=available>kImageHeight?available-kImageHeight:0;
    if(viewOffset_>maxOffset)viewOffset_=maxOffset;
    v.viewOffset=viewOffset_;return v;
  }
  void close(RadioCore& radio,WefaxService& service){
    if(!active())return;
    closing_=true;stage_=Stage::Closing;service.exit();previewPending_=false;
    if(previewValid_&&kind_==ApplyKind::None)startRestore(radio);
  }
  bool tick(RadioCore& radio,WefaxService& service,bool ready,bool wifiOff,uint32_t now){
    if(stage_==Stage::Idle)return false;
    if(stage_==Stage::Starting){
      if(now-startAt_>=10000){fail("AUDIO / WLAN BUSY");return false;}
      if(!ready||!wifiOff)return false;
      if(!radio.setAudioOutputState(true,!(sessionAudio_.amplifierEnabled&&!sessionAudio_.muted))){fail("AUDIO OUTPUT FAILED");return false;}
      if(!service.enter(wifiOff)){radio.restoreAudioOutputState(sessionAudio_);fail("PSRAM / AUDIO UNAVAILABLE");return false;}
      stage_=Stage::Active;
      if(initial_>=0&&initial_<presetCount()){
        preset_=initial_;initial_=-1;
        if(capturePreview(radio))applyPreset(radio,service,true);
      }
      return false;
    }
    if(kind_!=ApplyKind::None){
      const auto outcome=apply_.tick(radio);
      if(outcome==ManualTuning::Apply::Result::Running)return false;
      const auto previous=kind_;kind_=ApplyKind::None;
      if(outcome!=ManualTuning::Apply::Result::Done){
        if(previous==ApplyKind::Restore){service.exit();fail("RADIO RESTORE FAILED");return false;}
        error_="WEFAX PRESET FAILED";startRestore(radio);return false;
      }
      if(previous==ApplyKind::Restore){
        if(!radio.restoreAudioOutputState(original_.audio)){service.exit();fail("AUDIO RESTORE FAILED");return false;}
        previewValid_=previewActive_=previewPending_=false;presets_=false;
      }else if(closing_){startRestore(radio);return false;}
      else finishTune(radio,service,previous==ApplyKind::Commit);
    }
    if(stage_==Stage::Closing){
      if(previewValid_){startRestore(radio);return false;}
      if(!service.retire())return false;
      if(!service.saveSlant())BootDiagnostics::write("[WEFAX] slant save failed");
      if(audioSaved_&&!radio.restoreAudioOutputState(sessionAudio_)){fail("AUDIO RESTORE FAILED");return false;}
      audioSaved_=false;stage_=Stage::Idle;return true;
    }
    if(stage_==Stage::Active&&presets_&&previewPending_&&now-previewAt_>=2000){previewPending_=false;applyPreset(radio,service,false);}
    return false;
  }
  void rotate(int16_t delta,RadioCore& radio,WefaxService& service,uint32_t now){
    if(stage_!=Stage::Active||!delta||kind_!=ApplyKind::None)return;
    if(!actions_){
      const auto status=service.status();
      const uint32_t available=status.totalRows-status.oldestRow;
      const int maxOffset=available>kImageHeight?static_cast<int>(available-kImageHeight):0;
      viewOffset_=static_cast<uint32_t>(constrain(static_cast<int>(viewOffset_)+(delta>0?10:-10),0,maxOffset));return;
    }
    if(presets_){
      if(previewActive_&&!radio.setAudioOutputState(false,true)){error_="PREVIEW MUTE FAILED";startRestore(radio);return;}
      preset_=wrap(preset_,delta>0?1:-1,presetCount()+1);
      previewPending_=preset_<presetCount();previewAt_=now;return;
    }
    if(editing_){service.setSlantPpm(service.slantPpm()+(delta>0?25:-25));return;}
    action_=wrap(action_,delta>0?1:-1,kActionCount);
  }
  void click(RadioCore& radio,WefaxService& service,uint32_t now){
    if(stage_==Stage::Error){close(radio,service);return;}
    if(stage_!=Stage::Active||kind_!=ApplyKind::None)return;
    if(!actions_){actions_=true;action_=0;return;}
    if(presets_){
      previewPending_=false;
      if(preset_>=presetCount()){startRestore(radio);return;}
      if(previewActive_&&appliedPreset_==preset_){finishTune(radio,service,true);return;}
      applyPreset(radio,service,true);return;
    }
    if(editing_){editing_=false;if(!service.saveSlant())error_="SLANT SAVE FAILED";return;}
    switch(action_){
      case 0:
        if(!capturePreview(radio)){error_="RADIO STATE UNAVAILABLE";return;}
        presets_=true;preset_=0;previewPending_=true;previewAt_=now;break;
      case 1:service.start();actions_=false;break;
      case 2:service.stop();actions_=false;break;
      case 3:service.clear();viewOffset_=0;actions_=false;break;
      case 4:editing_=true;break;
      case 5:actions_=false;break;
      case 6:close(radio,service);break;
    }
  }
private:
  enum class ApplyKind:uint8_t{None,Preview,Commit,Restore};
  Stage stage_=Stage::Idle;ApplyKind kind_=ApplyKind::None;
  bool actions_=false,editing_=false,presets_=false,closing_=false,audioSaved_=false;
  bool previewValid_=false,previewActive_=false,previewPending_=false;
  uint8_t action_=0,preset_=0,appliedPreset_=0;int8_t initial_=-1;
  uint32_t startAt_=0,previewAt_=0,viewOffset_=0;
  const char* error_="";
  ManualTuning::State original_{};
  TunerAudioOutputState sessionAudio_{};
  ManualTuning::Apply apply_;
  static uint8_t wrap(uint8_t index,int delta,int count){int n=(static_cast<int>(index)+delta)%count;return static_cast<uint8_t>(n<0?n+count:n);}
  void fail(const char* msg){error_=msg;stage_=Stage::Error;}
  bool capturePreview(RadioCore& radio){
    if(!ManualTuning::captureState(radio,original_))return false;
    previewValid_=true;previewActive_=previewPending_=false;return true;
  }
  void startRestore(RadioCore& radio){
    previewPending_=false;
    if(!previewValid_){presets_=false;return;}
    if(!previewActive_){
      if(!radio.restoreAudioOutputState(original_.audio)){fail("AUDIO RESTORE FAILED");return;}
      previewValid_=false;presets_=false;return;
    }
    if(!radio.setAudioOutputState(false,true)){fail("RESTORE MUTE FAILED");return;}
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);kind_=ApplyKind::Restore;
  }
  void finishTune(RadioCore& radio,WefaxService& service,bool commit){
    if(closing_){startRestore(radio);return;}
    if(!radio.restoreAudioOutputState(original_.audio)){error_="PREVIEW AUDIO FAILED";startRestore(radio);return;}
    if(commit){
      if(!radio.restoreAudioOutputState(original_.audio)){error_="AUDIO RESTORE FAILED";startRestore(radio);return;}
      previewValid_=previewActive_=previewPending_=false;presets_=actions_=false;
      service.clear();viewOffset_=0;
    }
  }
  void applyPreset(RadioCore& radio,WefaxService& service,bool commit){
    const auto* p=presetAt(preset_);
    if(!p||!previewValid_){error_="WEFAX PRESET INVALID";return;}
    auto target=ManualTuning::broadbandPreset(radio,p->modulation,p->frequencyKHz);
    target.bandwidth=p->bandwidthChoice;target.step=0;
    if(!ManualTuning::valid(target,radio)||!radio.setAudioOutputState(false,true)){error_="WEFAX PRESET INVALID";startRestore(radio);return;}
    // A picture cannot continue coherently on a different carrier. Keep
    // the already received rows during preview; clear only on commit.
    service.stop();previewActive_=true;appliedPreset_=preset_;
    apply_.begin(target,p->bfoOffsetHz,original_.ssbBandwidth,original_.patch);
    kind_=commit?ApplyKind::Commit:ApplyKind::Preview;
  }
};
}
