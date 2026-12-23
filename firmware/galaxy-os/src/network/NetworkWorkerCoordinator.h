#pragma once

#include <Arduino.h>
#include "../radio/RadioSnapshot.h"

class WeatherService;
class StationLogoClient;
class BandOpeningService;

// Serializes the memory-heavy network workers. All lifecycle polling,
// task creation, and task deletion happen from the main loop.
class NetworkWorkerCoordinator {
public:
  void attach(WeatherService* weather, StationLogoClient* stationLogo, BandOpeningService* bandMonitor = nullptr);
  void setWeatherDemand(bool active);
  void setBandDemand(bool active) { bandDemand_ = active; }
  void requestStationLogo(const RadioSnapshot& snapshot, bool remoteAllowed);
  void clearPendingLogoRequest();
  void requestStopAll();
  void update(bool dataServicesAvailable, bool allowStarts = true);
  bool allRetired() const;
  bool anyWorkerActiveOrRetiring() const;

private:
  WeatherService* weather_ = nullptr;
  StationLogoClient* stationLogo_ = nullptr;
  BandOpeningService* bandMonitor_ = nullptr;
  bool bandDemand_ = false;
  uint32_t lastBandStartAttemptMs_ = 0;
  RadioSnapshot pendingLogoSnapshot_{};
  bool weatherDemand_ = false;
  bool pendingLogo_ = false;
  bool pendingLogoRemoteAllowed_ = false;
  uint32_t lastWeatherStartAttemptMs_ = 0;
  uint32_t lastLogoStartAttemptMs_ = 0;
  uint32_t lastLogoRequestMs_ = 0;
  char lastLogoRequestKey_[40] = {};
};
