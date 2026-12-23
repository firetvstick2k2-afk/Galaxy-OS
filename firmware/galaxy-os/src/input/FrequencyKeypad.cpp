#include "FrequencyKeypad.h"
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace {
constexpr uint8_t kFm = 0;
constexpr uint8_t kLsb = 1;
constexpr uint8_t kUsb = 2;
constexpr uint8_t kAm = 3;
constexpr const char* kKeys[16] = {
  "1", "2", "3", "BS", "4", "5", "6", "0",
  "7", "8", "9", ".", "OK", "UNIT", "", "BACK"
};

RadioModulation toRadioMode(uint8_t mode) {
  switch (mode) {
    case kFm: return RadioModulation::FM;
    case kLsb: return RadioModulation::LSB;
    case kUsb: return RadioModulation::USB;
    default: return RadioModulation::AM;
  }
}

bool applyFrequency(RadioCore& radio, uint32_t frequencyKHz, RadioModulation mode) {
  // Validate effective regional bounds before changing the current band.
  if(mode==RadioModulation::FM&&!FmRegionOptions::contains(radio.fmRegion(),frequencyKHz))return false;
  if ((mode == RadioModulation::LSB || mode == RadioModulation::USB) && (frequencyKHz < 1800 || frequencyKHz > 30000)) return false;
  int8_t selectedBand = -1;
  // Prefer a band whose preset modulation already matches the requested mode.
  for (uint8_t i = 0; i < BandManager::count(); ++i) {
    const RadioBandDefinition& band = BandManager::at(i);
    if (frequencyKHz < band.minimumKHz || frequencyKHz > band.maximumKHz) continue;
    if (mode == RadioModulation::FM) {
      if (band.type == RadioBandType::FM) { selectedBand = static_cast<int8_t>(i); break; }
    } else if (band.type != RadioBandType::FM && band.modulation == mode) {
      selectedBand = static_cast<int8_t>(i);
      break;
    } else if (band.type != RadioBandType::FM && selectedBand < 0) {
      selectedBand = static_cast<int8_t>(i);
    }
  }
  if (selectedBand < 0 || !radio.selectBand(static_cast<uint8_t>(selectedBand))) return false;
  if (radio.snapshot().modulation != mode && !radio.setModulation(mode)) return false;
  return radio.tune(frequencyKHz);
}
}

void FrequencyKeypad::clearInput() {
  memset(view_.input, 0, sizeof(view_.input));
  inputLength_ = 0;
}

void FrequencyKeypad::open(const RadioSnapshot& radioState) {
  clearInput();
  view_.index = 5; // Start on the "5" key, like ATS Mini DEV.
  view_.mode = radioState.modulation == RadioModulation::FM ? kFm :
    radioState.modulation == RadioModulation::LSB ? kLsb :
    radioState.modulation == RadioModulation::USB ? kUsb : kAm;
  view_.inputInMHz = view_.mode == kFm;
  view_.rangeError = false;
  active_ = true;
}

void FrequencyKeypad::rotate(int16_t delta) {
  if (!active_ || !delta) return;
  const int8_t direction = delta > 0 ? 1 : -1;
  int16_t next = static_cast<int16_t>(view_.index) + direction;
  if (next < 0) next = 16;
  if (next > 16) next = 0;
  while (next == 14) {
    next += direction;
    if (next < 0) next = 16;
    if (next > 16) next = 0;
  }
  view_.index = static_cast<uint8_t>(next);
}

bool FrequencyKeypad::press(RadioCore& radio) {
  if (!active_) return false;
  view_.rangeError = false;

  if (view_.index == 15) {
    active_ = false;
    return false;
  }
  if (view_.index == 16) {
    view_.mode = static_cast<uint8_t>((view_.mode + 1) % 4);
    view_.inputInMHz = view_.mode == kFm;
    return true;
  }
  if (view_.index == 14) return true;

  const char* key = kKeys[view_.index];
  if (strcmp(key, "UNIT") == 0) {
    if (view_.mode != kFm) view_.inputInMHz = !view_.inputInMHz;
    else view_.inputInMHz = true;
    return true;
  }
  if (strcmp(key, "BS") == 0) {
    if (inputLength_) view_.input[--inputLength_] = '\0';
    return true;
  }
  if (strcmp(key, "OK") == 0) {
    if (!inputLength_) {
      active_ = false;
      return false;
    }
    char* end = nullptr;
    const double entered = strtod(view_.input, &end);
    const bool mhz = view_.mode == kFm || view_.inputInMHz;
    const double scaled = mhz ? entered * 1000.0 : entered;
    if (end == view_.input || !end || *end != '\0' || !std::isfinite(scaled) ||
        scaled < 1.0 || scaled > static_cast<double>(UINT32_MAX) ||
        (!mhz && std::floor(scaled) != scaled)) {
      view_.rangeError = true;
      return true;
    }
    const uint32_t targetKHz = static_cast<uint32_t>(std::floor(scaled + 0.5));
    if (!applyFrequency(radio, targetKHz, toRadioMode(view_.mode))) {
      view_.rangeError = true;
      return true;
    }
    active_ = false;
    return false;
  }

  if (key[0] == '.' && strchr(view_.input, '.')) { view_.rangeError = true; return true; }
  if (inputLength_ < sizeof(view_.input) - 1 && key[0]) {
    view_.input[inputLength_++] = key[0];
    view_.input[inputLength_] = '\0';
  }
  return true;
}
