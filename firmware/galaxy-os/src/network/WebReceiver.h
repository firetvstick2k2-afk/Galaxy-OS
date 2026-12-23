#pragma once
#include "../programmes/ManualTuning.h"
#include "../system/MemoryManager.h"
#include "../radio/MemoryService.h"
#include "../display/DisplayDriver.h"
#include "../settings/SettingsStore.h"
#include "../system/ClockService.h"
#include "../display/ThemeManager.h"
#include <new>

// All web mutations are queued by the synchronous HTTP handler and executed
// by the existing loop, never an HTTP worker or a second tuner owner.
class WebReceiver {
public:
  struct Sample {uint32_t frequency=0;uint8_t rssi=255,snr=255;};
  struct Sweep {
    Sample* points=nullptr;uint16_t count=0,capacity=0;uint32_t touched=0;
    uint32_t first=0,last=0;uint16_t step=0;
    RadioModulation mode=RadioModulation::FM;bool ready=false,error=false;
  };
  enum class Job:uint8_t{Idle,TuneQueued,StepQueued,VolumeQueued,PatchQueued,ScanQueued,Applying,Scanning,Restoring,Fault};
  void begin(RadioCore& radio,MemoryService& memories,DisplayDriver& display,SettingsStore& settings,ClockService& clock){
    radio_=&radio;memories_=&memories;display_=&display;settings_=&settings;clock_=&clock;
  }
  RadioCore* radio()const{return radio_;}
  ClockService* clock()const{return clock_;}
  DisplayDriver* display()const{return display_;}
  uint8_t targetPatch()const{return targetPatch_;}
  void setSplash(const uint8_t* bytes,size_t length){splash_=bytes;splashLength_=length;}
  const uint8_t* splash()const{return splash_;}
  size_t splashLength()const{return splashLength_;}
  bool presentation(uint8_t theme,uint8_t zone){
    if(!canQueue()||!clock_||theme>=ThemeManager::count()||!ClockZoneOptions::valid(zone))return false;
    const uint8_t oldTheme=display_->themeIndex(),oldZone=clock_->localZoneCode();
    if(theme!=oldTheme){if(!settings_->saveDisplayTheme(theme))return false;display_->setTheme(theme);}
    if(zone!=oldZone){
      if(!clock_->setLocalZoneCode(zone)||!settings_->saveLocalZoneCode(zone)){
        clock_->setLocalZoneCode(oldZone);if(theme!=oldTheme){settings_->saveDisplayTheme(oldTheme);display_->setTheme(oldTheme);}return false;
      }
    }
    return true;
  }
  MemoryService* memories()const{return memories_;}
  bool busy()const{return job_!=Job::Idle;}
  bool owns()const{return owned_;}
  bool sampling()const{return owned_&&job_==Job::Scanning;}
  bool canQueue()const{return allowed_&&!busy()&&radio_&&radio_->isReady();}
  uint32_t originalFrequency()const{return owned_?original_.slot.frequency:radio_?radio_->snapshot().frequencyKHz:0;}
  const RadioSnapshot& snapshot()const{return owned_&&scanJob_?originalSnapshot_:radio_->snapshot();}
  static const char* modeName(RadioModulation m){return m==RadioModulation::FM?"FM":m==RadioModulation::AM?"AM":m==RadioModulation::USB?"USB":"LSB";}
  static uint8_t atsMode(RadioModulation m){return m==RadioModulation::FM?0:m==RadioModulation::LSB?1:m==RadioModulation::USB?2:3;}
  uint32_t requestId()const{return requestId_;}uint32_t completedId()const{return completedId_;}
  int result()const{return result_;}uint8_t phase()const{return !busy()?7:owned_?2:1;}
  uint32_t targetHz()const{return targetHz_;}uint8_t targetMode()const{return atsMode(static_cast<RadioModulation>(target_.mode));}
  uint32_t actualHz()const {if(!radio_)return 0;const auto& s=snapshot();return static_cast<uint32_t>(static_cast<int64_t>(s.frequencyKHz)*1000+(ManualTuning::ssb(s.modulation)?s.bfoOffsetHz:0));}
  bool tune(uint32_t hz, RadioModulation mode,bool explicitMode){
    if(!canQueue())return false;
    auto t=explicitMode?ManualTuning::broadbandPreset(*radio_,mode,hz/1000):ManualTuning::capture(*radio_);
    if(!explicitMode)t.frequency=hz/1000;
    if((mode==RadioModulation::FM&&hz%10000)||(mode==RadioModulation::AM&&hz%1000)||!ManualTuning::valid(t,*radio_))return false;
    target_=t;targetHz_=hz;targetBfo_=ManualTuning::ssb(mode)?hz%1000:0;newRequest();job_=Job::TuneQueued;return true;
  }
  bool step(int8_t direction){if(!canQueue()||!direction)return false;step_=direction;target_=ManualTuning::capture(*radio_);targetHz_=actualHz();newRequest();job_=Job::StepQueued;return true;}
  bool volume(uint8_t v){if(!canQueue()||v>63)return false;volume_=v;target_=ManualTuning::capture(*radio_);targetHz_=actualHz();newRequest();job_=Job::VolumeQueued;return true;}
  bool patch(uint8_t profile){
    if(!canQueue()||profile>2)return false;
    targetPatch_=profile;target_=ManualTuning::capture(*radio_);targetHz_=actualHz();
    patchJob_=true;newRequest();job_=Job::PatchQueued;return true;
  }
  bool scan(bool fm,uint32_t first,uint32_t last,uint16_t step,RadioModulation mode){
    if(!canQueue()||!step||last<=first||(last-first)%step||(fm!=(mode==RadioModulation::FM)))return false;
    const auto t=ManualTuning::broadbandPreset(*radio_,mode,first);
    const auto bounds=ManualTuning::bounds(t.band,mode,radio_->fmRegion());
    const uint32_t count=(last-first)/step+1;
    if(!ManualTuning::valid(t,*radio_)||!VfoRecord::contains(bounds,last)||step%bounds.quantum||
       count<2||count>(fm?441:201)||(fm?step!=100:last-first>1000))return false;
    if(!fm&&step!=5&&step!=10&&step!=25&&step!=50&&step!=100&&step!=250&&step!=500&&step!=1000)return false;
    auto& r=sweeps_[fm?0:1];
    release(r);
    r.points=static_cast<Sample*>(MemoryManager::allocate(sizeof(Sample)*count,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"WebSpectrum"));
    if(!r.points)return false;
    for(uint16_t i=0;i<count;++i)new(r.points+i)Sample{};
    r.capacity=count;r.first=first;r.last=last;r.step=step;r.mode=mode;r.touched=millis();
    scanIndex_=fm?0:1;target_=t;targetBfo_=0;job_=Job::ScanQueued;scanJob_=true;queuedAt_=millis();return true;
  }
  const Sweep& sweep(bool fm){auto& r=sweeps_[fm?0:1];r.touched=millis();return r;}
  void cancel(){if(scanJob_||job_==Job::Fault||(!owned_&&busy()))cancelRequested_=true;}
  // allowed excludes all local radio owners and active decoders; active
  // web work holds the existing receiver gate until its restore completes.
  void tick(bool allowed,bool network,bool resourcesReady){
    allowed_=allowed&&network;
    const uint32_t now=millis();
    for(uint8_t i=0;i<2;++i)if((!scanJob_||i!=scanIndex_)&&sweeps_[i].points&&(!network||now-sweeps_[i].touched>180000))release(sweeps_[i]);
    if(job_==Job::Idle||!radio_)return;
    if(job_==Job::Fault){if(allowed&&cancelRequested_){cancelRequested_=false;startRestore(false);}return;}
    if(!owned_){
      if(!allowed_||cancelRequested_||now-queuedAt_>=10000){if(scanJob_)failScan();else finish(false);return;}
      // Existing layout FFT/logo workers are retired by the normal loop
      // when a web command is queued. Do not start a tune/patch/sweep until
      // those bounded resources are released.
      if(!resourcesReady&&(job_==Job::TuneQueued||job_==Job::PatchQueued||job_==Job::ScanQueued))return;
      if(job_==Job::StepQueued){finish(radio_->nextChannel(step_));return;}
      if(job_==Job::VolumeQueued){finish(radio_->setVolume(volume_));return;}
      if(!ManualTuning::captureState(*radio_,original_)||!radio_->setAudioOutputState(false,true)){
        if(scanJob_)failScan();else finish(false);return;
      }
      originalSnapshot_=radio_->snapshot();owned_=true;waiting_=false;
      if(patchJob_){
        // Exactly the existing physical DSP PATCHES operation. Do not
        // change the patch data, decoder, or protected audio lifecycle.
        if(radio_->patchProfile()!=targetPatch_&&!radio_->setPatchProfile(targetPatch_)){startRestore(false);return;}
        apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,targetPatch_);
      }else apply_.begin(target_,targetBfo_,original_.ssbBandwidth,original_.patch);
      job_=Job::Applying;return;
    }
    if(!allowed&&job_!=Job::Restoring)return; // existing owner guard; do not fight another radio operation
    if((!network||cancelRequested_)&&scanJob_&&job_!=Job::Restoring){startRestore(false);return;}
    if(job_==Job::Scanning){
      auto& r=sweeps_[scanIndex_];
      if(!waiting_){
        expected_=r.first+static_cast<uint32_t>(r.count)*r.step;
        if(!radio_->beginSpectrumPoint(expected_)){startRestore(false);return;}
        tunedAt_=pollAt_=millis();waiting_=true;return;
      }
      if(now-pollAt_<10)return;pollAt_=now;
      int16_t rssi=-1,snr=-1;const bool ok=radio_->readSpectrumPoint(expected_,rssi,snr);
      if(!ok&&now-tunedAt_<350)return;
      auto& p=r.points[r.count++];p.frequency=expected_;
      if(ok){if(rssi>=0&&rssi<255)p.rssi=static_cast<uint8_t>(rssi);if(snr>=0&&snr<255)p.snr=static_cast<uint8_t>(snr);}
      waiting_=false;
      if(r.count==r.capacity){
        uint16_t validPoints=0;for(uint16_t n=0;n<r.count;++n)if(r.points[n].rssi!=255)++validPoints;
        startRestore(validPoints>=2);
      }
      return;
    }
    if(!allowed)return;
    const auto result=apply_.tick(*radio_);
    if(result==ManualTuning::Apply::Result::Running)return;
    if(job_==Job::Applying){
      if(result!=ManualTuning::Apply::Result::Done){startRestore(false);return;}
      if(scanJob_){job_=Job::Scanning;return;}
      if(!radio_->restoreAudioOutputState(original_.audio)){startRestore(false);return;}
      if(patchJob_&&radio_->patchProfile()!=original_.patch&&!settings_->savePatchProfile(radio_->patchProfile())){startRestore(false);return;}
      owned_=false;finish(true);return;
    }
    if(job_==Job::Restoring){
      if(result!=ManualTuning::Apply::Result::Done||!radio_->restoreAudioOutputState(original_.audio)){
        if(scanJob_)sweeps_[scanIndex_].error=true;else{result_=-1;completedId_=requestId_;}
        cancelRequested_=false;job_=Job::Fault;return; // explicit long-press retry; keep receiver locked
      }
      owned_=false;
      if(scanJob_){
        auto& r=sweeps_[scanIndex_];r.ready=restoreSuccess_;r.error=!restoreSuccess_;r.touched=millis();
        if(!r.ready){release(r);r.error=true;}
        scanJob_=false;cancelRequested_=false;job_=Job::Idle;display_->notifyTuning();
      }else finish(false);
    }
  }
