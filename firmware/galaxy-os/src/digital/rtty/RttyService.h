#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "RttyDecoder.h"

// Dedicated ATS 6 kHz RTTY acquisition. The existing shared 4 kHz capture
// and all FTX engine/worker code remain unchanged.
class RttyService {
public:
  bool enter(bool wifiOff,float baud);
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
  float baud()const{return baud_;}
  uint8_t polarity()const{return polarity_;}
  float markHz()const{return mark_;}
  float spaceHz()const{return space_;}
  float toneCenterHz()const{return (mark_+space_)*0.5f;}
  bool setBaud(float baud);
  bool setPolarity(uint8_t polarity);
private:
  static constexpr uint32_t kSampleRate=6000;
  static constexpr size_t kBlock=30,kText=512,kWindow=256;
  struct Buffers {
    rtty::Decoder decoder;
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
  float baud_=45.45f,mark_=0,space_=0;
  uint8_t polarity_=0;
  void configureLocked(float baud);
  uint32_t lastUiMs_=0,lastToneMs_=0,lastSpectrumMs_=0;
};
