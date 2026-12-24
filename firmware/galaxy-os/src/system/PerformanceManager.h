#pragma once
#include <Arduino.h>

enum class CpuProfile : uint8_t {
  Auto = 0,
  FixedLow,
  FixedMedium,
  FixedHigh
};

enum class PerformanceReason : uint8_t {
  RadioDns = 0,
  ImageDecode,
  SpectrumScan,
  UiAnimation,
  Waterfall,
  Count
};

// Central owner of CPU profile policy. UI/services must request temporary
// performance through this interface rather than changing the clock directly.
class PerformanceManager {
public:
  void begin();
  void update();

  bool setProfile(CpuProfile profile);
  CpuProfile profile() const { return selectedProfile_; }
  const char* profileName() const;

  // Temporary leases support overlapping work. Every successful request must
  // be released; update() also expires leases to prevent a stuck boost.
  bool request(PerformanceReason reason, uint32_t timeoutMs);
  void release(PerformanceReason reason);
  void setWaterfallActive(bool active);
  void setFastWaterfallActive(bool active);
  bool setFastWaterfallClock(uint8_t mhz);
  uint8_t fastWaterfallClock() const { return fastWaterfallClockMHz_; }
  bool waterfallActive() const { return waterfallActive_; }

private:
  struct Lease {
    bool active = false;
    uint32_t expiresAt = 0;
  };

  CpuProfile selectedProfile_ = CpuProfile::Auto;
  bool waterfallActive_ = false;
  bool fastWaterfallActive_ = false;
  uint8_t fastWaterfallClockMHz_ = 160;
  uint32_t autoClockMHz_ = 0;
  Lease leases_[static_cast<uint8_t>(PerformanceReason::Count)]{};

  void applyPolicy();
  bool anyLeaseActive() const;
};
