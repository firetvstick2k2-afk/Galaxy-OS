#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "SstvMartinDecoder.h"
#include "SstvRobot36Decoder.h"
#include "SstvMode.h"

enum class SstvImageState:uint8_t{Waiting,Receiving,Partial,Complete};
struct SstvStatus {
  SstvImageState state=SstvImageState::Waiting;
  SstvMode::Mode mode=SstvMode::Mode::MartinM1;
  uint16_t rows=0;
  int16_t offsetHz=0;
  uint32_t generation=0,gaps=0;
  bool paused=false;
};

// Dedicated RX-only, PSRAM-backed active session. No image allocation at boot.
class SstvService {
public:
  static constexpr size_t kImageBytes=static_cast<size_t>(sstv::kWidth)*sstv::kHeight*sizeof(uint16_t);
  bool enter(bool wifiOff,bool paused,SstvMode::Mode mode=SstvMode::Mode::MartinM1);
  void exit(){active_.store(false);}
  bool retire();
  bool running()const{return running_.load();}
  bool active()const{return active_.load();}
  void update(uint32_t now);
  void setPaused(bool paused);
  void clearImage();
  bool freezeForExport();
  bool exportReady()const{return exportFrozen_&&!active()&&!running();}
  bool resumeAfterExport(bool paused);
  SstvStatus status()const{return cached_;}
  bool copyRow(uint16_t row,uint32_t generation,SstvMode::Mode mode,uint16_t* out,size_t capacity);
private:
  static constexpr size_t kBlock=30;
  static void taskEntry(void* p){static_cast<SstvService*>(p)->task();}
  static void onStart(void* p,float offset);
  static void onRow(void* p,uint16_t row,const uint16_t* rgb,size_t count);
  static void onEnd(void* p,bool full,uint16_t rows);
  void task();
  void consume(const int16_t* samples,size_t count,uint32_t epoch);
  void restartAfterGap();
  void resetReceiver();
  SstvMode::Mode mode_=SstvMode::Mode::MartinM1;
  sstv::MartinReceiver* decoder_=nullptr;
  robot36::Receiver* robotDecoder_=nullptr;
  uint16_t* image_=nullptr;
  SemaphoreHandle_t control_=nullptr,imageLock_=nullptr;
  std::atomic<bool> active_{false},running_{false},inImage_{false};
  std::atomic<uint32_t> epoch_{0},gaps_{0};
  bool exportFrozen_=false; // main-loop only; buffers still owned until retire/resume
  bool paused_=false,rowBoundary_=false; // rowBoundary_ accessed only by RX worker while active
  SstvStatus state_{},cached_{};
  uint32_t lastUi_=0;
};
