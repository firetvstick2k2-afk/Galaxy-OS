#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "HfAprsDecoder.h"

// Dedicated 300 Bd HF RX; never shares GPIO11 with another decoder.
class HfAprsService {
public:
  bool enter(bool wifiOff,bool paused);
  void exit(){active_.store(false);}
  bool retire();
  bool running()const{return running_.load();}
  bool active()const{return active_.load();}
  void update(uint32_t now);
  bool setTone(uint16_t hz);
  void setPaused(bool paused);
  void clearText();
  void resetDecoder();
  uint16_t tone()const{return tone_;}
  const char* text()const{return shown_;}
  bool signal()const{return shownSignal_;}
  uint16_t level()const{return shownLevel_;}
  uint32_t frames()const{return shownFrames_;}
  uint32_t crcErrors()const{return shownCrcErrors_;}
  uint32_t gaps()const{return gaps_.load();}
private:
  static constexpr size_t kText=416,kBlock=30;
  static void taskEntry(void* p){static_cast<HfAprsService*>(p)->task();}
  static void receiveFrame(void* p,const hfaprs::FrameView& frame);
  void task();
  void consume(const int16_t* samples,size_t count,uint32_t epoch);
  void restartAfterGap();
  hfaprs::Receiver decoder_{};
  SemaphoreHandle_t lock_=nullptr;
  std::atomic<bool> active_{false},running_{false};
  std::atomic<uint32_t> epoch_{0},gaps_{0};
  bool paused_=false,shownSignal_=false;
  uint16_t tone_=1700,level_=0,shownLevel_=0;
  uint32_t frames_=0,crcErrors_=0,shownFrames_=0,shownCrcErrors_=0,lastUi_=0;
  float dc_=2048;
  char text_[kText+1]{},shown_[kText+1]{};
};
