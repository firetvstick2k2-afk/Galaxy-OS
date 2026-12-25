#include "HfAprsService.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <cstring>
#include <cstdio>
#include <cmath>

bool HfAprsService::enter(bool wifiOff,bool paused){
#if defined(LILYGO_SI473X)
  (void)wifiOff;(void)paused;return false; // GPIO11 is SPI MOSI on that profile.
#else
  if(!wifiOff||running()||active()||!retire())return false;
  lock_=xSemaphoreCreateMutex();if(!lock_)return false;
  tone_=1700;paused_=paused;text_[0]=shown_[0]=0;level_=shownLevel_=0;
  shownSignal_=false;frames_=crcErrors_=shownFrames_=shownCrcErrors_=0;lastUi_=0;dc_=2048;
  epoch_.store(0);gaps_.store(0);
  if(!decoder_.configure(tone_,receiveFrame,this)){retire();return false;}
  pinMode(11,INPUT);
  active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(taskEntry,"hfaprs-rx",4096,this,3,nullptr,0)!=pdPASS){
    active_.store(false);running_.store(false);retire();return false;
  }
  return true;
#endif
}
bool HfAprsService::retire(){
  if(running()||active())return false;
  if(lock_){vSemaphoreDelete(lock_);lock_=nullptr;}
  return true;
}
void HfAprsService::receiveFrame(void* p,const hfaprs::FrameView& f){
  auto& s=*static_cast<HfAprsService*>(p);
  ++s.frames_;
  // Copy immediately under the worker's mutex. FrameView owns no payload.
  // Show one complete latest valid frame; never interpret arbitrary data as
  // a position, an instruction, or an APRS UI payload without UI/PID check.
  int written=std::snprintf(s.text_,sizeof(s.text_),"%s>%s%s%s C=%02X%s ",
    f.source,f.destination,f.via[0]?",":"",f.via,static_cast<unsigned>(f.control),
    f.aprsUi?" APRS":" AX.25");
  size_t n=written>0?static_cast<size_t>(written):0;
  if(n>kText)n=kText;
  if(f.aprsUi)for(size_t i=0;i<f.infoLength&&n<kText;++i){
    const uint8_t c=f.info[i];
    s.text_[n++]=(c>=32&&c<=126)?static_cast<char>(c):(c=='\r'||c=='\n'?' ':'.');
  }
  s.text_[n]=0;
}
void HfAprsService::consume(const int16_t* samples,size_t count,uint32_t epoch){
  if(!active()||!lock_)return;
  if(xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(!paused_&&epoch==epoch_.load()){
    const uint32_t before=decoder_.crcErrors();
    decoder_.consume(samples,count);
    crcErrors_+=decoder_.crcErrors()-before;
    float dev=0;
    for(size_t n=0;n<count;++n){const float x=samples[n];dc_+=0.002f*(x-dc_);dev+=std::fabs(x-dc_);}
    const float avg=dev/static_cast<float>(count);
    level_=static_cast<uint16_t>(0.85f*level_+0.15f*avg);
  }
  xSemaphoreGive(lock_);
}
void HfAprsService::restartAfterGap(){
  if(xSemaphoreTake(lock_,portMAX_DELAY)==pdTRUE){
    decoder_.reset();epoch_.fetch_add(1);xSemaphoreGive(lock_);
  }
}
void HfAprsService::task(){
  int16_t samples[kBlock];
  size_t count=0;uint32_t currentEpoch=epoch_.load();int16_t last=2048;
  int64_t base=esp_timer_get_time(),lastYield=base,next=base;
  uint64_t index=0;
  // Absolute rational 6000 Hz grid: 166/167 us rather than 166 us drift.
  auto advance=[&](){next=base+static_cast<int64_t>((++index)*1000000ULL/hfaprs::kSampleRate);};
  while(active()){
    while(active()&&esp_timer_get_time()<next)taskYIELD();
    if(!active())break;
    const uint32_t e=epoch_.load();
    if(e!=currentEpoch){count=0;currentEpoch=e;}
    const int64_t now=esp_timer_get_time();
    // Count elapsed sample slots against the absolute grid. A short gap
    // holds the last sample; long gaps discard partial frames and reacquire.
    const uint64_t due=(static_cast<uint64_t>(now-base)*hfaprs::kSampleRate+hfaprs::kSampleRate-1)/1000000ULL;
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
    if(now-lastYield>=1000000){vTaskDelay(1);lastYield=now;}
  }
  BootDiagnostics::printf("[HF-APRS][TASK] stopped; gaps=%lu stack_high_water=%u",
    static_cast<unsigned long>(gaps()),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
bool HfAprsService::setTone(uint16_t hz){
  if(!active()||!lock_||hz<1400||hz>2000||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return false;
  tone_=hz;decoder_.configure(tone_,receiveFrame,this);epoch_.fetch_add(1);
  shownSignal_=false;xSemaphoreGive(lock_);return true;
}
void HfAprsService::setPaused(bool paused){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(paused_!=paused){paused_=paused;decoder_.reset();epoch_.fetch_add(1);level_=shownLevel_=0;shownSignal_=false;}
  xSemaphoreGive(lock_);
}
void HfAprsService::clearText(){
  if(!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  text_[0]=shown_[0]=0;xSemaphoreGive(lock_);
}
void HfAprsService::resetDecoder(){
  if(!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  decoder_.reset();epoch_.fetch_add(1);text_[0]=shown_[0]=0;shownSignal_=false;
  frames_=crcErrors_=shownFrames_=shownCrcErrors_=0;
  xSemaphoreGive(lock_);
}
void HfAprsService::update(uint32_t now){
  if(!active()||!lock_||now-lastUi_<100||xSemaphoreTake(lock_,0)!=pdTRUE)return;
  lastUi_=now;std::memcpy(shown_,text_,sizeof(shown_));
  shownSignal_=!paused_&&decoder_.signal();shownFrames_=frames_;shownCrcErrors_=crcErrors_;
  shownLevel_=paused_?0:level_;xSemaphoreGive(lock_);
}
