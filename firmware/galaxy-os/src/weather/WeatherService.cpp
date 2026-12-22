#include "WeatherService.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include "../system/BootDiagnostics.h"
#include <freertos/task.h>

namespace {
constexpr char kWeatherNamespace[] = "weather";
constexpr uint32_t kRefreshIntervalMs = 15UL * 60UL * 1000UL;
constexpr uint32_t kRetryIntervalMs = 60UL * 1000UL;

constexpr size_t kMaxJsonBytes = 65535;

// HTTPClient::getString() buffers an entire response before the caller can
// enforce a size limit. This Stream accepts response bytes only while the
// accumulated body remains within the configured hard limit.
class BoundedStringStream final : public Stream {
public:
  BoundedStringStream(String& target, size_t limit) : target_(target), limit_(limit) {}

  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}

  size_t write(uint8_t value) override {
    return write(&value, 1);
  }

  size_t write(const uint8_t* data, size_t size) override {
    if (!data || size == 0) return 0;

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
  size_t reservedCapacity_ = 0;
};

int32_t civilDayNumber(int year, unsigned month, unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yearOfEra = static_cast<unsigned>(year - era * 400);
  const unsigned adjustedMonth = month > 2 ? month - 3 : month + 9;
  const unsigned dayOfYear = (153 * adjustedMonth + 2) / 5 + day - 1;
  const unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
  return era * 146097 + static_cast<int>(dayOfEra) - 719468;
}
int16_t roundedTemperature(JsonVariantConst value) {
  return value.isNull() ? 0 : static_cast<int16_t>(lroundf(value.as<float>()));
}
uint8_t boundedPercent(JsonVariantConst value) {
  if (value.isNull()) return 0;
  return static_cast<uint8_t>(constrain(value.as<int>(), 0, 100));
}
String urlEncode(const String& input) {
  static const char hex[] = "0123456789ABCDEF";
  String encoded;
  encoded.reserve(input.length() * 3);
  for (size_t i = 0; i < input.length(); ++i) {
    const uint8_t c = static_cast<uint8_t>(input[i]);
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += static_cast<char>(c);
    } else {
      encoded += '%';
      encoded += hex[c >> 4];
      encoded += hex[c & 0x0F];
    }
  }
  return encoded;
}
const char* weatherDescription(uint8_t code) {
  if (code == 0) return "Klar";
  if (code <= 3) return "Teilweise bewoelkt";
  if (code == 45 || code == 48) return "Nebel";
  if (code >= 51 && code <= 57) return "Nieselregen";
  if (code >= 61 && code <= 67) return "Regen";
  if (code >= 71 && code <= 77) return "Schnee";
  if (code >= 80 && code <= 82) return "Regenschauer";
  if (code >= 85 && code <= 86) return "Schneeschauer";
  if (code >= 95) return "Gewitter";
  return "Wetter";
}

}

