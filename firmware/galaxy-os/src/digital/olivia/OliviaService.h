#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "OliviaDecoder.h"
#include "OliviaSampleQueue.h"

struct OliviaStatus {
  olivia::Mode mode=olivia::Mode::Olivia;
  uint16_t centerHz=1500;
  bool paused=false,locked=false;
  float quality=0; // Walsh peak/noise RMS, not RF SNR
  int16_t frequencyErrorHz=0;
  uint32_t epoch=0,gaps=0,overflows=0,characters=0;
  char text[385]{};
};

// Exclusive RX only. ADC and DSP are independently paced and exist
// only while the owning session is active. No GPIO access at boot.
class OliviaService {
public:
  bool enter(bool wifiOff,olivia::Mode mode=olivia::Mode::Olivia,uint16_t center=1500,bool paused=false);
  void exit(){active_.store(false);}
  bool retire();
  bool running()const{return captureRunning_.load()||dspRunning_.load();}
  bool active()const{return active_.load();}
  void update(uint32_t now);
  const OliviaStatus& status()const{return cached_;}
  void setPaused(bool paused);
  void setMode(olivia::Mode mode);
  void setCenter(uint16_t center);
  void clearText();
  void resetSync();
private:
  static void captureEntry(void* p){static_cast<OliviaService*>(p)->capture();}
  static void dspEntry(void* p){static_cast<OliviaService*>(p)->dsp();}
  static void onChar(void* p,char c);
  void capture();
  void dsp();
  void invalidateLocked(bool clear);
  void appendLocked(char c);
  olivia::Receiver* receiver_=nullptr;
  olivia::SampleQueue* queue_=nullptr;
  SemaphoreHandle_t stateLock_=nullptr;
  std::atomic<bool> active_{false},captureRunning_{false},dspRunning_{false},paused_{false};
  std::atomic<uint32_t> epoch_{1},gaps_{0},overflows_{0};
  OliviaStatus state_{},cached_{};
  uint32_t lastUi_=0;
  size_t textLen_=0;
  // Only the DSP thread writes this bounded per-hop callback staging area.
  char pending_[3]{};
  size_t pendingCount_=0;
};
