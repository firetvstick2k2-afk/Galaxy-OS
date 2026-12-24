#include "FmAudioFftService.h"
#include <math.h>
#include <string.h>
#include <new>
#include "../system/MemoryManager.h"

bool FmAudioFftService::enter(AudioCaptureService& capture, bool live) {
  if (active_) return capture_ == &capture && liveMode()==live;
  if (attempted_) return false;
  attempted_ = true;
#if defined(LILYGO_SI473X)
  (void)capture; (void)live;
  return false;
#else
  if (live) {
    void* memory=MemoryManager::allocate(sizeof(LiveState),MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT,"Live waterfall");
    if(!memory)return false;
    live_=new (memory) LiveState{};
  }
  if (!capture.begin()) { if(live_){live_->~LiveState();MemoryManager::deallocate(live_);live_=nullptr;} return false; }
  capture_ = &capture;
  portENTER_CRITICAL(&mux_);
  memset(sampleRing_, 0, sizeof(sampleRing_));
  memset(waterfall_, 0, sizeof(waterfall_));
  memset(smoothedBins_, 0, sizeof(smoothedBins_));
  samplesSeen_ = lastFrameAt_ = 0;
  lastFrequencyKHz_ = 0;
  holdRowsUntilMs_ = 0;
  nextRow_ = rowsFilled_ = 0;
  haveSmoothedBins_ = false;
  portEXIT_CRITICAL(&mux_);
  if (!capture_->subscribe(this, onAudioSamples)) {
    capture_ = nullptr;
    if(live_){live_->~LiveState();MemoryManager::deallocate(live_);live_=nullptr;}
    return false;
  }
  active_ = true;
  return true;
#endif
}

void FmAudioFftService::exit() {
  active_ = false;
  if (capture_) capture_->unsubscribe(this);
  capture_ = nullptr;
  if(live_){live_->~LiveState();MemoryManager::deallocate(live_);live_=nullptr;}
  attempted_ = false;
}

void FmAudioFftService::onAudioSamples(void* context, const int16_t* samples, size_t count, int64_t utcStartMicros) {
  (void)utcStartMicros;
  if (!context || !samples) return;
  static_cast<FmAudioFftService*>(context)->pushSamples(samples, count);
}

void FmAudioFftService::pushSamples(const int16_t* samples, size_t count) {
  if (!active_ || !samples) return;
  portENTER_CRITICAL(&mux_);
  for (size_t i = 0; i < count; ++i) {
    sampleRing_[samplesSeen_ % kFftSize] = samples[i];
    ++samplesSeen_;
  }
  portEXIT_CRITICAL(&mux_);
}

void FmAudioFftService::update(int16_t rssi, uint32_t frequencyKHz) {
  if (!active_) return;
  if (!live_ && frequencyKHz && lastFrequencyKHz_ && frequencyKHz != lastFrequencyKHz_) {
    // Keep the previous picture visible while the tuner settles; don't draw
    // the muted retune transient as a full-width blank/noise band.
    holdRowsUntilMs_ = millis() + 220;
    haveSmoothedBins_ = false;
  }
  if (frequencyKHz) lastFrequencyKHz_ = frequencyKHz;

  uint32_t seen = 0;
  portENTER_CRITICAL(&mux_);
  seen = samplesSeen_;
  portEXIT_CRITICAL(&mux_);
  if (seen < kFftSize || seen - lastFrameAt_ < (live_?LiveWaterfall::kHopSamples:kSamplesPerRow)) return;
  lastFrameAt_ = seen;
  if(live_)processLiveFrame();else processFrame(rssi);
}

void FmAudioFftService::processLiveFrame(){
  // Only the visualizer uses these on-demand PSRAM work arrays. Leave the
  // normal loop stack and original decoder/capture services untouched.
  if(!live_)return;
  portENTER_CRITICAL(&mux_);
  const uint32_t end=samplesSeen_;
  if(end<kFftSize){portEXIT_CRITICAL(&mux_);return;}
  for(size_t i=0;i<kFftSize;++i)
    live_->real[i]=static_cast<float>(sampleRing_[(end-kFftSize+i)%kFftSize]);
  portEXIT_CRITICAL(&mux_);
  memset(live_->imag,0,sizeof(live_->imag));
  LiveWaterfall::window(live_->real);
  LiveWaterfall::transform(live_->real,live_->imag);
  live_->contrast.consume(live_->real,live_->imag,live_->measured);
  live_->history.add(live_->measured);
  const uint32_t now=millis();
  if(!live_->rateAt){live_->rateAt=now;live_->rateGeneration=live_->history.generation;}
  else if(now-live_->rateAt>=1000){
    live_->history.measuredRowsPerSec=static_cast<uint16_t>((live_->history.generation-live_->rateGeneration)*1000UL/(now-live_->rateAt));
    live_->rateAt=now;live_->rateGeneration=live_->history.generation;
  }
}

