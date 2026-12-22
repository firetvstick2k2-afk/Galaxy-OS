#include "NetworkWorkerCoordinator.h"

#include "../weather/WeatherService.h"
#include "../logo/StationLogoClient.h"
#include "../system/BootDiagnostics.h"
#include <string.h>

void NetworkWorkerCoordinator::attach(WeatherService* weather, StationLogoClient* stationLogo) {
  weather_ = weather;
  stationLogo_ = stationLogo;
}

void NetworkWorkerCoordinator::setWeatherDemand(bool active) {
  weatherDemand_ = active;
}

void NetworkWorkerCoordinator::requestStationLogo(const RadioSnapshot& snapshot, bool remoteAllowed) {
  if (!snapshot.piCode || !snapshot.frequencyKHz) return;
  char key[40];
  snprintf(key, sizeof(key), "%04X_%lu",
    static_cast<unsigned>(snapshot.piCode),
    static_cast<unsigned long>(snapshot.frequencyKHz));
  const uint32_t now = millis();
  if (strcmp(lastLogoRequestKey_, key) == 0 &&
      lastLogoRequestMs_ && now - lastLogoRequestMs_ < 60000) {
    if (pendingLogo_) {
      pendingLogoSnapshot_ = snapshot;
      pendingLogoRemoteAllowed_ = remoteAllowed;
    }
    return;
  }
  strlcpy(lastLogoRequestKey_, key, sizeof(lastLogoRequestKey_));
  lastLogoRequestMs_ = now ? now : 1;
  pendingLogoSnapshot_ = snapshot;
  pendingLogoRemoteAllowed_ = remoteAllowed;
  pendingLogo_ = true;
}

void NetworkWorkerCoordinator::clearPendingLogoRequest() {
  pendingLogo_ = false;
}

void NetworkWorkerCoordinator::requestStopAll() {
  weatherDemand_ = false;
  pendingLogo_ = false;
  if (weather_) weather_->requestStop();
  if (stationLogo_) stationLogo_->requestStop();
}

bool NetworkWorkerCoordinator::allRetired() const {
  return (!weather_ || weather_->isIdle()) &&
         (!stationLogo_ || stationLogo_->isIdle());
}

bool NetworkWorkerCoordinator::anyWorkerActiveOrRetiring() const {
  return (weather_ && weather_->isActiveOrRetiring()) ||
         (stationLogo_ && stationLogo_->isActiveOrRetiring());
}

void NetworkWorkerCoordinator::update(bool dataServicesAvailable, bool allowStarts) {
  if (weather_) weather_->pollLifecycle();
  if (stationLogo_) stationLogo_->pollLifecycle();

  if (!allowStarts) {
    if (weather_) weather_->requestStop();
    if (stationLogo_) stationLogo_->requestStop();
    return;
  }

  if (!dataServicesAvailable && weather_) weather_->requestStop();
  if (!dataServicesAvailable && stationLogo_ && stationLogo_->remoteLookupActive())
    stationLogo_->requestStop();

  // The visible Weather page has priority over a pending station-logo lookup.
  if (weatherDemand_ && dataServicesAvailable && weather_) {
    if (stationLogo_ && !stationLogo_->isIdle()) {
      stationLogo_->requestStop();
      return;
    }
    if (weather_->isIdle() && (!stationLogo_ || stationLogo_->isIdle())) {
      const uint32_t now = millis();
      if (!lastWeatherStartAttemptMs_ || now - lastWeatherStartAttemptMs_ >= 5000) {
        lastWeatherStartAttemptMs_ = now ? now : 1;
        if (!weather_->begin()) {
          BootDiagnostics::write("[NETWORK][WORKERS] Weather start unavailable; retry delayed");
        }
      }
    }
    return;
  }

  if (weather_ && !weather_->isIdle()) {
    weather_->requestStop();
    return;
  }

  // At most one application network worker may own the temporary heap budget.
  if (pendingLogo_ && stationLogo_ && stationLogo_->isIdle() &&
      (!weather_ || weather_->isIdle())) {
    const uint32_t now = millis();
    if (!lastLogoStartAttemptMs_ || now - lastLogoStartAttemptMs_ >= 5000) {
      lastLogoStartAttemptMs_ = now ? now : 1;
      stationLogo_->update(pendingLogoSnapshot_,
                           pendingLogoRemoteAllowed_ && dataServicesAvailable);
      if (stationLogo_->isActiveOrRetiring()) pendingLogo_ = false;
    }
  }
}
