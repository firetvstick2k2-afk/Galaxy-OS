#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "NewCWDecoder.h"

// Dedicated ATS 6 kHz CW acquisition. The existing shared 4 kHz capture
// and all FTX engine/worker code remain unchanged.
class CwDecoderService {
public:
  bool enter(bool wifiOff);
  void exit(); // cooperative; no task deletion from another core
  bool retire(); // true only when the worker is no longer accessing resources
  bool active()const{return active_.load();}
  bool running()const{return running_.load();}
  void clearText();
  void resetDecoder();
  void setSpectrum(bool enabled);
  bool spectrumEnabled()const{return spectrumEnabled_;}
  void update(uint32_t now);
  const char* text()const{return shownText_;}
  const uint8_t* spectrumBins()const{return bins_;}
  bool signal()const{return signal_;}
  uint16_t audioLevel()const{return audioLevel_;}
  int wpm()const{return wpm_;}
private:
  static constexpr uint32_t kSampleRate=6000;
  static constexpr size_t kBlock=30,kText=192,kWindow=256;
  struct Buffers {
    cw::Decoder decoder;
    char text[kText+1]{};
    float spectrum[kWindow]{};
    float window[kWindow]{};
    size_t spectrumCount=0;
    float dc=2048.0f,devSum=0;
    uint32_t devCount=0;
    uint16_t level=0;
  };
  static void taskEntry(void* context);
  static void decodedChar(void* context,char c);
  void task();
  void consume(const int16_t* samples,size_t count);
  void release();
  Buffers* buffers_=nullptr;
  SemaphoreHandle_t lock_=nullptr;
  std::atomic<bool> active_{false},running_{false};
  bool spectrumEnabled_=false,signal_=false;
  char shownText_[kText+1]{};
  uint8_t bins_[32]{};
  uint16_t audioLevel_=0;
  int wpm_=0;
  uint32_t lastUiMs_=0,lastToneMs_=0,lastSpectrumMs_=0;
};