void FmAudioFftService::processFrame(int16_t rssi) {
  (void)rssi; // RF RSSI must not be used as an audio-level control.
  float real[kFftSize]{};
  float imag[kFftSize]{};
  portENTER_CRITICAL(&mux_);
  const uint32_t end = samplesSeen_;
  if (end < kFftSize) {
    portEXIT_CRITICAL(&mux_);
    return;
  }

  // Copy only the ADC samples under lock. All window/FFT/math runs outside
  // the critical section so the shared audio callback is never blocked by it.
  for(size_t i=0;i<kFftSize;++i)
    real[i]=static_cast<float>(sampleRing_[(end-kFftSize+i)%kFftSize]);
  portEXIT_CRITICAL(&mux_);
  static_assert(kFftSize==LiveWaterfall::kFftSize,"FFT visualization length");
  LiveWaterfall::window(real);
  LiveWaterfall::transform(real,imag);

  uint8_t row[kBins]{};
  for (size_t bin = 0; bin < kBins; ++bin) {
    const size_t first = 1 + bin * 4;
    float power = 0.0f;
    for (size_t n = 0; n < 4; ++n)
      power += real[first + n] * real[first + n] + imag[first + n] * imag[first + n];
    // Convert the FFT magnitude back to a fraction of ADC full scale.
    // The input samples are raw 12-bit ADC readings (0..4095), not
    // signed 16-bit audio. A Hann window has a coherent gain of ~0.5;
    // for a sinusoid its FFT peak is therefore approximately A*N/4.
    // Averaging four neighbouring bins keeps the display less speckled.
    const float magnitude = sqrtf(power * 0.25f) /
                            (static_cast<float>(kFftSize) * 0.25f * 2048.0f);
    const float dbfs = 20.0f * log10f(magnitude + 0.000003f);

    // Display range: -84 dBFS (near black) to -18 dBFS (bright).
    // This leaves ordinary low-level noise dark instead of clipping
    // almost every bin into the white end of the palette.
    const float target = constrain((dbfs + 84.0f) * (255.0f / 66.0f), 0.0f, 255.0f);
    if (!haveSmoothedBins_) smoothedBins_[bin] = target;
    else {
      const float alpha = target > smoothedBins_[bin] ? 0.48f : 0.20f;
      smoothedBins_[bin] += (target - smoothedBins_[bin]) * alpha;
    }
    row[bin] = static_cast<uint8_t>(constrain(static_cast<int>(smoothedBins_[bin] + 0.5f), 0, 255));
  }
  haveSmoothedBins_ = true;

  // Freeze the existing waterfall during the brief RF retune gap.
  if (static_cast<int32_t>(millis() - holdRowsUntilMs_) < 0) return;

  portENTER_CRITICAL(&mux_);
  memcpy(waterfall_[nextRow_], row, sizeof(row));
  nextRow_ = static_cast<uint8_t>((nextRow_ + 1) % kRows);
  if (rowsFilled_ < kRows) ++rowsFilled_;
  portEXIT_CRITICAL(&mux_);
}

void FmAudioFftService::copyWaterfall(uint8_t* destination) const {
  if (!destination) return;
  portENTER_CRITICAL(&mux_);
  const uint8_t first = rowsFilled_ == kRows ? nextRow_ : 0;
  for (uint8_t row = 0; row < kRows; ++row) {
    const uint8_t source = static_cast<uint8_t>((first + row) % kRows);
    if (row < rowsFilled_) memcpy(destination + static_cast<size_t>(row) * kBins, waterfall_[source], kBins);
    else memset(destination + static_cast<size_t>(row) * kBins, 0, kBins);
  }
  portEXIT_CRITICAL(&mux_);
}


bool FmAudioFftService::copyLatestBins(uint8_t* destination) const {
  if(!destination)return false;
  portENTER_CRITICAL(&mux_);
  const bool ready=rowsFilled_!=0;
  if(ready)memcpy(destination,waterfall_[(nextRow_+kRows-1)%kRows],kBins);
  else memset(destination,0,kBins);
  portEXIT_CRITICAL(&mux_);
  return ready;
}
