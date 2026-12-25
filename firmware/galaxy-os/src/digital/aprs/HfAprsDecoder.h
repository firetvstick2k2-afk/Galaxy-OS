#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace hfaprs {
// AX.25 link-layer protocol and APRS UI framing; RX only, no networking.
// 300 Bd AFSK with 200 Hz tone shift, 6 kHz existing-ADC-compatible input.
inline constexpr unsigned kSampleRate=6000,kBaud=300,kSamplesPerBit=kSampleRate/kBaud;
inline constexpr size_t kMaxFrame=340,kMaxInfo=256,kMaxAddresses=10;
inline constexpr float kDefaultCenter=1700.0f;

inline uint16_t frameFcs(const uint8_t* data,size_t n){
  // CRC-16/IBM-SDLC (X.25), reflected 0x1021 polynomial. On wire,
  // the complemented low FCS byte precedes the high byte.
  uint16_t crc=0xffff;
  for(size_t i=0;i<n;++i){
    crc^=data[i];
    for(unsigned b=0;b<8;++b)
      crc=static_cast<uint16_t>((crc>>1)^((crc&1)?0x8408u:0u));
  }
  return static_cast<uint16_t>(crc^0xffffu);
}

struct FrameView {
  char source[10]{},destination[10]{},via[8*11+1]{};
  uint8_t control=0,pid=0;
  bool aprsUi=false;
  size_t frameBytes=0,infoLength=0;
  const uint8_t* info=nullptr; // valid only during the frame callback
};
using FrameSink=void (*)(void*,const FrameView&);

inline bool formatAddress(const uint8_t* data,char (&out)[10]){
  size_t n=0;bool padded=false;
  for(unsigned i=0;i<6;++i){
    if(data[i]&1u)return false;
    const char c=static_cast<char>(data[i]>>1);
    if(c==' '){padded=true;continue;}
    if(padded||!((c>='A'&&c<='Z')||(c>='0'&&c<='9')))return false;
    out[n++]=c;
  }
  if(!n)return false;
  const unsigned ssid=(data[6]>>1)&15u;
  if(ssid){
    out[n++]='-';
    if(ssid>=10)out[n++]='1';
    out[n++]=static_cast<char>('0'+ssid%10);
  }
  out[n]=0;return true;
}
inline bool parseFrame(const uint8_t* data,size_t n,FrameView& view){
  // Called on FCS-valid bytes without the FCS. UI/APRS raw information is
  // exposed only for the expected control and PID; other valid AX.25 frames
  // expose address/control metadata alone, not guessed extended-PID fields.
  view=FrameView{};view.frameBytes=n;
  if(!data||n<15||n>kMaxFrame-2)return false;
  size_t offset=0,pathLen=0;bool last=false;
  for(size_t addr=0;addr<kMaxAddresses;++addr){
    if(offset+7>=n)return false; // require at least one control octet
    char call[10]{};
    if(!formatAddress(data+offset,call))return false;
    last=(data[offset+6]&1u)!=0;
    if(addr==0){
      if(last)return false;
      std::memcpy(view.destination,call,sizeof(call));
    }else if(addr==1){
      std::memcpy(view.source,call,sizeof(call));
    }else{
      const size_t len=std::strlen(call);
      const bool repeated=(data[offset+6]&0x80u)!=0;
      const size_t need=len+(pathLen?1u:0u)+(repeated?1u:0u);
      if(pathLen+need>=sizeof(view.via))return false;
      if(pathLen)view.via[pathLen++]=',';
      std::memcpy(view.via+pathLen,call,len);pathLen+=len;
      if(repeated)view.via[pathLen++]='*';
      view.via[pathLen]=0;
    }
    offset+=7;
    if(last)break;
  }
  if(!last||offset>=n)return false;
  view.control=data[offset++];
  if((view.control&0xefu)==0x03u){ // unnumbered information, optional P/F
    if(offset>=n)return false;
    view.pid=data[offset++];
    if(n-offset>kMaxInfo)return false;
    if(view.control==0x03&&view.pid==0xf0){
      view.aprsUi=true;view.info=data+offset;view.infoLength=n-offset;
    }
  }
  return true;
}

