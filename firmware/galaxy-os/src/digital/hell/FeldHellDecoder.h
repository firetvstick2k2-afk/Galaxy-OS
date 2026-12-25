#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace feldhell {
// Independent RX implementation of classic OOK Feld-Hell, not FSK-Hell.
// Protocol: https://www.w1hkj.org/FldigiHelp/feld_hell_page.html
// https://www.darc.de/der-club/referate/hf/digimodes/
// https://qsl.net/z/zl1bpu/HELL/Feld.htm
// 122.5 full dots/s, 245 half-pixels/s, 14 half-pixels bottom-to-top,
// 17.5 columns/s. No character synchronization or OCR; the display
// should repeat each column vertically, exactly as the original printer.
inline constexpr unsigned kInputRate=4000,kHalfPixelRate=245,kRows=14,kWindow=20;
inline constexpr float kDefaultCenter=1500.0f,kMinCenter=400.0f,kMaxCenter=1700.0f;
struct Column { uint8_t ink[kRows]{}; }; // 0=paper, 255=maximum ink, bottom first
using ColumnSink=void(*)(void*,const Column&);

class Receiver {
public:
  bool configure(float center,ColumnSink sink,void* context){
    if(!std::isfinite(center)||center<kMinCenter||center>kMaxCenter)return false;
    center_=center;sink_=sink;context_=context;
    const float angle=6.283185307179586f*center/kInputRate;
    oscStepI_=std::cos(angle);oscStepQ_=std::sin(angle);
    reset();configured_=true;return true;
  }
  void reset(){
    for(auto& x:window_)x={};
    sumI_=sumQ_=sumPower_=0;position_=filled_=0;
    phase_=pixels_=columns_=0;row_=0;column_={};
    componentEnergy_=wideEnergy_=0;pixelSamples_=0;
    oscI_=1;oscQ_=0;normalise_=0;dc_=0;dcValid_=false;
    peak_=64;level_=0;activityAge_=kHalfPixelRate;
  }
  float centerHz()const{return center_;}
  uint32_t pixels()const{return pixels_;}
  uint32_t columns()const{return columns_;}
  // Recent in-band amplitude evidence, not a decoded-character count.
  bool activity()const{return activityAge_<kHalfPixelRate/3;}
  uint8_t level()const{return level_;}
  void consume(const int16_t* samples,size_t count){
    if(!configured_||!samples)return;
    for(size_t n=0;n<count;++n)sample(static_cast<float>(samples[n]));
  }
private:
  struct Sample {float i=0,q=0,power=0;};
  Sample window_[kWindow]{};
  float sumI_=0,sumQ_=0,sumPower_=0;
  unsigned position_=0,filled_=0;
  float center_=kDefaultCenter,oscI_=1,oscQ_=0,oscStepI_=1,oscStepQ_=0,dc_=0;
  unsigned normalise_=0;bool dcValid_=false,configured_=false;
  uint32_t phase_=0,pixels_=0,columns_=0;
  unsigned row_=0,pixelSamples_=0,activityAge_=kHalfPixelRate;
  float componentEnergy_=0,wideEnergy_=0,peak_=64;
  uint8_t level_=0;
  Column column_{};
  ColumnSink sink_=nullptr;void* context_=nullptr;

  void sample(float raw){
    if(!dcValid_){dc_=raw;dcValid_=true;}
    dc_+=(raw-dc_)*0.01f;
    const float x=raw-dc_;
    // Short coherent quadrature window rejects out-of-band audio without
    // an FFT, and remains much shorter than a full 8.16 ms transmitted dot.
    const Sample fresh{x*oscI_,x*oscQ_,x*x};
    const Sample old=window_[position_];
    window_[position_]=fresh;position_=(position_+1)%kWindow;
    sumI_+=fresh.i-old.i;sumQ_+=fresh.q-old.q;sumPower_+=fresh.power-old.power;
    if(filled_<kWindow)++filled_;
    const float nextI=oscI_*oscStepI_-oscQ_*oscStepQ_;
    oscQ_=oscQ_*oscStepI_+oscI_*oscStepQ_;oscI_=nextI;
    if(++normalise_==256){
      const float mag=std::sqrt(oscI_*oscI_+oscQ_*oscQ_);
      if(mag>0){oscI_/=mag;oscQ_/=mag;}
      // Periodic exact sum prevents cancellation error accumulating during
      // long listening sessions, especially following a strong carrier.
      sumI_=sumQ_=sumPower_=0;
      for(const auto& v:window_){sumI_+=v.i;sumQ_+=v.q;sumPower_+=v.power;}
      normalise_=0;
    }
    if(filled_==kWindow){
      componentEnergy_+=(sumI_*sumI_+sumQ_*sumQ_)*(4.0f/(kWindow*kWindow));
      wideEnergy_+=std::max(0.0f,sumPower_/kWindow);
      ++pixelSamples_;
    }
    // Fractional clock, no per-column rounding drift. The unknown phase
    // and fixed filter delay shift the raster; vertical duplication is
    // deliberate. Do not slice the stream into invented ASCII characters.
    phase_+=kHalfPixelRate;
    if(phase_>=kInputRate){phase_-=kInputRate;finishPixel();}
  }
  void finishPixel(){
    uint8_t ink=0;
    peak_=std::max(64.0f,peak_*0.997f);
    if(pixelSamples_){
      const float narrow=componentEnergy_/pixelSamples_;
      const float wide=wideEnergy_/pixelSamples_;
      // A concentrated audio tone is needed before rendering ink. This is
      // an engineering squelch, not an SNR measurement; weak signals may be
      // lost. A steady carrier is a visible bar, never a fabricated letter.
      if(wide>1.0f&&narrow>=0.84f*wide){
        const float amplitude=std::sqrt(narrow);
        if(amplitude>=22.0f){
          peak_=std::max(peak_,amplitude);
          const float normalized=std::max(0.0f,std::min(1.0f,(amplitude-12.0f)/(peak_-12.0f)));
          ink=static_cast<uint8_t>(255.0f*normalized+0.5f);
        }
      }
    }
    componentEnergy_=wideEnergy_=0;pixelSamples_=0;level_=ink;
    if(ink>=32)activityAge_=0;
    else if(activityAge_<kHalfPixelRate)++activityAge_;
    column_.ink[row_++]=ink;++pixels_;
    if(row_==kRows){
      row_=0;++columns_;if(sink_)sink_(context_,column_);
    }
  }
};
static_assert(sizeof(Receiver)<=512,"Feld-Hell receiver must stay bounded");
}
