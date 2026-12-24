#include "NavtexService.h"
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <new>
#include <string.h>

bool NavtexService::enter(bool wifiOff){
#if defined(LILYGO_SI473X)
  (void)wifiOff;return false;
#else
  if(!wifiOff||running()||active()||!retire())return false;
  lock_=xSemaphoreCreateMutex();if(!lock_)return false;
  void* memory=MemoryManager::allocate(sizeof(Buffers),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"NAVTEX decoder");
  if(!memory){release();return false;}
  buffers_=new(memory) Buffers{};
  auto& b=*buffers_;
  b.demodulator.ctx=this;b.demodulator.onChar=nullptr;b.demodulator.onSoft=onSoft;
  b.demodulator.setReverse(false);
  // Same reference service configuration: 100 baud, 170-Hz shift,
  // nominal audio centre 1000 Hz. SITOR-B handles both polarities.
  b.demodulator.configure(navtex::SAMPLES_PER_BIT,navtex::CENTER_HZ-85.0f,
    navtex::CENTER_HZ-navtex::SEARCH_HZ,navtex::CENTER_HZ+navtex::SEARCH_HZ,170);
  b.demodulator.reset();
  b.decoder.ctx=this;b.decoder.onChar=onChar;b.decoder.reset();
  text_[0]=0;header_={};signal_=synced_=inverted_=false;lastUiMs_=0;
  pinMode(11,INPUT);active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(taskEntry,"navtex-6k-capture",4096,this,3,nullptr,0)!=pdPASS){
    active_.store(false);running_.store(false);release();return false;
  }
  return true;
#endif
}
void NavtexService::exit(){active_.store(false);}
bool NavtexService::retire(){if(running())return false;release();return true;}
void NavtexService::release(){
  if(buffers_){buffers_->~Buffers();MemoryManager::deallocate(buffers_);buffers_=nullptr;}
  if(lock_){vSemaphoreDelete(lock_);lock_=nullptr;}
}
void NavtexService::taskEntry(void* c){static_cast<NavtexService*>(c)->task();}
void NavtexService::task(){
  int16_t samples[kBlock];size_t count=0;uint64_t index=0;
  int64_t base=esp_timer_get_time(),next=base;
  while(active()){
    while(active()&&esp_timer_get_time()<next)taskYIELD();
    if(!active())break;
    ++index;next=base+static_cast<int64_t>(index*1000000ULL/kSampleRate);
    int value=analogRead(11);if(value<0)value=2048;
    samples[count++]=static_cast<int16_t>(value);
    if(count==kBlock){consume(samples,count);count=0;}
    if(index%(kSampleRate/2)==0){vTaskDelay(1);base=next=esp_timer_get_time();index=0;}
    if(esp_timer_get_time()-next>10000){base=next=esp_timer_get_time();index=0;}
  }
  BootDiagnostics::printf("[NAVTEX][TASK] stopped; stack_high_water=%u",static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
void NavtexService::onSoft(void* c,float value){static_cast<NavtexService*>(c)->buffers_->decoder.sample(value);}
void NavtexService::onChar(void* c,char value){
  auto& self=*static_cast<NavtexService*>(c);
  if(value=='\n'||value=='\r')value=' ';
  char* text=self.buffers_->text;size_t n=strlen(text);
  if(n>=kText){memmove(text,text+1,kText-1);n=kText-1;}
  text[n]=value;text[n+1]=0;
}
void NavtexService::consume(const int16_t* samples,size_t count){
  if(!active()||!lock_||xSemaphoreTake(lock_,0)!=pdTRUE)return;
  buffers_->demodulator.process(samples,count);xSemaphoreGive(lock_);
}
void NavtexService::clearText(){
  if(!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  buffers_->text[0]=text_[0]=0;xSemaphoreGive(lock_);
}
void NavtexService::resetDecoder(){
  if(!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  buffers_->demodulator.reset();buffers_->decoder.reset();buffers_->text[0]=text_[0]=0;
  header_={};signal_=synced_=inverted_=false;xSemaphoreGive(lock_);
}
void NavtexService::update(uint32_t now){
  if(!active()||!lock_||now-lastUiMs_<100||xSemaphoreTake(lock_,0)!=pdTRUE)return;
  lastUiMs_=now;memcpy(text_,buffers_->text,sizeof(text_));
  signal_=buffers_->demodulator.locked();synced_=buffers_->decoder.synced();inverted_=buffers_->decoder.inverted();header_=buffers_->decoder.header();
  xSemaphoreGive(lock_);
}
