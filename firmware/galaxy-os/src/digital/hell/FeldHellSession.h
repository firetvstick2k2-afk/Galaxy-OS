#pragma once
#include "FeldHellService.h"
#include "../../programmes/ManualTuning.h"
#include "../../radio/DecoderFrequencyList.h"
#include "../../locale/DecoderText.h"

namespace FeldHellSession {
constexpr uint8_t kPage=99,kActionCount=8;
enum class Stage:uint8_t{Idle,Starting,Active,Closing,Error};
struct View {
  Stage stage=Stage::Idle;
  bool actions=false,editing=false,presets=false,usb=false,busy=false,previewPending=false,previewLive=false;
  uint8_t action=0,preset=0,volume=0;
  uint32_t frequency=0;
  int16_t bfo=0;
  FeldHellStatus status{};
  const feldhell::Raster* raster=nullptr;
  const char* error="";
};
inline constexpr uint8_t presetCount(){return kFeldHellPresetCount;}
inline const DecoderFrequencyPreset* presetAt(uint8_t wanted){
  return wanted<kFeldHellPresetCount?&kDecoderFrequencyPresets[kFeldHellFirstPreset+wanted]:nullptr;
}

class Controller {
public:
  bool active()const{return stage_!=Stage::Idle;}
  bool begin(RadioCore& radio,uint32_t now){
    if(active()||!radio.isReady())return false;
    stage_=Stage::Starting;startAt_=now;volumeBefore_=radio.volume();volumeChanged_=false;
    actions_=editing_=presets_=closing_=false;action_=preset_=0;
    previewValid_=previewPending_=previewActive_=false;applyKind_=ApplyKind::None;
    error_="";return true;
  }
  View view(const RadioCore& radio,const FeldHellService& service)const{
    View v;v.stage=stage_;v.actions=actions_;v.editing=editing_;v.presets=presets_;
    v.usb=radio.snapshot().modulation==RadioModulation::USB;
    v.busy=applyKind_!=ApplyKind::None;v.previewPending=previewPending_;
    v.previewLive=previewActive_&&!previewPending_&&applyKind_==ApplyKind::None;
    v.action=action_;v.preset=preset_;v.volume=radio.volume();v.frequency=radio.snapshot().frequencyKHz;
    v.status=service.status();v.bfo=radio.bfoOffsetHz();v.error=error_;
    // Hide old raster during a preview of another frequency.
    v.raster=v.presets&&previewActive_?nullptr:service.raster();
    return v;
  }
  void close(RadioCore&,FeldHellService& service){
    if(!active())return;
    closing_=true;stage_=Stage::Closing;service.exit();previewPending_=false;
    // Wait for the worker to retire before restoring the receiver.
  }
  // Returns true only after cooperative worker retirement and receiver restore.
  bool tick(RadioCore& radio,FeldHellService& service,bool resourcesReady,bool wifiOff,uint32_t now){
    using namespace GalaxyLocale::DecoderText;
    if(stage_==Stage::Idle)return false;
    if(stage_==Stage::Starting){
      if(now-startAt_>=15000){fail(ErrAudioWifi,service);return false;}
      if(!resourcesReady||!wifiOff)return false;
      if(!service.enter(wifiOff,!isUsb(radio))){fail(ErrPsram,service);return false;}
      stage_=Stage::Active;return false;
    }
    service.update(now);
    if(stage_==Stage::Closing&&service.running())return false;
    if(applyKind_!=ApplyKind::None){
      const auto outcome=apply_.tick(radio);
      if(outcome==ManualTuning::Apply::Result::Running)return false;
      const auto kind=applyKind_;applyKind_=ApplyKind::None;
      if(outcome!=ManualTuning::Apply::Result::Done){
        if(kind==ApplyKind::Restore){fail(ErrRadioRestore,service);return false;}
        error_=FeldHellPresetFailed;startRestore(radio,service);return false;
      }
      if(kind==ApplyKind::Restore){
        if(!radio.restoreAudioOutputState(original_.audio)){fail(ErrAudioRestore,service);return false;}
        previewValid_=previewActive_=previewPending_=false;presets_=false;
        if(!closing_)service.setPaused(!isUsb(radio));
      }else if(closing_){startRestore(radio,service);return false;}
      else if(kind==ApplyKind::Commit){
        if(!radio.restoreAudioOutputState(original_.audio)){error_=ErrAudioRestore;startRestore(radio,service);return false;}
        finishPreset(radio,service);
      }else{
        previewActive_=true;
        if(!radio.restoreAudioOutputState(original_.audio)){error_=ErrPreviewAudio;startRestore(radio,service);return false;}
      }
    }
    if(stage_==Stage::Closing){
      if(previewValid_){startRestore(radio,service);return false;}
      if(!service.retire())return false;
      if(volumeChanged_&&!radio.setVolume(volumeBefore_)){fail(ErrVolumeRestore,service);return false;}
      volumeChanged_=false;stage_=Stage::Idle;return true;
    }
    if(stage_==Stage::Active&&presets_&&previewPending_&&now-previewAt_>=2000){
      previewPending_=false;beginPreset(radio,service,false);
    }
    return false;
  }
  void rotate(int16_t delta,RadioCore& radio,FeldHellService& service,uint32_t now){
    using namespace GalaxyLocale::DecoderText;
    if(stage_!=Stage::Active||!delta||applyKind_!=ApplyKind::None)return;
    if(!actions_){adjustCenter(service,delta);return;}
    if(presets_){
      if(previewActive_&&!radio.setAudioOutputState(false,true)){
        error_=ErrPreviewMute;startRestore(radio,service);return;
      }
      preset_=wrap(preset_,delta,presetCount()+1);
      previewPending_=preset_<presetCount();previewAt_=now;return;
    }
    if(editing_){
      if(action_==1)adjustCenter(service,delta);
      else if(action_==2){
        if(isUsb(radio)){
          const int32_t next=constrain(static_cast<int32_t>(radio.bfoOffsetHz())+static_cast<int32_t>(delta)*10,static_cast<int32_t>(-16000),static_cast<int32_t>(16000));
          service.setPaused(true);
          if(radio.setBfoOffsetHz(static_cast<int16_t>(next))){error_="";service.clearRaster();}
          else error_=FeldHellPresetFailed;
          service.setPaused(false);
        }
      }else if(action_==3){
        const int next=constrain(static_cast<int>(radio.volume())+delta,0,63);
        if(radio.setVolume(next))volumeChanged_=true;
      }
      return;
    }
    action_=wrap(action_,delta,kActionCount);
  }
  void click(RadioCore& radio,FeldHellService& service,uint32_t now){
    using namespace GalaxyLocale::DecoderText;
    if(stage_==Stage::Error){close(radio,service);return;}
    if(stage_!=Stage::Active||applyKind_!=ApplyKind::None)return;
    if(!actions_){actions_=true;editing_=false;action_=0;return;}
    if(presets_){
      previewPending_=false;
      if(preset_>=presetCount()){startRestore(radio,service);return;}
      if(previewActive_&&appliedPreset_==preset_){
        if(!radio.restoreAudioOutputState(original_.audio)){error_=ErrAudioRestore;startRestore(radio,service);return;}
        finishPreset(radio,service);
      }else beginPreset(radio,service,true);
      return;
    }
    if(editing_){editing_=false;return;}
    switch(action_){
      case 0:
        if(!ManualTuning::captureState(radio,original_)){error_=ErrRadioState;return;}
        service.setPaused(true);
        previewValid_=true;previewActive_=false;previewPending_=true;previewAt_=now;presets_=true;preset_=0;
        for(uint8_t i=0;i<presetCount();++i)
          if(presetAt(i)->frequencyKHz==(isUsb(radio)?radio.snapshot().frequencyKHz:14073)){preset_=i;break;}
        break;
      case 1:case 2:case 3:editing_=true;break;
      case 4:service.clearRaster();break;
      case 5:service.resetDecoder();break;
      case 6:actions_=false;break;
      case 7:close(radio,service);break;
    }
  }
private:
  enum class ApplyKind:uint8_t{None,Preview,Commit,Restore};
  Stage stage_=Stage::Idle;ApplyKind applyKind_=ApplyKind::None;
  bool actions_=false,editing_=false,presets_=false,closing_=false,volumeChanged_=false;
  bool previewValid_=false,previewPending_=false,previewActive_=false;
  uint8_t action_=0,preset_=0,appliedPreset_=0,volumeBefore_=0;
  uint32_t startAt_=0,previewAt_=0;
  const char* error_="";
  ManualTuning::State original_{};ManualTuning::Apply apply_;
  static bool isUsb(const RadioCore& radio){return radio.snapshot().modulation==RadioModulation::USB;}
  static uint8_t wrap(uint8_t index,int delta,int count){int n=(static_cast<int>(index)+delta)%count;return static_cast<uint8_t>(n<0?n+count:n);}
  static void adjustCenter(FeldHellService& service,int delta){
    const int32_t next=constrain(static_cast<int32_t>(service.status().centerHz)+static_cast<int32_t>(delta)*5,static_cast<int32_t>(400),static_cast<int32_t>(1700));
    service.setCenter(static_cast<uint16_t>(next));
  }
  void fail(const char* msg,FeldHellService& service){service.exit();error_=msg;stage_=Stage::Error;}
  void startRestore(RadioCore& radio,FeldHellService& service){
    using namespace GalaxyLocale::DecoderText;
    previewPending_=false;
    if(!previewValid_){presets_=false;return;}
    if(!previewActive_&&applyKind_==ApplyKind::None){
      if(!radio.restoreAudioOutputState(original_.audio)){fail(ErrAudioRestore,service);return;}
      previewValid_=false;presets_=false;
      if(!closing_)service.setPaused(!isUsb(radio));
      return;
    }
    if(!radio.setAudioOutputState(false,true)){fail(ErrRestoreMute,service);return;}
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);
    applyKind_=ApplyKind::Restore;
  }
  void finishPreset(RadioCore& radio,FeldHellService& service){
    previewValid_=previewActive_=previewPending_=false;presets_=false;actions_=false;error_="";
    service.setCenter(1500);service.clearRaster();service.setPaused(!isUsb(radio));
  }
  void beginPreset(RadioCore& radio,FeldHellService& service,bool commit){
    using namespace GalaxyLocale::DecoderText;
    const auto* preset=presetAt(preset_);
    if(!preset||!previewValid_){error_=FeldHellPresetFailed;return;}
    auto target=ManualTuning::broadbandPreset(radio,preset->modulation,preset->frequencyKHz);
    target.bandwidth=preset->bandwidthChoice;
    if(!ManualTuning::valid(target,radio)||!radio.setAudioOutputState(false,true)){
      error_=FeldHellPresetFailed;startRestore(radio,service);return;
    }
    previewActive_=true;appliedPreset_=preset_;
    apply_.begin(target,preset->bfoOffsetHz,original_.ssbBandwidth,original_.patch);
    applyKind_=commit?ApplyKind::Commit:ApplyKind::Preview;
  }
};
}
