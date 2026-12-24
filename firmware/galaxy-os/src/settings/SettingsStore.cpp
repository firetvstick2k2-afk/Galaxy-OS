#include "SettingsStore.h"
#include "../system/ClockZoneOptions.h"
#include "../display/RdsViewOptions.h"
#include "../display/ats/AtsLayoutCatalog.h"
#include <string.h>

bool SettingsStore::begin() {
  // Match ats-mini-dev: use the dedicated NVS partition named "settings".
  // Do not fall back to the default NVS partition, which may belong to the
  // boot environment rather than this application's settings storage.
  ready_ = preferences_.begin(kNamespace, false, "settings");
  return ready_;
}

void SettingsStore::end() {
  if (ready_) {
    preferences_.end();
    ready_ = false;
  }
}

uint32_t SettingsStore::lastFmFrequencyKHz(uint32_t fallbackKHz) {
  if (!ready_) return fallbackKHz;

  const uint32_t saved = preferences_.getUInt(kFrequencyKey, fallbackKHz);
  // Validate persisted values; corrupted or stale values must never be sent
  // to the tuner. The current first milestone is FM-only.
  if (saved < 76000 || saved > 108000 || (saved % 10) != 0) {
    return fallbackKHz;
  }
  return saved;
}

bool SettingsStore::saveLastFmFrequencyKHz(uint32_t frequencyKHz) {
  if (!ready_ || frequencyKHz < 76000 || frequencyKHz > 108000 ||
      (frequencyKHz % 10) != 0) {
    return false;
  }
  return preferences_.putUInt(kFrequencyKey, frequencyKHz) == sizeof(uint32_t);
}

uint8_t SettingsStore::volume(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kVolumeKey, fallback);
  return saved <= 63 ? saved : fallback;
}

bool SettingsStore::saveVolume(uint8_t volume) {
  return ready_ && volume <= 63 &&
         preferences_.putUChar(kVolumeKey, volume) == sizeof(uint8_t);
}

uint8_t SettingsStore::displayBrightness(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kDisplayBrightnessKey, fallback);
  // Keep the backlight above the hardware's unreliable near-zero range.
  return saved < 10 ? fallback : saved;
}

bool SettingsStore::saveDisplayBrightness(uint8_t brightness) {
  if (!ready_ || brightness < 10) return false;
  return preferences_.putUChar(kDisplayBrightnessKey, brightness) == sizeof(uint8_t);
}

uint8_t SettingsStore::displayTheme(uint8_t fallback) {
  if(!ready_)return AtsLayouts::normalizeTheme(fallback);
  if(preferences_.isKey(kAtsThemeKey))
    return AtsLayouts::normalizeTheme(preferences_.getUChar(kAtsThemeKey,fallback));
  const uint8_t migrated=AtsLayouts::migrateTheme(preferences_.getUChar(kDisplayThemeKey,0));
  preferences_.putUChar(kAtsThemeKey,migrated);
  return migrated;
}
bool SettingsStore::saveDisplayTheme(uint8_t theme) {
  return ready_&&theme<AtsLayouts::kThemeCount&&preferences_.putUChar(kAtsThemeKey,theme)==sizeof(uint8_t);
}
uint8_t SettingsStore::displayLayout() {
  if(!ready_)return AtsLayouts::kDefault;
  if(preferences_.isKey(kUiLayoutKey))
    return AtsLayouts::normalize(preferences_.getUChar(kUiLayoutKey,AtsLayouts::kDefault));
  // Existing devices boot in FM; migrate that last visible layout once.
  // Never overwrite either legacy layout key, so rollback is reversible.
  const uint8_t migrated=AtsLayouts::migrateFM(preferences_.getUChar(kDisplayFmLayoutKey,255));
  preferences_.putUChar(kUiLayoutKey,migrated);
  return migrated;
}
bool SettingsStore::saveDisplayLayout(uint8_t layout) {
  return ready_&&AtsLayouts::valid(layout)&&preferences_.putUChar(kUiLayoutKey,layout)==sizeof(uint8_t);
}