bool WeatherService::begin() {
  BootDiagnostics::write("[WEATHER] begin entered");
  if (taskHandle_) {
    BootDiagnostics::write("[WEATHER] worker already running");
    return true;
  }
  portENTER_CRITICAL(&controlMux_);
  stopRequested_ = false;
  portEXIT_CRITICAL(&controlMux_);
  if (!settingsLoaded_) {
    loadSettings();
    settingsLoaded_ = true;
  }
  if (!hasConfiguredLocation()) {
    BootDiagnostics::write("[WEATHER] worker not started: no postal code configured");
    return false;
  }
  portENTER_CRITICAL(&lifecycleMux_);
  completionPending_ = false;
  portEXIT_CRITICAL(&lifecycleMux_);
  Snapshot initial;
  publish(initial);
  const BaseType_t created = xTaskCreatePinnedToCore(taskEntry, "WeatherWorker", 12288, this, 1, &taskHandle_, 0);
  BootDiagnostics::printf("[WEATHER] worker task %s; postal_code='%s'\n",
    created == pdPASS ? "created" : "creation failed", postalCode().c_str());
  if (created != pdPASS) {
    taskHandle_ = nullptr;
    return false;
  }
  return true;
}
void WeatherService::loadSettings() {
  Preferences preferences;
  const bool opened = preferences.begin(kWeatherNamespace, true, "settings");
  BootDiagnostics::printf("[WEATHER] load settings namespace='%s' opened=%s\n",
    kWeatherNamespace, opened ? "yes" : "no");
  if (!opened) return;
  String saved = preferences.getString("postal", "");
  saved.trim();
  if (saved.length() == 5) {
    char savedCode[POSTAL_CODE_BYTES] = {};
    saved.toCharArray(savedCode, sizeof(savedCode));
    portENTER_CRITICAL(&controlMux_);
    memcpy(postalCode_, savedCode, sizeof(postalCode_));
    ++configGeneration_;
    portEXIT_CRITICAL(&controlMux_);
  }
  BootDiagnostics::printf("[WEATHER] stored postal='%s' length=%u valid=%s\n",
    saved.c_str(), static_cast<unsigned>(saved.length()),
    hasConfiguredLocation() ? "yes" : "no");
  preferences.end();
}
bool WeatherService::setPostalCode(const char* value) {
  BootDiagnostics::printf("[WEATHER] setPostalCode called value='%s'\n", value ? value : "(null)");
  if (!value) return false;
  String code(value); code.trim();
  if (code.length() != 5) {
    BootDiagnostics::printf("[WEATHER] rejected postal: length=%u (expected 5)\n", static_cast<unsigned>(code.length()));
    return false;
  }
  for (size_t i=0; i<code.length(); ++i) {
    if (code[i] < '0' || code[i] > '9') {
      BootDiagnostics::printf("[WEATHER] rejected postal: non-digit at index=%u\n", static_cast<unsigned>(i));
      return false;
    }
  }
  Preferences preferences;
  if (!preferences.begin(kWeatherNamespace, false, "settings")) {
    BootDiagnostics::write("[WEATHER] ERROR: Preferences.begin for write failed");
    return false;
  }
  const size_t written = preferences.putString("postal", code);
  const String readBack = preferences.getString("postal", "");
  preferences.end();
  BootDiagnostics::printf("[WEATHER] save postal='%s' bytes_written=%u read_back='%s'\n",
    code.c_str(), static_cast<unsigned>(written), readBack.c_str());
  if (written == 0 || readBack != code) {
    BootDiagnostics::write("[WEATHER] ERROR: postal persistence verification failed");
    return false;
  }
  char codeBuffer[POSTAL_CODE_BYTES] = {};
  code.toCharArray(codeBuffer, sizeof(codeBuffer));
  bool wifiConnected = false;
  portENTER_CRITICAL(&controlMux_);
  memcpy(postalCode_, codeBuffer, sizeof(postalCode_));
  ++configGeneration_;
  ++refreshGeneration_;
  wifiConnected = wifiConnected_;
  portEXIT_CRITICAL(&controlMux_);
  BootDiagnostics::printf("[WEATHER] postal accepted; refresh requested; wifi_connected=%s\n",
    wifiConnected ? "yes" : "no");
  return true;
}
String WeatherService::postalCode() const {
  char copy[POSTAL_CODE_BYTES] = {};
  portENTER_CRITICAL(&controlMux_);
  memcpy(copy, postalCode_, sizeof(copy));
  portEXIT_CRITICAL(&controlMux_);
  return String(copy);
}
bool WeatherService::hasConfiguredLocation() const {
  char copy[POSTAL_CODE_BYTES] = {};
  portENTER_CRITICAL(&controlMux_);
  memcpy(copy, postalCode_, sizeof(copy));
  portEXIT_CRITICAL(&controlMux_);
  return strlen(copy) == 5;
}
bool WeatherService::stopRequested() const {
  portENTER_CRITICAL(&controlMux_);
  const bool requested = stopRequested_;
  portEXIT_CRITICAL(&controlMux_);
  return requested;
}
bool WeatherService::isConfigGenerationCurrent(uint32_t generation) const {
  portENTER_CRITICAL(&controlMux_);
  const bool current = configGeneration_ == generation;
  portEXIT_CRITICAL(&controlMux_);
  return current;
}
WeatherService::Snapshot WeatherService::snapshot() const {
  Snapshot copy;
  portENTER_CRITICAL(&snapshotMux_); copy = snapshot_; portEXIT_CRITICAL(&snapshotMux_);
  return copy;
}
void WeatherService::publish(const Snapshot& value) {
  portENTER_CRITICAL(&snapshotMux_); snapshot_ = value; portEXIT_CRITICAL(&snapshotMux_);
}
void WeatherService::requestRefresh() {
  portENTER_CRITICAL(&controlMux_);
  ++refreshGeneration_;
  portEXIT_CRITICAL(&controlMux_);
}
void WeatherService::requestStop() {
  if (!taskHandle_) return;
  bool changed = false;
  portENTER_CRITICAL(&controlMux_);
  if (!stopRequested_) {
    wifiConnected_ = false;
    stopRequested_ = true;
    changed = true;
  }
  portEXIT_CRITICAL(&controlMux_);
  if (changed) BootDiagnostics::write("[WEATHER][TASK] cooperative stop requested");
}
bool WeatherService::pollLifecycle() {
  if (!taskHandle_) return true;
  portENTER_CRITICAL(&lifecycleMux_);
  const bool completed = completionPending_;
  portEXIT_CRITICAL(&lifecycleMux_);
  if (!completed || eTaskGetState(taskHandle_) != eSuspended) return false;

  // The worker has suspended itself after its final service access. Deleting a
  // non-running task from the loop context releases its TCB and stack here.
  TaskHandle_t retired = taskHandle_;
  vTaskDelete(retired);
  taskHandle_ = nullptr;
  portENTER_CRITICAL(&lifecycleMux_);
  completionPending_ = false;
  portEXIT_CRITICAL(&lifecycleMux_);
  portENTER_CRITICAL(&controlMux_);
  stopRequested_ = false;
  portEXIT_CRITICAL(&controlMux_);

  Snapshot current = snapshot();
  current.fetching = false;
  current.stale = true;
  publish(current);
  BootDiagnostics::write("[WEATHER][TASK] worker externally retired; task memory released");
  return true;
}
void WeatherService::waitForStop() {
  if (!taskHandle_) return;
  BootDiagnostics::write("[WEATHER][TASK] legacy blocking wait; polling external retire state");
  while (taskHandle_) {
    if (pollLifecycle()) break;
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}
void WeatherService::stop() {
  requestStop();
  waitForStop();
}
void WeatherService::update(bool wifiConnected) {
  static bool lastReported = false;
  static bool reportedOnce = false;
  portENTER_CRITICAL(&controlMux_);
  wifiConnected_ = wifiConnected;
  portEXIT_CRITICAL(&controlMux_);
  if (!reportedOnce || wifiConnected != lastReported) {
    reportedOnce = true;
    lastReported = wifiConnected;
    BootDiagnostics::printf("[WEATHER] data-service WiFi=%s postal_configured=%s\n",
      wifiConnected ? "connected" : "disconnected",
      hasConfiguredLocation() ? "yes" : "no");
  }
}
void WeatherService::taskEntry(void* context) {
  WeatherService* self = static_cast<WeatherService*>(context);
  self->taskLoop();

  // Publish completion before suspending. The loop owns task deletion and
  // therefore the only point at which the task stack is considered retired.
  portENTER_CRITICAL(&self->lifecycleMux_);
  self->completionPending_ = true;
  portEXIT_CRITICAL(&self->lifecycleMux_);
  vTaskSuspend(nullptr);
  // A suspended worker must never resume; its owner deletes it externally.
  for (;;) vTaskSuspend(nullptr);
}
void WeatherService::taskLoop() {
  BootDiagnostics::write("[WEATHER] worker task entered");
  BootDiagnostics::printf("[WEATHER][MEM] stage=worker_start free_heap=%u max_block=%u min_free=%u task_stack_high_water=%u",
    static_cast<unsigned>(ESP.getFreeHeap()),
    static_cast<unsigned>(ESP.getMaxAllocHeap()),
    static_cast<unsigned>(ESP.getMinFreeHeap()),
    static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  bool waitingLogged = false;
  uint32_t handledRefreshGeneration = 0;
  uint32_t handledConfigGeneration = 0;

  for (;;) {
    char postal[POSTAL_CODE_BYTES] = {};
    bool stop = false;
    bool wifiConnected = false;
    uint32_t refreshGeneration = 0;
    uint32_t configGeneration = 0;
    portENTER_CRITICAL(&controlMux_);
    memcpy(postal, postalCode_, sizeof(postal));
    stop = stopRequested_;
    wifiConnected = wifiConnected_;
    refreshGeneration = refreshGeneration_;
    configGeneration = configGeneration_;
    portEXIT_CRITICAL(&controlMux_);

    if (stop) {
      BootDiagnostics::printf("[WEATHER][STACK] stage=before_stop high_water_raw=%u",
        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
      Snapshot current = snapshot();
      current.fetching = false;
      current.stale = true;
      publish(current);
      BootDiagnostics::write("[WEATHER][TASK] stop requested; worker retiring");
      return;
    }

    const uint32_t now = millis();
    const bool configured = strlen(postal) == 5;
    const bool refreshDue = refreshGeneration != handledRefreshGeneration;
    const bool configChanged = configGeneration != handledConfigGeneration;
    const bool intervalDue = !lastAttemptMs_ || now - lastAttemptMs_ >= kRefreshIntervalMs;
    const bool due = refreshDue || configChanged || intervalDue;

    if (!configured && !waitingLogged) {
      BootDiagnostics::write("[WEATHER] waiting: no valid postal code configured");
      waitingLogged = true;
    }
    if (configured) waitingLogged = false;
    if (!wifiConnected && configured && due) {
      static bool wifiWaitLogged = false;
      if (!wifiWaitLogged) {
        BootDiagnostics::write("[WEATHER] waiting: data-service WiFi is not connected");
        wifiWaitLogged = true;
      }
    }

    if (wifiConnected && due && configured) {
      BootDiagnostics::printf("[WEATHER] refresh starting postal='%s' requested=%s",
        postal, refreshDue || configChanged ? "yes" : "no");
      handledRefreshGeneration = refreshGeneration;
      handledConfigGeneration = configGeneration;
      lastAttemptMs_ = now;
      Snapshot current = snapshot();
      current.fetching = true;
      publish(current);

      Snapshot fresh;
      const bool refreshed = fetchWeather(postal, fresh);
      BootDiagnostics::printf("[WEATHER][STACK] stage=after_refresh high_water_raw=%u",
        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));

      if (stopRequested()) continue;
      if (!isConfigGenerationCurrent(configGeneration)) {
        BootDiagnostics::write("[WEATHER] discarded result: postal-code configuration changed during fetch");
        continue;
      }
      if (refreshed) {
        fresh.valid = true;
        fresh.stale = false;
        fresh.fetching = false;
        fresh.updatedAtMs = millis();
        publish(fresh);
        BootDiagnostics::printf("[WEATHER] updated location=%s temperature=%d C", fresh.location, fresh.temperatureC);
      } else {
        current = snapshot();
        current.fetching = false;
        current.stale = true;
        publish(current);
        BootDiagnostics::write("[WEATHER] update failed; keeping last successful snapshot");
        lastAttemptMs_ = millis() - kRefreshIntervalMs + kRetryIntervalMs;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
bool WeatherService::fetchJson(const String& url, String& body) {
  if (stopRequested()) return false;
  const char* requestType = url.indexOf("openplzapi.org") >= 0 ? "postcode" :
    url.indexOf("geocoding-api.open-meteo.com") >= 0 ? "geocoding" :
    url.indexOf("current_weather") >= 0 ? "current" : "forecast";
  BootDiagnostics::printf("[WEATHER] HTTP request start type=%s\n", requestType);
  body.clear();

  WiFiClientSecure client; client.setTimeout(8000); client.useBuiltinCACertBundle();
  HTTPClient http; http.setConnectTimeout(5000); http.setTimeout(8000); http.setReuse(false);
  if (!http.begin(client, url)) {
    BootDiagnostics::printf("[WEATHER] HTTP begin failed type=%s\n", requestType);
    return false;
  }
  if (stopRequested()) {
    http.end();
    return false;
  }

  const int status = http.GET();
  if (stopRequested()) {
    http.end();
    return false;
  }
  BootDiagnostics::printf("[WEATHER] HTTP response type=%s status=%d\n", requestType, status);
  if (status != HTTP_CODE_OK) {
    BootDiagnostics::printf("[WEATHER] HTTP status=%d error=%s\n",
      status, http.errorToString(status).c_str());
    http.end();
    return false;
  }

  const int length = http.getSize();
  if (length > static_cast<int>(kMaxJsonBytes)) {
    BootDiagnostics::printf("[WEATHER] JSON too large: %d bytes\n", length);
    http.end();
    return false;
  }

  if (stopRequested()) {
    http.end();
    return false;
  }

  // This sink also limits chunked and unknown-length responses. A short
  // write makes HTTPClient abort instead of growing the String past the cap.
  BoundedStringStream boundedBody(body, kMaxJsonBytes);
  const int copiedBytes = http.writeToStream(&boundedBody);
  http.end();
  if (stopRequested()) {
    body.clear();
    return false;
  }

  if (copiedBytes < 0 || static_cast<size_t>(copiedBytes) != body.length()) {
    BootDiagnostics::printf(
      "[WEATHER] bounded HTTP body read failed type=%s result=%d bytes=%u limit=%u\n",
      requestType, copiedBytes, static_cast<unsigned>(body.length()),
      static_cast<unsigned>(kMaxJsonBytes));
    body.clear();
    return false;
  }

  BootDiagnostics::printf("[WEATHER] HTTP body type=%s bytes=%u\n",
    requestType, static_cast<unsigned>(body.length()));
  if (body.length() <= 16) {
    BootDiagnostics::printf("[WEATHER] invalid body size type=%s bytes=%u\n",
      requestType, static_cast<unsigned>(body.length()));
    body.clear();
    return false;
  }
  return true;
}

bool WeatherService::fetchWeather(const char* postalCode, Snapshot& result) {
  // Keep each HTTP body and parsed JSON document inside its own phase. The
  // published Snapshot contains the only data that must survive each phase.
  auto logMemory = [](const char* stage) {
    BootDiagnostics::printf("[WEATHER][MEM] stage=%s free_heap=%u max_block=%u min_free=%u task_stack_high_water=%u\n",
      stage,
      static_cast<unsigned>(ESP.getFreeHeap()),
      static_cast<unsigned>(ESP.getMaxAllocHeap()),
      static_cast<unsigned>(ESP.getMinFreeHeap()),
      static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  };

  logMemory("postcode_before");
  String searchName;
  {
    // Resolve German postcodes through the postal-code directory first.
    String localityBody;
    const String localityUrl = String("https://openplzapi.org/de/Localities?postalCode=") +
      postalCode + "&page=1&pageSize=5";
    if (stopRequested() || !fetchJson(localityUrl, localityBody)) {
      BootDiagnostics::write("[WEATHER] OpenPLZ postcode lookup failed");
      return false;
    }

    JsonDocument localityDoc;
    if (deserializeJson(localityDoc, localityBody)) {
      BootDiagnostics::write("[WEATHER] OpenPLZ JSON parse failed");
      return false;
    }
    // The parsed document owns the values needed below. Release the HTTP
    // response buffer before doing any further string processing.
    localityBody = String();

    JsonArrayConst localities = localityDoc.as<JsonArrayConst>();
    if (localities.isNull() || localities.size() == 0) {
      BootDiagnostics::printf("[WEATHER] no locality found for postal code %s", postalCode);
      return false;
    }

    JsonObjectConst locality = localities[0];
    const char* localityName = locality["name"] | "";
    const char* municipalityName = locality["municipality"]["name"] | "";
    searchName = municipalityName[0] ? String(municipalityName) : String(localityName);
    searchName.trim();
    // OpenPLZ may return administrative labels such as "Münster, Stadt".
    if (searchName.endsWith(", Stadt")) {
      searchName.remove(searchName.length() - 7);
      searchName.trim();
    }
    if (!searchName.length()) {
      BootDiagnostics::write("[WEATHER] OpenPLZ result has no locality name");
      return false;
    }
    BootDiagnostics::printf("[WEATHER] postcode resolved geocoding_name='%s' municipality='%s'",
      searchName.c_str(), municipalityName);
  }
  logMemory("postcode_parsed");

  // Open-Meteo is used only as a place-name geocoder; weather data comes
  // from Bright Sky / DWD.
  double latitude = 0.0;
  double longitude = 0.0;
  logMemory("geocoding_before");
  {
    String geoBody;
    const String geoUrl = String("https://geocoding-api.open-meteo.com/v1/search?name=") +
      urlEncode(searchName) + "&count=5&language=de&countryCode=DE&format=json";
    if (stopRequested() || !fetchJson(geoUrl, geoBody)) return false;

    JsonDocument geo;
    if (deserializeJson(geo, geoBody)) {
      BootDiagnostics::write("[WEATHER] locality geocoding JSON parse failed");
      return false;
    }
    geoBody = String();

    JsonArrayConst matches = geo["results"].as<JsonArrayConst>();
    if (matches.isNull() || matches.size() == 0) {
      BootDiagnostics::printf("[WEATHER] locality geocoding returned no coordinates for '%s'",
        searchName.c_str());
      return false;
    }

    JsonObjectConst place = matches[0];
    latitude = place["latitude"] | 0.0;
    longitude = place["longitude"] | 0.0;
    if (latitude == 0.0 && longitude == 0.0) {
      BootDiagnostics::write("[WEATHER] locality geocoding returned invalid coordinates");
      return false;
    }
  }
  strlcpy(result.location, searchName.c_str(), sizeof(result.location));
  strlcpy(result.country, "Deutschland", sizeof(result.country));
  BootDiagnostics::printf("[WEATHER] location coordinates lat=%.4f lon=%.4f", latitude, longitude);
  logMemory("geocoding_parsed");

  const String locationArgs = String("?lat=") + String(latitude, 4) +
    "&lon=" + String(longitude, 4) + "&tz=Europe%2FBerlin";

  // Current conditions are copied into the fixed-size Snapshot. The response
  // String and JsonDocument are released before the forecast request begins.
  logMemory("current_before");
  {
    String currentBody;
    if (stopRequested() || !fetchJson(String("https://api.brightsky.dev/current_weather") + locationArgs, currentBody))
      return false;

    JsonDocument currentDoc;
    if (deserializeJson(currentDoc, currentBody)) {
      BootDiagnostics::write("[WEATHER] Bright Sky current-weather JSON parse failed");
      return false;
    }
    currentBody = String();

    JsonObjectConst current = currentDoc["weather"];
    if (current.isNull()) {
      BootDiagnostics::write("[WEATHER] Bright Sky current-weather record missing");
      return false;
    }
    result.temperatureC = roundedTemperature(current["temperature"]);
    result.feelsLikeC = result.temperatureC;
    result.humidity = boundedPercent(current["relative_humidity"]);
    result.pressureHpa = static_cast<uint16_t>(
      constrain(current["pressure_msl"] | 0.0f, 0.0f, 1500.0f));
    result.windKmh = static_cast<uint16_t>(
      constrain(lroundf(current["wind_speed_10"] | 0.0f), 0L, 500L));
    const char* condition = current["condition"] | "dry";
    if (!strcmp(condition, "fog")) result.weatherCode = 45;
    else if (!strcmp(condition, "rain")) result.weatherCode = 61;
    else if (!strcmp(condition, "sleet")) result.weatherCode = 66;
    else if (!strcmp(condition, "snow")) result.weatherCode = 71;
    else if (!strcmp(condition, "hail")) result.weatherCode = 96;
    else if (!strcmp(condition, "thunderstorm")) result.weatherCode = 95;
    else result.weatherCode = 0;
    strlcpy(result.description, weatherDescription(result.weatherCode), sizeof(result.description));
  }
  logMemory("current_parsed");

  // Bright Sky's /weather endpoint returns hourly observations and forecasts.
  // Request six calendar days so the display can reliably fill five day slots.
  time_t now = time(nullptr);
  if (now < 1704067200) {
    BootDiagnostics::write("[WEATHER] system clock not synchronized; cannot request dated DWD forecast");
    return false;
  }
  struct tm dateParts;
  gmtime_r(&now, &dateParts);
  char firstDate[12] = {};
  strftime(firstDate, sizeof(firstDate), "%Y-%m-%d", &dateParts);
  time_t endTime = now + 5 * 24 * 60 * 60;
  struct tm endParts;
  gmtime_r(&endTime, &endParts);
  char lastDate[12] = {};
  strftime(lastDate, sizeof(lastDate), "%Y-%m-%d", &endParts);

  const String forecastUrl = String("https://api.brightsky.dev/weather") + locationArgs +
    "&date=" + firstDate + "&last_date=" + lastDate;
  logMemory("forecast_before");
  {
    String forecastBody;
    if (stopRequested() || !fetchJson(forecastUrl, forecastBody)) return false;

    JsonDocument forecast;
    {
      // Filter out provider metadata and retain only fields used by the display.
      JsonDocument forecastFilter;
      forecastFilter["weather"][0]["timestamp"] = true;
      forecastFilter["weather"][0]["temperature"] = true;
      forecastFilter["weather"][0]["precipitation_probability"] = true;
      forecastFilter["weather"][0]["icon"] = true;
      if (deserializeJson(forecast, forecastBody, DeserializationOption::Filter(forecastFilter))) {
        BootDiagnostics::write("[WEATHER] Bright Sky forecast JSON parse failed");
        return false;
      }
    }
    // The filtered document now owns the required fields; drop the full
    // response buffer before aggregating the five daily summaries.
    forecastBody = String();

    JsonArrayConst records = forecast["weather"].as<JsonArrayConst>();
    if (records.isNull() || records.size() == 0) {
      BootDiagnostics::write("[WEATHER] Bright Sky returned no hourly forecast records");
      return false;
    }

    static const char* const names[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
    int16_t highs[FORECAST_DAYS];
    int16_t lows[FORECAST_DAYS];
    uint8_t rain[FORECAST_DAYS] = {};
    uint8_t codes[FORECAST_DAYS] = {};
    bool found[FORECAST_DAYS] = {};
    for (uint8_t i = 0; i < FORECAST_DAYS; ++i) {
      highs[i] = INT16_MIN;
      lows[i] = INT16_MAX;
    }

    int firstYear = 0, firstMonth = 0, firstDay = 0;
    if (sscanf(firstDate, "%4d-%2d-%2d", &firstYear, &firstMonth, &firstDay) != 3)
      return false;
    const int32_t startDay = civilDayNumber(firstYear, firstMonth, firstDay);

    for (JsonObjectConst record : records) {
      const char* timestamp = record["timestamp"] | "";
      if (strlen(timestamp) < 10) continue;
      int year = 0, month = 0, day = 0;
      if (sscanf(timestamp, "%4d-%2d-%2d", &year, &month, &day) != 3) continue;
      const int32_t recordDay = civilDayNumber(year, month, day);
      const int dayIndex = recordDay - startDay;
      if (dayIndex < 0 || dayIndex >= FORECAST_DAYS) continue;

      const int16_t temperature = roundedTemperature(record["temperature"]);
      if (temperature > highs[dayIndex]) highs[dayIndex] = temperature;
      if (temperature < lows[dayIndex]) lows[dayIndex] = temperature;
      const uint8_t probability = boundedPercent(record["precipitation_probability"]);
      if (probability > rain[dayIndex]) rain[dayIndex] = probability;
      const char* icon = record["icon"] | "";
      uint8_t code = 0;
      if (strstr(icon, "thunderstorm")) code = 95;
      else if (strstr(icon, "snow")) code = 71;
      else if (strstr(icon, "sleet")) code = 66;
      else if (strstr(icon, "hail")) code = 96;
      else if (strstr(icon, "rain")) code = 61;
      else if (strstr(icon, "fog")) code = 45;
      else if (strstr(icon, "cloud")) code = 2;
      if (!found[dayIndex] || code > codes[dayIndex]) codes[dayIndex] = code;
      found[dayIndex] = true;
    }

    for (uint8_t i = 0; i < FORECAST_DAYS; ++i) {
      if (!found[i] || highs[i] == INT16_MIN || lows[i] == INT16_MAX) {
        BootDiagnostics::printf("[WEATHER] forecast day %u missing from Bright Sky response",
          static_cast<unsigned>(i + 1));
        return false;
      }
      result.days[i].maximumC = highs[i];
      result.days[i].minimumC = lows[i];
      result.days[i].precipitationChance = rain[i];
      result.days[i].weatherCode = codes[i];
      const int weekday = (startDay + i + 4) % 7;
      if (i == 0) strlcpy(result.weekdays[i], "Heute", sizeof(result.weekdays[i]));
      else strlcpy(result.weekdays[i], names[weekday], sizeof(result.weekdays[i]));
    }
    result.precipitation = rain[0];
    BootDiagnostics::printf("[WEATHER] Bright Sky forecast parsed hourly_records=%u days=%u",
      static_cast<unsigned>(records.size()), static_cast<unsigned>(FORECAST_DAYS));
  }
  logMemory("forecast_parsed");
  return true;
}
