#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace psk31 {

// Binary PSK modes only. No FEC, QPSK or simultaneous multi-decoding.
enum class Mode:uint8_t { Bpsk31=0,Bpsk63=1,Bpsk125=2 };
inline constexpr bool validMode(Mode m){return static_cast<uint8_t>(m)<=2;}
inline constexpr unsigned samplesPerSymbol(Mode m){return m==Mode::Bpsk125?32:m==Mode::Bpsk63?64:128;}
inline constexpr float baudRate(Mode m){return 4000.0f/static_cast<float>(samplesPerSymbol(m));}
inline constexpr const char* modeLabel(Mode m){return m==Mode::Bpsk125?"PSK125":m==Mode::Bpsk63?"PSK63":"PSK31";}
inline constexpr Mode modeForBaud(float baud){return baud==125.0f?Mode::Bpsk125:baud==62.5f?Mode::Bpsk63:Mode::Bpsk31;}

// ASCII mapping from joaquimorg/ham_decoder (MIT, see notice adjacent).
// Pinned revision 13c8934b52e93728ee01f5efc85ce015f6fbdd2f.
// Numerical representation of the Varicode protocol's published codewords.
inline constexpr uint16_t kVaricode[128] = {
  0b1010101011, 0b1011011011, 0b1011101101, 0b1101110111, 0b1011101011, 0b1101011111, 0b1011101111, 0b1011111101,
  0b1011111111, 0b11101111, 0b11101, 0b1101101111, 0b1011011101, 0b11111, 0b1101110101, 0b1110101011,
  0b1011110111, 0b1011110101, 0b1110101101, 0b1110101111, 0b1101011011, 0b1101101011, 0b1101101101, 0b1101010111,
  0b1101111011, 0b1101111101, 0b1110110111, 0b1101010101, 0b1101011101, 0b1110111011, 0b1011111011, 0b1101111111,
  0b1, 0b111111111, 0b101011111, 0b111110101, 0b111011011, 0b1011010101, 0b1010111011, 0b101111111,
  0b11111011, 0b11110111, 0b101101111, 0b111011111, 0b1110101, 0b110101, 0b1010111, 0b110101111,
  0b10110111, 0b10111101, 0b11101101, 0b11111111, 0b101110111, 0b101011011, 0b101101011, 0b110101101,
  0b110101011, 0b110110111, 0b11110101, 0b110111101, 0b111101101, 0b1010101, 0b111010111, 0b1010101111,
  0b1010111101, 0b1111101, 0b11101011, 0b10101101, 0b10110101, 0b1110111, 0b11011011, 0b11111101,
  0b101010101, 0b1111111, 0b111111101, 0b101111101, 0b11010111, 0b10111011, 0b11011101, 0b10101011,
  0b11010101, 0b111011101, 0b10101111, 0b1101111, 0b1101101, 0b101010111, 0b110110101, 0b101011101,
  0b101110101, 0b101111011, 0b1010101101, 0b111110111, 0b111101111, 0b111111011, 0b1010111111, 0b101101101,
  0b1011011111, 0b1011, 0b1011111, 0b101111, 0b101101, 0b11, 0b111101, 0b1011011,
  0b101011, 0b1101, 0b111101011, 0b10111111, 0b11011, 0b111011, 0b1111, 0b111,
  0b111111, 0b110111111, 0b10101, 0b10111, 0b101, 0b110111, 0b1111011, 0b1101011,
  0b11011111, 0b1011101, 0b111010101, 0b1010110111, 0b110111011, 0b1010110101, 0b1011010111, 0b1110110101,
};

