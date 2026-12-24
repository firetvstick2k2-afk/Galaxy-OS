#pragma once
#include <cstddef>
#include <cstdint>

// Fixed NORMAL-slot coarse search. Caller owns the scratch; on-device use
// will require PSRAM, bounded time slices and worker lifecycle validation.
class Js8NormalBlind {
public:
  static constexpr size_t kSlotSamples=60000, kWindow=640, kHop=160, kFft=2048;
  static constexpr size_t kRows=(kSlotSamples-kWindow)/kHop+1, kBins=625, kMaxCandidates=8;
  struct Workspace {
    uint8_t spectrum[kRows][kBins];
    float real[kFft],imag[kFft],window[kWindow];
    float cosTable[kFft/2],sinTable[kFft/2];
    uint16_t bitReverse[kFft];
  };
  struct Candidate {
    size_t start=0;
    float firstToneHz=0;
    int32_t score=0;
    uint8_t matched=0;
  };
  struct Result {
    Candidate candidates[kMaxCandidates]{};
    size_t count=0;
  };
  using Progress=bool(*)(void*);
  static bool discover(const int16_t* samples,size_t count,Workspace& workspace,Result& result,Progress progress=nullptr,void* context=nullptr);
};
