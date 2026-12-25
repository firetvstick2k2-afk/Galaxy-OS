#include "WsprService.h"
#include "../../system/MemoryManager.h"
#include "../../system/BootDiagnostics.h"
#include <esp_timer.h>
#include <sys/time.h>
#include <new>

bool WsprService::enter(bool wifiOff,bool utcValid,bool paused){
#if defined(LILYGO_SI473X)
  (void)wifiOff;(void)utcValid;(void)paused;return false;
#else
  if(!wifiOff||!utcValid||running()||active()||!retire())return false;
  if(clockPoint().utcUs<wspr::kValidUtcUs)return false;
  constexpr uint32_t caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
  constexpr size_t reserve=256*1024;
  if(ESP.getFreePsram()<sizeof(wspr::Receiver)+reserve||
     heap_caps_get_largest_free_block(caps)<sizeof(wspr::Receiver))return false;
  lock_=xSemaphoreCreateMutex();if(!lock_)return false;
  void* memory=MemoryManager::allocate(sizeof(wspr::Receiver),caps,"WSPR receiver");
  if(!memory){retire();return false;}
  receiver_=new(memory) wspr::Receiver();
  state_={};state_.stage=paused?WsprStage::Paused:WsprStage::Waiting;
  cached_=state_;lastUi_=0;paused_.store(paused);epoch_.store(1);gaps_.store(0);aborted_.store(0);
  pinMode(11,INPUT);active_.store(true);running_.store(true);
  if(xTaskCreatePinnedToCore(entry,"wspr-rx",6144,this,2,nullptr,0)!=pdPASS){
    running_.store(false);active_.store(false);retire();return false;
  }
  return true;
#endif
}
bool WsprService::retire(){
  if(active()||running())return false;
  if(receiver_){receiver_->~Receiver();MemoryManager::deallocate(receiver_);receiver_=nullptr;}
  if(lock_){vSemaphoreDelete(lock_);lock_=nullptr;}
  state_={};cached_={};return true;
}
wspr::ClockPoint WsprService::clockPoint(){
  timeval value{};
  const int64_t before=esp_timer_get_time();
  if(gettimeofday(&value,nullptr)!=0)return {};
  const int64_t after=esp_timer_get_time();
  return {static_cast<int64_t>(value.tv_sec)*1000000+value.tv_usec,before+(after-before)/2};
}
void WsprService::publish(uint32_t epoch,WsprStage stage,int64_t slot,uint32_t countdown,uint32_t progress,uint32_t work){
  // Never wait on the LCD during sampling; the next periodic publication
  // repairs a missed status update. No large data crosses the mutex.
  if(xSemaphoreTake(lock_,0)!=pdTRUE)return;
  if(valid(epoch)){
    state_.stage=stage;state_.slotUtc=slot;state_.nextSeconds=countdown;state_.progress=progress;state_.work=work;
  }
  xSemaphoreGive(lock_);
}
void WsprService::finish(uint32_t epoch,WsprOutcome outcome,const wspr::SlotPlan& plan){
  if(xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(valid(epoch)){
    state_.outcome=outcome;
    if(outcome==WsprOutcome::Decoded){
      state_.message=receiver_->message();state_.hasResult=true;state_.resultUtc=plan.utcUs/1000000;
    }
  }
  xSemaphoreGive(lock_);
}
void WsprService::task(){
  constexpr unsigned blockSize=48;
  constexpr uint64_t slotSamples=120ULL*wspr::kInputRate;
  while(active()){
    if(paused_.load()){vTaskDelay(1);continue;}
    const uint32_t epoch=epoch_.load();
    wspr::SlotPlan plan{};
    if(!wspr::planSlot(clockPoint(),plan)){
      publish(epoch,WsprStage::ClockInvalid,0,0,0,0);vTaskDelay(pdMS_TO_TICKS(100));continue;
    }
    // Prepare FFT tables before the boundary, not in the timed sample loop.
    receiver_->start();
    bool clockLost=false;
    int64_t checkAt=0;
    while(valid(epoch)){
      const int64_t now=esp_timer_get_time(),remain=plan.monoUs-now;
      if(now>=checkAt){
        if(!wspr::clockStable(plan,clockPoint())){clockLost=true;break;}
        publish(epoch,WsprStage::Waiting,plan.utcUs/1000000,wspr::secondsToSlot(plan,now),0,0);
        checkAt=now+100000;
      }
      if(remain<=0)break;
      if(remain>2000)vTaskDelay(1);else taskYIELD();
    }
    if(!valid(epoch)){receiver_->cancel();continue;}
    if(clockLost){receiver_->cancel();aborted_.fetch_add(1);finish(epoch,WsprOutcome::ClockChanged,plan);continue;}
    // Rational 166/167-us sample grid anchored to the UTC boundary.
    // Small scheduling holes hold the preceding ADC value; >8 missing
    // samples rejects the entire slot and waits for a new boundary.
    publish(epoch,WsprStage::Receiving,plan.utcUs/1000000,0,0,0);
    // Use the measured first sample anchor, within 1.3 ms of UTC. No
    // extrapolation before the first sample; this residual is far below
    // the core's 250-ms acquisition grid.
    const int64_t anchor=esp_timer_get_time();
    if(anchor-plan.monoUs>1300){receiver_->cancel();gaps_.fetch_add(1);aborted_.fetch_add(1);finish(epoch,WsprOutcome::Gap,plan);continue;}
    uint64_t index=0;
    size_t count=0;int16_t block[blockSize]{},last=2048;
    int64_t next=anchor,lastYield=anchor,lastStatus=anchor;
    bool gap=false;
    auto push=[&](int16_t v){
      block[count++]=v;++index;
      next=anchor+static_cast<int64_t>(index*1000000ULL/wspr::kInputRate);
      if(count==blockSize){receiver_->consume(block,count);count=0;}
    };
    while(index<slotSamples&&valid(epoch)){
      while(valid(epoch)&&esp_timer_get_time()<next)taskYIELD();
      if(!valid(epoch))break;
      const int64_t now=esp_timer_get_time();
      const uint64_t due=now>=anchor?static_cast<uint64_t>(now-anchor)*wspr::kInputRate/1000000ULL:index;
      const uint64_t missing=due>index?due-index:0;
      if(missing){
        gaps_.fetch_add(1);
        // No preceding sample at slot start: don't extrapolate a missed boundary.
        if(missing>8||index==0){gap=true;break;}
        for(uint64_t j=0;j<missing&&index<slotSamples;++j)push(last);
      }
      if(index==slotSamples)break;
      const int v=analogRead(11);
      if(v<0){gap=true;gaps_.fetch_add(1);break;}
      last=static_cast<int16_t>(v);push(last);
      if(now-lastStatus>=200000){
        if(!wspr::clockStable(plan,clockPoint())){clockLost=true;break;}
        publish(epoch,WsprStage::Receiving,plan.utcUs/1000000,0,static_cast<uint32_t>(index/wspr::kInputRate),0);
        lastStatus=now;
      }
      if(now-lastYield>=200000){vTaskDelay(1);lastYield=esp_timer_get_time();}
    }
    if(!valid(epoch)){receiver_->cancel();continue;}
    if(gap||clockLost||!wspr::clockStable(plan,clockPoint())){
      receiver_->cancel();aborted_.fetch_add(1);finish(epoch,gap?WsprOutcome::Gap:WsprOutcome::ClockChanged,plan);continue;
    }
    if(count)receiver_->consume(block,count);
    using Stage=wspr::Receiver::Stage;
    if(receiver_->stage()!=Stage::Search){
      receiver_->cancel();aborted_.fetch_add(1);finish(epoch,WsprOutcome::Gap,plan);continue;
    }
    publish(epoch,WsprStage::Analysing,plan.utcUs/1000000,0,120,0);
    checkAt=0;
    while(valid(epoch)&&(receiver_->stage()==Stage::Search||receiver_->stage()==Stage::Extract)){
      receiver_->step(4);
      const int64_t now=esp_timer_get_time();
      if(now>=checkAt){
        if(!wspr::clockStable(plan,clockPoint())){clockLost=true;break;}
        publish(epoch,WsprStage::Analysing,plan.utcUs/1000000,0,120,receiver_->searched());
        checkAt=now+100000;
      }
      vTaskDelay(1);
    }
    if(!valid(epoch)){receiver_->cancel();continue;}
    if(clockLost||!wspr::clockStable(plan,clockPoint())){
      aborted_.fetch_add(1);finish(epoch,WsprOutcome::ClockChanged,plan);
    }else finish(epoch,receiver_->stage()==Stage::Done?WsprOutcome::Decoded:WsprOutcome::NoDecode,plan);
    receiver_->cancel();
    // A late analysis never shifts the next capture: skip to a new even
    // minute with preparation lead, no ADC during FFT/FEC.
  }
  receiver_->cancel();
  BootDiagnostics::printf("[WSPR][TASK] stopped gaps=%lu aborted=%lu stack_high_water=%u",
    static_cast<unsigned long>(gaps_.load()),static_cast<unsigned long>(aborted_.load()),
    static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  running_.store(false);vTaskDelete(nullptr);
}
void WsprService::setPaused(bool paused){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  if(paused_.load()!=paused){
    // Epoch changes stop current capture/analysis and invalidate its result.
    paused_.store(paused);epoch_.fetch_add(1);
    state_.stage=paused?WsprStage::Paused:WsprStage::Waiting;
    state_.nextSeconds=state_.progress=state_.work=0;cached_=state_;
  }
  xSemaphoreGive(lock_);
}
void WsprService::clearResult(){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  epoch_.fetch_add(1);state_.hasResult=false;state_.message={};state_.resultUtc=0;
  state_.outcome=WsprOutcome::None;state_.stage=paused_.load()?WsprStage::Paused:WsprStage::Waiting;
  state_.progress=state_.work=state_.nextSeconds=0;cached_=state_;xSemaphoreGive(lock_);
}
void WsprService::resetSlot(){
  if(!active()||!lock_||xSemaphoreTake(lock_,portMAX_DELAY)!=pdTRUE)return;
  epoch_.fetch_add(1);state_.stage=paused_.load()?WsprStage::Paused:WsprStage::Waiting;
  state_.progress=state_.work=state_.nextSeconds=0;cached_=state_;xSemaphoreGive(lock_);
}
void WsprService::update(uint32_t now){
  if(!active()||!lock_||now-lastUi_<100||xSemaphoreTake(lock_,0)!=pdTRUE)return;
  lastUi_=now;cached_=state_;cached_.gaps=gaps_.load();cached_.aborted=aborted_.load();xSemaphoreGive(lock_);
}
