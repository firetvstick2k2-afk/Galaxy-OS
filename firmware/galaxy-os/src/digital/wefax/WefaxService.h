#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "WefaxDecoder.h"

struct WefaxStatus {
  bool active=false,hasMeasured=false;
  uint8_t state=wefax::WAIT;
  int16_t ppm=0,measured=0,offsetHz=0;
  uint32_t revision=0,totalRows=0,oldestRow=0,droppedRows=0;
};

class WefaxService {
public:
  static constexpr uint16_t kRowsKept=1200;
  static constexpr size_t kImageBytes=static_cast<size_t>(kRowsKept)*wefax::WIDTH;
  bool enter(bool wifiOff);
  void exit();
  bool retire();
  bool active()const{return active_.load();}
  bool running()const{return running_.load();}
  void start();
  void stop();
  void clear();
  void setSlantPpm(int ppm);
  bool saveSlant();
  int slantPpm()const{return slantPpm_.load();}
  WefaxStatus status();
  bool copyRow(uint32_t row,uint8_t* out,size_t capacity);
private:
  static void taskEntry(void*);
  static void onStart(void*);
  static void onRow(void*,const uint8_t*);
  static void onEnd(void*,int);
  void task();
  void process(const int16_t*,size_t);
  void publish();
  void release();
  static constexpr uint8_t kStart=1,kStop=2,kClear=4;
  static constexpr uint32_t kSampleRate=6000;
  static constexpr size_t kBlock=30;
  wefax::Decoder* decoder_=nullptr;
  uint8_t* rows_=nullptr;
  SemaphoreHandle_t rowLock_=nullptr;
  std::atomic<bool> active_{false},running_{false};
  std::atomic<uint8_t> commands_{0};
  std::atomic<int> slantPpm_{0};
  uint32_t totalRows_=0,oldestRow_=0,droppedRows_=0,lastPublish_=0,lastRevision_=0,imageStartRow_=0;
  int savedSlant_=0;
  WefaxStatus state_{},cached_{};
};