class HdlcReceiver {
public:
  void configure(FrameSink sink,void* context){
    *this=HdlcReceiver{};sink_=sink;context_=context;
  }
  void resetSync(){window_=0;pending_=0;collecting_=false;clearFrame();}
  uint32_t validFrames()const{return valid_;}
  uint32_t crcErrors()const{return crcErrors_;}
  uint32_t malformedFrames()const{return malformed_;}
  uint32_t overflows()const{return overflows_;}
  // Input is raw decoded NRZI data (flags and stuffing still present).
  // Delay eight raw symbols to identify an entire flag BEFORE destuffing.
  // Standard consecutive complete 0x7e flags are supported.
  void pushRawBit(bool one){
    window_=static_cast<uint8_t>((window_>>1)|(one?0x80u:0u));
    if(pending_<8)++pending_;
    if(pending_<8)return;
    if(window_==0x7e){
      if(collecting_)finish();
      collecting_=true;clearFrame();window_=0;pending_=0;
      return;
    }
    const bool oldest=(window_&1u)!=0;
    pending_=7;
    if(collecting_)pushPayloadBit(oldest);
  }
private:
  void clearFrame(){length_=0;ones_=0;bitPosition_=0;octet_=0;}
  void abortFrame(){if(collecting_)++malformed_;collecting_=false;clearFrame();}
  void pushPayloadBit(bool one){
    if(one){
      if(++ones_>=6){abortFrame();return;} // six unescaped ones outside a flag
    }else{
      if(ones_==5){ones_=0;return;} // stuffed zero
      ones_=0;
    }
    if(one)octet_|=static_cast<uint8_t>(1u<<bitPosition_);
    if(++bitPosition_==8){
      if(length_>=sizeof(frame_)){++overflows_;collecting_=false;clearFrame();return;}
      frame_[length_++]=octet_;octet_=0;bitPosition_=0;
    }
  }
  void finish(){
    if(!length_&&!bitPosition_)return; // adjacent flags, no frame
    if(bitPosition_||length_<17||ones_==5){++malformed_;return;}
    const size_t body=length_-2;
    const uint16_t got=static_cast<uint16_t>(frame_[body]|(static_cast<uint16_t>(frame_[body+1])<<8));
    if(frameFcs(frame_,body)!=got){++crcErrors_;return;}
    FrameView view;
    if(!parseFrame(frame_,body,view)){++malformed_;return;}
    ++valid_;
    if(sink_)sink_(context_,view);
  }

  uint8_t frame_[kMaxFrame]{};
  size_t length_=0;
  uint8_t window_=0,pending_=0,ones_=0,bitPosition_=0,octet_=0;
  bool collecting_=false;
  uint32_t valid_=0,crcErrors_=0,malformed_=0,overflows_=0;
  FrameSink sink_=nullptr;void* context_=nullptr;
};

