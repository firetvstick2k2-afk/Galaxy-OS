#include "NetworkWorkerCoordinator.h"

#include "../weather/WeatherService.h"
#include "../radio/BandOpeningService.h"
#include "../logo/StationLogoClient.h"
#include "../system/BootDiagnostics.h"
#include <string.h>

void NetworkWorkerCoordinator::attach(WeatherService* weather, StationLogoClient* stationLogo, BandOpeningService* bandMonitor) {
  weather_ = weather;
  stationLogo_ = stationLogo;
  bandMonitor_ = bandMonitor;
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
  bandDemand_ = false;
  if(bandMonitor_) bandMonitor_->requestStop();
  pendingLogo_ = false;
  if (weather_) weather_->requestStop();
  if (stationLogo_) stationLogo_->requestStop();
}

bool NetworkWorkerCoordinator::allRetired() const {
  return (!weather_ || weather_->isIdle()) &&
         (!stationLogo_ || stationLogo_->isIdle()) &&
         (!bandMonitor_ || bandMonitor_->isIdle());
}

bool NetworkWorkerCoordinator::anyWorkerActiveOrRetiring() const {
  return (weather_ && weather_->isActiveOrRetiring()) ||
         (stationLogo_ && stationLogo_->isActiveOrRetiring()) ||
         (bandMonitor_ && bandMonitor_->isActiveOrRetiring());
}

void NetworkWorkerCoordinator::update(bool dataServicesAvailable, bool allowStarts) {
  if (weather_) weather_->pollLifecycle();
  if (stationLogo_) stationLogo_->pollLifecycle();
  if(bandMonitor_) {
    bandMonitor_->pollLifecycle();
    bandMonitor_->setAvailable(dataServicesAvailable && allowStarts);
    if(!bandDemand_ || !dataServicesAvailable || !allowStarts || weatherDemand_) bandMonitor_->requestStop();
  }

  if (!allowStarts) {
    if (weather_) weather_->requestStop();
    if (stationLogo_) stationLogo_->requestStop();
    if(bandMonitor_) bandMonitor_->requestStop();
    return;
  }

  if (!dataServicesAvailable && weather_) weather_->requestStop();
  if (!dataServicesAvailable && stationLogo_ && stationLogo_->remoteLookupActive())
    stationLogo_->requestStop();

  // A retiring HF task owns its temporary resources until it has really
  // stopped. No new Weather/logo worker may enter during that interval.
  if(bandMonitor_ && !bandMonitor_->isIdle()) return;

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

  // The visible HF monitor shares the existing serialized network budget.
  // Fetch only when due; don't keep an idle worker alive.
  if(bandDemand_ && dataServicesAvailable && bandMonitor_) {
    if(stationLogo_ && !stationLogo_->isIdle()) {
      stationLogo_->requestStop();
      return;
    }
    const uint32_t now=millis();
    if(bandMonitor_->needsStart(now) &&
       (!lastBandStartAttemptMs_ || now-lastBandStartAttemptMs_>=5000)) {
      lastBandStartAttemptMs_=now?now:1;
      if(!bandMonitor_->begin()) BootDiagnostics::write("[NETWORK][WORKERS] HF monitor start unavailable; retry delayed");
    }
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