private:
  RadioCore* radio_=nullptr;MemoryService* memories_=nullptr;DisplayDriver* display_=nullptr;SettingsStore* settings_=nullptr;ClockService* clock_=nullptr;
  const uint8_t* splash_=nullptr;size_t splashLength_=0;
  Job job_=Job::Idle;bool allowed_=false,owned_=false,scanJob_=false,waiting_=false,restoreSuccess_=false,cancelRequested_=false,patchJob_=false;
  uint8_t volume_=0,scanIndex_=0,targetPatch_=0;int8_t step_=0;int16_t targetBfo_=0;int result_=0;
  uint32_t requestId_=0,completedId_=0,targetHz_=0,expected_=0,tunedAt_=0,pollAt_=0,queuedAt_=0;
  Sweep sweeps_[2];ManualTuning::State original_{};RadioSnapshot originalSnapshot_{};
  ManualTuning::Slot target_{};ManualTuning::Apply apply_;
  void release(Sweep& r){if(r.points)MemoryManager::deallocate(r.points);r=Sweep{};}
  void newRequest(){if(++requestId_==0)++requestId_;result_=0;queuedAt_=millis();}
  void finish(bool ok){
    const bool tuning=job_==Job::Applying&&!patchJob_;patchJob_=false;cancelRequested_=false;
    result_=ok?1:-1;completedId_=requestId_;job_=Job::Idle;
    if(ok){display_->notifyTuning();if(tuning)settings_->saveBfoOffsetHz(radio_->bfoOffsetHz());}
  }
  void failScan(){auto& r=sweeps_[scanIndex_];release(r);r.error=true;scanJob_=cancelRequested_=false;job_=Job::Idle;}
  void startRestore(bool success){
    restoreSuccess_=success;waiting_=false;
    if(!radio_->setAudioOutputState(false,true)){if(scanJob_)sweeps_[scanIndex_].error=true;else{result_=-1;completedId_=requestId_;}cancelRequested_=false;job_=Job::Fault;return;}
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);job_=Job::Restoring;
  }
};
