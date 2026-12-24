#pragma once
#include <stddef.h>
#include <stdint.h>

// RX protocol geometry. NORMAL stays the default. SLOW uses the published
// 30 s/3.125 Hz geometry; pilot values are interoperable protocol numbers,
// confirmed against the pinned E_1_1 reference waveform (blocks 2 and 3).
namespace Js8Mode {
enum class Mode:uint8_t{Normal,Slow};
constexpr bool valid(Mode m){return m==Mode::Normal||m==Mode::Slow;}
constexpr bool slow(Mode m){return m==Mode::Slow;}
constexpr size_t slotSamples(Mode m){return slow(m)?120000u:60000u;}
constexpr size_t symbolSamples(Mode m){return slow(m)?1280u:640u;}
constexpr size_t frameSamples(Mode m){return 79u*symbolSamples(m);}
constexpr size_t hop(Mode m){return symbolSamples(m)/4u;}
constexpr size_t fft(Mode m){return slow(m)?4096u:2048u;}
constexpr size_t bins(Mode m){return slow(m)?1250u:625u;}
constexpr float spacing(Mode m){return slow(m)?3.125f:6.25f;}
constexpr float grid(Mode m){return spacing(m)*0.5f;}
constexpr uint32_t slotUs(Mode m){return slow(m)?30000000u:15000000u;}
constexpr uint8_t minimumPilots(Mode m){return slow(m)?13u:17u;}
constexpr const char* label(Mode m){return slow(m)?"SLOW":"NORMAL";}
inline constexpr uint8_t original[7]={4,2,5,6,1,3,0};
inline constexpr uint8_t modified[3][7]={{0,6,2,3,5,4,1},{1,5,0,2,3,6,4},{2,5,0,6,4,1,3}};
constexpr uint8_t pilot(Mode m,uint8_t block,uint8_t index){return slow(m)?modified[block][index]:original[index];}
}
