#pragma once
#include "Js8NormalAcquire.h"
#include "Js8NormalDemod.h"
#include "Js8NormalCrc12.h"

// Host-only interoperable physical-layer milestone, not a finished decoder.
// No payload is exposed as text or accepted as a corrected frame.
class Js8NormalReceiver {
public:
  struct Result {
    Js8NormalAcquire::Result acquisition{};
    Js8NormalDemod::Result demodulation{};
    float channelLlr[Js8NormalDemod::kCodewordBits]{};
    uint8_t diagnosticPayload[Js8NormalCrc12::kPayloadBits]{};
    uint8_t flags=0;
    bool synchronized=false;
    bool softBitsReady=false;
    bool crcMatched=false; // systematic hard bits only, NOT full FEC verification
  };
  static bool receive(const int16_t* slotSamples,size_t sampleCount,
                      const Js8NormalAcquire::Search& search,Result& result);
};
