#pragma once
#include <cstddef>
// DBFM recovery first copies a firmware image to LittleFS. Preserve the full
// maximum app slot size, plus conservative filesystem overhead on new writes.
namespace StorageBudget {
constexpr size_t kRecoveryReserve=3670016;
constexpr size_t kWriteMargin=128*1024;
inline bool canWrite(size_t capacity,size_t used,size_t additional){
  if(used>capacity)return false;
  const size_t free=capacity-used;
  return free>=kRecoveryReserve+kWriteMargin&&additional<=free-kRecoveryReserve-kWriteMargin;
}
inline bool reserveIntact(size_t capacity,size_t used){
  return used<=capacity&&capacity-used>=kRecoveryReserve;
}
}
