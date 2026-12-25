#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace olivia {
// One producer (ADC), one consumer (DSP). Bounded, no overwrite and no
// capture-side locks. Publish only whole 16-ms blocks; copy before release.
struct SampleBlock {
  static constexpr size_t kSamples=64;
  uint32_t epoch=0;
  int16_t samples[kSamples]{};
};
class SampleQueue {
public:
  static constexpr uint32_t kCapacity=16;
  bool push(const SampleBlock& block){
    const uint32_t w=write_.load(std::memory_order_relaxed);
    if(w-read_.load(std::memory_order_acquire)>=kCapacity)return false;
    blocks_[w&(kCapacity-1)]=block;
    write_.store(w+1,std::memory_order_release);
    return true;
  }
  bool pop(SampleBlock& block){
    const uint32_t r=read_.load(std::memory_order_relaxed);
    if(r==write_.load(std::memory_order_acquire))return false;
    block=blocks_[r&(kCapacity-1)];
    read_.store(r+1,std::memory_order_release);
    return true;
  }
private:
  static_assert((kCapacity&(kCapacity-1))==0,"power-of-two queue");
  SampleBlock blocks_[kCapacity]{};
  std::atomic<uint32_t> write_{0},read_{0};
};
static_assert(sizeof(SampleQueue)<=2304,"bounded ADC queue");
} // namespace olivia
