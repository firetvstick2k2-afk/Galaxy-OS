#pragma once
#include <stddef.h>
#include <stdint.h>
#include <math.h>

// Reuses the experimental engine's existing FFT/LDPC decode, with no UTC.
// Ring is already full; writeIndex points to its oldest sample. No allocation.
namespace FftOfflineAcquisition {
template <typename Engine>
bool scan(Engine& engine, const int16_t* ring, size_t capacity,
          size_t writeIndex, float& offsetSeconds) {
  if (!ring || writeIndex >= capacity || !engine.initialized()) return false;
  const int blocks = engine.waterfallMaxBlocks(), blockSize = engine.fftBlockSize();
  if (blocks <= 0 || blockSize <= 0 ||
      static_cast<size_t>(blocks) > capacity / static_cast<size_t>(blockSize)) return false;
  if (!engine.startSlot(0, false)) return false;
  const size_t samples = static_cast<size_t>(blocks) * static_cast<size_t>(blockSize);
  size_t first = capacity - writeIndex;
  if (first > samples) first = samples;
  engine.pushSamples(ring + writeIndex, first);
  if (first < samples) engine.pushSamples(ring, samples - first);
  if (!engine.slotReady()) return false;
  engine.decodeSlot();
  if (!engine.resultCount()) return false;
  const float offset = engine.result(0).slotOffsetSeconds;
  if (!isfinite(offset)) return false;
  offsetSeconds = offset;
  return true;
}
}
