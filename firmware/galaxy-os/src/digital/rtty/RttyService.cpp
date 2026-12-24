#include "RttyService.h"
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <math.h>
#include <new>
#include <string.h>

bool RttyService::enter(bool wifiOff,float baud){
#if defined(LILYGO_SI473X)
  (void)wifiOff;(void)baud;return false; // GPIO11 is SPI MOSI on this profile.
#else
  if(!wifiOff||running()||active()||!retire())return false;
  lock_=xSemaphoreCreateMutex();if(!lock_)return false;
  void* memory=MemoryManager::allocate(sizeof(Buffers),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"RTTY decoder");
  if(!memory){release();return false;}
  buffers_=new(memory) Buffers{};
  buffers_->decoder.ctx=this;buffers_->decoder.onChar=decodedChar;polarity_=0;buffers_->decoder.setReverse(false);configureLocked(baud==50.0f?50.0f:45.45f);
  for(size_t i=0;i<kWindow;++i)buffers_->window[i]=0.5f-0.5f*cosf(6.28318530718f*(i+0.5f)/kWindow);
  spectrumEnabled_=false;signal_=false;audioLevel_=0;mark_=space_=0;lastToneMs_=lastUiMs_=lastSpectrumMs_=0;
  shownText_[0]=0;memset(bins_,0,sizeof(bins_));
  pinMode(11,INPUT);
  active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(taskEntry,"rtty-6k-capture",4096,this,3,nullptr,0)!=pdPASS){
    active_.store(false);running_.store(false);release();return false;
  }
  return true;
