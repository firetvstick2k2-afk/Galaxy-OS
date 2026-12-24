/* Adapted from ATS MiniDev, ats-mini/src/radio/BandOpeningService.h
 * Reference commit f018c5181657a5199d897a88bc505a9ba48509d3.
 * MIT License, Copyright (c) 2025 ESP32-SI4732 Radio.
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

class BandOpeningService {
public:
  enum class Status : uint8_t { Unknown = 0, Poor, Fair, Good };
  static constexpr uint8_t kBandsPerPage = 2;
  static constexpr uint8_t kBandCount = 29;
  static constexpr uint8_t kPageCount = (kBandCount + kBandsPerPage - 1) / kBandsPerPage;
  struct Band {
    const char* name;
    const char* type;
    uint32_t minimumKHz;
    uint32_t maximumKHz;
    uint16_t bandMeters; // zero means no directly comparable Map For HAM band value
  };
  struct Row {
    Status day = Status::Unknown;
    Status night = Status::Unknown;
  };
  struct Snapshot {
    Row rows[kBandCount]{};
    uint32_t updatedAtMs = 0;
    char sourceUpdated[32] = {};
    bool valid = false;
    bool stale = true;
    bool fetching = false;
    bool waitingForWifi = true;
    bool fetchFailed = false;
    bool hfFailed = false;
    bool vhfFailed = false;
    bool wsprFailed = false;
    uint32_t vhf2mUpdatedAtMs = 0;
    uint32_t vhf70cmUpdatedAtMs = 0;
    uint32_t wsprUpdatedAtMs = 0;
  };
  static constexpr uint8_t kPage = 72;
  bool begin();
  bool needsStart(uint32_t now) const;
  void requestStop();
  bool pollLifecycle();
  bool isIdle() const { return taskHandle_ == nullptr; }
  bool isActiveOrRetiring() const { return taskHandle_ != nullptr; }
  void setAvailable(bool available) { available_ = available; }
  void requestRefresh();
  Snapshot snapshot() const;
  static const Band& band(uint8_t index);
  static const char* statusText(Status status);
private:
  enum class Feed : uint8_t { Hf, Wspr, Vhf };
  static void taskEntry(void* context);
  void taskLoop();
  bool fetchConditions(Snapshot& result);
  bool fetchVhfConditions(Snapshot& result);
  bool fetchWsprConditions(Snapshot& result);
  Snapshot rawSnapshot() const;
  void publish(const Snapshot& value);
  bool due(uint32_t now, uint32_t last, uint32_t interval) const {
    return last == 0 || now - last >= interval;
  }
  std::atomic<bool> stopRequested_{false};
  std::atomic<bool> completionPending_{false};
  bool available_ = false;
  Feed feed_ = Feed::Hf;
  uint32_t lastAttemptMs_ = 0;
  uint32_t lastVhfAttemptMs_ = 0;
  uint32_t lastWsprAttemptMs_ = 0;
  uint32_t lastRefreshMs_ = 0;
  TaskHandle_t taskHandle_ = nullptr;
  mutable portMUX_TYPE snapshotMux_ = portMUX_INITIALIZER_UNLOCKED;
  Snapshot snapshot_{};
};
