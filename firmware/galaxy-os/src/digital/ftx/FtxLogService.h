#pragma once

#include <Arduino.h>
#include "FtxDecoderService.h"

class FtxLogService {
public:
  bool begin();
  void stop();
  void update(FtxDecoderService& service);
  bool enabled() const { return enabled_; }
  const char* path() const { return path_; }

private:
  uint64_t messageHash(const FtxDecodedMessage& message) const;
  bool alreadySeen(uint64_t hash) const;
  void remember(uint64_t hash);

  FtxDecodedMessage messages_[FtxDecoderService::kResultCapacity] = {};
  char path_[64] = {};
  uint64_t seen_[32] = {};
  uint8_t seenWrite_ = 0;
  bool enabled_ = false;
};