class VaricodeRx {
public:
  void reset() { word_=0; bits_=0; zeros_=0; discard_=false; }
  // Returns an ASCII character or -1. Invalid/oversized words are discarded
  // through the next separator, never decoded as a spurious valid suffix.
  int pushDecodedBit(bool one) {
    if (!one) {
      if (zeros_ < 2) ++zeros_;
      if (zeros_ != 2) return -1;
      int ch=-1;
      if (!discard_ && bits_) {
        for (unsigned i=0; i<128; ++i)
          if (kVaricode[i]==word_) { ch=static_cast<int>(i); break; }
      }
      word_=0; bits_=0; discard_=false;
      return ch;
    }
    const unsigned add=(zeros_==1 && bits_)?2:1;
    zeros_=0;
    if (discard_ || bits_+add>10) { discard_=true; return -1; }
    word_=static_cast<uint16_t>((word_<<add)|1u);
    bits_+=add;
    return -1;
  }
  void invalidate() { word_=0; bits_=0; zeros_=0; discard_=true; }
private:
  uint16_t word_=0;
  unsigned bits_=0, zeros_=0;
  bool discard_=false;
};

// Fixed-storage, selectable single-channel BPSK31/63/125 RX. No Arduino, hardware, allocation,
// transmission, callbacks into existing decoder cores or real-time scheduling.
// 4 kHz samples; 128/64/32 samples/symbol. A tone is selected manually by the caller;
// differential frequency tracking is limited to offsets within +/- baud/4.
// First implementation acquires on the standard alternating preamble; fixed
// nominal symbol clock after acquisition. Real receiver testing is required.
class Decoder {
public:
  static constexpr unsigned kSampleRate=4000;
  static constexpr unsigned kSamplesPerSymbol=128;
  static constexpr float kBaud=31.25f;
  using CharSink=void (*)(void*,char);

  bool configure(float tone, CharSink sink, void* context, Mode mode=Mode::Bpsk31) {
    if (!std::isfinite(tone) || tone<300.0f || tone>1700.0f || !sink || !validMode(mode))
      return false;
    *this=Decoder{};
    tone_=tone; sink_=sink; context_=context;
    mode_=mode; symbolSamples_=samplesPerSymbol(mode); blockSamples_=symbolSamples_/kPhases;
    const float a=2.0f*kPi*tone/static_cast<float>(kSampleRate);
    stepI_=std::cos(a); stepQ_=-std::sin(a);
    return true;
  }
  void reset() { if (sink_) configure(tone_,sink_,context_,mode_); }
  Mode mode()const{return mode_;}
  bool locked() const { return locked_; }
  float frequencyErrorHz() const { return locked_ ? phaseError_*baudRate(mode_)/(2.0f*kPi) : 0.0f; }

  // Raw 12-bit ADC counts from the caller (int16_t storage); removes DC.
  void consume(const int16_t* samples, size_t count) {
    if (!sink_ || !samples) return;
    for (size_t n=0;n<count;++n) {
      const float x=static_cast<float>(samples[n])/2048.0f;
      if (!haveDc_) { dc_=x; haveDc_=true; }
      const float a=x-dc_; dc_+=0.002f*a;
      block_.i+=a*oscI_; block_.q+=a*oscQ_; block_.p+=a*a;
      const float nextI=oscI_*stepI_-oscQ_*stepQ_;
      oscQ_=oscI_*stepQ_+oscQ_*stepI_; oscI_=nextI;
      if (++samplesInBlock_==blockSamples_) {
        samplesInBlock_=0;
        // Bound numerical oscillator drift at each timing block.
        const float norm=std::sqrt(oscI_*oscI_+oscQ_*oscQ_);
        if (norm>0.0f) { oscI_/=norm; oscQ_/=norm; }
        blockComplete();
      }
    }
  }

private:
  static constexpr float kPi=3.14159265358979323846f;
  static constexpr unsigned kPhases=8;
  struct IQP { float i=0,q=0,p=0; };
  struct Candidate {
    float i=0,q=0, energy=0, err=0;
    unsigned reversals=0;
    bool previous=false;
  };