bool SettingsStore::agcAutomatic(bool fallback) {
  return ready_ ? preferences_.getBool(kAgcAutomaticKey, fallback) : fallback;
}
bool SettingsStore::saveAgcAutomatic(bool automatic) {
  return ready_ && preferences_.putBool(kAgcAutomaticKey, automatic) == sizeof(bool);
}
uint8_t SettingsStore::agcGainIndex(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kAgcGainIndexKey, fallback);
  return (saved <= 24 && (saved % 8) == 0) ? saved : fallback;
}
bool SettingsStore::saveAgcGainIndex(uint8_t index) {
  return ready_ && index <= 24 && (index % 8) == 0 &&
         preferences_.putUChar(kAgcGainIndexKey, index) == sizeof(uint8_t);
}
uint8_t SettingsStore::softMuteAttenuationDb(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kSoftMuteKey, fallback);
  return (saved <= 12 && (saved % 4) == 0) ? saved : fallback;
}
bool SettingsStore::saveSoftMuteAttenuationDb(uint8_t attenuationDb) {
  return ready_ && attenuationDb <= 12 && (attenuationDb % 4) == 0 &&
         preferences_.putUChar(kSoftMuteKey, attenuationDb) == sizeof(uint8_t);
}
uint8_t SettingsStore::avcGain(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kAvcGainKey, fallback);
  return (saved >= 12 && saved <= 90) ? saved : fallback;
}
bool SettingsStore::saveAvcGain(uint8_t gain) {
  return ready_ && gain >= 12 && gain <= 90 &&
         preferences_.putUChar(kAvcGainKey, gain) == sizeof(uint8_t);
}
uint8_t SettingsStore::attenuationIndex(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t value = preferences_.getUChar(kAttenuationKey, fallback);
  return value <= 37 ? value : fallback;
}
bool SettingsStore::saveAttenuationIndex(uint8_t index) {
  return ready_ && index <= 37 && preferences_.putUChar(kAttenuationKey, index) == sizeof(uint8_t);
}
uint8_t SettingsStore::squelchThreshold(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t value = preferences_.getUChar(kSquelchKey, fallback);
  return value <= 100 ? value : fallback;
}
bool SettingsStore::saveSquelchThreshold(uint8_t threshold) {
  return ready_ && threshold <= 100 && preferences_.putUChar(kSquelchKey, threshold) == sizeof(uint8_t);
}
bool SettingsStore::squelchUsesSnr(bool fallback) {
  return ready_ ? preferences_.getBool(kSquelchSnrKey, fallback) : fallback;
}
bool SettingsStore::saveSquelchUsesSnr(bool enabled) {
  return ready_ && preferences_.putBool(kSquelchSnrKey, enabled) == sizeof(bool);
}
uint8_t SettingsStore::fmRegion(uint8_t fallback) {
  if (!ready_) return fallback;
  if(preferences_.isKey(kFmRegionV2Key)){
    const uint8_t value=preferences_.getUChar(kFmRegionV2Key,fallback);
    return FmRegionOptions::valid(value)?value:fallback;
  }
  // Existing default EU/AU and unset values migrate once to FULL; preserve
  // deliberate US/Japan choices. A later selection of EU is stored in V2.
  const uint8_t legacy=preferences_.getUChar(kFmRegionKey,fallback);
  const uint8_t initial=(legacy==1||legacy==2)?legacy:FmRegionOptions::kDefault;
  preferences_.putUChar(kFmRegionV2Key,initial);
  return initial;
}
bool SettingsStore::saveFmRegion(uint8_t region) {
  return ready_ && FmRegionOptions::valid(region) && preferences_.putUChar(kFmRegionV2Key,region) == sizeof(uint8_t);
}
uint8_t SettingsStore::fmStereoMode(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t value = preferences_.getUChar(kFmStereoKey, fallback);
  return value <= 2 ? value : fallback;
}
bool SettingsStore::saveFmStereoMode(uint8_t mode) {
  return ready_ && mode <= 2 && preferences_.putUChar(kFmStereoKey, mode) == sizeof(uint8_t);
}