// Tone correlation, independent peak/valley normalization and transition DPLL
// adapted for single HF mode from joaquimorg/ham_decoder src/aprs_decoder.cpp
// at 13c8934b52e93728ee01f5efc85ce015f6fbdd2f (MIT; notice adjacent).
// Sized for 6 kHz / 300 Bd (20 samples/bit), not the source's 12 kHz dual modem.
// The HDLC receiver and bounded packet-view parser above are separate.
class Receiver {
public:
  bool configure(float center,FrameSink sink,void* context){
    if(!std::isfinite(center)||center<1400.0f||center>2000.0f||!sink)return false;
    *this=Receiver{};center_=center;sink_=sink;context_=context;
    mark_.init(center-100.0f);space_.init(center+100.0f);
    hdlc_.configure(sink,context);return true;
  }
  void reset(){if(sink_)configure(center_,sink_,context_);}
  uint32_t validFrames()const{return hdlc_.validFrames();}
  uint32_t crcErrors()const{return hdlc_.crcErrors();}
  uint32_t malformedFrames()const{return hdlc_.malformedFrames();}
  uint32_t overflows()const{return hdlc_.overflows();}
  bool signal()const{return goodEdges_>=8&&quiet_==0;}
  void consume(const int16_t* samples,size_t count){
    if(!sink_||!samples)return;
    for(size_t i=0;i<count;++i){
      const float x=static_cast<float>(samples[i])/2048.0f;
      if(!haveDc_){dc_=x;haveDc_=true;}
      const float v=x-dc_;dc_+=0.002f*v;
      power_+=0.025f*(v*v-power_);
      // Sub-ADC-count silence detector. CRC remains the integrity gate.
      if(power_<1e-8f){
        if(quiet_<kSampleRate/10)++quiet_;
        if(quiet_==kSampleRate/10){
          hdlc_.resetSync();goodEdges_=0;phase_=0;
        }
      }else quiet_=0;
      const float m=mark_.push(v,ringPosition_),s=space_.push(v,ringPosition_);
      if(++ringPosition_==kSamplesPerBit)ringPosition_=0;
      const float d=m-s;
      smoothSum_+=d-smoothRing_[smoothPosition_];
      smoothRing_[smoothPosition_]=d;
      if(++smoothPosition_==kSmooth)smoothPosition_=0;
      const bool level=smoothSum_>0.0f;
      phase_+=1.0f/kSamplesPerBit;
      if(phase_>=0.5f){
        phase_-=1.0f;
        if(quiet_<kSampleRate/10)hdlc_.pushRawBit(level==previousRaw_);
        previousRaw_=level; // NRZI: unchanged tone = 1, transition = 0
      }
      if(level!=previousLevel_){
        if(std::fabs(phase_)<2.0f/kSamplesPerBit){
          if(goodEdges_<64)++goodEdges_;
        }else if(goodEdges_)--goodEdges_;
        phase_*=goodEdges_>32?0.74f:0.5f;
        previousLevel_=level;
      }
    }
    mark_.normalise();space_.normalise();
  }
private:
  static constexpr float kPi=3.14159265358979323846f;
  static constexpr unsigned kSmooth=kSamplesPerBit/2;
  struct Tone {
    float wr=1,wi=0,cr=1,ci=0;
    float ringR[kSamplesPerBit]{},ringI[kSamplesPerBit]{};
    float accR=0,accI=0,peak=0,valley=0;
    void init(float hz){
      const float w=2*kPi*hz/kSampleRate;wr=std::cos(w);wi=-std::sin(w);
    }
    float push(float x,unsigned pos){
      const float r=x*cr,i=x*ci;
      const float next=cr*wr-ci*wi;
      ci=cr*wi+ci*wr;cr=next;
      accR+=r-ringR[pos];accI+=i-ringI[pos];
      ringR[pos]=r;ringI[pos]=i;
      const float mag=std::sqrt(accR*accR+accI*accI);
      constexpr float attack=0.3f,decay=0.003f/kSamplesPerBit;
      peak+=(mag>peak?attack:decay)*(mag-peak);
      valley+=(mag<valley?attack:decay)*(mag-valley);
      const float span=peak-valley;
      return span>1e-9f?(mag-valley)/span:0.0f;
    }
    void normalise(){
      const float norm=std::sqrt(cr*cr+ci*ci);
      if(norm>0){cr/=norm;ci/=norm;}
    }
  };
  Tone mark_{},space_{};
  HdlcReceiver hdlc_{};
  float smoothRing_[kSmooth]{},smoothSum_=0,phase_=0,center_=kDefaultCenter,dc_=0,power_=0;
  unsigned ringPosition_=0,smoothPosition_=0,goodEdges_=0,quiet_=0;
  bool haveDc_=false,previousLevel_=false,previousRaw_=false;
  FrameSink sink_=nullptr;void* context_=nullptr;
};
static_assert(sizeof(Receiver)<=1536,"HF APRS RX state exceeds fixed memory budget");
} // namespace hfaprs
