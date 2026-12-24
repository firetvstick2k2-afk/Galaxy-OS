#pragma once
#include <Arduino.h>
#include "BandManager.h"

// Fixed receiver presets. SI4735 AM/SSB tuning is expressed in whole kHz;
// decimal-kHz carriers are rounded to the nearest receiver kHz.
enum class DecoderKind : uint8_t { None, CW, FT8, FT4, RTTY, NAVTEX, WEFAX, PSK31 };

struct DecoderFrequencyPreset {
  const char* label;
  uint32_t frequencyKHz;
  RadioModulation modulation;
  uint8_t bandwidthChoice;
  DecoderKind decoder = DecoderKind::None;
  int16_t bfoOffsetHz = 0;
  float recommendedBaud = 45.45f;
};

static constexpr DecoderFrequencyPreset kDecoderFrequencyPresets[] = {
  // CW activity
  {"CW 160m QRP", 1836, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 80m QRP", 3560, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 40m QRP", 7030, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 30m QRP", 10116, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 20m QRP", 14060, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 17m", 18096, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 15m", 21060, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 12m", 24906, RadioModulation::USB, 0, DecoderKind::CW},
  {"CW 10m", 28060, RadioModulation::USB, 0, DecoderKind::CW},

  // FT8
  {"FT8 160m", 1840, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 80m", 3573, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 60m", 5357, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 40m", 7074, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 30m", 10136, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 20m", 14074, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 17m", 18100, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 15m", 21074, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 12m", 24915, RadioModulation::USB, 4, DecoderKind::FT8},
  {"FT8 10m", 28074, RadioModulation::USB, 4, DecoderKind::FT8},

  // FT4
  {"FT4 80m", 3575, RadioModulation::USB, 4, DecoderKind::FT4},
  {"FT4 40m", 7048, RadioModulation::USB, 4, DecoderKind::FT4},
  {"FT4 30m", 10140, RadioModulation::USB, 4, DecoderKind::FT4},
  {"FT4 20m", 14080, RadioModulation::USB, 4, DecoderKind::FT4},
  {"FT4 17m", 18104, RadioModulation::USB, 4, DecoderKind::FT4},
  {"FT4 15m", 21140, RadioModulation::USB, 4, DecoderKind::FT4},
  {"FT4 12m", 24919, RadioModulation::USB, 4, DecoderKind::FT4},
  {"FT4 10m", 28180, RadioModulation::USB, 4, DecoderKind::FT4},

  // RTTY
  {"RTTY 80m", 3580, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 45.45f},
  {"RTTY 40m", 7045, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 45.45f},
  {"RTTY 20m", 14080, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 45.45f},
  {"RTTY 15m", 21080, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 45.45f},
  {"RTTY 10m", 28080, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 45.45f},

  // DWD Pinneberg: RTTY/weather data and weather fax
  {"PINNEBERG DDH 47", 147, RadioModulation::AM, 4},
  {"PINNEBERG DDK 2", 4583, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 50.0f},
  {"PINNEBERG DDH 7", 7646, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 50.0f},
  {"PINNEBERG DDK 9", 10101, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 50.0f},
  {"PINNEBERG DDH 9", 11039, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 50.0f},
  {"PINNEBERG DDH 8", 14467, RadioModulation::USB, 4, DecoderKind::RTTY, 0, 50.0f},
  {"DWD FAX 7.880", 7880, RadioModulation::USB, 4},
  {"DWD FAX 13.882", 13883, RadioModulation::USB, 4},
  {"DWD RTTY 3.855", 3855, RadioModulation::USB, 4},

  // NCDXF / IARU international propagation beacons
  {"NCDXF BEACON 20m", 14100, RadioModulation::USB, 4},
  {"NCDXF BEACON 17m", 18110, RadioModulation::USB, 4},
  {"NCDXF BEACON 15m", 21150, RadioModulation::USB, 4},
  {"NCDXF BEACON 12m", 24930, RadioModulation::USB, 4},
  {"NCDXF BEACON 10m", 28200, RadioModulation::USB, 4},

  // Time and frequency standards
  {"WWV / WWVH 2.5 MHz", 2500, RadioModulation::AM, 4},
  {"WWV / WWVH 5 MHz", 5000, RadioModulation::AM, 4},
  {"WWV / WWVH 10 MHz", 10000, RadioModulation::AM, 4},
  {"WWV / WWVH 15 MHz", 15000, RadioModulation::AM, 4},
  {"WWV 20 MHz", 20000, RadioModulation::AM, 4},
  {"WWV TEST 25 MHz", 25000, RadioModulation::AM, 4},

  // Shortwave broadcast / utility listening points
  {"KURZWELLE 3.950", 3950, RadioModulation::AM, 4},
  {"60m BC / UTILITY", 5000, RadioModulation::AM, 4},
  {"49m BROADCAST", 6000, RadioModulation::AM, 4},
  {"41m BROADCAST", 7300, RadioModulation::AM, 4},
  {"31m BROADCAST", 9500, RadioModulation::AM, 4},
  {"25m BROADCAST", 11800, RadioModulation::AM, 4},
  {"19m BROADCAST", 15100, RadioModulation::AM, 4},
  {"16m BROADCAST", 17500, RadioModulation::AM, 4},

  // Amateur SSB voice activity
  {"80m SSB QSO", 3700, RadioModulation::LSB, 4},
  {"40m SSB QSO", 7100, RadioModulation::LSB, 4},
  {"20m SSB QSO", 14200, RadioModulation::USB, 4},
  {"17m SSB QSO", 18130, RadioModulation::USB, 4},
  {"15m SSB QSO", 21285, RadioModulation::USB, 4},
  {"12m SSB QSO", 24950, RadioModulation::USB, 4},
  {"10m SSB QSO", 28400, RadioModulation::USB, 4},

  // Well-known voice / marker stations and signal-hunting spots
  {"UVB-76 / BUZZER", 4625, RadioModulation::USB, 4},
  {"V32 NUMBERS", 7910, RadioModulation::USB, 4},
  {"V32 ALTERNATE", 7842, RadioModulation::USB, 4},
  {"HF DATA HUNT 10.150", 10150, RadioModulation::USB, 4},
  {"HF DATA HUNT 14.070", 14070, RadioModulation::USB, 4},
  {"HF DATA HUNT 21.070", 21070, RadioModulation::USB, 4},
  {"RUSSIA PIP DAY", 5448, RadioModulation::USB, 3},
  {"RUSSIA PIP NIGHT", 3756, RadioModulation::USB, 3},
  {"RUSSIA SQUEAKY DAY", 5367, RadioModulation::USB, 3},
  {"RUSSIA SQUEAKY NIGHT", 3364, RadioModulation::USB, 3},
  {"HFGCS NIGHT", 4724, RadioModulation::USB, 4},
  {"HFGCS PRIMARY", 8992, RadioModulation::USB, 4},
  {"HFGCS PRIMARY", 11175, RadioModulation::USB, 4},
  {"HFGCS DAY", 15016, RadioModulation::USB, 4},

  // CB
  {"CB KANAL 24", 27235, RadioModulation::AM, 4},
  {"CB KANAL 25", 27245, RadioModulation::AM, 4},
  {"JAPAN JMH Tokyo 3620.6", 3621, RadioModulation::USB, 4, DecoderKind::WEFAX, -400},
  {"CHINA XSQ Guangzhou 4197.85", 4198, RadioModulation::USB, 4, DecoderKind::WEFAX, -150},
  {"SOUTH KOREA HLL2 Seoul 5855.6", 5856, RadioModulation::USB, 4, DecoderKind::WEFAX, -400},
  {"THAILAND HSW64 Bangkok 7393.1", 7393, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"SOUTH KOREA HLL2 Seoul 7431.6", 7432, RadioModulation::USB, 4, DecoderKind::WEFAX, -400},
  {"JAPAN JMH Tokyo 7793.1", 7793, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"GERMANY DDK3 Hamburg 7878.1", 7878, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"CHINA XSQ Guangzhou 8410.6", 8411, RadioModulation::USB, 4, DecoderKind::WEFAX, -400},
  {"USA NMC Pt Reyes 8680.1", 8680, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"SOUTH KOREA HLL2 Seoul 9163.1", 9163, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"USA KVM70 Honolulu 9980.6", 9981, RadioModulation::USB, 4, DecoderKind::WEFAX, -400},
  {"AUSTRALIA VMC 11028.1", 11028, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"CHINA XSQ Guangzhou 12627.35", 12627, RadioModulation::USB, 4, DecoderKind::WEFAX, 350},
  {"USA NMC Pt Reyes 12784.1", 12784, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"AUSTRALIA VMC 13918.1", 13918, RadioModulation::USB, 4, DecoderKind::WEFAX, 100},
  {"JAPAN JMH Tokyo 13986.6", 13987, RadioModulation::USB, 4, DecoderKind::WEFAX, -400},
  // ATS NAVTEX USB dial frequencies. MF USB is scoped to the NAVTEX
  // receiver owner; ordinary SSB limits remain unchanged.
  {"NAVTEX 518 kHz International", 517, RadioModulation::USB, 4, DecoderKind::NAVTEX},
  {"NAVTEX 490 kHz National", 489, RadioModulation::USB, 4, DecoderKind::NAVTEX},
  {"NAVTEX 4208.5 kHz HF", 4209, RadioModulation::USB, 4, DecoderKind::NAVTEX},
  // PSK31 USB dial activity points; appended so all earlier preset IDs stay stable.
  {"PSK31 160m", 1838, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 80m", 3580, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 40m 7040", 7040, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 40m 7070", 7070, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 40m R2", 7080, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 30m 10140", 10140, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 30m 10142", 10142, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 20m", 14070, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 17m", 18100, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 15m", 21070, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 12m", 24920, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
  {"PSK31 10m", 28120, RadioModulation::USB, 4, DecoderKind::PSK31, 0, 31.25f},
};
struct DecoderFrequencyCategory { const char* name; const char* nameDe; uint8_t firstPreset; uint8_t presetCount; };
static constexpr DecoderFrequencyCategory kDecoderFrequencyCategories[] = {
  {"CW","CW",0,9},{"FT8","FT8",9,10},{"FT4","FT4",19,8},{"RTTY","RTTY",27,5},
  {"DWD / Pinneberg","DWD / Pinneberg",32,9},{"NCDXF Beacons","NCDXF-Baken",41,5},
  {"Time Signals","Zeitzeichen",46,6},{"Shortwave Broadcast","Kurzwellen-Rundfunk",52,8},
  {"SSB QSO","SSB-QSO",60,7},{"Signal / Data","Signal / Datenfunk",67,14},
  {"CB","CB-Funk",81,2},{"WEFAX","WEFAX",83,16},{"NAVTEX","NAVTEX",99,3},{"PSK31","PSK31",102,12}
};
static constexpr uint8_t kDecoderFrequencyCategoryCount =
  sizeof(kDecoderFrequencyCategories)/sizeof(kDecoderFrequencyCategories[0]);
static constexpr uint8_t kDecoderFrequencyCategoryPages[] = {30,31,32,33,34,35,36,37,38,39,40,55,56,57};
static constexpr uint8_t kDecoderFrequencyPresetCount =
  sizeof(kDecoderFrequencyPresets) / sizeof(kDecoderFrequencyPresets[0]);

// Keep the new collection aligned with its Actions list. The original 102
// preset IDs and 13 category/page IDs precede the appended PSK31 entries.
inline constexpr uint8_t kPsk31PresetCount=12;
constexpr bool psk31PresetInvariant(){
  if(kDecoderFrequencyCategoryCount<14||kDecoderFrequencyPresetCount<114||
     sizeof(kDecoderFrequencyCategoryPages)/sizeof(kDecoderFrequencyCategoryPages[0])!=kDecoderFrequencyCategoryCount)return false;
  const auto& group=kDecoderFrequencyCategories[13];
  if(group.firstPreset!=102||group.presetCount!=kPsk31PresetCount||kDecoderFrequencyCategoryPages[13]!=57)return false;
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
    const auto& preset=kDecoderFrequencyPresets[i];
    const bool pskEntry=i>=102&&i<102+kPsk31PresetCount;
    if((preset.decoder==DecoderKind::PSK31)!=pskEntry)return false;
    if(pskEntry&&(preset.modulation!=RadioModulation::USB||preset.recommendedBaud!=31.25f||preset.bandwidthChoice!=4))return false;
  }
  return true;
}
static_assert(psk31PresetInvariant(),"PSK31 frequency collection and Actions invariants");
