#pragma once
#include "DecoderFrequencyList.h"
#include "../locale/ProgramText.h"
#include <cstring>

// User-visible labels only; preserve the canonical preset identity used by
// tuning, preview, diagnostics and the existing decoder sessions.
namespace DecoderFrequencyPresentation {
inline const char* label(const DecoderFrequencyPreset& preset) {
  using namespace GalaxyLocale::ProgramText;
  if(std::strcmp(preset.label,"NCDXF BEACON 20m")==0)return PresetBeacon20;
  if(std::strcmp(preset.label,"NCDXF BEACON 17m")==0)return PresetBeacon17;
  if(std::strcmp(preset.label,"NCDXF BEACON 15m")==0)return PresetBeacon15;
  if(std::strcmp(preset.label,"NCDXF BEACON 12m")==0)return PresetBeacon12;
  if(std::strcmp(preset.label,"NCDXF BEACON 10m")==0)return PresetBeacon10;
  if(std::strcmp(preset.label,"WWV TEST 25 MHz")==0)return PresetWwvTest;
  if(std::strcmp(preset.label,"KURZWELLE 3.950")==0)return PresetSw3950;
  if(std::strcmp(preset.label,"60m BC / UTILITY")==0)return PresetSw60;
  if(std::strcmp(preset.label,"49m BROADCAST")==0)return PresetSw49;
  if(std::strcmp(preset.label,"41m BROADCAST")==0)return PresetSw41;
  if(std::strcmp(preset.label,"31m BROADCAST")==0)return PresetSw31;
  if(std::strcmp(preset.label,"25m BROADCAST")==0)return PresetSw25;
  if(std::strcmp(preset.label,"19m BROADCAST")==0)return PresetSw19;
  if(std::strcmp(preset.label,"16m BROADCAST")==0)return PresetSw16;
  if(std::strcmp(preset.label,"V32 NUMBERS")==0)return PresetV32Numbers;
  if(std::strcmp(preset.label,"V32 ALTERNATE")==0)return PresetV32Alt;
  if(std::strcmp(preset.label,"HF DATA HUNT 10.150")==0)return PresetData10150;
  if(std::strcmp(preset.label,"HF DATA HUNT 14.070")==0)return PresetData14070;
  if(std::strcmp(preset.label,"HF DATA HUNT 21.070")==0)return PresetData21070;
  if(std::strcmp(preset.label,"RUSSIA PIP DAY")==0)return PresetPipDay;
  if(std::strcmp(preset.label,"RUSSIA PIP NIGHT")==0)return PresetPipNight;
  if(std::strcmp(preset.label,"RUSSIA SQUEAKY DAY")==0)return PresetSqueakyDay;
  if(std::strcmp(preset.label,"RUSSIA SQUEAKY NIGHT")==0)return PresetSqueakyNight;
  if(std::strcmp(preset.label,"HFGCS NIGHT")==0)return PresetHfgcsNight;
  if(std::strcmp(preset.label,"HFGCS PRIMARY")==0)return PresetHfgcsPrimary;
  if(std::strcmp(preset.label,"HFGCS DAY")==0)return PresetHfgcsDay;
  if(std::strcmp(preset.label,"CB KANAL 24")==0)return PresetCb24;
  if(std::strcmp(preset.label,"CB KANAL 25")==0)return PresetCb25;
  if(std::strcmp(preset.label,"JAPAN JMH Tokyo 3620.6")==0)return PresetFax3621;
  if(std::strcmp(preset.label,"CHINA XSQ Guangzhou 4197.85")==0)return PresetFax4198;
  if(std::strcmp(preset.label,"SOUTH KOREA HLL2 Seoul 5855.6")==0)return PresetFax5856;
  if(std::strcmp(preset.label,"THAILAND HSW64 Bangkok 7393.1")==0)return PresetFax7393;
  if(std::strcmp(preset.label,"SOUTH KOREA HLL2 Seoul 7431.6")==0)return PresetFax7432;
  if(std::strcmp(preset.label,"JAPAN JMH Tokyo 7793.1")==0)return PresetFax7793;
  if(std::strcmp(preset.label,"GERMANY DDK3 Hamburg 7878.1")==0)return PresetFax7878;
  if(std::strcmp(preset.label,"CHINA XSQ Guangzhou 8410.6")==0)return PresetFax8411;
  if(std::strcmp(preset.label,"USA NMC Pt Reyes 8680.1")==0)return PresetFax8680;
  if(std::strcmp(preset.label,"SOUTH KOREA HLL2 Seoul 9163.1")==0)return PresetFax9163;
  if(std::strcmp(preset.label,"USA KVM70 Honolulu 9980.6")==0)return PresetFax9981;
  if(std::strcmp(preset.label,"AUSTRALIA VMC 11028.1")==0)return PresetFax11028;
  if(std::strcmp(preset.label,"CHINA XSQ Guangzhou 12627.35")==0)return PresetFax12627;
  if(std::strcmp(preset.label,"USA NMC Pt Reyes 12784.1")==0)return PresetFax12784;
  if(std::strcmp(preset.label,"AUSTRALIA VMC 13918.1")==0)return PresetFax13918;
  if(std::strcmp(preset.label,"JAPAN JMH Tokyo 13986.6")==0)return PresetFax13987;
  if(std::strcmp(preset.label,"NAVTEX 518 kHz International")==0)return PresetNav518;
  if(std::strcmp(preset.label,"NAVTEX 490 kHz National")==0)return PresetNav490;
  return preset.label;
}
}
