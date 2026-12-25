#include "Psk31Service.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <cstring>
#include <cmath>

bool Psk31Service::enter(bool wifiOff,bool paused,psk31::Mode mode){
#if defined(LILYGO_SI473X)
  (void)wifiOff;(void)paused;(void)mode;return false; // GPIO11 is SPI MOSI on that profile.
#else
  if(!wifiOff||!psk31::validMode(mode)||running()||active()||!retire())return false;
  lock_=xSemaphoreCreateMutex();if(!lock_)return false;
  tone_=1000;mode_=mode;paused_=paused;text_[0]=shown_[0]=0;level_=shownLevel_=0;
  shownLock_=false;shownErrorHz_=0;lastUi_=0;dc_=2048;
  epoch_.store(0);gaps_.store(0);
  if(!decoder_.configure(tone_,receiveChar,this,mode_)){retire();return false;}
  pinMode(11,INPUT);
  active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(taskEntry,"psk31-rx",4096,this,3,nullptr,0)!=pdPASS){
    active_.store(false);running_.store(false);retire();return false;
  }
  return true;
#endif
}
bool Psk31Service::retire(){
  if(running()||active())return false;
  if(lock_){vSemaphoreDelete(lock_);lock_=nullptr;}
  return true;
}
void Psk31Service::receiveChar(void* p,char c){
  auto& s=*static_cast<Psk31Service*>(p);
  // A bounded text tail; line controls are shown as spaces on the compact LCD.
  if(c=='\r'||c=='\n')c=' ';
  size_t n=std::strlen(s.text_);
  if(n>=kText){std::memmove(s.text_,s.text_+1,kText-1);n=kText-1;}
  s.text_[n]=c;s.text_[n+1]=0;
}
void Psk31Service::consume(const int16_t* samples,size_t count,uint32_t epoch){
  if(!active()||!lock_)return;
  // Do not silently drop a whole block when the short UI copy owns the mutex.
  // The absolute timer accounts for any delay at the subsequent sample.
  if(xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(!paused_&&epoch==epoch_.load()){
    decoder_.consume(samples,count);
    float dev=0;
    for(size_t n=0;n<count;++n){const float x=samples[n];dc_+=0.002f*(x-dc_);dev+=std::fabs(x-dc_);}
    const float avg=dev/static_cast<float>(count);
    level_=static_cast<uint16_t>(0.85f*level_+0.15f*avg);
  }
  xSemaphoreGive(lock_);
}
void Psk31Service::restartAfterGap(){
  if(xSemaphoreTake(lock_,portMAX_DELAY)==pdTRUE){
    decoder_.reset();epoch_.fetch_add(1);xSemaphoreGive(lock_);
  }
}
void Psk31Service::task(){
  int16_t samples[kBlock];
  size_t count=0;uint32_t currentEpoch=epoch_.load();int16_t last=2048;
  int64_t next=esp_timer_get_time(),lastYield=next;
  while(active()){
    while(active()&&esp_timer_get_time()<next)taskYIELD();
    if(!active())break;
    const uint32_t e=epoch_.load();
    if(e!=currentEpoch){count=0;currentEpoch=e;}
    const int64_t now=esp_timer_get_time();
    // Preserve the nominal 4-kHz clock across short scheduler gaps. At most
    // eight missing samples are held at the last observed ADC value; a longer
    // gap discards partial data and forces fresh preamble acquisition.
    const int64_t missing=(now-next)/kPeriodUs;
    if(missing>0){
      gaps_.fetch_add(1);
      if(missing>8){count=0;restartAfterGap();currentEpoch=epoch_.load();next=now;}
      else for(int64_t i=0;i<missing;++i){
        samples[count++]=last;next+=kPeriodUs;
        if(count==kBlock){consume(samples,count,currentEpoch);count=0;}
      }
    }
    const int v=analogRead(11);last=static_cast<int16_t>(v>=0?v:2048);
    samples[count++]=last;next+=kPeriodUs;
    if(count==kBlock){consume(samples,count,currentEpoch);count=0;}
    // Give the idle task regular time, retaining the absolute sample grid.
    if(now-lastYield>=1000000){vTaskDelay(1);lastYield=now;}
  }
  BootDiagnostics::printf("[PSK31][TASK] stopped; gaps=%lu stack_high_water=%u",
    static_cast<unsigned long>(gaps()),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
bool Psk31Service::setTone(uint16_t hz){
  if(!active()||!lock_||hz<300||hz>1700||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return false;
  tone_=hz;decoder_.configure(tone_,receiveChar,this,mode_);epoch_.fetch_add(1);
  shownLock_=false;shownErrorHz_=0;xSemaphoreGive(lock_);return true;
}
bool Psk31Service::setMode(psk31::Mode mode){
  if(!active()||!lock_||!psk31::validMode(mode)||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return false;
  if(mode_!=mode){
    mode_=mode;decoder_.configure(tone_,receiveChar,this,mode_);
    epoch_.fetch_add(1);text_[0]=shown_[0]=0;shownLock_=false;shownErrorHz_=0;
  }
  xSemaphoreGive(lock_);return true;
}
void Psk31Service::setPaused(bool paused){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(paused_!=paused){paused_=paused;decoder_.reset();epoch_.fetch_add(1);level_=shownLevel_=0;shownLock_=false;shownErrorHz_=0;}
  xSemaphoreGive(lock_);
}
void Psk31Service::clearText(){
  if(!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  text_[0]=shown_[0]=0;xSemaphoreGive(lock_);
}
void Psk31Service::resetDecoder(){
  if(!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  decoder_.reset();epoch_.fetch_add(1);text_[0]=shown_[0]=0;shownLock_=false;shownErrorHz_=0;
  xSemaphoreGive(lock_);
}
void Psk31Service::update(uint32_t now){
  if(!active()||!lock_||now-lastUi_<100||xSemaphoreTake(lock_,0)!=pdTRUE)return;
  lastUi_=now;std::memcpy(shown_,text_,sizeof(shown_));
  shownLock_=!paused_&&decoder_.locked();shownErrorHz_=shownLock_?decoder_.frequencyErrorHz():0;
  shownLevel_=paused_?0:level_;xSemaphoreGive(lock_);
}
