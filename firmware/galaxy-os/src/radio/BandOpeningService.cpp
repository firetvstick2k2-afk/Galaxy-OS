/* Adapted from ATS MiniDev, ats-mini/src/radio/BandOpeningService.cpp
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
#include "BandOpeningService.h"
#include "../system/BootDiagnostics.h"
#include "../system/MemoryManager.h"
#include <WiFi.h>
#include <atomic>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <string.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>


namespace {
constexpr char kFeedUrl[] = "https://www.mapforham.com/hf-propagation/data/solar.json";
constexpr char kVhfApiBase[] = "https://skeds.sq3swg.com/api/v1/public/";
constexpr char kWsprUrl[] = "https://db1.wspr.live/?query=SELECT+band%2Ccount%28%29+AS+spots%2CuniqExact%28rx_sign%29+AS+receivers%2Cmax%28distance%29+AS+max_km+FROM+wspr.rx+WHERE+time+%3E+now%28%29+-+INTERVAL+6+HOUR+AND+band+IN+%28-1%2C0%29+AND+rx_lat+BETWEEN+35+AND+72+AND+rx_lon+BETWEEN+-15+AND+35+GROUP+BY+band+FORMAT+JSON";
constexpr uint32_t kRefreshIntervalMs = 5UL * 60UL * 1000UL;
constexpr uint32_t kVhfRefreshIntervalMs = 15UL * 60UL * 1000UL;
constexpr uint32_t kWsprRefreshIntervalMs = 15UL * 60UL * 1000UL;
constexpr uint32_t kWsprMaximumAgeMs = 6UL * 60UL * 60UL * 1000UL;
constexpr uint32_t kVhfMaximumAgeMs = 6UL * 60UL * 60UL * 1000UL;
constexpr size_t kMaxVhfResponseBytes = 32768;
constexpr size_t kMaxResponseBytes = 16384;
// These are the exact receive windows in BandManager.cpp, represented in kHz.
// Direct band_detail values are used where available; SWL group estimates and
// the 11m interpolation are visibly marked with "~". LW/MW use WSPR LF/MF
// activity as clearly labelled propagation proxies.
const BandOpeningService::Band kBands[BandOpeningService::kBandCount] = {
  {"LW Band", "LF ~", 100, 495, 0},
  {"MW1 Band", "MF ~", 100, 1800, 0},
  {"MW2 Band", "MF ~", 495, 1701, 0},
  {"MW3 Band", "MF ~", 1700, 3500, 0},
  {"160m Band", "AFU", 1800, 2000, 160},
  {"90m Band", "SWL ~", 3200, 3400, 0},
  {"80m Band", "AFU", 3500, 4000, 80},
  {"75m Band", "SWL ~", 3900, 4000, 0},
  {"60m Band", "AFU", 4700, 5100, 60},
  {"49m Band", "SWL ~", 5900, 6200, 0},
  {"40m Band", "AFU", 7000, 7300, 40},
  {"41m Band", "SWL ~", 7200, 7500, 0},
  {"31m Band", "SWL ~", 9400, 9900, 0},
  {"30m Band", "AFU", 10000, 10200, 30},
  {"25m Band", "SWL ~", 11600, 12100, 0},
  {"22m Band", "SWL ~", 13500, 13900, 0},
  {"20m Band", "AFU", 14000, 14400, 20},
  {"19m Band", "SWL ~", 15100, 15900, 0},
  {"17m Band", "AFU", 18000, 18200, 17},
  {"16m Band", "SWL ~", 17400, 18100, 0},
  {"15m Band (BC)", "SWL ~", 18900, 19100, 0},
  {"15m Band (AFU)", "AFU", 21000, 21500, 15},
  {"13m Band", "SWL ~", 21500, 21900, 0},
  {"12m Band", "AFU", 24800, 25000, 12},
  {"11m Band", "CB ~", 25600, 26100, 0},
  {"10m Band", "AFU", 28000, 29700, 10},
  {"2m Band", "DX-AKT", 144000, 146000, 0},
  {"70cm Band", "DX-AKT", 430000, 440000, 0},
  {"UKW / FM", "2m ~", 64000, 108000, 0}
};


int64_t civilDays(int year, unsigned month, unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const unsigned mp = month > 2 ? month - 3 : month + 9;
  const unsigned doy = (153 * mp + 2) / 5 + day - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<int64_t>(era) * 146097 + doe - 719468;
}
bool timestampIsFresh(const char* value, bool* stale = nullptr) {
  int year=0, month=0, day=0, hour=0, minute=0, second=0;
  if (!value || sscanf(value,"%4d-%2d-%2dT%2d:%2d:%2d",&year,&month,&day,&hour,&minute,&second)!=6)
    return false;
  if (year < 2024 || month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 || second > 60) return false;
  const int64_t days=civilDays(year,static_cast<unsigned>(month),static_cast<unsigned>(day));
  int64_t epoch=days*86400LL+hour*3600LL+minute*60LL+second;
  const size_t length=strlen(value);
  if (length>=6) {
    const char* zone=value+length-6;
    if ((*zone=='+' || *zone=='-') && zone[3]==':') {
      const int offsetHours=(zone[1]-'0')*10+(zone[2]-'0');
      const int offsetMinutes=(zone[4]-'0')*10+(zone[5]-'0');
      const int offset=(offsetHours*60+offsetMinutes)*60;
      epoch += (*zone=='+') ? -offset : offset;
    }
  }
  const time_t now=time(nullptr);
  // Without a synchronized system clock, the feed timestamp cannot be aged reliably.
  if (now < 1700000000) { if (stale) *stale = true; return true; }
  const int64_t age=static_cast<int64_t>(now)-epoch;
  // The feed normally refreshes every ~5 minutes, but serves its last valid
  // upstream values during outages. Keep a 2-hour grace window so a temporary
  // source outage does not blank every band; older data is still rejected.
  if (stale) *stale = age >= 2*60*60;
  return age >= -300 && age <= 24*60*60;
}

BandOpeningService::Status parseStatus(JsonVariantConst value) {
  if (!value.is<const char*>()) return BandOpeningService::Status::Unknown;
  const char* text = value.as<const char*>();
  if (!text) return BandOpeningService::Status::Unknown;
  if (strcmp(text, "Poor") == 0) return BandOpeningService::Status::Poor;
  if (strcmp(text, "Fair") == 0) return BandOpeningService::Status::Fair;
  if (strcmp(text, "Good") == 0) return BandOpeningService::Status::Good;
  return BandOpeningService::Status::Unknown;
}

class BoundedStringStream final : public Stream {
public:
  BoundedStringStream(String& target, size_t limit, const std::atomic<bool>& cancel) : target_(target), limit_(limit), cancel_(cancel) {}

  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}

  size_t write(uint8_t value) override {
    return write(&value, 1);
  }

  size_t write(const uint8_t* data, size_t size) override {
    if (cancel_.load() || !data || size == 0) return 0;

    const size_t current = target_.length();
    if (current > limit_ || size > limit_ - current) return 0;

    const size_t required = current + size;
    if (required > reservedCapacity_) {
      size_t nextCapacity = reservedCapacity_ < 256 ? 256 : reservedCapacity_;
      while (nextCapacity < required) {
        const size_t doubled = nextCapacity * 2;
        nextCapacity = doubled > limit_ ? limit_ : doubled;
      }
      if (!target_.reserve(static_cast<unsigned int>(nextCapacity))) return 0;
      reservedCapacity_ = nextCapacity;
    }

    return target_.concat(data, static_cast<unsigned int>(size)) ? size : 0;
  }

private:
  String& target_;
  const size_t limit_;
  const std::atomic<bool>& cancel_;
  size_t reservedCapacity_ = 0;
};


// The response is bounded even when the server omits Content-Length.
// TLS is verified using the same bundled CA configuration as Weather.
bool fetchJsonDocument(const char* url, JsonDocument& doc, size_t limit,
                       const std::atomic<bool>& cancel) {
  doc.clear();
  if (cancel.load()) return false;
  String body;
  {
    WiFiClientSecure client;
    client.setTimeout(8000);
    client.useBuiltinCACertBundle();
    HTTPClient http;
    http.setConnectTimeout(5000);
    http.setTimeout(8000);
    http.setReuse(false);
    http.setUserAgent("Galaxy-OS/1.0");
    if (!http.begin(client, url)) return false;
    http.addHeader("Accept", "application/json");
    if (cancel.load()) { http.end(); return false; }
    const int status = http.GET();
    if (cancel.load() || status != HTTP_CODE_OK ||
        http.getSize() > static_cast<int>(limit)) {
      http.end(); return false;
    }
    BoundedStringStream bounded(body, limit, cancel);
    const int copied = http.writeToStream(&bounded);
    http.end();
    if (cancel.load() || copied <= 0 ||
        static_cast<size_t>(copied) != body.length()) return false;
  }
  if (cancel.load()) return false;
  return !deserializeJson(doc, body, DeserializationOption::NestingLimit(12));
}
}

const BandOpeningService::Band& BandOpeningService::band(uint8_t index) {
  return kBands[index < kBandCount ? index : 0];
}
const char* BandOpeningService::statusText(Status status) {
  switch (status) {
    case Status::Poor: return "SCHWACH";
    case Status::Fair: return "MITTEL";
    case Status::Good: return "GUT";
    default: return "KEINE DATEN";
  }
}
bool BandOpeningService::needsStart(uint32_t now) const {
  return available_ && isIdle() &&
    (due(now,lastAttemptMs_,kRefreshIntervalMs) ||
     due(now,lastWsprAttemptMs_,kWsprRefreshIntervalMs) ||
     due(now,lastVhfAttemptMs_,kVhfRefreshIntervalMs));
}
bool BandOpeningService::begin() {
  const uint32_t now=millis();
  if (!needsStart(now)) return false;
  uint32_t* attempt=nullptr;
  if (due(now,lastAttemptMs_,kRefreshIntervalMs)) {
    feed_=Feed::Hf; attempt=&lastAttemptMs_;
  } else if (due(now,lastWsprAttemptMs_,kWsprRefreshIntervalMs)) {
    feed_=Feed::Wspr; attempt=&lastWsprAttemptMs_;
  } else {
    feed_=Feed::Vhf; attempt=&lastVhfAttemptMs_;
  }
  // All scheduling fields belong to the loop. The task only reads feed_
  // after creation and before it publishes completion.
  stopRequested_.store(false);
  completionPending_.store(false);
  Snapshot current=rawSnapshot();
  current.fetching=true;
  publish(current);
  const BaseType_t created=xTaskCreatePinnedToCore(taskEntry,"BandOpenWorker",12288,this,1,&taskHandle_,0);
  if (created!=pdPASS) {
    taskHandle_=nullptr;
    current.fetching=false;
    current.fetchFailed=true;
    publish(current);
    return false;
  }
  *attempt=now?now:1;
  MemoryManager::logStage("HF_MONITOR_START");
  return true;
}
void BandOpeningService::requestStop() {
  if(taskHandle_ && !completionPending_.load()) stopRequested_.store(true);
}
bool BandOpeningService::pollLifecycle() {
  if(!taskHandle_) return true;
  if(!completionPending_.load() || eTaskGetState(taskHandle_)!=eSuspended) return false;
  TaskHandle_t retired=taskHandle_;
  const bool cancelled=stopRequested_.load();
  vTaskDelete(retired);
  taskHandle_=nullptr;
  if(cancelled) {
    // Re-entering/reconnecting may retry an interrupted feed.
    switch(feed_) {
      case Feed::Hf: lastAttemptMs_=0; break;
      case Feed::Wspr: lastWsprAttemptMs_=0; break;
      case Feed::Vhf: lastVhfAttemptMs_=0; break;
    }
  }
  completionPending_.store(false);
  stopRequested_.store(false);
  MemoryManager::logStage("HF_MONITOR_RETIRED");
  return true;
}
void BandOpeningService::requestRefresh() {
  const uint32_t now=millis();
  if(!isIdle() || (lastRefreshMs_ && now-lastRefreshMs_<5000)) return;
  lastRefreshMs_=now?now:1;
  lastAttemptMs_=lastWsprAttemptMs_=lastVhfAttemptMs_=0;
}
BandOpeningService::Snapshot BandOpeningService::rawSnapshot() const {
  Snapshot copy;
  portENTER_CRITICAL(&snapshotMux_); copy=snapshot_; portEXIT_CRITICAL(&snapshotMux_);
  return copy;
}
BandOpeningService::Snapshot BandOpeningService::snapshot() const {
  Snapshot copy=rawSnapshot();
  copy.waitingForWifi=!available_;
  bool ageStale = true;
  if (copy.valid && !timestampIsFresh(copy.sourceUpdated, &ageStale)) {
    copy.valid = false;
    for (uint8_t i = 0; i < kBandCount; ++i) {
      // LW/MW (WSPR) and VHF/UHF/FM have independent source freshness.
      if (i > 3 && i != 26 && i != 27 && i != 28) copy.rows[i] = {};
    }
  }
  if (copy.vhf2mUpdatedAtMs &&
      millis() - copy.vhf2mUpdatedAtMs >= kVhfMaximumAgeMs) {
    copy.rows[26] = {};
    copy.rows[28] = {};
  }
  if (copy.vhf70cmUpdatedAtMs &&
      millis() - copy.vhf70cmUpdatedAtMs >= kVhfMaximumAgeMs)
    copy.rows[27] = {};
  if (copy.wsprUpdatedAtMs &&
      millis() - copy.wsprUpdatedAtMs >= kWsprMaximumAgeMs) {
    for (uint8_t i = 0; i < 4; ++i) copy.rows[i] = {};
  }
  copy.stale = ageStale || copy.hfFailed;
  copy.fetchFailed=copy.hfFailed||copy.vhfFailed||copy.wsprFailed;
  return copy;
}
void BandOpeningService::publish(const Snapshot& value) {
  portENTER_CRITICAL(&snapshotMux_); snapshot_ = value; portEXIT_CRITICAL(&snapshotMux_);
}
void BandOpeningService::taskEntry(void* context) {
  static_cast<BandOpeningService*>(context)->taskLoop();
}
void BandOpeningService::taskLoop() {
  {
    Snapshot result=rawSnapshot();
    bool ok=false;
    switch(feed_) {
      case Feed::Hf: {
        // Keep WSPR and VHF data from their independent feed cycles.
        Snapshot fresh=result;
        if(!stopRequested_.load()) ok=fetchConditions(fresh);
        if(ok && !stopRequested_.load()) {
          fresh.valid=true; fresh.updatedAtMs=millis();
          result=fresh;
        }
        if(!stopRequested_.load()) result.hfFailed=!ok;
        break;
      }
      case Feed::Wspr:
        if(!stopRequested_.load()) ok=fetchWsprConditions(result);
        if(!stopRequested_.load()) result.wsprFailed=!ok;
        break;
      case Feed::Vhf:
        if(!stopRequested_.load()) ok=fetchVhfConditions(result);
        if(!stopRequested_.load()) result.vhfFailed=!ok;
        break;
    }
    if(stopRequested_.load()) {
      // Discard partially completed feed updates on cancellation.
      result=rawSnapshot();
    }
    result.fetching=false;
    publish(result);
    BootDiagnostics::printf("[HF MONITOR] feed=%u success=%u cancelled=%u stack_water=%u\n",
       static_cast<unsigned>(feed_),static_cast<unsigned>(ok),
       static_cast<unsigned>(stopRequested_.load()),
       static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  }
  // Never delete a live task or retire while HTTP/TLS/JSON owns memory.
  completionPending_.store(true);
  vTaskSuspend(nullptr);
}
bool BandOpeningService::fetchVhfConditions(Snapshot& result) {
  using Status = BandOpeningService::Status;
    bool anyUpdated = false;
  float europeEsMufMHz = 0.0f;
  JsonDocument doc;

  const String propagationUrl = String(kVhfApiBase) + "propagation";
  const bool propagationOk = fetchJsonDocument(propagationUrl.c_str(), doc, kMaxVhfResponseBytes, stopRequested_) && !doc["europe"]["highest"]["esMuf"].isNull();
  if (stopRequested_.load()) return false;
  if (propagationOk) {
    europeEsMufMHz = doc["europe"]["highest"]["esMuf"] | 0.0f;
  }

  // The service asks for a six-hour spot window. A spot proves reported
  // activity, not that the whole band is closed when no spot is present.
  vTaskDelay(pdMS_TO_TICKS(1100));
  if (stopRequested_.load()) return false;
  const String twoMeterUrl = String(kVhfApiBase) + "spots?band=144&hours=6&limit=30";
  const bool twoMeterOk = fetchJsonDocument(twoMeterUrl.c_str(), doc, kMaxVhfResponseBytes, stopRequested_) && doc["spots"].is<JsonArrayConst>();
  if (stopRequested_.load()) return false;
  if (twoMeterOk || propagationOk) {
    size_t spots = twoMeterOk ? doc["spots"].size() : 0;
    Status status = Status::Unknown;
    if (europeEsMufMHz >= 144.0f || spots >= 3) status = Status::Good;
    else if (spots > 0) status = Status::Fair;
    // No spots and no 2m Es opening means unknown, never a false "closed".
    result.rows[26].day = status;
    result.rows[26].night = status;
    result.vhf2mUpdatedAtMs = millis();
    anyUpdated = true;
  } else {
  }

  // UKW/FM is intentionally a personal estimate: mirror the 2m status.
  // 2m Sporadic-E openings are a strong indicator for possible FM-DX, but
  // this is not a direct measurement of the 88-108 MHz broadcast band.
  result.rows[28] = result.rows[26];

  vTaskDelay(pdMS_TO_TICKS(1100));
  if (stopRequested_.load()) return false;
  const String seventyCmUrl = String(kVhfApiBase) + "spots?band=432&hours=6&limit=30";
  const bool seventyCmOk = fetchJsonDocument(seventyCmUrl.c_str(), doc, kMaxVhfResponseBytes, stopRequested_) && doc["spots"].is<JsonArrayConst>();
  if (stopRequested_.load()) return false;
  if (seventyCmOk) {
    const size_t spots = doc["spots"].size();
    Status status = Status::Unknown;
    if (spots >= 3) status = Status::Good;
    else if (spots > 0) status = Status::Fair;
    // The public feed has activity spots, not a reliable "band closed" flag.
    result.rows[27].day = status;
    result.rows[27].night = status;
    result.vhf70cmUpdatedAtMs = millis();
    anyUpdated = true;
  } else {
  }

  return anyUpdated && (twoMeterOk || propagationOk) && seventyCmOk;
}


bool BandOpeningService::fetchWsprConditions(Snapshot& result) {
  using Status = BandOpeningService::Status;
  JsonDocument doc;
  if(!fetchJsonDocument(kWsprUrl,doc,8192,stopRequested_)) return false;
  JsonArrayConst rows = doc["data"].as<JsonArrayConst>();
  if (rows.isNull()) {
    return false;
  }

  bool foundLf = false;
  bool foundMf = false;
  Status lfStatus = Status::Unknown;
  Status mfStatus = Status::Unknown;

  for (JsonObjectConst item : rows) {
    const int band = item["band"] | 99;
    const uint32_t spots = item["spots"] | 0U;
    const uint32_t receivers = item["receivers"] | 0U;
    const uint32_t maxKm = item["max_km"] | 0U;
    if (band == -1) {
      foundLf = true;
      if (spots > 0) lfStatus = (receivers >= 3 && maxKm >= 500) ? Status::Good : Status::Fair;
    } else if (band == 0) {
      foundMf = true;
      if (spots > 0) mfStatus = (receivers >= 3 && maxKm >= 500) ? Status::Good : Status::Fair;
    }
  }

  if (!foundLf && !foundMf) {
    return false;
  }

  // WSPR band -1 is LF (136 kHz); band 0 is MF (474.2 kHz).
  // These are propagation proxies, not direct LW/MW broadcast measurements.
  result.rows[0] = {};
  for (uint8_t i = 1; i <= 3; ++i) result.rows[i] = {};
  if (foundLf) {
    result.rows[0].day = lfStatus;
    result.rows[0].night = lfStatus;
  }
  if (foundMf) {
    for (uint8_t i = 1; i <= 3; ++i) {
      result.rows[i].day = mfStatus;
      result.rows[i].night = mfStatus;
    }
  }
  result.wsprUpdatedAtMs = millis();
  return true;
}

bool BandOpeningService::fetchConditions(Snapshot& result) {
  using Status = BandOpeningService::Status;
  JsonDocument doc;
  if(!fetchJsonDocument(kFeedUrl,doc,kMaxResponseBytes,stopRequested_)) return false;
  const char* updated = doc["updated"] | "";
  bool sourceStale = true;
  if (!updated[0] || !timestampIsFresh(updated, &sourceStale)) {
    return false;
  }
  result.stale = sourceStale;
  strncpy(result.sourceUpdated, updated, sizeof(result.sourceUpdated) - 1);
  result.sourceUpdated[sizeof(result.sourceUpdated) - 1] = '\0';
  JsonArrayConst details = doc["bands_detail"].as<JsonArrayConst>();
  if (details.isNull() || details.size() == 0) {
    return false;
  }

  uint8_t matchedBands = 0;
  for (uint8_t i = 0; i < kBandCount; ++i) {
    if(i<=3 || i>=26) continue;
    result.rows[i] = {};
    const uint16_t meters = kBands[i].bandMeters;
    if (!meters) continue;
    for (JsonObjectConst item : details) {
      if ((item["band_m"] | 0) == meters) {
        result.rows[i].day = parseStatus(item["day"]);
        result.rows[i].night = parseStatus(item["night"]);
        if (result.rows[i].day != Status::Unknown || result.rows[i].night != Status::Unknown)
          ++matchedBands;
        break;
      }
    }
  }
  // Map For HAM also publishes four wider HF groups. Use those published
  // day/night estimates for the SWL broadcast bands that have no individual
  // band_detail entry. The UI marks these rows with "~" to distinguish them.
  const JsonArrayConst groups = doc["bands"].as<JsonArrayConst>();
  const auto groupStatus = [&groups](const char* groupName, bool day) -> Status {
    for (JsonObjectConst item : groups) {
      const char* name = item["name"] | "";
      if (strcmp(name, groupName) == 0)
        return parseStatus(day ? item["day"] : item["night"]);
    }
    return Status::Unknown;
  };
  const auto setSwlEstimate = [&result, &groupStatus](uint8_t row,
      const char* groupName) {
    result.rows[row].day = groupStatus(groupName, true);
    result.rows[row].night = groupStatus(groupName, false);
  };
  setSwlEstimate(5, "80m-40m");   // 90m
  setSwlEstimate(7, "80m-40m");   // 75m
  setSwlEstimate(9, "80m-40m");   // 49m
  setSwlEstimate(11, "80m-40m");  // 41m
  setSwlEstimate(12, "30m-20m"); // 31m
  setSwlEstimate(14, "30m-20m"); // 25m
  setSwlEstimate(15, "30m-20m"); // 22m
  setSwlEstimate(17, "17m-15m"); // 19m
  setSwlEstimate(19, "17m-15m"); // 16m
  setSwlEstimate(20, "17m-15m"); // 15m broadcast
  setSwlEstimate(22, "12m-10m"); // 13m


  // 11m CB is not supplied as a direct Map For HAM assessment.
  // Estimate it from the adjacent 10m and 12m amateur-band assessments.
  // If both neighbours agree, use that status; if they differ, stay cautious
  // and use Fair. If either neighbour is unknown, keep 11m unknown.
  const auto estimateBetween = [](Status lower, Status upper) -> Status {
    if (lower == Status::Unknown || upper == Status::Unknown)
      return Status::Unknown;
    return lower == upper ? lower : Status::Fair;
  };
  result.rows[24].day = estimateBetween(result.rows[25].day, result.rows[23].day);
  result.rows[24].night = estimateBetween(result.rows[25].night, result.rows[23].night);

  // At least one directly rated amateur band must have a usable assessment.
  // The derived 11m estimate must not make an otherwise empty feed valid.
  const bool any = matchedBands > 0;
  return any;
}
