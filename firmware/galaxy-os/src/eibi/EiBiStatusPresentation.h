#pragma once
#include <stdio.h>
#include <string.h>
#include "../locale/ProgramText.h"

// Translate published strings at their presentation boundary only.
// EiBiService's raw status/control comparisons and download state remain unchanged.
namespace EiBiStatusPresentation {
inline const char* text(const char* raw,char* buffer,size_t capacity) {
  using namespace GalaxyLocale::ProgramText;
  if (!raw) return "";
  struct Label { const char* raw; const char* localized; };
  static constexpr Label labels[]={
    {"EiBi not loaded", LayoutEibiMissing}, {"EiBi CSV ready", EiBiCsvReady},
    {"EiBi legacy cache ready", EiBiLegacyReady}, {"EiBi: WLAN unavailable", EiBiWifiUnavailable},
    {"EiBi: storage unavailable", EiBiStorageUnavailable}, {"EiBi: HTTP init failed", EiBiHttpInit},
    {"EiBi: cannot create temp file", EiBiTempCreate}, {"Downloading EiBi Schedules ...", LayoutEibiLoading},
    {"EiBi: WLAN lost", EiBiWifiLost}, {"EiBi: invalid order/write failed", EiBiWriteFailed},
    {"EiBi: stream timeout", EiBiTimeout}, {"EiBi CSV updated", EiBiCsvUpdated},
    {"EiBi: incomplete or invalid CSV", EiBiInvalidCsv}, {"EiBi: cannot stage old CSV", EiBiStageFailed},
    {"EiBi: install failed", EiBiInstallFailed}, {"EiBi: invalid temporary file", EiBiBadTemp},
    {"WLAN-Verbindung fehlt", EiBiWifiMissing}
  };
  for (const auto& label:labels) if (!strcmp(raw,label.raw)) return label.localized;
  int code=0;
  unsigned pct=0;
  if (buffer && capacity && sscanf(raw,"EiBi: HTTP error %d",&code)==1) {
    snprintf(buffer,capacity,EiBiHttpError,code); return buffer;
  }
  if (buffer && capacity && sscanf(raw,"Downloading EiBi Schedules %u%%",&pct)==1 && pct<=100) {
    snprintf(buffer,capacity,EiBiDownloadPercent,pct); return buffer;
  }
  return raw;
}
}