uint8_t SettingsStore::ssbBandwidthChoice(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kSsbBandwidthKey, fallback);
  return saved < 6 ? saved : fallback;
}
bool SettingsStore::saveSsbBandwidthChoice(uint8_t choice) {
  return ready_ && choice < 6 && preferences_.putUChar(kSsbBandwidthKey, choice) == sizeof(uint8_t);
}
uint8_t SettingsStore::patchProfile(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kPatchProfileKey, fallback);
  return saved <= 2 ? saved : fallback;
}
bool SettingsStore::savePatchProfile(uint8_t profile) {
  return ready_ && profile <= 2 && preferences_.putUChar(kPatchProfileKey, profile) == sizeof(uint8_t);
}

int16_t SettingsStore::bfoOffsetHz(int16_t fallback) {
  if (!ready_) return fallback;
  const int16_t saved = preferences_.getShort(kBfoOffsetKey, fallback);
  return saved >= -16000 && saved <= 16000 ? saved : fallback;
}
bool SettingsStore::saveBfoOffsetHz(int16_t offsetHz) {
  return ready_ && offsetHz >= -16000 && offsetHz <= 16000 && preferences_.putShort(kBfoOffsetKey, offsetHz) == sizeof(int16_t);
}

uint8_t SettingsStore::cpuProfile(uint8_t fallback) {
  if (!ready_) return fallback;
  const uint8_t saved = preferences_.getUChar(kCpuProfileKey, fallback);
  return saved <= 3 ? saved : fallback;
}
bool SettingsStore::saveCpuProfile(uint8_t profile) {
  return ready_ && profile <= 3 &&
         preferences_.putUChar(kCpuProfileKey, profile) == sizeof(uint8_t);
}
uint8_t SettingsStore::liveWaterfallClock() {
  if(!ready_)return 160;
  const uint8_t mhz=preferences_.getUChar(kLiveWaterfallClockKey,160);
  return mhz==80||mhz==160||mhz==240?mhz:160;
}
bool SettingsStore::saveLiveWaterfallClock(uint8_t mhz) {
  return ready_&&(mhz==80||mhz==160||mhz==240)&&
    preferences_.putUChar(kLiveWaterfallClockKey,mhz)==sizeof(uint8_t);
}

bool SettingsStore::usbLoggingEnabled(bool fallback) {
  return ready_ ? preferences_.getBool(kUsbLoggingEnabledKey, fallback) : fallback;
}

bool SettingsStore::saveUsbLoggingEnabled(bool enabled) {
  return ready_ && preferences_.putBool(kUsbLoggingEnabledKey, enabled) == sizeof(bool);
}


bool SettingsStore::usbRemoteEnabled(bool fallback) {
  return ready_ ? preferences_.getBool(kUsbRemoteEnabledKey, fallback) : fallback;
}
bool SettingsStore::saveUsbRemoteEnabled(bool enabled) {
  return ready_ && preferences_.putBool(kUsbRemoteEnabledKey, enabled) == sizeof(bool);
}

bool SettingsStore::bleAdhocEnabled(bool fallback) {
  return ready_?preferences_.getBool(kBleAdhocKey,fallback):fallback;
}
bool SettingsStore::saveBleAdhocEnabled(bool enabled) {
  return ready_&&preferences_.putBool(kBleAdhocKey,enabled)==sizeof(bool);
}

uint8_t SettingsStore::bleMode() {
  if(!ready_)return 0;
  const uint8_t mode=preferences_.getUChar(kBleModeKey,bleAdhocEnabled(false)?1:0);
  return mode<=2?mode:0;
}
bool SettingsStore::saveBleMode(uint8_t mode) {
  return ready_&&mode<=2&&preferences_.putUChar(kBleModeKey,mode)==sizeof(uint8_t);
}