  void blockComplete() {
    // Every 16/8/4 input samples, the ring holds a full symbol of baseband.
    // Recompute the sum from 8 blocks to avoid long-run cancellation drift.
    ring_[position_]=block_; block_={};
    const unsigned phase=position_;
    position_=(position_+1)%kPhases;
    if (filled_<kPhases) ++filled_;
    if (filled_!=kPhases) return;
    IQP z{};
    for (const auto& b:ring_) { z.i+=b.i; z.q+=b.q; z.p+=b.p; }
    const float energy=z.i*z.i+z.q*z.q;
    const float coherence=z.p>1e-7f ? energy/(z.p*symbolSamples_) : 0.0f;
    Candidate& c=candidates_[phase];
    if (locked_) {
      if (phase==selected_) decodeSymbol(z,coherence,c);
    } else {
      acquire(z,energy,coherence,c);
      if (phase==kPhases-1) {
        int best=-1;
        for (unsigned i=0;i<kPhases;++i)
          if (candidates_[i].reversals>=16 &&
              (best<0 || candidates_[i].energy>candidates_[static_cast<unsigned>(best)].energy))
            best=static_cast<int>(i);
        if (best>=0) {
          selected_=static_cast<unsigned>(best); locked_=true;
          phaseError_=candidates_[selected_].err;
          bad_=ones_=0; varicode_.reset();
        }
      }
    }
    c.i=z.i; c.q=z.q; c.previous=true;
  }

  static void differential(const IQP& z,const Candidate& c,float& r,float& i) {
    r=z.i*c.i+z.q*c.q;
    i=z.q*c.i-z.i*c.q;
  }
  static float wrapBpsk(float angle) {
    if (angle>kPi*0.5f) angle-=kPi;
    if (angle<-kPi*0.5f) angle+=kPi;
    return angle;
  }

  void acquire(const IQP& z,float energy,float coherence,Candidate& c) {
    float r=0,i=0; differential(z,c,r,i);
    const float m=std::sqrt(r*r+i*i);
    // A continuous plain carrier cannot pass the preamble check.
    if (c.previous && coherence>0.12f && m>1e-6f && r < -0.5f*m) {
      const float error=wrapBpsk(std::atan2(i,r));
      if (c.reversals==0) { c.energy=energy; c.err=error; }
      else { c.energy+=0.15f*(energy-c.energy); c.err+=0.15f*(error-c.err); }
      if (c.reversals<32) ++c.reversals;
    } else { c.reversals=0; c.energy=0; c.err=0; }
  }
  void loseLock() {
    locked_=false; phaseError_=0; bad_=ones_=0; varicode_.reset();
    for (auto& c:candidates_) c=Candidate{};
  }
  void decodeSymbol(const IQP& z,float coherence,const Candidate& prev) {
    float r=0,i=0; differential(z,prev,r,i);
    const float m=std::sqrt(r*r+i*i);
    const float observed=std::atan2(i,r);
    const float corrected=r*std::cos(phaseError_)+i*std::sin(phaseError_);
    if (!prev.previous || coherence<0.08f || m<1e-6f || std::fabs(corrected)<0.65f*m) {
      varicode_.invalidate();
      if (++bad_>=3) loseLock();
      return;
    }
    bad_=0;
    phaseError_+=0.12f*wrapBpsk(observed-phaseError_);
    const bool one=corrected>0;
    if (one) {
      if (++ones_>=18) { loseLock(); return; } // postamble or unmodulated carrier
    } else ones_=0;
    const int ch=varicode_.pushDecodedBit(one);
    // Only display ordinary ASCII and line breaks; received control characters
    // cannot perform UI actions. CR is normalized to LF by the future UI.
    if (ch>=32 && ch<127) sink_(context_,static_cast<char>(ch));
    else if (ch==10 || ch==13) sink_(context_,static_cast<char>(ch));
  }

  IQP ring_[kPhases]{},block_{};
  Candidate candidates_[kPhases]{};
  VaricodeRx varicode_{};
  unsigned position_=0,filled_=0,samplesInBlock_=0,selected_=0,bad_=0,ones_=0;
  unsigned symbolSamples_=128,blockSamples_=16;
  Mode mode_=Mode::Bpsk31;
  float tone_=1000,dc_=0,oscI_=1,oscQ_=0,stepI_=0,stepQ_=-1,phaseError_=0;
  bool haveDc_=false,locked_=false;
  CharSink sink_=nullptr;
  void* context_=nullptr;
};

static_assert(sizeof(Decoder)<1024,"BPSK core must remain bounded below 1 KiB");
} // namespace psk31
