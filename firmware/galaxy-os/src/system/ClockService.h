#pragma once

#include <Arduino.h>
#include <time.h>

// The system epoch is always UTC. Timezone selection changes local presentation only.
#include "ClockZoneOptions.h"
class ClockService {
public:
  void begin();
  void update(bool wifiConnected);

  bool synchronized() const;
  time_t utcEpoch() const;
  bool getUtc(struct tm& out) const;
  bool getLocal(struct tm& out) const;
  bool utcToLocal(time_t utc, struct tm& out) const;
  bool localToUtc(const struct tm& local, time_t& utc) const;
  bool setUtcEpoch(time_t utc);
  bool setLocalZoneCode(uint8_t code);
  uint8_t localZoneCode() const { return localZoneCode_; }

private:
  char localTimezone_[64] = "CET-1CEST,M3.5.0/2,M10.5.0/3";
  uint8_t localZoneCode_ = ClockZoneOptions::kAutomatic;
  bool sntpStarted_ = false;
  bool lastSyncState_ = false;
  uint32_t lastStatusLogMs_ = 0;
};