bool SettingsStore::loadVfoSlots(VfoRecord::Store& out){
  return ready_&&preferences_.getBytesLength(kVfoKey)==sizeof(out)&&
    preferences_.getBytes(kVfoKey,&out,sizeof(out))==sizeof(out)&&VfoRecord::validHeader(out);
}
bool SettingsStore::saveVfoSlots(const VfoRecord::Store& record){
  return ready_&&VfoRecord::validHeader(record)&&preferences_.putBytes(kVfoKey,&record,sizeof(record))==sizeof(record);
}

// FT8 preferences are stored in the existing ATS Mini OS NVS namespace.
bool SettingsStore::ftxOfflineSync(bool fallback) {
  return ready_ ? preferences_.getBool(kFtxOfflineSyncKey, fallback) : fallback;
}

bool SettingsStore::saveFtxOfflineSync(bool enabled) {
  return ready_ && preferences_.putBool(kFtxOfflineSyncKey, enabled) == sizeof(bool);
}
bool SettingsStore::fftOfflineSync(bool fallback) {
  return ready_ ? preferences_.getBool(kFftOfflineSyncKey, fallback) : fallback;
}
bool SettingsStore::saveFftOfflineSync(bool enabled) {
  return ready_ && preferences_.putBool(kFftOfflineSyncKey, enabled) == sizeof(bool);
}

namespace {
bool validFtxQthLocator(const char* locator) {
  if (!locator || strlen(locator) != 6) return false;
  const char a = locator[0], b = locator[1];
  const char c = locator[2], d = locator[3];
  const char e = locator[4], f = locator[5];
  return a >= 'A' && a <= 'R' && b >= 'A' && b <= 'R' &&
         c >= '0' && c <= '9' && d >= '0' && d <= '9' &&
         e >= 'A' && e <= 'X' && f >= 'A' && f <= 'X';
}
}

bool SettingsStore::ftxQthLocator(char* output, size_t capacity, const char* fallback) {
  if (!output || capacity < 7) return false;
  const char* safeFallback = validFtxQthLocator(fallback) ? fallback : "JO31TV";
  String saved = ready_ ? preferences_.getString(kFtxQthLocatorKey, "") : String("");
  const bool configured = validFtxQthLocator(saved.c_str());
  if (!configured) saved = safeFallback; // seed editor, never assert this is the receiver location
  saved.toCharArray(output, capacity);
  return configured;
}

bool SettingsStore::saveFtxQthLocator(const char* locator) {
  return ready_ && validFtxQthLocator(locator) &&
         preferences_.putString(kFtxQthLocatorKey, locator) == strlen(locator);
}


uint8_t SettingsStore::localZoneCode() {
  if(!ready_) return ClockZoneOptions::kAutomatic;
  const uint8_t code=preferences_.getUChar(kLocalZoneKey,ClockZoneOptions::kAutomatic);
  return ClockZoneOptions::valid(code)?code:ClockZoneOptions::kAutomatic;
}
bool SettingsStore::saveLocalZoneCode(uint8_t code) {
  return ready_ && ClockZoneOptions::valid(code) &&
    preferences_.putUChar(kLocalZoneKey,code)==sizeof(uint8_t);
}


uint8_t SettingsStore::rdsViewMode() {
  if(!ready_)return RdsViewOptions::kDefault;
  const uint8_t mode=preferences_.getUChar(kRdsViewKey,RdsViewOptions::kDefault);
  return RdsViewOptions::valid(mode)?mode:RdsViewOptions::kDefault;
}
bool SettingsStore::saveRdsViewMode(uint8_t mode) {
  return ready_&&RdsViewOptions::valid(mode)&&preferences_.putUChar(kRdsViewKey,mode)==sizeof(uint8_t);
}
