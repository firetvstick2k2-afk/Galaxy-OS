#pragma once
#include <Arduino.h>
#include "BandManager.h"
#include "../digital/js8/Js8Presets.h"

// Fixed receiver presets. SI4735 AM/SSB tuning is expressed in whole kHz;
// decimal-kHz carriers are rounded to the nearest receiver kHz.
enum class DecoderKind : uint8_t { None, CW, FT8, FT4, RTTY, NAVTEX, WEFAX, PSK31, PSK63, PSK125, HFAPRS, SSTV, OLIVIA, CONTESTIA, WSPR, FELDHELL, JS8 };
inline constexpr bool isOliviaDecoderKind(DecoderKind kind){return kind==DecoderKind::OLIVIA||kind==DecoderKind::CONTESTIA;}
inline constexpr bool isPskDecoderKind(DecoderKind kind){return kind==DecoderKind::PSK31||kind==DecoderKind::PSK63||kind==DecoderKind::PSK125;}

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
  // PSK63/125 search points in EPC PSK activity ranges, beyond each first 2 kHz.
  {"PSK63 160m", 1840, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 80m", 3582, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 40m", 7042, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 30m", 10142, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 20m", 14072, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 17m", 18097, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 15m", 21072, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 12m", 24917, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK63 10m", 28072, RadioModulation::USB, 4, DecoderKind::PSK63, 0, 62.5f},
  {"PSK125 160m", 1840, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 80m", 3582, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 40m", 7042, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 30m", 10142, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 20m", 14072, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 17m", 18097, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 15m", 21072, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 12m", 24917, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  {"PSK125 10m", 28072, RadioModulation::USB, 4, DecoderKind::PSK125, 0, 125.0f},
  // HF 300 Bd, 1600/1800 Hz; decimal dial via established WEFAX BFO convention.
  {"HF APRS 30m 10147.6", 10148, RadioModulation::USB, 4, DecoderKind::HFAPRS, -400, 300.0f},
  {"HF APRS 40m AU 7045.2", 7045, RadioModulation::USB, 4, DecoderKind::HFAPRS, 200, 300.0f},
  {"HF APRS 20m AU 14103", 14103, RadioModulation::USB, 4, DecoderKind::HFAPRS, 0, 300.0f},
  // Analog SSTV calling/activity points: DARC HF and ARRL band plans.
  {"SSTV 80m EU", 3735, RadioModulation::LSB, 4, DecoderKind::SSTV},
  {"SSTV 80m US", 3845, RadioModulation::LSB, 4, DecoderKind::SSTV},
  {"SSTV 40m EU", 7165, RadioModulation::LSB, 4, DecoderKind::SSTV},
  {"SSTV 40m US", 7171, RadioModulation::LSB, 4, DecoderKind::SSTV},
  {"SSTV 20m", 14230, RadioModulation::USB, 4, DecoderKind::SSTV},
  {"SSTV 15m", 21340, RadioModulation::USB, 4, DecoderKind::SSTV},
  {"SSTV 10m", 28680, RadioModulation::USB, 4, DecoderKind::SSTV},
  // Olivia operator 8/250 calling dials, 2022 and operator guidelines; R1 DARC alternative.
  {"OLIVIA 160m R1", 1838, RadioModulation::USB, 4, DecoderKind::OLIVIA, -500, 31.25f},
  {"OLIVIA 160m R2", 1826, RadioModulation::USB, 4, DecoderKind::OLIVIA, -500, 31.25f},
  {"OLIVIA 80m", 3582, RadioModulation::USB, 4, DecoderKind::OLIVIA, -500, 31.25f},
  {"OLIVIA 40m R2", 7039, RadioModulation::USB, 4, DecoderKind::OLIVIA, 0, 31.25f},
  {"OLIVIA 40m R1", 7042, RadioModulation::USB, 4, DecoderKind::OLIVIA, -500, 31.25f},
  {"OLIVIA 40m ALT", 7071, RadioModulation::USB, 4, DecoderKind::OLIVIA, 0, 31.25f},
  {"OLIVIA 30m", 10142, RadioModulation::USB, 4, DecoderKind::OLIVIA, -500, 31.25f},
  {"OLIVIA 20m", 14071, RadioModulation::USB, 4, DecoderKind::OLIVIA, 0, 31.25f},
  {"OLIVIA 17m", 18101, RadioModulation::USB, 4, DecoderKind::OLIVIA, 0, 31.25f},
  {"OLIVIA 15m", 21071, RadioModulation::USB, 4, DecoderKind::OLIVIA, 0, 31.25f},
  {"OLIVIA 12m", 24921, RadioModulation::USB, 4, DecoderKind::OLIVIA, 0, 31.25f},
  {"OLIVIA 10m", 28121, RadioModulation::USB, 4, DecoderKind::OLIVIA, 0, 31.25f},
  // Contestia shared narrow digital activity search points from DARC, NOT dedicated calling channels.
  {"CONTESTIA 160m", 1842, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 80m", 3582, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 40m", 7042, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 30m", 10142, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 20m", 14072, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 17m", 18102, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 15m", 21072, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 12m", 24922, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  {"CONTESTIA 10m", 28122, RadioModulation::USB, 4, DecoderKind::CONTESTIA, -500, 31.25f},
  // WSPRnet published USB dial frequencies; 60m availability is regional.
  {"WSPR 160m", 1837, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  {"WSPR 80m", 3569, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  {"WSPR 60m", 5287, RadioModulation::USB, 4, DecoderKind::WSPR, 200, 375.0f/256.0f},
  {"WSPR 40m", 7039, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  {"WSPR 30m", 10139, RadioModulation::USB, 4, DecoderKind::WSPR, -300, 375.0f/256.0f},
  {"WSPR 20m", 14096, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  {"WSPR 17m", 18105, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  {"WSPR 15m", 21095, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  {"WSPR 12m", 24925, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  {"WSPR 10m", 28125, RadioModulation::USB, 4, DecoderKind::WSPR, -400, 375.0f/256.0f},
  // DARC audio centre frequencies and FHC shared search / regional nets,
  // nominal 1500 Hz tone; not exclusive channels.
  {"FELD-HELL FHC 160m", 1842, RadioModulation::USB, 4, DecoderKind::FELDHELL, 0, 122.5f},
  {"FELD-HELL 80m", 3583, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL 40m", 7043, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL 30m", 10143, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL 20m", 14073, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL 17m", 18103, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL 15m", 21073, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL 12m", 24923, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL 10m", 28073, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL FHC 20m", 14062, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL EU 80m", 3591, RadioModulation::USB, 4, DecoderKind::FELDHELL, -500, 122.5f},
  {"FELD-HELL EU 40m", 7085, RadioModulation::USB, 4, DecoderKind::FELDHELL, 0, 122.5f},
  {"FELD-HELL EU 30m", 10144, RadioModulation::USB, 4, DecoderKind::FELDHELL, 0, 122.5f},
  {"FELD-HELL EU 20m", 14068, RadioModulation::USB, 4, DecoderKind::FELDHELL, 0, 122.5f},
  // The actual frequencies are sourced from the existing JS8 Actions list.
  {"JS8 160m", Js8Presets::entries[0].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 80m", Js8Presets::entries[1].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 40m", Js8Presets::entries[2].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 30m", Js8Presets::entries[3].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 20m", Js8Presets::entries[4].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 17m", Js8Presets::entries[5].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 15m", Js8Presets::entries[6].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 12m", Js8Presets::entries[7].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 CB 24", Js8Presets::entries[8].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 CB 25", Js8Presets::entries[9].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
  {"JS8 10m", Js8Presets::entries[10].kHz, RadioModulation::USB, 4, DecoderKind::JS8, 0},
};
struct DecoderFrequencyCategory { const char* name; const char* nameDe; uint8_t firstPreset; uint8_t presetCount; };
static constexpr DecoderFrequencyCategory kDecoderFrequencyCategories[] = {
  {"CW","CW",0,9},{"FT8","FT8",9,10},{"FT4","FT4",19,8},{"RTTY","RTTY",27,5},
  {"DWD / Pinneberg","DWD / Pinneberg",32,9},{"NCDXF Beacons","NCDXF-Baken",41,5},
  {"Time Signals","Zeitzeichen",46,6},{"Shortwave Broadcast","Kurzwellen-Rundfunk",52,8},
  {"SSB QSO","SSB-QSO",60,7},{"Signal / Data","Signal / Datenfunk",67,14},
  {"CB","CB-Funk",81,2},{"WEFAX","WEFAX",83,16},{"NAVTEX","NAVTEX",99,3},{"PSK31","PSK31",102,12},{"PSK63","PSK63",114,9},{"PSK125","PSK125",123,9},{"HF APRS","HF APRS",132,3},{"SSTV","SSTV",135,7},{"OLIVIA 8/250","OLIVIA 8/250",142,12},{"CONTESTIA 8/250","CONTESTIA 8/250",154,9},{"WSPR","WSPR",163,10},{"FELD-HELL","FELD-HELL",173,14},{"JS8","JS8",187,11}
};
static constexpr uint8_t kDecoderFrequencyCategoryCount =
  sizeof(kDecoderFrequencyCategories)/sizeof(kDecoderFrequencyCategories[0]);
static constexpr uint8_t kDecoderFrequencyCategoryPages[] = {30,31,32,33,34,35,36,37,38,39,40,55,56,89,90,91,88,93,95,96,98,100,101};
static constexpr uint8_t kDecoderFrequencyPresetCount =
  sizeof(kDecoderFrequencyPresets) / sizeof(kDecoderFrequencyPresets[0]);

// Preserve the original 102 entries plus the 12 established PSK31 presets.
// The next two complete categories share the existing exclusive PSK service.
inline constexpr uint8_t kPsk31PresetCount=12,kPsk63PresetCount=9,kPsk125PresetCount=9;
constexpr bool psk31PresetInvariant(){
  if(kDecoderFrequencyCategoryCount<16||kDecoderFrequencyPresetCount<132||
     sizeof(kDecoderFrequencyCategoryPages)/sizeof(kDecoderFrequencyCategoryPages[0])!=kDecoderFrequencyCategoryCount)return false;
  const uint8_t first[]={102,114,123},count[]={12,9,9};
  const DecoderKind kind[]={DecoderKind::PSK31,DecoderKind::PSK63,DecoderKind::PSK125};
  const float baud[]={31.25f,62.5f,125.0f};
  for(uint8_t n=0;n<3;++n){
    const auto& group=kDecoderFrequencyCategories[13+n];
    if(group.firstPreset!=first[n]||group.presetCount!=count[n]||kDecoderFrequencyCategoryPages[13+n]!=89+n)return false;
    for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
      const auto& preset=kDecoderFrequencyPresets[i];
      const bool member=i>=first[n]&&i<first[n]+count[n];
      if((preset.decoder==kind[n])!=member)return false;
      if(member&&(preset.modulation!=RadioModulation::USB||preset.recommendedBaud!=baud[n]||preset.bandwidthChoice!=4))return false;
    }
  }
  return true;
}
static_assert(psk31PresetInvariant(),"BPSK frequency collections and Actions invariants");

inline constexpr uint8_t kHfAprsFirstPreset=132,kHfAprsPresetCount=3;
constexpr bool hfAprsPresetInvariant(){
  if(kDecoderFrequencyCategoryCount<17||kDecoderFrequencyPresetCount<135||
     kDecoderFrequencyCategories[16].firstPreset!=kHfAprsFirstPreset||
     kDecoderFrequencyCategories[16].presetCount!=kHfAprsPresetCount||
     kDecoderFrequencyCategoryPages[16]!=88)return false;
  const uint32_t dial[]={10147600,7045200,14103000};
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
    const auto& p=kDecoderFrequencyPresets[i];
    const bool member=i>=kHfAprsFirstPreset&&i<kHfAprsFirstPreset+kHfAprsPresetCount;
    if((p.decoder==DecoderKind::HFAPRS)!=member)return false;
    if(member&&(p.modulation!=RadioModulation::USB||p.recommendedBaud!=300.0f||
      p.bandwidthChoice!=4||static_cast<int32_t>(p.frequencyKHz*1000)+p.bfoOffsetHz!=static_cast<int32_t>(dial[i-kHfAprsFirstPreset])))return false;
  }
  return true;
}
static_assert(hfAprsPresetInvariant(),"HF APRS category and BFO dial invariants");

inline constexpr int8_t decoderFrequencyCategoryForPage(uint8_t page){
  for(uint8_t i=0;i<kDecoderFrequencyCategoryCount;++i)
    if(kDecoderFrequencyCategoryPages[i]==page)return static_cast<int8_t>(i);
  return -1;
}
constexpr bool uniqueDecoderFrequencyPages(){
  for(uint8_t i=0;i<kDecoderFrequencyCategoryCount;++i)
    for(uint8_t j=i+1;j<kDecoderFrequencyCategoryCount;++j)
      if(kDecoderFrequencyCategoryPages[i]==kDecoderFrequencyCategoryPages[j])return false;
  return true;
}
static_assert(uniqueDecoderFrequencyPages(),"Frequency categories must have unique UI pages");

inline constexpr uint8_t kSstvFirstPreset=135,kSstvPresetCount=7;
constexpr bool sstvPresetInvariant(){
  if(kDecoderFrequencyCategoryCount<18||kDecoderFrequencyPresetCount<142||
     kDecoderFrequencyCategories[17].firstPreset!=kSstvFirstPreset||
     kDecoderFrequencyCategories[17].presetCount!=kSstvPresetCount||
     kDecoderFrequencyCategoryPages[17]!=93)return false;
  const uint32_t dial[]={3735,3845,7165,7171,14230,21340,28680};
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
    const auto& p=kDecoderFrequencyPresets[i];
    const bool member=i>=kSstvFirstPreset&&i<kSstvFirstPreset+kSstvPresetCount;
    if((p.decoder==DecoderKind::SSTV)!=member)return false;
    if(member){
      const uint8_t n=i-kSstvFirstPreset;
      if(p.frequencyKHz!=dial[n]||p.modulation!=(n<4?RadioModulation::LSB:RadioModulation::USB)||
         p.bandwidthChoice!=4||p.bfoOffsetHz!=0)return false;
    }
  }
  return true;
}
static_assert(sstvPresetInvariant(),"SSTV frequency collection and sideband invariants");

inline constexpr uint8_t kOliviaPresetCount=12,kContestiaPresetCount=9;
constexpr bool oliviaPresetInvariant(){
  if(kDecoderFrequencyCategoryCount<20||kDecoderFrequencyPresetCount<163)return false;
  const uint8_t first[]={142,154},counts[]={12,9};
  const DecoderKind kinds[]={DecoderKind::OLIVIA,DecoderKind::CONTESTIA};
  const int32_t centers[]={1839000,1827000,3583000,7040500,7043000,7072500,10143000,14072500,18102500,21072500,24922500,28122500,
    1843000,3583000,7043000,10143000,14073000,18103000,21073000,24923000,28123000};
  for(uint8_t n=0;n<2;++n){
    const auto& group=kDecoderFrequencyCategories[18+n];
    if(group.firstPreset!=first[n]||group.presetCount!=counts[n]||kDecoderFrequencyCategoryPages[18+n]!=95+n)return false;
    for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
      const auto& p=kDecoderFrequencyPresets[i];
      const bool member=i>=first[n]&&i<first[n]+counts[n];
      if((p.decoder==kinds[n])!=member)return false;
      if(member&&(p.modulation!=RadioModulation::USB||p.bandwidthChoice!=4||p.recommendedBaud!=31.25f||
         static_cast<int32_t>(p.frequencyKHz*1000)+p.bfoOffsetHz+1500!=centers[i-142]))return false;
    }
  }
  return true;
}
static_assert(oliviaPresetInvariant(),"Olivia/Contestia category, USB dial and 1500 Hz center invariant");

inline constexpr uint8_t kWsprFirstPreset=163,kWsprPresetCount=10;
constexpr bool wsprPresetInvariant(){
  if(kDecoderFrequencyCategoryCount<21||kDecoderFrequencyPresetCount<173||
    kDecoderFrequencyCategories[20].firstPreset!=kWsprFirstPreset||
    kDecoderFrequencyCategories[20].presetCount!=kWsprPresetCount||
    kDecoderFrequencyCategoryPages[20]!=98)return false;
  const int32_t dials[]={1836600,3568600,5287200,7038600,10138700,14095600,18104600,21094600,24924600,28124600};
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
    const auto& p=kDecoderFrequencyPresets[i];
    const bool member=i>=kWsprFirstPreset&&i<kWsprFirstPreset+kWsprPresetCount;
    if((p.decoder==DecoderKind::WSPR)!=member)return false;
    if(member&&(p.modulation!=RadioModulation::USB||p.bandwidthChoice!=4||
      static_cast<int32_t>(p.frequencyKHz*1000)+p.bfoOffsetHz!=dials[i-kWsprFirstPreset]))return false;
  }
  return true;
}
static_assert(wsprPresetInvariant(),"WSPR USB dials and frequency collection invariant");

inline constexpr uint8_t kFeldHellFirstPreset=173,kFeldHellPresetCount=14;
constexpr bool feldHellPresetInvariant(){
  if(kDecoderFrequencyCategoryCount<22||kDecoderFrequencyPresetCount<187||
    kDecoderFrequencyCategories[21].firstPreset!=kFeldHellFirstPreset||
    kDecoderFrequencyCategories[21].presetCount!=kFeldHellPresetCount||
    kDecoderFrequencyCategoryPages[21]!=100)return false;
  const int32_t centers[]={1843500,3584000,7044000,10144000,14074000,18104000,21074000,24924000,28074000,14063000,3592000,7086500,10145500,14069500};
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
    const auto& p=kDecoderFrequencyPresets[i];
    const bool member=i>=kFeldHellFirstPreset&&i<kFeldHellFirstPreset+kFeldHellPresetCount;
    if((p.decoder==DecoderKind::FELDHELL)!=member)return false;
    if(member&&(p.modulation!=RadioModulation::USB||p.bandwidthChoice!=4||p.recommendedBaud!=122.5f||
      static_cast<int32_t>(p.frequencyKHz*1000)+p.bfoOffsetHz+1500!=centers[i-kFeldHellFirstPreset]))return false;
  }
  return true;
}
static_assert(feldHellPresetInvariant(),"Feld-Hell category and 1500 Hz centre invariant");

inline constexpr uint8_t kJs8FirstPreset=187,kJs8PresetCount=11;
constexpr bool js8PresetInvariant(){
  if(Js8Presets::count!=kJs8PresetCount||kDecoderFrequencyCategoryCount<23||
     kDecoderFrequencyPresetCount<198||kDecoderFrequencyCategories[22].firstPreset!=kJs8FirstPreset||
     kDecoderFrequencyCategories[22].presetCount!=kJs8PresetCount||kDecoderFrequencyCategoryPages[22]!=101)return false;
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i){
    const auto& p=kDecoderFrequencyPresets[i];
    const bool member=i>=kJs8FirstPreset&&i<kJs8FirstPreset+kJs8PresetCount;
    if((p.decoder==DecoderKind::JS8)!=member)return false;
    if(member&&(p.frequencyKHz!=Js8Presets::entries[i-kJs8FirstPreset].kHz||
       p.modulation!=RadioModulation::USB||p.bandwidthChoice!=4||p.bfoOffsetHz!=0))return false;
  }
  return true;
}
static_assert(js8PresetInvariant(),"JS8 common and Actions frequencies must agree");
