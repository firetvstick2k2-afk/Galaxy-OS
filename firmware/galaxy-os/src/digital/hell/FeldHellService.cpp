#include "FeldHellService.h"
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <new>

bool FeldHellService::enter(bool wifiOff,bool paused){
#if defined(LILYGO_SI473X)
  (void)wifiOff;(void)paused;return false; // GPIO11 is SPI on this profile.
#else
  if(!wifiOff||running()||active()||!retire())return false;
  constexpr uint32_t caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
  if(ESP.getFreePsram()<sizeof(Data)+256*1024||
     heap_caps_get_largest_free_block(caps)<sizeof(Data))return false;
  lock_=xSemaphoreCreateMutex();if(!lock_)return false;
  void* memory=MemoryManager::allocate(sizeof(Data),caps,"Feld-Hell receiver");
  if(!memory){retire();return false;}
  data_=new(memory) Data();
  center_=1500;cached_={};cached_.paused=paused;lastUi_=0;
  paused_.store(paused);epoch_.store(1);gaps_.store(0);
  if(!data_->decoder.configure(center_,receiveColumn,this)){retire();return false;}
  pinMode(11,INPUT);active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(entry,"feld-hell-rx",4096,this,2,nullptr,0)!=pdPASS){
    active_.store(false);running_.store(false);retire();return false;
  }
  return true;
#endif
}
bool FeldHellService::retire(){
  if(active()||running())return false;
  if(data_){data_->~Data();MemoryManager::deallocate(data_);data_=nullptr;}
  if(lock_){vSemaphoreDelete(lock_);lock_=nullptr;}
  cached_={};return true;
}
void FeldHellService::receiveColumn(void* p,const feldhell::Column& column){
  auto& self=*static_cast<FeldHellService*>(p);
  self.data_->live.append(column);
}
void FeldHellService::consume(const int16_t* samples,size_t count,uint32_t epoch){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(active()&&!paused_.load()&&epoch_.load()==epoch)data_->decoder.consume(samples,count);
  xSemaphoreGive(lock_);
}
void FeldHellService::restartAfterGap(){
  if(xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(!paused_.load()){
    data_->decoder.reset();data_->live.markGap();epoch_.fetch_add(1);
  }
  xSemaphoreGive(lock_);
}
void FeldHellService::task(){
  int16_t samples[kBlock]{},last=2048;size_t count=0;
  uint32_t currentEpoch=epoch_.load();
  int64_t next=esp_timer_get_time(),lastYield=next;
  while(active()){
    if(paused_.load()){
      count=0;vTaskDelay(1);next=esp_timer_get_time();lastYield=next;continue;
    }
    const uint32_t e=epoch_.load();
    if(e!=currentEpoch){count=0;currentEpoch=e;next=esp_timer_get_time();last=2048;}
    while(active()&&!paused_.load()&&esp_timer_get_time()<next)taskYIELD();
    if(!active())break;
    if(paused_.load()||epoch_.load()!=currentEpoch)continue;
    const int64_t now=esp_timer_get_time(),missing=(now-next)/kPeriodUs;
    if(missing>0){
      gaps_.fetch_add(1);
      if(missing>8){count=0;restartAfterGap();currentEpoch=epoch_.load();next=now;last=2048;}
      else for(int64_t i=0;i<missing;++i){
        samples[count++]=last;next+=kPeriodUs;
        if(count==kBlock){consume(samples,count,currentEpoch);count=0;}
      }
    }
    if(paused_.load()||epoch_.load()!=currentEpoch)continue;
    const int v=analogRead(11);
    if(v<0){count=0;gaps_.fetch_add(1);restartAfterGap();currentEpoch=epoch_.load();next=esp_timer_get_time()+kPeriodUs;if(now-lastYield>=1000000){vTaskDelay(1);lastYield=now;}continue;}
    last=static_cast<int16_t>(v);samples[count++]=last;next+=kPeriodUs;
    if(count==kBlock){consume(samples,count,currentEpoch);count=0;}
    if(now-lastYield>=1000000){vTaskDelay(1);lastYield=now;}
  }
  BootDiagnostics::printf("[FELD-HELL][TASK] stopped gaps=%lu stack_high_water=%u",
    static_cast<unsigned long>(gaps_.load()),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
bool FeldHellService::setCenter(uint16_t hz){
  if(!active()||hz<400||hz>1700||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return false;
  if(hz!=center_){
    center_=hz;data_->decoder.configure(center_,receiveColumn,this);
    data_->live.markGap();epoch_.fetch_add(1);
    cached_.centerHz=center_;cached_.activity=false;cached_.level=0;
  }
  xSemaphoreGive(lock_);return true;
}
void FeldHellService::setPaused(bool paused){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(paused_.load()!=paused){
    paused_.store(paused);data_->decoder.reset();data_->live.markGap();
    epoch_.fetch_add(1);cached_.paused=paused;cached_.activity=false;cached_.level=0;
  }
  xSemaphoreGive(lock_);
}
void FeldHellService::clearRaster(){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  data_->live.clear();data_->shown.clear();data_->decoder.reset();epoch_.fetch_add(1);
  cached_.activity=false;cached_.level=0;xSemaphoreGive(lock_);
}
void FeldHellService::resetDecoder(){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  data_->decoder.reset();data_->live.markGap();epoch_.fetch_add(1);
  cached_.activity=false;cached_.level=0;xSemaphoreGive(lock_);
}
void FeldHellService::update(uint32_t now){
  if(!active()||!lock_||now-lastUi_<150||xSemaphoreTake(lock_,0)!=pdTRUE)return;
  lastUi_=now;data_->shown=data_->live;
  cached_.centerHz=center_;cached_.paused=paused_.load();
  cached_.activity=!cached_.paused&&data_->decoder.activity();
  cached_.level=cached_.paused?0:data_->decoder.level();cached_.gaps=gaps_.load();
  xSemaphoreGive(lock_);
}
