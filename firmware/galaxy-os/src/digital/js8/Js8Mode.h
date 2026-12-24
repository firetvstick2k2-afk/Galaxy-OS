#pragma once
#include <stddef.h>
#include <stdint.h>

// RX protocol geometry. NORMAL stays the default. SLOW uses the published
// 30 s/3.125 Hz geometry; pilot values are interoperable protocol numbers,
// confirmed against the pinned E_1_1 reference waveform (blocks 2 and 3).
namespace Js8Mode {
enum class Mode:uint8_t{Normal,Slow,Fast,Turbo,Ultra,Auto};
constexpr uint8_t physicalCount=5;
constexpr bool valid(Mode m){return m==Mode::Normal||m==Mode::Slow||m==Mode::Fast||m==Mode::Turbo||m==Mode::Ultra;}
constexpr bool automatic(Mode m){return m==Mode::Auto;}
constexpr bool validSelection(Mode m){return valid(m)||automatic(m);}
constexpr bool slow(Mode m){return m==Mode::Slow;}
constexpr bool fast(Mode m){return m==Mode::Fast;}
constexpr bool turbo(Mode m){return m==Mode::Turbo;}
constexpr bool ultra(Mode m){return m==Mode::Ultra;}
constexpr bool modifiedPilots(Mode m){return m!=Mode::Normal;}
constexpr size_t slotSamples(Mode m){return (slow(m)||automatic(m))?120000u:fast(m)?40000u:turbo(m)?24000u:ultra(m)?16000u:60000u;}
constexpr size_t symbolSamples(Mode m){return slow(m)?1280u:fast(m)?400u:turbo(m)?200u:ultra(m)?128u:640u;}
constexpr size_t frameSamples(Mode m){return 79u*symbolSamples(m);}
constexpr size_t hop(Mode m){return symbolSamples(m)/4u;}
constexpr size_t fft(Mode m){return slow(m)?4096u:turbo(m)?1024u:ultra(m)?512u:2048u;}
constexpr size_t bins(Mode m){return slow(m)?1250u:fast(m)?391u:turbo(m)?196u:ultra(m)?126u:625u;}
constexpr float spacing(Mode m){return slow(m)?3.125f:fast(m)?10.0f:turbo(m)?20.0f:ultra(m)?31.25f:6.25f;}
constexpr float grid(Mode m){return spacing(m)*0.5f;}
constexpr uint32_t slotUs(Mode m){return static_cast<uint32_t>(slotSamples(m)*250u);}
// Published nominal start delays: NORMAL/SLOW 500 ms, FAST 200 ms,
// TURBO/ULTRA 100 ms. Offline phase search steps are less than slot slack.
constexpr uint32_t expectedStart(Mode m){return fast(m)?800u:(turbo(m)||ultra(m))?400u:2000u;}
constexpr uint32_t offlineSlip(Mode m){return (ultra(m)||automatic(m))?4000u:8000u;}
constexpr uint8_t minimumPilots(Mode m){return modifiedPilots(m)?13u:17u;}
constexpr const char* label(Mode m){return automatic(m)?"AUTO":slow(m)?"SLOW":fast(m)?"FAST":turbo(m)?"TURBO":ultra(m)?"ULTRA":"NORMAL";}
inline constexpr uint8_t original[7]={4,2,5,6,1,3,0};
inline constexpr uint8_t modified[3][7]={{0,6,2,3,5,4,1},{1,5,0,2,3,6,4},{2,5,0,6,4,1,3}};
constexpr uint8_t pilot(Mode m,uint8_t block,uint8_t index){return modifiedPilots(m)?modified[block][index]:original[index];}
}
