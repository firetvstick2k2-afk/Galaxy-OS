#pragma once
#include <cstdint>

namespace wspr {
// UTC slot arithmetic uses microseconds, never the displayed local timezone.
inline constexpr int64_t kSlotUs=120000000LL,kValidUtcUs=1700000000000000LL;
inline constexpr int64_t kLeadUs=2000000,kClockToleranceUs=100000;
struct ClockPoint {int64_t utcUs=0,monoUs=0;};
struct SlotPlan {int64_t utcUs=0,monoUs=0,offsetUs=0;};
inline bool planSlot(ClockPoint now,SlotPlan& out){
  if(now.utcUs<kValidUtcUs||now.monoUs<0)return false;
  int64_t target=(now.utcUs/kSlotUs+1)*kSlotUs;
  if(target-now.utcUs<kLeadUs)target+=kSlotUs;
  out={target,now.monoUs+(target-now.utcUs),now.utcUs-now.monoUs};return true;
}
inline bool clockStable(const SlotPlan& plan,ClockPoint now){
  if(now.utcUs<kValidUtcUs||now.monoUs<0)return false;
  const int64_t diff=(now.utcUs-now.monoUs)-plan.offsetUs;
  return diff>=-kClockToleranceUs&&diff<=kClockToleranceUs;
}
inline uint32_t secondsToSlot(const SlotPlan& plan,int64_t monoNow){
  return monoNow<plan.monoUs?static_cast<uint32_t>((plan.monoUs-monoNow+999999)/1000000):0;
}
} // namespace wspr
