#include "WefaxService.h"
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <Preferences.h>
#include <esp_timer.h>
#include <math.h>
#include <new>
#include <string.h>

bool WefaxService::enter(bool wifiOff){
#if defined(LILYGO_SI473X)
  (void)wifiOff;return false;
#else
  if(!wifiOff||running()||active()||!retire())return false;
  // Preserve the full ATS image history only if it fits in PSRAM with
  // a conservative reserve. Never fall back to scarce internal RAM.
  constexpr size_t reserve=256*1024;
  if(ESP.getFreePsram()<kImageBytes+sizeof(wefax::Decoder)+reserve||
     heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)<kImageBytes)return false;
  rowLock_=xSemaphoreCreateMutex();if(!rowLock_)return false;
  rows_=static_cast<uint8_t*>(MemoryManager::allocate(kImageBytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"WEFAX image"));
  void* memory=MemoryManager::allocate(sizeof(wefax::Decoder),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"WEFAX decoder");
  if(!rows_||!memory){if(memory)MemoryManager::deallocate(memory);release();return false;}
  decoder_=new(memory) wefax::Decoder();
  Preferences preferences;savedSlant_=0;
  if(preferences.begin("wefax",true)){savedSlant_=preferences.getShort("ppm",0);preferences.end();}
  setSlantPpm(savedSlant_);
  decoder_->ctx=this;decoder_->onStart=onStart;decoder_->onRow=onRow;decoder_->onEnd=onEnd;
  decoder_->begin();decoder_->setSlantPpm(static_cast<float>(slantPpm_.load()));
  totalRows_=oldestRow_=droppedRows_=lastPublish_=lastRevision_=imageStartRow_=0;state_={};cached_={};
  commands_.store(0);pinMode(11,INPUT);active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(taskEntry,"wefax-6k-capture",8192,this,3,nullptr,0)!=pdPASS){
    active_.store(false);running_.store(false);release();return false;
  }
  return true;
