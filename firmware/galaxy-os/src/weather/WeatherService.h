#pragma once

#include <Arduino.h>

class WeatherService {
public:
  static constexpr size_t POSTAL_CODE_BYTES = 12;
  static constexpr uint8_t FORECAST_DAYS = 5;

  struct Day {
    int16_t maximumC = 0;
    int16_t minimumC = 0;
    uint8_t precipitationChance = 0;
    uint8_t weatherCode = 0;
  };

  struct Snapshot {
    char location[48] = {};
    char country[32] = {};
    char description[32] = {};
    int16_t temperatureC = 0;
    int16_t feelsLikeC = 0;
    uint8_t humidity = 0;
    uint8_t precipitation = 0;
    uint16_t pressureHpa = 0;
    uint16_t windKmh = 0;
    uint8_t weatherCode = 0;
    Day days[FORECAST_DAYS] = {};
    char weekdays[FORECAST_DAYS][8] = {};
    uint32_t updatedAtMs = 0;
    bool valid = false;
    bool stale = true;
    bool fetching = false;
  };

  bool begin();
  void requestStop();
  bool pollLifecycle();
  bool isIdle() const { return taskHandle_ == nullptr; }
  bool isActiveOrRetiring() const { return taskHandle_ != nullptr; }
  void waitForStop();
  void stop();
  bool running() const { return taskHandle_ != nullptr; }
  void update(bool wifiConnected);
  bool setPostalCode(const char* postalCode);
  void requestRefresh();
  String postalCode() const;
  bool hasConfiguredLocation() const;
  Snapshot snapshot() const;

private:
  static void taskEntry(void* context);
  void taskLoop();
  bool fetchWeather(const char* postalCode, Snapshot& result);
  bool fetchJson(const String& url, String& body);
  void publish(const Snapshot& value);
  void loadSettings();
  bool stopRequested() const;
  bool isConfigGenerationCurrent(uint32_t generation) const;

  char postalCode_[POSTAL_CODE_BYTES] = {};
  mutable portMUX_TYPE controlMux_ = portMUX_INITIALIZER_UNLOCKED;
  uint32_t configGeneration_ = 0;
  uint32_t refreshGeneration_ = 0;
  bool stopRequested_ = false;
  bool wifiConnected_ = false;
  mutable portMUX_TYPE snapshotMux_ = portMUX_INITIALIZER_UNLOCKED;
  Snapshot snapshot_{};
  TaskHandle_t taskHandle_ = nullptr;
  mutable portMUX_TYPE lifecycleMux_ = portMUX_INITIALIZER_UNLOCKED;
  bool completionPending_ = false;
  uint32_t lastAttemptMs_ = 0;
  bool settingsLoaded_ = false;
};
