#pragma once
#include "SstvService.h"
#include "SstvImageSaver.h"
#include "../../programmes/ManualTuning.h"
#include "../../radio/DecoderFrequencyList.h"
#include "../../locale/DecoderText.h"

namespace SstvSession {
constexpr uint8_t kPage=92,kActionCount=10;
enum class Stage:uint8_t{Idle,Starting,Active,Switching,Saving,Closing,Error};
struct View {
  Stage stage=Stage::Idle;
  bool actions=false,editing=false,presets=false,ssb=false,busy=false,previewPending=false,previewLive=false,manualPause=false;
  uint8_t action=0,preset=0,volume=0;
  uint32_t frequency=0;
  int16_t bfo=0;
  RadioModulation modulation=RadioModulation::AM;
  SstvStatus status{};
  SstvMode::Mode mode=SstvMode::Mode::MartinM1,modeChoice=SstvMode::Mode::MartinM1;
  SstvImageSaver::State saveState=SstvImageSaver::State::Idle;
  unsigned savePercent=0;
  const char* savePath="";
  SstvService* service=nullptr;
  const char* error="";
};
inline uint8_t presetCount(){return kSstvPresetCount;}
inline const DecoderFrequencyPreset* presetAt(uint8_t wanted){
  return wanted<kSstvPresetCount?&kDecoderFrequencyPresets[kSstvFirstPreset+wanted]:nullptr;
}

class Controller {
public:
  bool active()const{return stage_!=Stage::Idle;}
  bool begin(RadioCore& radio,uint32_t now){
    if(active()||!radio.isReady())return false;
    stage_=Stage::Starting;startAt_=now;volumeBefore_=radio.volume();volumeChanged_=false;
    actions_=editing_=presets_=closing_=manualPause_=false;action_=preset_=0;
    previewValid_=previewPending_=previewActive_=false;applyKind_=ApplyKind::None;
    mode_=modeChoice_=SstvMode::Mode::MartinM1;saveStarted_=saveDone_=false;error_="";return true;
  }
  View view(const RadioCore& radio,SstvService& service)const{
    View v;v.stage=stage_;v.actions=actions_;v.editing=editing_;v.presets=presets_;
    v.ssb=isSsb(radio);v.modulation=radio.snapshot().modulation;v.manualPause=manualPause_;
    v.busy=applyKind_!=ApplyKind::None;v.previewPending=previewPending_;
    v.previewLive=previewActive_&&!previewPending_&&applyKind_==ApplyKind::None;
    v.action=action_;v.preset=preset_;v.volume=radio.volume();v.frequency=radio.snapshot().frequencyKHz;
    v.bfo=radio.bfoOffsetHz();v.status=service.status();v.mode=mode_;v.modeChoice=modeChoice_;v.saveState=saver_.state();v.savePercent=saver_.percent();v.savePath=saver_.path();v.service=&service;v.error=error_;
    return v;
  }
  void close(RadioCore& radio,SstvService& service){
    if(!active())return;
    if(stage_==Stage::Saving)saver_.cancel();
    closing_=true;stage_=Stage::Closing;service.exit();previewPending_=false;
    if(previewValid_&&applyKind_==ApplyKind::None)startRestore(radio,service);
  }
  // Returns true only after cooperative worker retirement and receiver restore.
  bool tick(RadioCore& radio,SstvService& service,bool resourcesReady,bool wifiOff,uint32_t now){
    using namespace GalaxyLocale::DecoderText;
    if(stage_==Stage::Idle)return false;
    if(stage_==Stage::Saving){
      if(!saveStarted_){
        if(now-startAt_>=10000){fail(ErrAudioWifi,service);return false;}
        if(!service.exportReady())return false;
        saver_.begin(service);saveStarted_=true;
      }else if(saver_.busy())saver_.tick(service);
      if(!saver_.busy()){
        if(!saveDone_){saveDone_=true;saveDoneAt_=now;}
        if(now-saveDoneAt_>=5000)finishSave(radio,service);
      }
      return false;
    }
    if(stage_==Stage::Switching){
      if(now-startAt_>=10000){fail(ErrAudioWifi,service);return false;}
      if(!service.retire())return false;
      stage_=Stage::Starting;startAt_=now;return false;
    }
    if(stage_==Stage::Starting){
      if(now-startAt_>=10000){fail(ErrAudioWifi,service);return false;}
      if(!resourcesReady||!wifiOff)return false;
      if(!service.enter(wifiOff,!isSsb(radio)||manualPause_,mode_)){fail(ErrPsram,service);return false;}
      stage_=Stage::Active;return false;
    }
    service.update(now);
    if(applyKind_!=ApplyKind::None){
      const auto outcome=apply_.tick(radio);
      if(outcome==ManualTuning::Apply::Result::Running)return false;
      const auto kind=applyKind_;applyKind_=ApplyKind::None;
      if(outcome!=ManualTuning::Apply::Result::Done){
        if(kind==ApplyKind::Restore){fail(ErrRadioRestore,service);return false;}
        error_=SstvPresetFailed;startRestore(radio,service);return false;
      }
      if(kind==ApplyKind::Restore){
        if(!radio.restoreAudioOutputState(original_.audio)){fail(ErrAudioRestore,service);return false;}
        previewValid_=previewActive_=previewPending_=false;presets_=false;
        if(!closing_)service.setPaused(!isSsb(radio)||manualPause_);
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
  void rotate(int16_t delta,RadioCore& radio,SstvService& service,uint32_t now){
    using namespace GalaxyLocale::DecoderText;
    if(stage_!=Stage::Active||!delta||applyKind_!=ApplyKind::None)return;
    if(!actions_){
      adjustBfo(radio,service,delta);
      return;
    }
    if(presets_){
      if(previewActive_&&!radio.setAudioOutputState(false,true)){
        error_=ErrPreviewMute;startRestore(radio,service);return;
      }
      preset_=wrap(preset_,delta,presetCount()+1);
      previewPending_=preset_<presetCount();previewAt_=now;return;
    }
    if(editing_){
      if(action_==1)adjustBfo(radio,service,delta);
      else if(action_==2){
        const int next=constrain(static_cast<int>(radio.volume())+delta,0,63);
        if(radio.setVolume(next))volumeChanged_=true;
      }else if(action_==6)modeChoice_=delta%2?SstvMode::alternate(modeChoice_):modeChoice_;
      return;
    }
    action_=wrap(action_,delta,kActionCount);
  }
  void click(RadioCore& radio,SstvService& service,uint32_t now){
    using namespace GalaxyLocale::DecoderText;
    if(stage_==Stage::Error){close(radio,service);return;}
    if(stage_==Stage::Saving){if(saveDone_)finishSave(radio,service);return;}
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
    if(editing_){
      editing_=false;
      if(action_==6&&modeChoice_!=mode_){
        // Stop the old worker first. Do not retain image rows across modes.
        mode_=modeChoice_;service.exit();stage_=Stage::Switching;startAt_=now;actions_=false;error_="";
      }
      return;
    }
    switch(action_){
      case 0:
        if(!ManualTuning::captureState(radio,original_)){error_=ErrRadioState;return;}
        service.setPaused(true);
        previewValid_=true;previewActive_=false;previewPending_=true;previewAt_=now;presets_=true;preset_=0;
        for(uint8_t i=0;i<presetCount();++i)
          if(presetAt(i)->frequencyKHz==(isSsb(radio)?radio.snapshot().frequencyKHz:14230)){preset_=i;break;}
        break;
      case 1:case 2:editing_=true;break;
      case 3:manualPause_=!manualPause_;service.setPaused(manualPause_||!isSsb(radio));break;
      case 4:service.clearImage();break;
      case 5:service.setPaused(true);manualPause_=false;service.setPaused(!isSsb(radio));break;
      case 6:modeChoice_=mode_;editing_=true;break;
      case 7:
        error_="";
        if(!service.freezeForExport()){error_=SstvSaveNoImage;break;}
        saver_.cancel();saveStarted_=saveDone_=false;startAt_=now;
        stage_=Stage::Saving;actions_=false;break;
      case 8:actions_=false;break;
      case 9:close(radio,service);break;
    }
  }
private:
  enum class ApplyKind:uint8_t{None,Preview,Commit,Restore};
  Stage stage_=Stage::Idle;ApplyKind applyKind_=ApplyKind::None;
  SstvMode::Mode mode_=SstvMode::Mode::MartinM1,modeChoice_=SstvMode::Mode::MartinM1;
  SstvImageSaver saver_{};
  bool saveStarted_=false,saveDone_=false;
  uint32_t saveDoneAt_=0;
  bool actions_=false,editing_=false,presets_=false,closing_=false,volumeChanged_=false,manualPause_=false;
  bool previewValid_=false,previewPending_=false,previewActive_=false;
  uint8_t action_=0,preset_=0,appliedPreset_=0,volumeBefore_=0;
  uint32_t startAt_=0,previewAt_=0;
  const char* error_="";
  ManualTuning::State original_{};ManualTuning::Apply apply_;
  static bool isSsb(const RadioCore& radio){const auto m=radio.snapshot().modulation;return m==RadioModulation::USB||m==RadioModulation::LSB;}
  static uint8_t wrap(uint8_t index,int delta,int count){int n=(static_cast<int>(index)+delta)%count;return static_cast<uint8_t>(n<0?n+count:n);}
  void adjustBfo(RadioCore& radio,SstvService& service,int delta){
    if(!isSsb(radio))return;
    const int32_t next=constrain(static_cast<int32_t>(radio.bfoOffsetHz())+static_cast<int32_t>(delta)*10,static_cast<int32_t>(-16000),static_cast<int32_t>(16000));
    service.setPaused(true);
    if(radio.setBfoOffsetHz(static_cast<int16_t>(next)))error_="";
    else error_=GalaxyLocale::DecoderText::SstvPresetFailed;
    service.setPaused(manualPause_);
  }
  void finishSave(RadioCore& radio,SstvService& service){
    if(!service.resumeAfterExport(!isSsb(radio)||manualPause_)){
      fail(GalaxyLocale::DecoderText::ErrAudioInput,service);return;
    }
    stage_=Stage::Active;saveStarted_=saveDone_=false;actions_=false;
  }
  void fail(const char* msg,SstvService& service){service.exit();error_=msg;stage_=Stage::Error;}
  void startRestore(RadioCore& radio,SstvService& service){
    using namespace GalaxyLocale::DecoderText;
    previewPending_=false;
    if(!previewValid_){presets_=false;return;}
    if(!previewActive_&&applyKind_==ApplyKind::None){
      if(!radio.restoreAudioOutputState(original_.audio)){fail(ErrAudioRestore,service);return;}
      previewValid_=false;presets_=false;
      if(!closing_)service.setPaused(!isSsb(radio)||manualPause_);
      return;
    }
    if(!radio.setAudioOutputState(false,true)){fail(ErrRestoreMute,service);return;}
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);
    applyKind_=ApplyKind::Restore;
  }
  void finishPreset(RadioCore& radio,SstvService& service){
    previewValid_=previewActive_=previewPending_=false;presets_=false;actions_=false;error_="";
    service.clearImage();service.setPaused(!isSsb(radio)||manualPause_);
  }
  void beginPreset(RadioCore& radio,SstvService& service,bool commit){
    using namespace GalaxyLocale::DecoderText;
    const auto* preset=presetAt(preset_);
    if(!preset||!previewValid_){error_=SstvPresetFailed;return;}
    auto target=ManualTuning::broadbandPreset(radio,preset->modulation,preset->frequencyKHz);
    target.bandwidth=preset->bandwidthChoice;
    if(!ManualTuning::valid(target,radio)||!radio.setAudioOutputState(false,true)){
      error_=SstvPresetFailed;startRestore(radio,service);return;
    }
    previewActive_=true;appliedPreset_=preset_;
    apply_.begin(target,preset->bfoOffsetHz,original_.ssbBandwidth,original_.patch);
    applyKind_=commit?ApplyKind::Commit:ApplyKind::Preview;
  }
};
}