#endif
}
void RttyService::exit(){active_.store(false);}
bool RttyService::retire(){if(running())return false;release();return true;}
void RttyService::release(){
  if(buffers_){buffers_->~Buffers();MemoryManager::deallocate(buffers_);buffers_=nullptr;}
  if(lock_){vSemaphoreDelete(lock_);lock_=nullptr;}
  spectrumEnabled_=false;
}
void RttyService::taskEntry(void* c){static_cast<RttyService*>(c)->task();}
void RttyService::task(){
  int16_t samples[kBlock];size_t count=0;uint64_t index=0;
  int64_t base=esp_timer_get_time(),next=base;
  while(active()){
    while(active()&&esp_timer_get_time()<next)taskYIELD();
    if(!active())break;
    ++index;next=base+static_cast<int64_t>(index*1000000ULL/kSampleRate);
    int value=analogRead(11);if(value<0)value=2048;
    samples[count++]=static_cast<int16_t>(value);
    if(count==kBlock){consume(samples,count);count=0;}
    // Retain ATS's periodic idle-task opportunity for watchdog safety.
    if(index%(kSampleRate/2)==0){vTaskDelay(1);base=next=esp_timer_get_time();index=0;}
    if(esp_timer_get_time()-next>10000){base=next=esp_timer_get_time();index=0;}
  }
  BootDiagnostics::printf("[RTTY][TASK] stopped; stack_high_water=%u",static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  // Last memory access before retiring; main may now release all buffers.
  running_.store(false);
  vTaskDelete(nullptr);
}
void RttyService::decodedChar(void* c,char value){
  auto& self=*static_cast<RttyService*>(c);
  char* text=self.buffers_->text;size_t n=strlen(text);
  if(value=='\r')return;
  if(n>=kText){memmove(text,text+1,kText-1);n=kText-1;}
  text[n]=value;text[n+1]=0;
}
void RttyService::consume(const int16_t* samples,size_t count){
  if(!active()||!lock_||xSemaphoreTake(lock_,0)!=pdTRUE)return;
  auto& b=*buffers_;b.decoder.process(samples,count);
  for(size_t i=0;i<count;++i){
    const float value=samples[i];
    if(spectrumEnabled_&&b.spectrumCount<kWindow)b.spectrum[b.spectrumCount++]=(value-b.dc)/2048.0f;
    b.dc+=(value-b.dc)*0.001f;b.devSum+=fabsf(value-b.dc);
    if(++b.devCount>=kSampleRate/2){b.level=static_cast<uint16_t>(b.devSum/b.devCount);b.devCount=0;b.devSum=0;}
  }
  xSemaphoreGive(lock_);
}
void RttyService::clearText(){
  if(!active()||!lock_)return;
  if(xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  buffers_->text[0]=shownText_[0]=0;xSemaphoreGive(lock_);
}
void RttyService::resetDecoder(){
  if(!active()||!lock_)return;
  if(xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  buffers_->decoder.reset();buffers_->text[0]=shownText_[0]=0;mark_=space_=0;signal_=false;lastToneMs_=0;
  xSemaphoreGive(lock_);
}
void RttyService::setSpectrum(bool enabled){
  if(!active()||!lock_)return;
  if(xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return;
  spectrumEnabled_=enabled;buffers_->spectrumCount=0;memset(bins_,0,sizeof(bins_));xSemaphoreGive(lock_);
}
void RttyService::update(uint32_t now){
  if(!active()||!lock_)return;
  const bool updateText=now-lastUiMs_>=100;
  const bool spectrumTick=spectrumEnabled_&&now-lastSpectrumMs_>=33;
  if(!updateText&&!spectrumTick)return;
  float frame[kWindow];bool spectrumReady=false;
  if(xSemaphoreTake(lock_,0)!=pdTRUE)return;
  if(updateText){
    lastUiMs_=now;memcpy(shownText_,buffers_->text,sizeof(shownText_));
    signal_=buffers_->decoder.locked();mark_=signal_?buffers_->decoder.markHz():0;space_=signal_?buffers_->decoder.spaceHz():0;
    audioLevel_=buffers_->level;
  }
  if(spectrumTick&&buffers_->spectrumCount==kWindow){
    lastSpectrumMs_=now;
    for(size_t i=0;i<kWindow;++i)frame[i]=buffers_->spectrum[i]*buffers_->window[i];
    buffers_->spectrumCount=0;spectrumReady=true;
  }
  xSemaphoreGive(lock_);
  if(!spectrumReady)return;
  // Same 32-bin, 250 Hz + 100 Hz spacing display. Do not alias beyond
  // the 6 kHz sampler's Nyquist, and clamp before conversion.
  for(uint8_t b=0;b<32;++b){
    const float hz=250.0f+b*100.0f;
    if(hz>=kSampleRate/2){bins_[b]=0;continue;}
    const float coeff=2.0f*cosf(6.28318530718f*hz/kSampleRate);
    float q1=0,q2=0;
    for(size_t n=0;n<kWindow;++n){const float q0=frame[n]+coeff*q1-q2;q2=q1;q1=q0;}
    const float p=q1*q1+q2*q2-coeff*q1*q2;
    const float mag=sqrtf(p>0?p:0)*2.2f;
    const uint8_t height=mag>=9.0f?9:static_cast<uint8_t>(mag);
    if(height>bins_[b])bins_[b]=height;else if(bins_[b])--bins_[b];
  }
}

void RttyService::configureLocked(float baud){
  baud_=baud;const int shift=baud==50.0f?450:170;
  buffers_->decoder.configure(static_cast<int>(lroundf(kSampleRate/baud)),2125.0f,400.0f,static_cast<float>(kSampleRate/2-100-shift),shift);
  buffers_->decoder.reset();buffers_->text[0]=shownText_[0]=0;signal_=false;mark_=space_=0;
}
bool RttyService::setBaud(float baud){
  if((baud!=45.45f&&baud!=50.0f)||!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return false;
  configureLocked(baud);xSemaphoreGive(lock_);return true;
}
bool RttyService::setPolarity(uint8_t polarity){
  if(polarity>1||!active()||!lock_||xSemaphoreTake(lock_,pdMS_TO_TICKS(20))!=pdTRUE)return false;
  polarity_=polarity;buffers_->decoder.setReverse(polarity==1);buffers_->decoder.reset();
  buffers_->text[0]=shownText_[0]=0;signal_=false;mark_=space_=0;
  xSemaphoreGive(lock_);return true;
}
