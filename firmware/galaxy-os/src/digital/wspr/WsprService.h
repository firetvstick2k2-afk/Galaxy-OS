#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "WsprDecoder.h"
#include "WsprSlotClock.h"

enum class WsprStage:uint8_t{Waiting,Receiving,Analysing,Paused,ClockInvalid};
enum class WsprOutcome:uint8_t{None,Decoded,NoDecode,Gap,ClockChanged};
struct WsprStatus {
  WsprStage stage=WsprStage::Waiting;
  WsprOutcome outcome=WsprOutcome::None;
  uint32_t nextSeconds=0,progress=0,work=0,gaps=0,aborted=0;
  bool hasResult=false;
  int64_t slotUtc=0,resultUtc=0;
  wspr::Message message{};
};

// One active-only task owns capture and then DSP. No concurrent ADC
// service, no network/spot upload, no changes to system clock.
class WsprService {
public:
  bool enter(bool wifiOff,bool utcValid,bool paused=false);
  void exit(){active_.store(false);}
  bool retire();
  bool running()const{return running_.load();}
  bool active()const{return active_.load();}
  void update(uint32_t now);
  const WsprStatus& status()const{return cached_;}
  void setPaused(bool paused);
  void clearResult();
  void resetSlot();
private:
  static void entry(void* p){static_cast<WsprService*>(p)->task();}
  static wspr::ClockPoint clockPoint();
  bool valid(uint32_t epoch)const{return active()&&!paused_.load()&&epoch_.load()==epoch;}
  void task();
  void publish(uint32_t epoch,WsprStage stage,int64_t slot,uint32_t countdown,uint32_t progress,uint32_t work);
  void finish(uint32_t epoch,WsprOutcome outcome,const wspr::SlotPlan& plan);
  wspr::Receiver* receiver_=nullptr;
  SemaphoreHandle_t lock_=nullptr;
  std::atomic<bool> active_{false},running_{false},paused_{false};
  std::atomic<uint32_t> epoch_{1},gaps_{0},aborted_{0};
  WsprStatus state_{},cached_{};
  uint32_t lastUi_=0;
};
