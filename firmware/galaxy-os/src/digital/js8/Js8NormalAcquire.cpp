// Galaxy OS: recovered independent MIT JS8 receiver groundwork (2026-11-29).
// Host-only until complete interoperability and worker validation.
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
#include "Js8NormalAcquire.h"

#include <math.h>

bool Js8NormalAcquire::search(const int16_t* samples, size_t sampleCount,
                              const Search& cfg, Result& result) {
  result = Result{};
  if (!Js8Mode::valid(cfg.mode) || !samples || !cfg.startStep || !cfg.maxCandidates ||
      !isfinite(cfg.firstToneHz) || !isfinite(cfg.minFrequencyOffsetHz) ||
      !isfinite(cfg.maxFrequencyOffsetHz) || !isfinite(cfg.frequencyStepHz) ||
      cfg.frequencyStepHz <= 0.0f ||
      cfg.maxFrequencyOffsetHz < cfg.minFrequencyOffsetHz ||
      cfg.lastStart < cfg.firstStart ||
      cfg.minimumMatchedPilots > Js8NormalSync::kSyncSymbols ||
      !isfinite(cfg.minimumMeanExpectedToBest) ||
      !isfinite(cfg.minimumMeanExpectedToTotal) ||
      cfg.minimumMeanExpectedToBest < 0.0f ||
      cfg.minimumMeanExpectedToBest > 1.0f ||
      cfg.minimumMeanExpectedToTotal < 0.0f ||
      cfg.minimumMeanExpectedToTotal > 1.0f) return false;

  float bestScore = -1.0f;
  size_t start = cfg.firstStart;
  while (start <= cfg.lastStart &&
         result.candidatesEvaluated < cfg.maxCandidates) {
    float offset = cfg.minFrequencyOffsetHz;
    while (offset <= cfg.maxFrequencyOffsetHz + cfg.frequencyStepHz * 0.001f &&
           result.candidatesEvaluated < cfg.maxCandidates) {
      if(cfg.progress&&!cfg.progress(cfg.progressContext)){result=Result{};return false;}
      ++result.candidatesEvaluated;
      if (start <= sampleCount &&
          sampleCount - start >= Js8Mode::frameSamples(cfg.mode)) {
        const float lowest = cfg.firstToneHz + offset;
        const float highest = lowest + 7.0f * Js8Mode::spacing(cfg.mode);
        if (lowest > 0.0f && highest < Js8NormalSync::kSampleRate * 0.5f) {
          Js8NormalSync::Result metric{};
          if (Js8NormalSync::evaluate(samples, sampleCount, start,
                                      cfg.firstToneHz, offset, metric,cfg.mode)) {
            // Rank pilot agreement first; energy concentration breaks ties.
            const float score =
                static_cast<float>(metric.matchedPilots) * 2.0f +
                metric.meanExpectedToBest + metric.meanExpectedToTotal;
            if (score > bestScore) {
              bestScore = score;
              result.candidateFound = true;
              result.frameStart = start;
              result.frequencyOffsetHz = offset;
              result.sync = metric;
            }
          }
        }
      }
      offset += cfg.frequencyStepHz;
    }
    if (cfg.lastStart - start < cfg.startStep) break;
    start += cfg.startStep;
  }

  result.syncCandidate = result.candidateFound &&
      result.sync.matchedPilots >= cfg.minimumMatchedPilots &&
      result.sync.meanExpectedToBest >= cfg.minimumMeanExpectedToBest &&
      result.sync.meanExpectedToTotal >= cfg.minimumMeanExpectedToTotal;
  return result.candidateFound;
}

#endif
