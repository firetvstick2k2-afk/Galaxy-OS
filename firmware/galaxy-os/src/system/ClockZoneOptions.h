#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

// Stable persisted codes: 0 retains Europe/Berlin automatic CET/CEST;
// a fixed UTC offset is represented by its signed quarter-hours plus 49.
// The fixed choices match the ATS MiniDev offset table, including non-hour zones.
namespace ClockZoneOptions {
constexpr uint8_t kAutomatic = 0;
constexpr uint8_t kBias = 49;
constexpr char kAutomaticTz[] = "CET-1CEST,M3.5.0/2,M10.5.0/3";
constexpr int8_t kFixedQuarters[] = {-48,-44,-40,-38,-36,-32,-28,-24,-20,-16,-14,-12,-10,-8,-4,0,4,8,12,14,16,18,20,22,23,24,26,28,32,35,36,38,40,42,44,48,51,52,55,56};
inline bool valid(uint8_t code) {
  if(code==kAutomatic) return true;
  for(int8_t offset:kFixedQuarters) if(code==offset+kBias) return true;
  return false;
}
inline int8_t quarterHours(uint8_t code) {
  return static_cast<int8_t>(static_cast<int>(code)-kBias);
}
inline bool formatPosix(uint8_t code,char* output,size_t capacity) {
  if(!output || !capacity || !valid(code)) return false;
  int count;
  if(code==kAutomatic) count=snprintf(output,capacity,"%s",kAutomaticTz);
  else {
    const int quarters=quarterHours(code);
    const int magnitude=quarters<0?-quarters:quarters;
    count=snprintf(output,capacity,"UTC%c%d:%02d",quarters>0?'-':'+',magnitude/4,(magnitude%4)*15);
  }
  return count>=0 && static_cast<size_t>(count)<capacity;
}
}
