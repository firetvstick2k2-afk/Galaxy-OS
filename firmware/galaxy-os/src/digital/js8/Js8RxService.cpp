// JS8 RX-only worker. No changes to shared capture, FT8 or other decoders.
#include "Js8RxService.h"
#if defined(ARDUINO_ARCH_ESP32)
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <new>
#include <cstring>
#include <algorithm>
#include <cmath>

namespace {
constexpr uint8_t Free=0,Filling=1,Ready=2,Decoding=3;
constexpr uint32_t maxSlotSamples=Js8Mode::slotSamples(Js8Mode::Mode::Slow);
}
struct Js8RxService::Runtime{
  Js8RxPipeline::Workspace pipeline;
  Js8RxPipeline::Result result,autoResult;
  Js8DictionaryStorage dictionary;
  int16_t samples[2][maxSlotSamples];
  std::atomic<uint8_t> states[2]{{Free},{Free}};
  uint32_t slotStart[2]{},epochs[2]{};
  uint64_t slotUtcUs[2]{};bool slotUtc[2]{};
};
bool Js8RxService::prepare(AudioCaptureService& capture,bool download){
#if defined(LILYGO_SI473X)
  (void)capture;(void)download;return false;
#else
  if(active()||running()||rt_)return false;
  constexpr size_t reserve=256*1024;
  if(ESP.getFreePsram()<sizeof(Runtime)+reserve||
     heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)<sizeof(Runtime))return false;
  if(ESP.getFreeHeap()<32768||heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<16384)return false;
  statusLock_=xSemaphoreCreateMutex();if(!statusLock_)return false;
  void* mem=MemoryManager::allocate(sizeof(Runtime),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"JS8 RX workspace");
  if(!mem){release();return false;}
  rt_=new(mem) Runtime;
  capture_=&capture;
  status_.count=0;status_.dictionary=Js8DictionaryStorage::State::Missing;status_.decodeMs=0;allowDownload_=download;progressTicks_=0;offlineMisses_=0;
  windows_.store(0);frames_.store(0);dropped_.store(0);fillPercent_.store(0);
  prepared_.store(false);captureOn_.store(false);decoding_.store(false);workerPaused_.store(false);
  active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(taskEntry,"js8-rx",10240,this,1,nullptr,1)!=pdPASS){
    active_.store(false);running_.store(false);release();return false;
  }
  BootDiagnostics::printf("[JS8][MEM] PSRAM workspace=%u",static_cast<unsigned>(sizeof(Runtime)));
  return true;
