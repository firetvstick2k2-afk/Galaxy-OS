#include "SstvService.h"
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <new>
#include <cstring>
#include <cmath>

bool SstvService::enter(bool wifiOff,bool paused){
#if defined(LILYGO_SI473X)
  (void)wifiOff;(void)paused;return false; // GPIO11 is SPI MOSI on that profile.
#else
  if(!wifiOff||running()||active()||!retire())return false;
  // Same conservative PSRAM reserve as the independent WEFAX service.
  constexpr size_t reserve=256*1024;
  constexpr uint32_t caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
  if(ESP.getFreePsram()<kImageBytes+sizeof(sstv::MartinReceiver)+reserve||
     heap_caps_get_largest_free_block(caps)<kImageBytes)return false;
  control_=xSemaphoreCreateMutex();imageLock_=xSemaphoreCreateMutex();
  if(!control_||!imageLock_){retire();return false;}
  image_=static_cast<uint16_t*>(MemoryManager::allocate(kImageBytes,caps,"SSTV image"));
  void* memory=MemoryManager::allocate(sizeof(sstv::MartinReceiver),caps,"SSTV decoder");
  if(!image_||!memory){if(memory)MemoryManager::deallocate(memory);retire();return false;}
  decoder_=new(memory) sstv::MartinReceiver();
  if(!decoder_->configure({this,onStart,onRow,onEnd})){retire();return false;}
  paused_=paused;rowBoundary_=false;lastUi_=0;state_={};cached_={};
  state_.paused=paused;cached_=state_;epoch_.store(0);gaps_.store(0);inImage_.store(false);
  pinMode(11,INPUT);active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(taskEntry,"sstv-m1-rx",4096,this,3,nullptr,0)!=pdPASS){
    active_.store(false);running_.store(false);retire();return false;
  }
  return true;
