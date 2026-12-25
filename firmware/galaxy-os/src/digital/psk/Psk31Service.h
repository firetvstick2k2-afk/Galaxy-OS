#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "Psk31Decoder.h"

// A dedicated RX-only worker, active only inside the exclusive PSK31 screen.
// Existing CW/RTTY/WEFAX/FTX/JS8 capture services are never modified.
class Psk31Service {
public:
  bool enter(bool wifiOff,bool paused,psk31::Mode mode=psk31::Mode::Bpsk31);
  void exit(){active_.store(false);}
  bool retire();
  bool running()const{return running_.load();}
  bool active()const{return active_.load();}
  void update(uint32_t now);
  bool setTone(uint16_t hz);
  bool setMode(psk31::Mode mode);
  psk31::Mode mode()const{return mode_;}
  void setPaused(bool paused);
  void clearText();
  void resetDecoder();
  uint16_t tone()const{return tone_;}
  const char* text()const{return shown_;}
  bool signal()const{return shownLock_;}
  uint16_t level()const{return shownLevel_;}
  float errorHz()const{return shownErrorHz_;}
  uint32_t gaps()const{return gaps_.load();}
private:
  static constexpr size_t kText=384,kBlock=24;
  static constexpr uint32_t kPeriodUs=1000000/psk31::Decoder::kSampleRate;
  static void taskEntry(void* p){static_cast<Psk31Service*>(p)->task();}
  static void receiveChar(void* p,char c);
  void task();
  void consume(const int16_t* samples,size_t count,uint32_t epoch);
  void restartAfterGap();
  psk31::Decoder decoder_{};
  SemaphoreHandle_t lock_=nullptr;
  std::atomic<bool> active_{false},running_{false};
  std::atomic<uint32_t> epoch_{0},gaps_{0};
  bool paused_=false,shownLock_=false;
  uint16_t tone_=1000,level_=0,shownLevel_=0;
  psk31::Mode mode_=psk31::Mode::Bpsk31;
  float shownErrorHz_=0,dc_=2048;
  char text_[kText+1]{},shown_[kText+1]{};
  uint32_t lastUi_=0;
};
