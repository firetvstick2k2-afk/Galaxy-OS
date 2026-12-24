#pragma once

#include "Js8NormalSync.h"
#include <stddef.h>
#include <stdint.h>

class Js8NormalAcquire {
public:
  struct Search {
    Js8Mode::Mode mode=Js8Mode::Mode::Normal;
    size_t firstStart = 0;
    size_t lastStart = 0;
    size_t startStep = 640;
    float firstToneHz = 1000.0f;
    float minFrequencyOffsetHz = -2.5f;
    float maxFrequencyOffsetHz = 2.5f;
    float frequencyStepHz = 1.25f;
    uint32_t maxCandidates = 256;
    bool (*progress)(void*) = nullptr;
    void* progressContext = nullptr;
    uint8_t minimumMatchedPilots = 15;
    float minimumMeanExpectedToBest = 0.55f;
    float minimumMeanExpectedToTotal = 0.25f;
  };

  struct Result {
    bool candidateFound = false;
    bool syncCandidate = false;
    size_t frameStart = 0;
    float frequencyOffsetHz = 0.0f;
    uint32_t candidatesEvaluated = 0;
    Js8NormalSync::Result sync{};
  };

  // Bounded candidate ranking only. A candidate is not a decoded message.
  static bool search(const int16_t* samples, size_t sampleCount,
                     const Search& cfg, Result& result);
};