#endif
}
bool SstvService::retire(){
  if(running()||active())return false;
  if(decoder_){decoder_->~MartinReceiver();MemoryManager::deallocate(decoder_);decoder_=nullptr;}
  if(image_){MemoryManager::deallocate(image_);image_=nullptr;}
  if(control_){vSemaphoreDelete(control_);control_=nullptr;}
  if(imageLock_){vSemaphoreDelete(imageLock_);imageLock_=nullptr;}
  inImage_.store(false);state_={};cached_={};return true;
}
void SstvService::onStart(void* p,float offset){
  auto& s=*static_cast<SstvService*>(p);
  s.inImage_.store(true);
  if(xSemaphoreTake(s.imageLock_,portMAX_DELAY)!=pdTRUE)return;
  // The generation check makes old display snapshots invalid immediately.
  // Unwritten PSRAM bytes are never published or drawn.
  ++s.state_.generation;s.state_.rows=0;s.state_.state=SstvImageState::Receiving;
  s.state_.offsetHz=static_cast<int16_t>(std::lround(offset));
  xSemaphoreGive(s.imageLock_);
}
void SstvService::onRow(void* p,uint16_t row,const uint16_t* rgb,size_t count){
  auto& s=*static_cast<SstvService*>(p);
  if(!rgb||count!=sstv::kWidth||row>=sstv::kHeight||!s.image_)return;
  if(xSemaphoreTake(s.imageLock_,portMAX_DELAY)!=pdTRUE)return;
  // Publish only consecutive complete rows; no placeholder or stale pixels.
  if(s.state_.state==SstvImageState::Receiving&&row==s.state_.rows){
    std::memcpy(s.image_+static_cast<size_t>(row)*sstv::kWidth,rgb,sstv::kWidth*sizeof(uint16_t));
    ++s.state_.rows;
  }
  s.rowBoundary_=true;
  xSemaphoreGive(s.imageLock_);
}
void SstvService::onEnd(void* p,bool full,uint16_t rows){
  auto& s=*static_cast<SstvService*>(p);s.inImage_.store(false);
  if(xSemaphoreTake(s.imageLock_,portMAX_DELAY)!=pdTRUE)return;
  s.state_.state=full&&rows==sstv::kHeight&&s.state_.rows==sstv::kHeight?
    SstvImageState::Complete:SstvImageState::Partial;
  xSemaphoreGive(s.imageLock_);
}
void SstvService::consume(const int16_t* samples,size_t count,uint32_t epoch){
  if(!active()||!control_)return;
  if(xSemaphoreTake(control_,portMAX_DELAY)!=pdTRUE)return;
  if(!paused_&&epoch==epoch_.load())decoder_->consume(samples,count);
  xSemaphoreGive(control_);
}
void SstvService::restartAfterGap(){
  if(xSemaphoreTake(control_,portMAX_DELAY)==pdTRUE){
    // End partial image explicitly. Preserve already valid rows; never
    // manufacture data across a lost sampling interval.
    decoder_->reset();epoch_.fetch_add(1);xSemaphoreGive(control_);
  }
}
void SstvService::task(){
  int16_t samples[kBlock];
  size_t count=0;uint32_t currentEpoch=epoch_.load();int16_t last=2048;
  int64_t base=esp_timer_get_time(),lastYield=base,next=base;
  uint64_t index=0;
  auto advance=[&](){next=base+static_cast<int64_t>((++index)*1000000ULL/sstv::kSampleRate);};
  while(active()){
    while(active()&&esp_timer_get_time()<next)taskYIELD();
    if(!active())break;
    const uint32_t e=epoch_.load();
    if(e!=currentEpoch){count=0;currentEpoch=e;}
    const int64_t now=esp_timer_get_time();
    const uint64_t due=(static_cast<uint64_t>(now-base)*sstv::kSampleRate+sstv::kSampleRate-1)/1000000ULL;
    const uint64_t missing=due>index?due-index:0;
    if(missing){
      gaps_.fetch_add(1);
      if(missing>8){count=0;restartAfterGap();currentEpoch=epoch_.load();base=now;index=0;next=now;}
      else for(uint64_t i=0;i<missing;++i){
        samples[count++]=last;advance();
        if(count==kBlock){consume(samples,count,currentEpoch);count=0;}
      }
    }
    const int v=analogRead(11);last=static_cast<int16_t>(v>=0?v:2048);
    samples[count++]=last;advance();
    if(count==kBlock){consume(samples,count,currentEpoch);count=0;}
    // Give idle regular CPU time, preferably just after a completed image
    // row rather than in the middle of a colour scan. Absolute clock stays.
    const bool boundary=rowBoundary_;rowBoundary_=false;
    if((boundary&&now-lastYield>=200000)||(!inImage_.load()&&now-lastYield>=500000)||now-lastYield>=1000000){
      vTaskDelay(1);lastYield=now;
    }
  }
  BootDiagnostics::printf("[SSTV][TASK] stopped; gaps=%lu stack_high_water=%u",
    static_cast<unsigned long>(gaps_.load()),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
void SstvService::setPaused(bool paused){
  if(!active()||!control_||xSemaphoreTake(control_,portMAX_DELAY)!=pdTRUE)return;
  if(paused_!=paused){
    paused_=paused;decoder_->reset();epoch_.fetch_add(1);
    if(xSemaphoreTake(imageLock_,portMAX_DELAY)==pdTRUE){
      state_.paused=paused_;cached_=state_;xSemaphoreGive(imageLock_);
    }
  }
  xSemaphoreGive(control_);
}
void SstvService::clearImage(){
  if(!active()||!control_||xSemaphoreTake(control_,portMAX_DELAY)!=pdTRUE)return;
  decoder_->reset();epoch_.fetch_add(1);
  if(xSemaphoreTake(imageLock_,portMAX_DELAY)==pdTRUE){
    ++state_.generation;state_.rows=0;state_.offsetHz=0;state_.state=SstvImageState::Waiting;
    cached_=state_;xSemaphoreGive(imageLock_);
  }
  xSemaphoreGive(control_);
}
void SstvService::update(uint32_t now){
  if(!active()||!imageLock_||now-lastUi_<100||xSemaphoreTake(imageLock_,0)!=pdTRUE)return;
  lastUi_=now;cached_=state_;cached_.gaps=gaps_.load();xSemaphoreGive(imageLock_);
}
bool SstvService::copyRow(uint16_t row,uint32_t generation,uint16_t* out,size_t capacity){
  if(!out||capacity<sstv::kWidth||!active()||!image_||!imageLock_||
     xSemaphoreTake(imageLock_,0)!=pdTRUE)return false;
  const bool valid=state_.generation==generation&&row<state_.rows;
  if(valid)std::memcpy(out,image_+static_cast<size_t>(row)*sstv::kWidth,sstv::kWidth*sizeof(uint16_t));
  xSemaphoreGive(imageLock_);return valid;
}
