#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "NavtexDecoder.h"
#include "../rtty/RttyDecoder.h"

class NavtexService {
public:
  bool enter(bool wifiOff);
  void exit();
  bool retire();
  bool active()const{return active_.load();}
  bool running()const{return running_.load();}
  void update(uint32_t now);
  void clearText();
  void resetDecoder();
  bool signal()const{return signal_;}
  bool synced()const{return synced_;}
  bool inverted()const{return inverted_;}
  navtex::Header header()const{return header_;}
  const char* text()const{return text_;}
private:
  static constexpr uint32_t kSampleRate=6000;
  static constexpr size_t kBlock=30,kText=512;
  struct Buffers {
    rtty::Decoder demodulator;
    navtex::Decoder decoder;
    char text[kText+1]{};
  };
  static void taskEntry(void*);
  static void onSoft(void*,float);
  static void onChar(void*,char);
  void task();
  void consume(const int16_t*,size_t);
  void release();
  Buffers* buffers_=nullptr;
  SemaphoreHandle_t lock_=nullptr;
  std::atomic<bool> active_{false},running_{false};
  bool signal_=false,synced_=false,inverted_=false;
  navtex::Header header_{};
  char text_[kText+1]{};
  uint32_t lastUiMs_=0;
};