#endif
}
bool Js8RxService::beginCapture(bool utcSync,Js8Mode::Mode mode){
  if(!Js8Mode::validSelection(mode)||!active()||!prepared()||!rt_||!capture_||!captureStopped()||!capture_->begin())return false;
  mode_=mode;offlineMisses_=0;autoState_={};autoBudget_=false;
  for(auto& state:rt_->states)state.store(Free);
  writeSlot_=-1;filled_=0;nextUtcUs_=0;sampleCounter_=nextOffline_=0;appliedPhaseVersion_=0;
  offlineLocked_.store(false);phaseVersion_.store(0);offlinePhase_.store(0);
  utc_.store(utcSync);fillPercent_.store(0);generation_.fetch_add(1);workerPaused_.store(false);captureOn_.store(true);
  if(!capture_->subscribe(this,onAudio)){
    captureOn_.store(false);return false;
  }
  BootDiagnostics::printf("[JS8][AUDIO] %s start %s",Js8Mode::label(mode_),utcSync?"UTC":"offline phase search");
  return true;
}
void Js8RxService::pauseCapture(){
  captureOn_.store(false);generation_.fetch_add(1);
  if(capture_)capture_->unsubscribe(this);
}
bool Js8RxService::captureStopped()const{
  return !captureOn_.load()&&!decoding_.load()&&(!running()||workerPaused_.load())&&(!capture_||!capture_->running());
}
void Js8RxService::exit(){
  active_.store(false);pauseCapture();
}
bool Js8RxService::retire(){
  if(running()||!captureStopped())return false;
  release();return true;
}
void Js8RxService::release(){
  if(rt_){rt_->~Runtime();MemoryManager::deallocate(rt_);rt_=nullptr;}
  if(statusLock_){vSemaphoreDelete(statusLock_);statusLock_=nullptr;}
  capture_=nullptr;prepared_.store(false);status_.count=0;status_.dictionary=Js8DictionaryStorage::State::Missing;status_.decodeMs=0;
}
void Js8RxService::taskEntry(void* context){static_cast<Js8RxService*>(context)->task();}
void Js8RxService::onAudio(void* context,const int16_t* samples,size_t n,int64_t utcStart){
  static_cast<Js8RxService*>(context)->consume(samples,n,utcStart);
}
bool Js8RxService::progress(void* context){
  auto& self=*static_cast<Js8RxService*>(context);
  if(!self.active()||(self.decoding_.load()&&self.workerGeneration_!=self.generation_.load()))return false;
  if(self.autoBudget_&&millis()-self.autoStarted_>=Js8AutoRx::kBudgetMs)return false;
  if((++self.progressTicks_&3u)==0)vTaskDelay(1);
  return true;
}
void Js8RxService::advanceOffline(uint32_t now){
  const uint32_t slotSamples=Js8Mode::slotSamples(mode_);
  const uint32_t phase=offlinePhase_.load()%slotSamples;
  if(offlineLocked_.load()){
    const uint32_t delta=(phase+slotSamples-now%slotSamples)%slotSamples;
    nextOffline_=now+delta;
  }else nextOffline_=now+Js8Mode::offlineSlip(mode_);
}
void Js8RxService::consume(const int16_t* samples,size_t n,int64_t utcStart){
  if(!rt_||!samples||!captureOn_.load())return;
  const bool utcMode=utc_.load()&&utcStart>=0;
  const uint32_t slotSamples=Js8Mode::slotSamples(mode_),slotUs=Js8Mode::slotUs(mode_),offlineStride=slotSamples+Js8Mode::offlineSlip(mode_);
  for(size_t i=0;i<n;++i){
    if(!captureOn_.load())return;
    const uint32_t index=sampleCounter_++;
    uint64_t stamp=utcMode?static_cast<uint64_t>(utcStart)+i*250u:0;
    if(writeSlot_<0){
      if(utcMode){
        if(!nextUtcUs_||stamp>nextUtcUs_+500000u)nextUtcUs_=((stamp+slotUs-1)/slotUs)*slotUs;
        if(stamp<nextUtcUs_)continue;
      }else{
        const uint32_t version=phaseVersion_.load();
        if(version!=appliedPhaseVersion_){
          appliedPhaseVersion_=version;advanceOffline(index);
        }
        if(index<nextOffline_)continue;
      }
      for(int k=0;k<2;++k){
        uint8_t expected=Free;
        if(rt_->states[k].compare_exchange_strong(expected,Filling)){
          writeSlot_=k;filled_=0;rt_->slotStart[k]=index;rt_->epochs[k]=generation_.load();
          rt_->slotUtcUs[k]=stamp;rt_->slotUtc[k]=utcMode;break;
        }
      }
      if(writeSlot_<0){
        dropped_.fetch_add(1);
        if(utcMode)nextUtcUs_+=slotUs;
        else nextOffline_=index+(offlineLocked_.load()?slotSamples:offlineStride);
        continue;
      }
    }
    rt_->samples[writeSlot_][filled_++]=samples[i];
    if(filled_==slotSamples){
      const uint32_t start=rt_->slotStart[writeSlot_];
      rt_->states[writeSlot_].store(Ready);
      writeSlot_=-1;filled_=0;fillPercent_.store(0);
      if(utcMode)nextUtcUs_+=slotUs;
      else if(offlineLocked_.load())advanceOffline(index+1);
      else nextOffline_=start+offlineStride;
    }
  }
  if(writeSlot_>=0)fillPercent_.store(static_cast<uint16_t>(filled_*100u/slotSamples));
}
void Js8RxService::task(){
  auto state=rt_->dictionary.prepare(allowDownload_,progress,this);
  if(statusLock_&&xSemaphoreTake(statusLock_,portMAX_DELAY)==pdTRUE){
    status_.dictionary=state;xSemaphoreGive(statusLock_);
  }
  workerPaused_.store(true);prepared_.store(active());
  while(active()){
    // Pause on preset changes; ready buffers from the old epoch are discarded.
    int slot=-1;
    if(captureOn_.load()){
      workerPaused_.store(false);
      for(int i=0;i<2;++i){
        uint8_t expected=Ready;
        if(rt_->states[i].compare_exchange_strong(expected,Decoding)){slot=i;break;}
      }
    }
    else workerPaused_.store(true);
    if(slot<0){vTaskDelay(pdMS_TO_TICKS(10));continue;}
    workerGeneration_=rt_->epochs[slot];
    decoding_.store(true);
    const uint32_t started=millis();
    Js8RxPipeline::Config cfg;cfg.mode=mode_;cfg.candidateLimit=4;cfg.startStep=40;cfg.frequencyStep=0.75f;
    cfg.progress=progress;cfg.progressContext=this;
    const bool current=workerGeneration_==generation_.load();
    const bool autoMode=Js8Mode::automatic(cfg.mode);
    bool ok=false;Js8AutoRx::Stats autoStats{};
    const Js8RxPipeline::Result* result=&rt_->result;
    if(current&&autoMode){
      autoStarted_=started;autoBudget_=true;
      ok=Js8AutoRx::scan(rt_->samples[slot],Js8AutoRx::kSamples,rt_->slotUtc[slot],rt_->slotUtcUs[slot],autoState_,cfg,rt_->dictionary.dictionary(),rt_->pipeline,rt_->result,rt_->autoResult,autoStats);
      autoBudget_=false;result=&rt_->autoResult;
      BootDiagnostics::printf("[JS8][AUTO] tried=%u completed=%u budget_or_cancel=%u",unsigned(autoStats.tried),unsigned(autoStats.completed),unsigned(autoStats.interrupted));
    }else if(current)ok=Js8RxPipeline::decode(rt_->samples[slot],Js8Mode::slotSamples(cfg.mode),cfg,rt_->dictionary.dictionary(),rt_->pipeline,rt_->result);
    if(ok&&active()&&workerGeneration_==generation_.load()){
      windows_.fetch_add(1);
      const uint32_t elapsed=millis()-started;
      publish(*result,rt_->slotStart[slot],elapsed);
      BootDiagnostics::printf("[JS8][WINDOW] %s ms=%lu candidates=%u verified=%u stack_hwm=%u drops=%lu",
        Js8Mode::label(cfg.mode),static_cast<unsigned long>(elapsed),static_cast<unsigned>(result->candidateCount),
        static_cast<unsigned>(result->count),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)),
        static_cast<unsigned long>(dropped_.load()));
    }
    rt_->states[slot].store(Free);decoding_.store(false);
    vTaskDelay(1);
  }
  rt_->dictionary.close();prepared_.store(false);decoding_.store(false);workerPaused_.store(true);
  BootDiagnostics::printf("[JS8][TASK] stopped stack_hwm=%u",static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
void Js8RxService::publish(const Js8RxPipeline::Result& r,uint32_t start,uint32_t elapsed){
  frames_.fetch_add(r.count);
  const uint32_t slotSamples=Js8Mode::slotSamples(mode_);
  if(!utc_.load()&&!Js8Mode::automatic(mode_)){
    if(r.count){
      const uint32_t phase=(start%slotSamples+static_cast<uint32_t>(r.frames[0].start)+slotSamples-Js8Mode::expectedStart(mode_))%slotSamples;
      if(!offlineLocked_.load()){offlinePhase_.store(phase);offlineLocked_.store(true);phaseVersion_.fetch_add(1);}
      offlineMisses_=0;
    }else if(offlineLocked_.load()&&++offlineMisses_>=6){
      offlineLocked_.store(false);phaseVersion_.fetch_add(1);offlineMisses_=0;
    }
  }
  if(!statusLock_||xSemaphoreTake(statusLock_,pdMS_TO_TICKS(10))!=pdTRUE)return;
  status_.decodeMs=elapsed;
  for(size_t i=0;i<r.count;++i){
    const auto& f=r.frames[i];
    if(!f.textReady)continue;
    if(status_.count<kHistory)++status_.count;
    else for(size_t j=1;j<kHistory;++j)status_.lines[j-1]=status_.lines[j];
    auto& line=status_.lines[status_.count-1];
    // Preserve the complete bounded decoded text in history; no command execution.
    strlcpy(line.text,f.text,sizeof(line.text));
    line.offsetHz=static_cast<uint16_t>(std::max(0.0f,f.firstToneHz));line.flags=f.flags;line.mode=f.mode;
  }
  xSemaphoreGive(statusLock_);
}
void Js8RxService::snapshot(Status& out){
  if(statusLock_&&xSemaphoreTake(statusLock_,0)==pdTRUE){out=status_;xSemaphoreGive(statusLock_);}
  else if(!statusLock_){out.count=0;out.dictionary=Js8DictionaryStorage::State::Missing;out.decodeMs=0;}
  out.prepared=prepared();out.receiving=captureOn_.load();out.decoding=decoding_.load();
  out.utc=utc_.load();out.offlineLocked=offlineLocked_.load();
  out.windows=windows_.load();out.frames=frames_.load();out.dropped=dropped_.load();out.fillPercent=fillPercent_.load();
}
void Js8RxService::clearHistory(){
  if(statusLock_&&xSemaphoreTake(statusLock_,pdMS_TO_TICKS(10))==pdTRUE){status_.count=0;xSemaphoreGive(statusLock_);}
}
#endif
