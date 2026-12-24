#pragma once
#include "Js8RxService.h"
#include "Js8Presets.h"
#include "../../programmes/ManualTuning.h"
#include "../../system/BootDiagnostics.h"
namespace Js8Session {
constexpr uint8_t kPage=85,kActions=8;
constexpr uint32_t kPreviewDelayMs=2000;
enum class Stage:uint8_t{Idle,Waiting,Preparing,Suspending,Tuning,Active,Restarting,Closing,Restoring,Error};
struct View{
 Stage stage=Stage::Idle;
 bool actions=false,presets=false,volumeEdit=false,speaker=false,offline=false;
 bool previewPending=false,previewBusy=false,previewed=false,modeMenu=false;
 Js8Mode::Mode mode=Js8Mode::Mode::Normal;
 uint8_t modeChoice=0;
 uint8_t action=0,preset=0,history=0,volume=0;
 uint32_t frequency=0;
 const Js8RxService::Status* status=nullptr;
 const char* error="";
};
class Controller{
public:
 bool active()const{return stage_!=Stage::Idle;}
 bool needsWifiOff()const{return stage_==Stage::Suspending;}
 bool begin(RadioCore& radio,uint32_t now){
   if(active()||!ManualTuning::captureState(radio,saved_))return false;
   originalVolume_=radio.volume();speaker_=saved_.audio.amplifierEnabled&&!saved_.audio.muted;
   uint32_t current=radio.snapshot().frequencyKHz;
   preset_=2;
   for(size_t i=0;i<Js8Presets::count;++i)if(Js8Presets::entries[i].kHz==current){preset_=static_cast<uint8_t>(i);break;}
   targetFrequency_=radio.snapshot().modulation==RadioModulation::USB&&current>=1800&&current<=30000?current:Js8Presets::entries[preset_].kHz;
   stage_=Stage::Waiting;started_=now;actions_=presets_=volumeEdit_=false;forceOffline_=false;
   action_=history_=0;error_="";
   previewPending_=previewActive_=previewOnly_=clearOnTune_=retune_=false;
   mode_=Js8Mode::Mode::Normal;modeChoice_=0;modeMenu_=false;
   committedFrequency_=targetFrequency_;return true;
 }
 View view(RadioCore& radio,Js8RxService& service){
   service.snapshot(status_);
   if(history_>=status_.count)history_=status_.count?status_.count-1:0;
   View v;v.stage=stage_;v.actions=actions_;v.presets=presets_;v.volumeEdit=volumeEdit_;
   v.speaker=speaker_;v.offline=forceOffline_;v.action=action_;v.preset=preset_;v.history=history_;
   v.frequency=radio.snapshot().frequencyKHz;v.volume=radio.volume();v.status=&status_;v.error=error_;
   v.mode=mode_;v.modeMenu=modeMenu_;v.modeChoice=modeChoice_;
   v.previewPending=previewPending_;v.previewBusy=presets_&&(stage_==Stage::Restarting||stage_==Stage::Tuning);
   v.previewed=previewActive_&&!previewPending_&&preset_<Js8Presets::count&&v.frequency==Js8Presets::entries[preset_].kHz;
   return v;
 }
 void close(Js8RxService& s){
   if(!active()||stage_==Stage::Closing||stage_==Stage::Restoring)return;
   previewPending_=false;stage_=Stage::Closing;s.exit();
 }
 void fail(const char* message,Js8RxService& s){error_=message;stage_=Stage::Error;s.exit();}
 bool tick(RadioCore& radio,Js8RxService& s,AudioCaptureService& capture,bool ready,bool wifiConnected,bool wifiOff,bool utc,uint32_t now){
   switch(stage_){
   case Stage::Idle:return false;
   case Stage::Waiting:
     if(now-started_>10000){fail("AUDIO / WLAN BUSY",s);return false;}
     if(!ready)return false;
     if(!s.prepare(capture,wifiConnected)){fail("JS8 PSRAM / WORKER FAILED",s);return false;}
     stage_=Stage::Preparing;started_=now;return false;
   case Stage::Preparing:
     if(!s.running()){fail("JS8 PREPARE FAILED",s);return false;}
     if(s.prepared()){stage_=Stage::Suspending;started_=now;}
     else if(now-started_>200000){fail("JSC PREPARE TIMEOUT",s);}
     return false;
   case Stage::Suspending:
     if(!wifiOff){if(now-started_>15000)fail("WLAN BUSY",s);return false;}
     startTune(radio);return false;
   case Stage::Tuning:{
     const auto result=apply_.tick(radio);
     if(result==ManualTuning::Apply::Result::Running)return false;
     if(result!=ManualTuning::Apply::Result::Done){fail("JS8 TUNING FAILED",s);return false;}
     if(!radio.setAudioOutputState(true,!speaker_)){fail("AUDIO OUTPUT FAILED",s);return false;}
     if(previewOnly_){previewActive_=true;stage_=Stage::Active;return false;}
     if(clearOnTune_){s.clearHistory();history_=0;clearOnTune_=false;}
     if(!s.beginCapture(utc&&!forceOffline_,mode_)){fail("JS8 CAPTURE FAILED",s);return false;}
     committedFrequency_=targetFrequency_;previewActive_=false;stage_=Stage::Active;return false;
   }
   case Stage::Restarting:
     if(now-started_>15000){fail("JS8 WORKER BUSY",s);return false;}
     if(!s.captureStopped())return false;
     if(retune_){startTune(radio);return false;}
     if(clearOnTune_){s.clearHistory();history_=0;clearOnTune_=false;}
     if(!s.beginCapture(utc&&!forceOffline_,mode_)){fail("JS8 CAPTURE RESTART FAILED",s);return false;}
     stage_=Stage::Active;return false;
   case Stage::Active:
     if(presets_&&previewPending_&&now-previewAt_>=kPreviewDelayMs){
       previewPending_=false;
       if(preset_<Js8Presets::count)startPresetSwitch(radio,s,Js8Presets::entries[preset_].kHz,true,false,now);
     }
     return false;
   case Stage::Closing:
     if(!s.retire())return false;
     apply_.begin(saved_.slot,saved_.bfo,saved_.ssbBandwidth,saved_.patch,true);
     stage_=Stage::Restoring;return false;
   case Stage::Restoring:{
     const auto result=apply_.tick(radio);
     if(result==ManualTuning::Apply::Result::Running)return false;
     if(result!=ManualTuning::Apply::Result::Done||!radio.setVolume(originalVolume_)||!radio.restoreAudioOutputState(saved_.audio)){
       stage_=Stage::Error;error_="RECEIVER RESTORE FAILED";return false;
     }
     stage_=Stage::Idle;return true;
   }
   case Stage::Error:
     return false;
   }
   return false;
 }
 void rotate(int delta,RadioCore& radio,Js8RxService& service,uint32_t now){
   if(stage_!=Stage::Active||!delta)return;
   if(presets_){
     if(previewActive_&&!radio.setAudioOutputState(false,true)){fail("PREVIEW MUTE FAILED",service);return;}
     preset_=wrap(preset_,delta,Js8Presets::count+1);
     previewPending_=preset_<Js8Presets::count;previewAt_=now;return;
   }
   if(modeMenu_){modeChoice_=wrap(modeChoice_,delta,3);return;}
   if(volumeEdit_){int v=int(radio.volume())+delta;radio.setVolume(static_cast<uint8_t>(v<0?0:v>63?63:v));return;}
   if(actions_){action_=wrap(action_,delta,kActions);return;}
   if(status_.count)history_=wrap(history_,delta,status_.count);
 }
 void click(RadioCore& radio,Js8RxService& service,uint32_t now){
    if(stage_==Stage::Error){close(service);return;}
    if(stage_!=Stage::Active)return;
    if(presets_){
      previewPending_=false;presets_=false;
      if(preset_>=Js8Presets::count){
        preset_=0;
        if(previewActive_)startPresetSwitch(radio,service,committedFrequency_,false,false,now);
        return;
      }
      actions_=false;
      startPresetSwitch(radio,service,Js8Presets::entries[preset_].kHz,false,true,now);return;
    }
    if(modeMenu_){
      modeMenu_=false;if(modeChoice_>=2)return;
      const auto next=modeChoice_==0?Js8Mode::Mode::Normal:Js8Mode::Mode::Slow;
      if(next!=mode_){mode_=next;service.pauseCapture();retune_=false;clearOnTune_=true;stage_=Stage::Restarting;started_=now;actions_=false;}
      return;
    }
    if(volumeEdit_){volumeEdit_=false;return;}
    if(!actions_){actions_=true;action_=0;return;}
    switch(action_){
      case 0:
        presets_=true;previewAt_=now;previewPending_=preset_<Js8Presets::count;return;
      case 1:speaker_=!speaker_;if(!radio.setAudioOutputState(true,!speaker_))fail("AUDIO OUTPUT FAILED",service);return;
      case 2:volumeEdit_=true;return;
      case 3:forceOffline_=!forceOffline_;service.pauseCapture();retune_=false;stage_=Stage::Restarting;started_=now;actions_=false;return;
      case 4:modeMenu_=true;modeChoice_=Js8Mode::slow(mode_)?1:0;return;
      case 5:service.clearHistory();history_=0;actions_=false;return;
      case 6:actions_=false;return;
      default:close(service);return;
    }
 }
private:
 // The RF preview is audible at the current session volume, but never
 // decodes a mixed-frequency window. Capture stays paused until confirmation
 // or BACK. Reuse the same worker, buffers and cooperative tuner state machine.
 void startPresetSwitch(RadioCore& radio,Js8RxService& service,uint32_t frequency,bool preview,bool clear,uint32_t now){
   if(!radio.setAudioOutputState(false,true)){fail("PREVIEW MUTE FAILED",service);return;}
   targetFrequency_=frequency;previewOnly_=preview;clearOnTune_=clear;retune_=true;
   service.pauseCapture();stage_=Stage::Restarting;started_=now;
 }
 static uint8_t wrap(uint8_t v,int d,size_t count){int n=(int(v)+d)%int(count);if(n<0)n+=count;return static_cast<uint8_t>(n);}
 void startTune(RadioCore& radio){
   auto p=ManualTuning::broadbandPreset(radio,RadioModulation::USB,targetFrequency_);p.bandwidth=4;
   apply_.begin(p,0,4,radio.patchProfile());
   stage_=Stage::Tuning;
 }
 ManualTuning::State saved_{};
 ManualTuning::Apply apply_;
 Js8RxService::Status status_{};
 Stage stage_=Stage::Idle;
 bool actions_=false,presets_=false,volumeEdit_=false,speaker_=false,forceOffline_=false,retune_=false;
 uint8_t action_=0,preset_=2,history_=0,originalVolume_=0;
 bool previewPending_=false,previewActive_=false,previewOnly_=false,clearOnTune_=false,modeMenu_=false;
 Js8Mode::Mode mode_=Js8Mode::Mode::Normal;
 uint8_t modeChoice_=0;
 uint32_t started_=0,targetFrequency_=7078,committedFrequency_=7078,previewAt_=0;
 const char* error_="";
};
}