#endif
}
void WefaxService::exit(){active_.store(false);}
bool WefaxService::retire(){if(running())return false;release();return true;}
void WefaxService::release(){
  if(decoder_){decoder_->~Decoder();MemoryManager::deallocate(decoder_);decoder_=nullptr;}
  if(rows_){MemoryManager::deallocate(rows_);rows_=nullptr;}
  if(rowLock_){vSemaphoreDelete(rowLock_);rowLock_=nullptr;}
  commands_.store(0);state_={};cached_={};
}
void WefaxService::taskEntry(void* self){static_cast<WefaxService*>(self)->task();}
void WefaxService::task(){
  int16_t samples[kBlock];size_t count=0;uint64_t index=0;
  int64_t base=esp_timer_get_time(),next=base;
  while(active()){
    while(active()&&esp_timer_get_time()<next)taskYIELD();
    if(!active())break;
    ++index;next=base+static_cast<int64_t>(index*1000000ULL/kSampleRate);
    int value=analogRead(11);if(value<0)value=2048;
    samples[count++]=static_cast<int16_t>(value);
    if(count==kBlock){process(samples,count);count=0;}
    if(index%(kSampleRate/2)==0){vTaskDelay(1);base=next=esp_timer_get_time();index=0;}
    if(esp_timer_get_time()-next>10000){base=next=esp_timer_get_time();index=0;}
  }
  BootDiagnostics::printf("[WEFAX][TASK] stopped; stack_high_water=%u",static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
void WefaxService::process(const int16_t* samples,size_t count){
  if(!active()||!decoder_)return;
  const uint8_t commands=commands_.exchange(0);
  if(commands&kStop)decoder_->stopNow();
  if(commands&kClear){
    decoder_->stopNow();decoder_->reset();
    if(xSemaphoreTake(rowLock_,pdMS_TO_TICKS(5))==pdTRUE){totalRows_=oldestRow_=droppedRows_=imageStartRow_=0;xSemaphoreGive(rowLock_);}
    else commands_.fetch_or(kClear);
  }
  if(commands&kStart)decoder_->startNow();
  decoder_->setSlantPpm(static_cast<float>(slantPpm_.load()));
  decoder_->process(samples,count);
  const uint32_t now=millis();
  if(now-lastPublish_>=100||decoder_->revision()!=lastRevision_)publish();
}
void WefaxService::onStart(void* context){auto& s=*static_cast<WefaxService*>(context);s.imageStartRow_=s.totalRows_;}
void WefaxService::onRow(void* context,const uint8_t* grey){
  auto& s=*static_cast<WefaxService*>(context);
  if(!grey||!s.rows_||!s.rowLock_)return;
  if(xSemaphoreTake(s.rowLock_,pdMS_TO_TICKS(5))!=pdTRUE){++s.droppedRows_;return;}
  memcpy(s.rows_+static_cast<size_t>(s.totalRows_%kRowsKept)*wefax::WIDTH,grey,wefax::WIDTH);
  ++s.totalRows_;if(s.totalRows_>kRowsKept&&s.totalRows_-kRowsKept>s.oldestRow_)s.oldestRow_=s.totalRows_-kRowsKept;
  xSemaphoreGive(s.rowLock_);
}
void WefaxService::onEnd(void* context,int drop){
  auto& s=*static_cast<WefaxService*>(context);
  if(drop<=0||!s.rowLock_||xSemaphoreTake(s.rowLock_,pdMS_TO_TICKS(5))!=pdTRUE)return;
  const uint32_t first=s.imageStartRow_>s.oldestRow_?s.imageStartRow_:s.oldestRow_;
  const uint32_t available=s.totalRows_>first?s.totalRows_-first:0;
  const uint32_t remove=static_cast<uint32_t>(drop)<available?static_cast<uint32_t>(drop):available;
  s.totalRows_-=remove; // don't resurrect previously overwritten rows
  xSemaphoreGive(s.rowLock_);
}
void WefaxService::publish(){
  if(xSemaphoreTake(rowLock_,0)!=pdTRUE)return;
  state_.active=active();state_.state=static_cast<uint8_t>(decoder_->state());
  state_.ppm=static_cast<int16_t>(slantPpm_.load());state_.hasMeasured=decoder_->hasMeasured();
  state_.measured=state_.hasMeasured?static_cast<int16_t>(lroundf(decoder_->measuredPpm())):0;
  state_.offsetHz=static_cast<int16_t>(lroundf(decoder_->offsetHz()));
  state_.revision=decoder_->revision();state_.totalRows=totalRows_;state_.oldestRow=oldestRow_;state_.droppedRows=droppedRows_;
  lastPublish_=millis();lastRevision_=state_.revision;xSemaphoreGive(rowLock_);
}
WefaxStatus WefaxService::status(){
  if(rowLock_&&xSemaphoreTake(rowLock_,0)==pdTRUE){cached_=state_;xSemaphoreGive(rowLock_);}
  cached_.active=active();cached_.ppm=static_cast<int16_t>(slantPpm_.load());return cached_;
}
bool WefaxService::copyRow(uint32_t row,uint8_t* out,size_t capacity){
  if(!out||capacity<wefax::WIDTH||!rows_||!rowLock_||xSemaphoreTake(rowLock_,0)!=pdTRUE)return false;
  const bool valid=row>=oldestRow_&&row<totalRows_;
  if(valid)memcpy(out,rows_+static_cast<size_t>(row%kRowsKept)*wefax::WIDTH,wefax::WIDTH);
  xSemaphoreGive(rowLock_);return valid;
}
void WefaxService::start(){if(active())commands_.fetch_or(kStart);}
void WefaxService::stop(){if(active())commands_.fetch_or(kStop);}
void WefaxService::clear(){if(active())commands_.fetch_or(kClear);}
void WefaxService::setSlantPpm(int ppm){slantPpm_.store(constrain(ppm,-static_cast<int>(wefax::MAX_PPM),static_cast<int>(wefax::MAX_PPM)));}
bool WefaxService::saveSlant(){
  const int ppm=slantPpm_.load();if(ppm==savedSlant_)return true;
  Preferences p;if(!p.begin("wefax",false))return false;
  const bool ok=p.putShort("ppm",static_cast<int16_t>(ppm))==sizeof(int16_t);p.end();
  if(ok)savedSlant_=ppm;return ok;
}
