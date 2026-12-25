#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "../wefax/FmDemod.h"

namespace sstv {
// Martin M1: 320 x 256, VIS 44, G/B/R; one 4.862 ms line sync, four
// 0.572 ms gaps and three 146.432 ms scans. No mid-image auto-start,
// transmission, persistence or whole-picture allocation in this RX core.
// Timing: https://www.sstv-handbook.com/download/sstv_03.pdf
//         https://www.sstv-handbook.com/download/sstv_04.pdf
// 1-ms VIS averaging, leader-based offset and the timing table are informed
// by MIT joaquimorg/ham_decoder src/sstv_decoder.cpp revision
// 13c8934b52e93728ee01f5efc85ce015f6fbdd2f; notice adjacent.
// The strict preamble / per-line state machine below is Galaxy OS-specific.
inline constexpr unsigned kSampleRate=6000,kWidth=320,kHeight=256,kVis=44;
inline constexpr uint32_t kSyncUs=4862,kGapUs=572,kScanUs=146432;
inline constexpr uint32_t kLineUs=kSyncUs+4*kGapUs+3*kScanUs;
inline constexpr uint32_t kVideoUs=3*(kGapUs+kScanUs);
inline constexpr uint32_t kCaptureSamples=(kVideoUs*6+999)/1000;
static_assert(kLineUs==446446&&kCaptureSamples==2647,"Martin M1 sample grid");

struct Sink {
  void* context=nullptr;
  void (*start)(void*,float)=nullptr;
  void (*row)(void*,uint16_t,const uint16_t*,size_t)=nullptr; // RGB565, callback lifetime
  void (*end)(void*,bool,uint16_t)=nullptr; // complete only with all 256 rows
};

class MartinReceiver {
public:
  bool configure(const Sink& sink){
    if(!sink.row)return false;
    reset();sink_=sink;demod_.begin(1900.0f,2700.0f,true);return true;
  }
  void reset(){
    if(receiving())finish(false);
    clearHeader();demod_.reset();rows_=0;offset_=0;complete_=false;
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
          offset_=offset;rows_=0;complete_=false;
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
    if(wait_>(first?125u:90u)){finish(false);return;}
    if(hz>=900&&std::fabs(f-1200.0f)<=100.0f){
      edgeGap_=0;
      if(++syncRun_>(first?190u:58u)){finish(false);return;}
      return;
    }
    if(f>=1350.0f&&f<=2450.0f&&syncRun_>=15u&&
       wait_>=(first?80u:18u)){
      state_=State::Capture;captured_=0;
      // Anchor sample zero to the detected trailing sync edge. Relative
      // scan offsets use the exact microsecond clock (not rounded pixels).
      pushVideo(f);return;
    }
    // FIR transition from 1200 Hz to 1500 Hz may pass through
    // the narrow gap between the sync and video classifiers.
    if(syncRun_>=15u&&f>1300.0f&&f<1350.0f&&++edgeGap_<=6u)return;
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
  uint8_t channels_[3][kWidth]{};
  uint16_t rgb_[kWidth]{};
  uint64_t binsSeen_=0;
  uint32_t binSum_=0,binSamples_=0,captured_=0,wait_=0,syncRun_=0,edgeGap_=0;
  uint16_t rows_=0;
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
    if(!renderRow()){finish(false);return;}
    sink_.row(sink_.context,rows_,rgb_,kWidth);
    if(++rows_==kHeight){finish(true);return;}
    state_=State::NextSync;wait_=syncRun_=edgeGap_=captured_=0;
  }
  bool renderRow(){
    // Exact 6 samples/ms represented in thousandths of a sample.
    // Each pixel has 2 or 3 nominal observations; average valid values,
    // clamp actual black/white levels, never invent a missing pixel.
    for(unsigned c=0;c<3;++c){
      const uint32_t start=(kGapUs+c*(kScanUs+kGapUs))*6;
      for(unsigned x=0;x<kWidth;++x){
        const uint32_t from=(start+(kScanUs*6*x)/kWidth+999)/1000;
        const uint32_t to=(start+(kScanUs*6*(x+1))/kWidth+999)/1000;
        if(from>=to||to>kCaptureSamples)return false;
        uint32_t sum=0,n=0;
        for(uint32_t i=from;i<to;++i)if(video_[i]){sum+=video_[i];++n;}
        if(!n)return false;
        const float value=(static_cast<float>(sum)/n-1500.0f)*(255.0f/800.0f);
        channels_[c][x]=value<=0?0:value>=255?255:static_cast<uint8_t>(std::lround(value));
      }
    }
    for(unsigned x=0;x<kWidth;++x){
      const uint8_t r=channels_[2][x],g=channels_[0][x],b=channels_[1][x];
      rgb_[x]=static_cast<uint16_t>(((r&0xf8u)<<8)|((g&0xfcu)<<3)|(b>>3));
    }
    return true;
  }
};
static_assert(sizeof(MartinReceiver)<=12*1024,"SSTV core fixed-state budget");
} // namespace sstv
