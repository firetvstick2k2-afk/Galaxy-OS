// Adapted orchestration from the independent ATS MIT implementation.
// The old unverified payload-text decoder is intentionally not imported.
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
#include "Js8NormalReceiver.h"
#include <math.h>

bool Js8NormalReceiver::receive(const int16_t* slotSamples,size_t sampleCount,
                               const Js8NormalAcquire::Search& search,Result& result){
  result=Result{};
  if(!slotSamples||!Js8Mode::valid(search.mode)||sampleCount<Js8Mode::frameSamples(search.mode))return false;
  if(!Js8NormalAcquire::search(slotSamples,sampleCount,search,result.acquisition))return true;
  if(!result.acquisition.syncCandidate)return true;
  result.synchronized=true;
  result.softBitsReady=Js8NormalDemod::demodulate(slotSamples,sampleCount,
      result.acquisition.frameStart,search.firstToneHz,result.acquisition.frequencyOffsetHz,
      result.channelLlr,result.demodulation,search.mode);
  if(!result.softBitsReady)return false;
  uint8_t hard[Js8NormalCrc12::kCodewordBits]{};
  for(size_t i=0;i<Js8NormalCrc12::kCodewordBits;++i){
    if(!isfinite(result.channelLlr[i]))return false;
    hard[i]=result.channelLlr[i]<0.0f?1:0;
  }
  result.crcMatched=Js8NormalCrc12::extractAndVerify(hard,sizeof(hard),result.diagnosticPayload,result.flags);
  // Even when CRC matches, parity is not verified: no production message.
  return true;
}
#endif
