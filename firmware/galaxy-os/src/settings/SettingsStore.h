#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "../programmes/VfoRecord.h"
#include "../radio/FmRegionOptions.h"

// Persistent settings owned by this module. Uses the same dedicated NVS
// partition ("settings") as ats-mini-dev. The namespace remains unique to
// ATS Mini OS so its keys do not collide with the reference firmware.
class SettingsStore {
public:
  bool begin();
  void end();

  uint32_t lastFmFrequencyKHz(uint32_t fallbackKHz);
  bool saveLastFmFrequencyKHz(uint32_t frequencyKHz);
  uint8_t volume(uint8_t fallback = 32);
  bool saveVolume(uint8_t volume);

  uint8_t displayBrightness(uint8_t fallback = 180);
  bool saveDisplayBrightness(uint8_t brightness);
  uint8_t displayTheme(uint8_t fallback = 0);
  bool saveDisplayTheme(uint8_t theme);
  uint8_t displayLayout();
  bool saveDisplayLayout(uint8_t layout);
  bool agcAutomatic(bool fallback = true);
  bool saveAgcAutomatic(bool automatic);
  uint8_t agcGainIndex(uint8_t fallback = 20);
  bool saveAgcGainIndex(uint8_t index);
  uint8_t softMuteAttenuationDb(uint8_t fallback = 8);
  bool saveSoftMuteAttenuationDb(uint8_t attenuationDb);
  uint8_t avcGain(uint8_t fallback = 90);
  bool saveAvcGain(uint8_t gain);
  uint8_t attenuationIndex(uint8_t fallback = 0);
  bool saveAttenuationIndex(uint8_t index);
  uint8_t squelchThreshold(uint8_t fallback = 0);
  bool saveSquelchThreshold(uint8_t threshold);
  bool squelchUsesSnr(bool fallback = false);
  bool saveSquelchUsesSnr(bool enabled);
  uint8_t fmRegion(uint8_t fallback = FmRegionOptions::kDefault);
  bool saveFmRegion(uint8_t region);
  uint8_t fmStereoMode(uint8_t fallback = 0);
  bool saveFmStereoMode(uint8_t mode);
  uint8_t ssbBandwidthChoice(uint8_t fallback = 4);
  bool saveSsbBandwidthChoice(uint8_t choice);
  uint8_t patchProfile(uint8_t fallback = 0);
  bool savePatchProfile(uint8_t profile);
  int16_t bfoOffsetHz(int16_t fallback = 0);
  bool saveBfoOffsetHz(int16_t offsetHz);
  uint8_t cpuProfile(uint8_t fallback = 0);
  bool saveCpuProfile(uint8_t profile);
  uint8_t liveWaterfallClock();
  bool saveLiveWaterfallClock(uint8_t mhz);
  bool usbLoggingEnabled(bool fallback = false);
  bool saveUsbLoggingEnabled(bool enabled);
  bool usbRemoteEnabled(bool fallback = false);
  bool saveUsbRemoteEnabled(bool enabled);
  bool bleAdhocEnabled(bool fallback=false);
  bool saveBleAdhocEnabled(bool enabled);
  uint8_t bleMode();
  bool saveBleMode(uint8_t mode);
  bool loadVfoSlots(VfoRecord::Store& out);
  bool saveVfoSlots(const VfoRecord::Store& record);
  uint8_t localZoneCode();
  bool saveLocalZoneCode(uint8_t code);
  uint8_t rdsViewMode();
  bool saveRdsViewMode(uint8_t mode);
  bool ftxOfflineSync(bool fallback = false);
  bool saveFtxOfflineSync(bool enabled);
  bool fftOfflineSync(bool fallback = true);
  bool saveFftOfflineSync(bool enabled);
  // Returns true only for a valid saved locator; outputs an editor seed otherwise.
  bool ftxQthLocator(char* output, size_t capacity, const char* fallback = "JO31TV");
  bool saveFtxQthLocator(const char* locator);
  bool isReady() const { return ready_; }

private:
  static constexpr char kNamespace[] = "atsmini_os";
  static constexpr char kFrequencyKey[] = "fm_freq";
  static constexpr char kVolumeKey[] = "rx_volume";
  static constexpr char kDisplayBrightnessKey[] = "disp_bri";
  static constexpr char kDisplayThemeKey[] = "disp_theme"; // legacy only
  static constexpr char kAtsThemeKey[] = "ats_theme";
  static constexpr char kUiLayoutKey[] = "ui_layout";
  static constexpr char kDisplayFmLayoutKey[] = "disp_fm";
  static constexpr char kDisplayAmLayoutKey[] = "disp_am";
  static constexpr char kDisplayAmLayoutMigratedKey[] = "am_wf_v1";
  static constexpr char kAgcAutomaticKey[] = "rx_agc_auto";
  static constexpr char kAgcGainIndexKey[] = "rx_agc_idx";
  static constexpr char kSoftMuteKey[] = "rx_softmute";
  static constexpr char kAvcGainKey[] = "rx_avc";
  static constexpr char kAttenuationKey[] = "rx_att";
  static constexpr char kSquelchKey[] = "rx_sql";
  static constexpr char kSquelchSnrKey[] = "rx_sql_snr";
  static constexpr char kFmRegionKey[] = "fm_region"; // legacy, retained for downgrade
  static constexpr char kFmRegionV2Key[] = "fm_region_v2";
  static constexpr char kFmStereoKey[] = "fm_stereo";
  static constexpr char kSsbBandwidthKey[] = "ssb_bw";
  static constexpr char kBfoOffsetKey[] = "ssb_bfo";
  static constexpr char kPatchProfileKey[] = "dsp_patch";
  static constexpr char kCpuProfileKey[] = "cpu_prof";
  static constexpr char kLiveWaterfallClockKey[] = "live_wf_clk";
  static constexpr char kUsbLoggingEnabledKey[] = "usb_log";
  static constexpr char kUsbRemoteEnabledKey[] = "usb_remote";
  static constexpr char kBleAdhocKey[] = "ble_adhoc"; // legacy #140 preference
  static constexpr char kBleModeKey[] = "ble_mode";
  static constexpr char kVfoKey[] = "vfo_slots_v1";
  static constexpr char kLocalZoneKey[] = "clock_zone";
  static constexpr char kRdsViewKey[] = "disp_rds";
  static constexpr char kFtxOfflineSyncKey[] = "ftx_offline";
  static constexpr char kFftOfflineSyncKey[] = "fft_offline";
  static constexpr char kFtxQthLocatorKey[] = "ftx_qth";

  Preferences preferences_;
  bool ready_ = false;
};
