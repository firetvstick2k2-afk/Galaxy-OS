#pragma once
#if defined(ARDUINO_ARCH_ESP32)
#include <Arduino.h>
#include <FS.h>
#include <miniz.h>
#include "Js8JscDictionary.h"
#include "Js8DataParser.h"
#include "../../storage/StorageBudget.h"

// Instantiate only in the JS8 worker's PSRAM-owned state.
// All I/O from the exclusive worker, never the main display/audio callbacks.
class Js8DictionaryStorage {
public:
  enum class State:uint8_t{Missing,Ready,Unavailable,Invalid,LowSpace,Failed,Cancelled};
  using Progress=bool(*)(void*);
  static constexpr size_t kFileBytes=1123572;
  static constexpr size_t kRecoveryReserve=StorageBudget::kRecoveryReserve;
  static constexpr size_t kSafetyMargin=StorageBudget::kWriteMargin;
  static constexpr const char* kPath="/js8.jsc";
  State prepare(bool allowDownload,Progress progress=nullptr,void* context=nullptr);
  void close();
  Js8DataParser::Dictionary dictionary();
  State state()const{return state_;}
private:
  static bool readAt(void*,uint32_t,uint8_t*,size_t);
  static bool inflate(void*,const uint8_t*,size_t,uint8_t*,size_t,size_t&);
  static bool lookup(void*,uint32_t,char*,size_t);
  bool verify(File& file,Progress progress,void* context);
  State download(Progress progress,void* context);
  File file_;
  Js8JscDictionary::Source source_{};
  Js8JscDictionary::Workspace scratch_{};
  tinfl_decompressor inflater_{};
  State state_=State::Missing;
  bool ownedMount_=false;
};
#endif
