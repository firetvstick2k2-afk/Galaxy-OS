#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "FeldHellRaster.h"
struct FeldHellStatus {
  uint16_t centerHz=1500;
  bool paused=false,activity=false;
  uint8_t level=0;
  uint32_t gaps=0;
};
class FeldHellService {
public:
  bool enter(bool wifiOff,bool paused=false);
  void exit(){active_.store(false);}
  bool retire();
  bool running()const{return running_.load();}
  bool active()const{return active_.load();}
  void update(uint32_t now);
  const FeldHellStatus& status()const{return cached_;}
  const feldhell::Raster* raster()const{return data_?&data_->shown:nullptr;}
  bool setCenter(uint16_t hz);
  void setPaused(bool paused);
  void clearRaster();
  void resetDecoder();
private:
  struct Data{
    feldhell::Receiver decoder{};
    feldhell::Raster live{},shown{};
  };
  static constexpr size_t kBlock=24;
  static constexpr uint32_t kPeriodUs=1000000/feldhell::kInputRate;
  static void entry(void* p){static_cast<FeldHellService*>(p)->task();}
  static void receiveColumn(void* p,const feldhell::Column& column);
  void task();
  void consume(const int16_t* samples,size_t count,uint32_t epoch);
  void restartAfterGap();
  Data* data_=nullptr;
  SemaphoreHandle_t lock_=nullptr;
  std::atomic<bool> active_{false},running_{false},paused_{false};
  std::atomic<uint32_t> epoch_{1},gaps_{0};
  uint16_t center_=1500;
  FeldHellStatus cached_{};
  uint32_t lastUi_=0;
};
