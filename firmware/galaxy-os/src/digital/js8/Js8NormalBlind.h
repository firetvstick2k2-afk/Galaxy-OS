#pragma once
#include "Js8Mode.h"
#include <cstddef>
#include <cstdint>

// Bounded coarse search for selected slot geometry. Caller owns the shared
// scratch; on-device it resides in PSRAM.
class Js8NormalBlind {
public:
  static constexpr size_t kSlotSamples=60000, kWindow=640, kHop=160, kFft=2048;
  static constexpr size_t kRows=(kSlotSamples-kWindow)/kHop+1, kBins=625, kMaxCandidates=8;
  struct Workspace {
    static constexpr size_t maxFft=4096,maxWindow=1280,maxBins=1250;
    // Packed rows use the selected bin stride; SLOW is the largest matrix.
    uint8_t spectrum[kRows*maxBins];
    float real[maxFft],imag[maxFft],window[maxWindow];
    float cosTable[maxFft/2],sinTable[maxFft/2];
    uint16_t bitReverse[maxFft];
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
  static bool discover(const int16_t* samples,size_t count,Workspace& workspace,Result& result,Progress progress=nullptr,void* context=nullptr,Js8Mode::Mode mode=Js8Mode::Mode::Normal);
};
