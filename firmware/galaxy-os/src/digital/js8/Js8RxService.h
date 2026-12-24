#pragma once
#if defined(ARDUINO_ARCH_ESP32)
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "Js8RxPipeline.h"
#include "Js8AutoRx.h"
#include "Js8DictionaryStorage.h"
#include "../../audio/AudioCaptureService.h"

class Js8RxService{
public:
  static constexpr size_t kHistory=6;
  struct Line{char text[256]{};uint16_t offsetHz=0;uint8_t flags=0;Js8Mode::Mode mode=Js8Mode::Mode::Normal;};
  struct Status{
    bool prepared=false,receiving=false,decoding=false,utc=false,offlineLocked=false;
    Js8DictionaryStorage::State dictionary=Js8DictionaryStorage::State::Missing;
    uint32_t windows=0,frames=0,dropped=0,decodeMs=0;
    uint16_t fillPercent=0;
    uint8_t count=0;
    Line lines[kHistory]{};
  };
  bool prepare(AudioCaptureService& capture,bool allowDownload);
  bool beginCapture(bool utcSynchronized,Js8Mode::Mode mode=Js8Mode::Mode::Normal);
  void pauseCapture();
  bool captureStopped()const;
  void exit();
  bool retire();
  bool active()const{return active_.load();}
  bool running()const{return running_.load();}
  bool prepared()const{return prepared_.load();}
  void snapshot(Status& out);
  void clearHistory();
private:
  struct Runtime;
  Runtime* rt_=nullptr;
  AudioCaptureService* capture_=nullptr;
  SemaphoreHandle_t statusLock_=nullptr;
  Status status_{};
  std::atomic<bool> active_{false},running_{false},prepared_{false},captureOn_{false},decoding_{false},workerPaused_{true};
  std::atomic<bool> utc_{false},offlineLocked_{false};
  std::atomic<uint32_t> generation_{0},phaseVersion_{0},offlinePhase_{0};
  std::atomic<uint32_t> windows_{0},frames_{0},dropped_{0};
  std::atomic<uint16_t> fillPercent_{0};
  uint32_t workerGeneration_=0,progressTicks_=0;
  uint32_t autoStarted_=0;bool autoBudget_=false;
  Js8AutoRx::State autoState_{};
  bool allowDownload_=false;
  Js8Mode::Mode mode_=Js8Mode::Mode::Normal;
  int writeSlot_=-1;
  size_t filled_=0;
  uint64_t nextUtcUs_=0;
  uint32_t sampleCounter_=0,nextOffline_=0,appliedPhaseVersion_=0;
  uint8_t offlineMisses_=0;
  static void taskEntry(void*);
  static void onAudio(void*,const int16_t*,size_t,int64_t);
  static bool progress(void*);
  void task();
  void consume(const int16_t*,size_t,int64_t);
  void release();
  void publish(const Js8RxPipeline::Result&,uint32_t,uint32_t);
  void advanceOffline(uint32_t now);
};
#endif
