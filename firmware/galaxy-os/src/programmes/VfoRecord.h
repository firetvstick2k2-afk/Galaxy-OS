#pragma once
#include <stdint.h>
#include "../radio/FmRegionOptions.h"
namespace VfoRecord {
struct Slot {
  uint32_t frequency=0;
  uint8_t band=0,mode=0,step=0,bandwidth=0;
};
struct Store {
  uint32_t magic=0x56464f31UL; // VFO1
  Slot slot[2]{};
  uint8_t active=0,version=1,reserved[2]={};
};
static_assert(sizeof(Slot)==8&&sizeof(Store)==24,"VFO NVS layout");
inline bool same(const Slot& a,const Slot& b){
  return a.frequency==b.frequency&&a.band==b.band&&a.mode==b.mode&&a.step==b.step&&a.bandwidth==b.bandwidth;
}
inline bool validShape(const Slot& s){
  return s.frequency&&s.mode<4&&s.step<(s.mode==0?5:4)&&
    s.bandwidth<(s.mode==0?5:s.mode==1?7:6);
}
inline bool validHeader(const Store& s){
  return s.magic==0x56464f31UL&&s.version==1&&s.active<2&&validShape(s.slot[0])&&validShape(s.slot[1]);
}
struct Bounds {uint32_t low,high,quantum;};
inline Bounds fmBounds(uint8_t region){
  const auto spec=FmRegionOptions::at(region);return {spec.lowKHz,spec.highKHz,10};
}
inline Bounds allBounds(uint8_t mode){return mode==1?Bounds{100,30000,1}:(mode==2||mode==3)?Bounds{1800,30000,1}:Bounds{0,0,0};}
inline bool contains(Bounds b,uint32_t f){return b.quantum&&f>=b.low&&f<=b.high&&f%b.quantum==0;}
}
