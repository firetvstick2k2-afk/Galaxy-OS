#pragma once
#include <stdint.h>

// Receiver FM band profiles; preserve legacy region IDs (EU/AU=0, US=1,
// Japan=2). FULL is the Galaxy default and uses the European 50us deemphasis.
namespace FmRegionOptions {
constexpr uint8_t kDefault=3,kCount=4;
struct Spec {uint32_t lowKHz,highKHz;uint16_t stepKHz;uint8_t deEmphasis;};
static constexpr Spec profiles[kCount]={
  {87500,108000,100,2},{87900,107900,200,1},{76000,95000,100,2},{64000,108000,100,2}
};
inline constexpr bool valid(uint8_t region){return region<kCount;}
inline constexpr Spec at(uint8_t region){return profiles[valid(region)?region:kDefault];}
inline constexpr bool contains(uint8_t region,uint32_t kHz){return kHz>=at(region).lowKHz&&kHz<=at(region).highKHz&&kHz%10==0;}
}
