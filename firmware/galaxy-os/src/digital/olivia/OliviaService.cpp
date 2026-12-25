#include "OliviaService.h"
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <new>
#include <cstring>
#include <cmath>

bool OliviaService::enter(bool wifiOff,olivia::Mode mode,uint16_t center,bool paused){
#if defined(LILYGO_SI473X)
  (void)wifiOff;(void)mode;(void)center;(void)paused;return false;
#else
  if(!wifiOff||running()||active()||!retire()||!olivia::validMode(mode)||center<400||center>1700)return false;
  constexpr size_t reserve=256*1024;
  constexpr uint32_t psramCaps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
  constexpr uint32_t internalCaps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
  if(ESP.getFreePsram()<sizeof(olivia::Receiver)+reserve||
     heap_caps_get_largest_free_block(psramCaps)<sizeof(olivia::Receiver))return false;
  stateLock_=xSemaphoreCreateMutex();
  if(!stateLock_)return false;
  void* rx=MemoryManager::allocate(sizeof(olivia::Receiver),psramCaps,"Olivia decoder");
  void* q=MemoryManager::allocate(sizeof(olivia::SampleQueue),internalCaps,"Olivia ADC queue");
  if(rx)receiver_=new(rx) olivia::Receiver();
  if(q)queue_=new(q) olivia::SampleQueue();
  if(!receiver_||!queue_){retire();return false;}
  state_={};state_.mode=mode;state_.centerHz=center;state_.paused=paused;state_.epoch=1;
  cached_=state_;textLen_=0;lastUi_=0;pendingCount_=0;
  epoch_.store(1);gaps_.store(0);overflows_.store(0);paused_.store(paused);
  pinMode(11,INPUT);active_.store(true);
  dspRunning_.store(true);
  // DSP shares the application core at the same scheduling priority as loop();
  // ADC stays on core 0 so an FFT burst cannot stall the sample grid.
  if(xTaskCreatePinnedToCore(dspEntry,"olivia-dsp",4096,this,1,nullptr,1)!=pdPASS){
    dspRunning_.store(false);active_.store(false);retire();return false;
  }
  captureRunning_.store(true);
  if(xTaskCreatePinnedToCore(captureEntry,"olivia-adc",3072,this,2,nullptr,0)!=pdPASS){
    captureRunning_.store(false);active_.store(false);
    // Session must wait for DSP retirement before restoring radio resources.
    return false;
  }
  return true;
#endif
}
bool OliviaService::retire(){
  if(active()||running())return false;
  if(receiver_){receiver_->~Receiver();MemoryManager::deallocate(receiver_);receiver_=nullptr;}
  if(queue_){queue_->~SampleQueue();MemoryManager::deallocate(queue_);queue_=nullptr;}
  if(stateLock_){vSemaphoreDelete(stateLock_);stateLock_=nullptr;}
  state_={};cached_={};textLen_=0;return true;
}
void OliviaService::capture(){
  olivia::SampleBlock block{};
  size_t count=0;uint32_t e=epoch_.load();
  constexpr int64_t period=1000000/olivia::kSampleRate;
  static_assert(period*olivia::kSampleRate==1000000,"integral ADC period");
  int16_t last=2048;int64_t next=esp_timer_get_time(),lastYield=next;
  auto push=[&](int16_t sample){
    if(count==0)block.epoch=e;
    block.samples[count++]=sample;
    if(count==olivia::SampleBlock::kSamples){
      if(epoch_.load()==e&&!paused_.load()&&!queue_->push(block)){
        overflows_.fetch_add(1);epoch_.fetch_add(1);
      }
      count=0;
    }
  };
  while(active()){
    if(paused_.load()){
      count=0;vTaskDelay(1);next=esp_timer_get_time();lastYield=next;e=epoch_.load();last=2048;
      continue;
    }
    while(active()&&!paused_.load()&&esp_timer_get_time()<next)taskYIELD();
    if(!active()||paused_.load())continue;
    const uint32_t current=epoch_.load();
    if(e!=current){count=0;e=current;}
    const int64_t now=esp_timer_get_time(),missing=now>next?(now-next)/period:0;
    if(missing){
      gaps_.fetch_add(1);
      if(missing>8){count=0;e=epoch_.fetch_add(1)+1;next=now;last=2048;}
      else for(int64_t i=0;i<missing;++i){push(last);next+=period;}
    }
    const int v=analogRead(11);last=static_cast<int16_t>(v>=0?v:2048);
    push(last);next+=period;
    // Explicit idle time on the capture core. Short gaps are held up to
    // 2 ms; longer gaps discard partial synchronization, never splice frames.
    if(now-lastYield>=200000){vTaskDelay(1);lastYield=esp_timer_get_time();}
  }
  BootDiagnostics::printf("[OLIVIA][ADC] stopped gaps=%lu overflows=%lu stack_high_water=%u",
    static_cast<unsigned long>(gaps_.load()),static_cast<unsigned long>(overflows_.load()),
    static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  captureRunning_.store(false);vTaskDelete(nullptr);
}
void OliviaService::onChar(void* p,char c){
  auto& s=*static_cast<OliviaService*>(p);
  if(s.pendingCount_<sizeof(s.pending_))s.pending_[s.pendingCount_++]=c;
}
void OliviaService::appendLocked(char c){
  if(textLen_==sizeof(state_.text)-1){
    std::memmove(state_.text,state_.text+1,--textLen_);
  }
  state_.text[textLen_++]=c;state_.text[textLen_]=0;++state_.characters;
}
void OliviaService::dsp(){
  olivia::SampleBlock block{};
  uint32_t configuredEpoch=0;
  olivia::Mode mode=olivia::Mode::Olivia;
  uint16_t center=0;
  bool configured=false;
  while(active()){
    if(!queue_->pop(block)){vTaskDelay(1);continue;}
    if(paused_.load()||block.epoch!=epoch_.load())continue;
    if(block.epoch!=configuredEpoch||!configured){
      if(xSemaphoreTake(stateLock_,portMAX_DELAY)!=pdTRUE)continue;
      const auto requestedMode=state_.mode;const uint16_t requestedCenter=state_.centerHz;
      const bool valid=active()&&!state_.paused&&block.epoch==epoch_.load();
      xSemaphoreGive(stateLock_);
      if(!valid)continue;
      if(!configured||requestedMode!=mode||requestedCenter!=center){
        mode=requestedMode;center=requestedCenter;
        configured=receiver_->configure(center,onChar,this,mode);
      }else receiver_->reset();
      configuredEpoch=block.epoch;
    }
    if(!configured||!active()||paused_.load()||block.epoch!=epoch_.load())continue;
    pendingCount_=0;
    receiver_->consume(block.samples,olivia::SampleBlock::kSamples);
    // Never hold the UI mutex through FFT/FEC. Staged characters from
    // old epochs (retune, gap, pause, overflow or stop) are discarded.
    if(xSemaphoreTake(stateLock_,portMAX_DELAY)==pdTRUE){
      if(active()&&!state_.paused&&block.epoch==epoch_.load()){
        for(size_t i=0;i<pendingCount_;++i)appendLocked(pending_[i]);
        state_.epoch=block.epoch;state_.locked=receiver_->locked();
        state_.quality=receiver_->quality();
        state_.frequencyErrorHz=state_.locked?static_cast<int16_t>(std::lround(receiver_->frequencyErrorHz())):0;
      }
      xSemaphoreGive(stateLock_);
    }
    // Even when catching up, permit the application and idle tasks to run.
    vTaskDelay(1);
  }
  BootDiagnostics::printf("[OLIVIA][DSP] stopped stack_high_water=%u",
    static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  dspRunning_.store(false);vTaskDelete(nullptr);
}
void OliviaService::invalidateLocked(bool clear){
  state_.epoch=epoch_.fetch_add(1)+1;
  state_.locked=false;state_.quality=0;state_.frequencyErrorHz=0;
  if(clear){state_.text[0]=0;textLen_=0;state_.characters=0;}
  cached_=state_;cached_.gaps=gaps_.load();cached_.overflows=overflows_.load();
}
void OliviaService::setPaused(bool paused){
  if(!active()||!stateLock_||xSemaphoreTake(stateLock_,portMAX_DELAY)!=pdTRUE)return;
  if(state_.paused!=paused){
    state_.paused=paused;paused_.store(paused);invalidateLocked(false);
  }
  xSemaphoreGive(stateLock_);
}
void OliviaService::setMode(olivia::Mode mode){
  if(!olivia::validMode(mode)||!active()||!stateLock_||xSemaphoreTake(stateLock_,portMAX_DELAY)!=pdTRUE)return;
  if(state_.mode!=mode){state_.mode=mode;invalidateLocked(true);}
  xSemaphoreGive(stateLock_);
}
void OliviaService::setCenter(uint16_t center){
  if(center<400||center>1700||!active()||!stateLock_||xSemaphoreTake(stateLock_,portMAX_DELAY)!=pdTRUE)return;
  if(state_.centerHz!=center){state_.centerHz=center;invalidateLocked(false);}
  xSemaphoreGive(stateLock_);
}
void OliviaService::clearText(){
  if(!active()||!stateLock_||xSemaphoreTake(stateLock_,portMAX_DELAY)!=pdTRUE)return;
  invalidateLocked(true);xSemaphoreGive(stateLock_);
}
void OliviaService::resetSync(){
  if(!active()||!stateLock_||xSemaphoreTake(stateLock_,portMAX_DELAY)!=pdTRUE)return;
  invalidateLocked(false);xSemaphoreGive(stateLock_);
}
void OliviaService::update(uint32_t now){
  if(!active()||!stateLock_||now-lastUi_<100||xSemaphoreTake(stateLock_,0)!=pdTRUE)return;
  lastUi_=now;cached_=state_;cached_.gaps=gaps_.load();cached_.overflows=overflows_.load();
  if(cached_.epoch!=epoch_.load()){cached_.locked=false;cached_.quality=0;cached_.frequencyErrorHz=0;}
  xSemaphoreGive(stateLock_);
}
