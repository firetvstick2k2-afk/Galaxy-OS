#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "../wefax/FmDemod.h"

namespace robot36 {
// Independent Robot 36 RX. Strict VIS acquisition follows the existing
// Galaxy OS Martin receiver's own header state machine, with a separate
// demodulator and independent line timing/colour-pair validation.
// Martin header's VIS averaging/leader offset was informed by MIT
// joaquimorg/ham_decoder revision 13c8934b52e93728ee01f5efc85ce015f6fbdd2f;
// original notice is retained adjacent. No third-party Robot 36 code used.
// Published timing: N7CXI, A Technical Description of SSTV Modes,
// https://www.classicsstv.com/downloads/daytonpaper.pdf (Robot 36 and Appendix B)
// https://www.sstv-handbook.com/download/sstv_03.pdf
// https://www.sstv-handbook.com/download/sstv_04.pdf
// BT.601 limited-range Y/Cr/Cb, 4:2:0, no mid-image auto-start / TX.
inline constexpr unsigned kSampleRate=6000,kWidth=320,kHeight=240,kVis=8,kChromaWidth=160;
inline constexpr uint32_t kSyncUs=9000,kPorchUs=3000,kYUs=88000,kSeparatorUs=4500,kChromaPorchUs=1500,kChromaUs=44000;
inline constexpr uint32_t kVideoUs=kPorchUs+kYUs+kSeparatorUs+kChromaPorchUs+kChromaUs;
inline constexpr uint32_t kLineUs=kSyncUs+kVideoUs,kCaptureSamples=kVideoUs*6/1000;
static_assert(kLineUs==150000&&kCaptureSamples==846,"Robot 36 line grid");
inline uint8_t clampByte(int32_t value){return value<=0?0:value>=255?255:static_cast<uint8_t>(value);}
inline uint16_t rgb565(uint8_t y,uint8_t cr,uint8_t cb){
  const int32_t l=static_cast<int32_t>(y)-16,r=static_cast<int32_t>(cr)-128,b=static_cast<int32_t>(cb)-128;
  // BT.601 inverse matrix, fixed point 8-bit. Division rounds toward zero;
  // negative RGB values are then clipped, not wrapped.
  const uint8_t red=clampByte((298*l+409*r+128)/256);
  const uint8_t green=clampByte((298*l-208*r-100*b+128)/256);
  const uint8_t blue=clampByte((298*l+516*b+128)/256);
  return static_cast<uint16_t>(((red&0xf8u)<<8)|((green&0xfcu)<<3)|(blue>>3));
}

struct Sink {
  void* context=nullptr;
  void (*start)(void*,float)=nullptr;
  void (*row)(void*,uint16_t,const uint16_t*,size_t)=nullptr; // RGB565, callback lifetime
  void (*end)(void*,bool,uint16_t)=nullptr; // complete only with all 240 paired rows
};

class Receiver {
public:
  bool configure(const Sink& sink){
    if(!sink.row)return false;
    reset();sink_=sink;demod_.begin(1900.0f,2700.0f,true);return true;
  }
  void reset(){
    if(receiving())finish(false);
    clearHeader();demod_.reset();rows_=line_=0;offset_=0;complete_=false;
  }
  bool receiving()const{return state_!=State::Header;}
  bool complete()const{return complete_;}
  uint16_t rows()const{return rows_;}
  float offsetHz()const{return offset_;}
  void consume(const int16_t* samples,size_t count){
    if(!samples||!sink_.row)return;
    for(size_t n=0;n<count;++n)consumeTone(static_cast<uint16_t>(demod_.process(samples[n])));
  }
  // One measured audio-subcarrier frequency per nominal 6-kHz sample.
  // This public seam permits independent deterministic protocol vectors.
  // 0/invalid/silent estimates do not count as a tone.
  void consumeTone(uint16_t hz){
    if(!sink_.row)return;
    if(state_==State::Header){
      binSum_+=(hz>=900&&hz<=2600)?hz:0;
      if(++binSamples_==6){
        const uint16_t mean=static_cast<uint16_t>(binSum_/6);
        bins_[binsSeen_&(kHistory-1)]=mean;++binsSeen_;
        binSum_=0;binSamples_=0;
        float offset=0;
        if(binsSeen_>=900&&validateVis(binsSeen_-900,offset)){
          offset_=offset;rows_=line_=0;complete_=false;
          state_=State::FirstSync;wait_=syncRun_=edgeGap_=captured_=0;
          if(sink_.start)sink_.start(sink_.context,offset_);
        }
      }
      return;
    }
    const float f=static_cast<float>(hz)-offset_;
    if(state_==State::Capture){
      pushVideo(f);return;
    }
    // A real 1200-Hz pulse is mandatory for each row. VIS stop and
    // first line sync have the same frequency, so the first run may
    // be longer. Subsequent lines must land near their expected grid.
    const bool first=state_==State::FirstSync;
    ++wait_;
    if(wait_>(first?175u:115u)){finish(false);return;}
    if(hz>=900&&std::fabs(f-1200.0f)<=100.0f){
      edgeGap_=0;
      if(++syncRun_>(first?205u:95u)){finish(false);return;}
      return;
    }
    if(f>=1350.0f&&f<=2450.0f&&syncRun_>=32u&&
       wait_>=(first?90u:36u)){
      state_=State::Capture;captured_=0;
      // Anchor sample zero to the detected trailing sync edge. Relative
      // scan offsets use the exact microsecond clock (not rounded pixels).
      pushVideo(f);return;
    }
    // FIR transition from 1200 Hz to 1500 Hz may pass through
    // the narrow gap between the sync and video classifiers.
    if(syncRun_>=32u&&f>1300.0f&&f<1350.0f&&++edgeGap_<=6u)return;
    syncRun_=edgeGap_=0;
  }
private:
  enum class State:uint8_t{Header,FirstSync,NextSync,Capture};
  static constexpr uint32_t kHistory=1024;
  Sink sink_{};
  // Separate instance of the existing 6-kHz audio FM demodulator. Reusing the
  // header does not change WEFAX's capture or DSP parameters.
  FmDemod demod_{};
  uint16_t bins_[kHistory]{};
  uint16_t video_[kCaptureSamples]{};
  uint8_t luma_[2][kWidth]{},chroma_[2][kChromaWidth]{};
  uint16_t rgb_[kWidth]{};
  uint64_t binsSeen_=0;
  uint32_t binSum_=0,binSamples_=0,captured_=0,wait_=0,syncRun_=0,edgeGap_=0;
  uint16_t rows_=0,line_=0;
  float offset_=0;
  State state_=State::Header;
  bool complete_=false;
  void clearHeader(){
    state_=State::Header;binsSeen_=0;binSum_=binSamples_=captured_=wait_=syncRun_=edgeGap_=0;
  }
  void finish(bool full){
    complete_=full;state_=State::Header;
    if(sink_.end)sink_.end(sink_.context,full,rows_);
    clearHeader();
  }
  float mean(uint64_t begin,unsigned n)const{
    uint32_t sum=0;
    for(unsigned i=0;i<n;++i)sum+=bins_[(begin+i)&(kHistory-1)];
    return static_cast<float>(sum)/static_cast<float>(n);
  }
  bool mostlyNear(uint64_t begin,unsigned n,float hz,float tolerance)const{
    unsigned good=0;
    for(unsigned i=0;i<n;++i)
      if(std::fabs(static_cast<float>(bins_[(begin+i)&(kHistory-1)])-hz)<=tolerance)++good;
    return good*10>=n*9;
  }
  bool validateVis(uint64_t header,float& offset)const{
    // Candidate is evaluated roughly 10 ms before the nominal VIS end,
    // leaving time to observe the contiguous stop/first-line sync pulse.
    // Reject absent break, start or stop before evaluating long leaders.
    if(std::fabs(mean(header+303,4)-1200.0f)>240.0f)return false;
    const float off=mean(header+350,200)-1900.0f;
    if(std::fabs(off)>150.0f)return false;
    if(!mostlyNear(header+303,4,1200.0f+off,65.0f)||
       !mostlyNear(header+615,20,1200.0f+off,65.0f)||
       !mostlyNear(header+885,15,1200.0f+off,65.0f))return false;
    if(!mostlyNear(header+40,220,1900.0f+off,65.0f)||
       !mostlyNear(header+350,200,1900.0f+off,65.0f))return false;
    uint8_t code=0;unsigned ones=0;
    for(unsigned bit=0;bit<8;++bit){
      const uint64_t start=header+645+30*bit;
      const bool one=mostlyNear(start,20,1100.0f+off,60.0f);
      if(!one&&!mostlyNear(start,20,1300.0f+off,60.0f))return false;
      if(one){++ones;if(bit<7)code|=static_cast<uint8_t>(1u<<bit);}
    }
    if((ones&1u)||code!=kVis)return false;
    offset=off;return true;
  }
  void pushVideo(float f){
    if(captured_>=kCaptureSamples){finish(false);return;}
    video_[captured_++]=f>=1300.0f&&f<=2600.0f?static_cast<uint16_t>(std::lround(f)):0;
    if(captured_<kCaptureSamples)return;
    if(!decodeLine()){finish(false);return;}
    if(line_&1u){
      // A paired Y/Cr + Y/Cb is the minimum complete colour unit.
      // Do not publish an even row with unavailable or guessed chroma.
      for(unsigned parity=0;parity<2;++parity){
        for(unsigned x=0;x<kWidth;++x)rgb_[x]=rgb565(luma_[parity][x],chroma_[0][x/2],chroma_[1][x/2]);
        sink_.row(sink_.context,rows_,rgb_,kWidth);++rows_;
      }
    }
    if(++line_==kHeight){finish(rows_==kHeight);return;}
    state_=State::NextSync;wait_=syncRun_=edgeGap_=captured_=0;
  }
  bool nearSegment(uint32_t first,uint32_t last,float expected,float tolerance)const{
    unsigned good=0;
    for(uint32_t i=first;i<last;++i)if(std::fabs(static_cast<float>(video_[i])-expected)<=tolerance)++good;
    return good*4>=(last-first)*3;
  }
  bool component(uint32_t startUs,uint32_t durationUs,unsigned width,uint8_t* out){
    // Use the exact shared sample grid. At 6 kHz the nominal luminance
    // and half-width chroma pixels have 1 or 2 observations; bandwidth
    // limits real horizontal detail. Explicit missing observations reject
    // the pair rather than synthesizing colour for lost data.
    const uint32_t start=startUs*6,length=durationUs*6;
    for(unsigned x=0;x<width;++x){
      const uint32_t from=(start+(length*x)/width+999)/1000;
      const uint32_t to=(start+(length*(x+1))/width+999)/1000;
      if(from>=to||to>kCaptureSamples)return false;
      uint32_t sum=0,n=0;
      for(uint32_t i=from;i<to;++i)if(video_[i]){sum+=video_[i];++n;}
      if(!n)return false;
      const float value=(static_cast<float>(sum)/n-1500.0f)*(255.0f/800.0f);
      out[x]=value<=0?0:value>=255?255:static_cast<uint8_t>(std::lround(value));
    }
    return true;
  }
  bool decodeLine(){
    const unsigned parity=line_&1u;
    // Check the stable centre of the porch and alternating separator,
    // leaving the FIR transient edges outside the voting window.
    if(!nearSegment(5,14,1500.0f,150.0f)||
       !nearSegment(552,567,parity?2300.0f:1500.0f,165.0f))return false;
    return component(kPorchUs,kYUs,kWidth,luma_[parity])&&
           component(kPorchUs+kYUs+kSeparatorUs+kChromaPorchUs,kChromaUs,kChromaWidth,chroma_[parity]);
  }
};
static_assert(sizeof(Receiver)<=8*1024,"Robot 36 fixed-state budget");
} // namespace robot36
