#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace olivia {
// RX-only Olivia 8/250 and Contestia 8/250. Protocol:
// https://www.arrl.org/olivia and https://www.w1hkj.org/FldigiHelp/contestia_page.html
// Soft MFSK decisions, rotated Walsh/FHT and timing/tuning metric adapted
// from MIT joaquimorg/ham_decoder src/mfsk_decoder.cpp and src/fft.cpp,
// revision 13c8934b52e93728ee01f5efc85ce015f6fbdd2f (notice adjacent).
// Fixed 4-kHz direct mixer (no 12-kHz front end, no persistent worker/ring,
// no dynamic allocation); only 8 tones / 250 Hz, manual protocol selection.
enum class Mode:uint8_t{Olivia,Contestia};
inline constexpr bool validMode(Mode m){return m==Mode::Olivia||m==Mode::Contestia;}
inline constexpr const char* modeLabel(Mode m){return m==Mode::Contestia?"CONTESTIA 8/250":"OLIVIA 8/250";}
inline constexpr unsigned kSampleRate=4000,kFft=256,kHop=64,kTones=8,kBits=3,kMaxSymbols=64;
inline constexpr int kMargin=3,kOffsets=2*kMargin+1;
inline constexpr float kSpacing=31.25f,kBinHz=15.625f,kPi=3.14159265358979323846f;
inline constexpr uint64_t kOliviaScramble=0xE257E6D0291574ECULL,kContestiaScramble=0xEDB88320ULL;
inline constexpr unsigned symbolsPerBlock(Mode m){return m==Mode::Contestia?32:64;}
inline constexpr unsigned scrambleShift(Mode m){return m==Mode::Contestia?5:13;}
inline constexpr uint64_t scramble(Mode m){return m==Mode::Contestia?kContestiaScramble:kOliviaScramble;}
inline constexpr uint8_t grayDecode(uint8_t g){g^=g>>4;g^=g>>2;g^=g>>1;return g;}

struct FecResult {
  uint32_t packed=0;
  float signal=0,noise=0,minQuality=0;
  uint8_t character(unsigned i)const{return static_cast<uint8_t>((packed>>(8*i))&0xffu);}
  float quality()const{return signal/std::sqrt(std::max(noise,1.0f));}
};
// Walsh transform of one soft-bit codeword, sign convention as the encoder.
// Positive peak indexes the lower half of the alphabet; negative the upper.
inline FecResult decodeBlock(const int8_t* soft,unsigned oldest,Mode mode){
  FecResult result{};
  if(!soft||!validMode(mode))return result;
  const unsigned n=symbolsPerBlock(mode),length=n*kBits;
  if(oldest>=n)return result;
  const uint64_t code=scramble(mode);
  result.minQuality=1e9f;
  for(unsigned fb=0;fb<kBits;++fb){
    int32_t d[kMaxSymbols]{};
    int32_t energy=0;
    for(unsigned t=0;t<n;++t){
      const unsigned rotation=(fb+t)%kBits;
      const unsigned i=((oldest+t)*kBits+rotation)%length;
      const unsigned k=(fb*scrambleShift(mode)+t)&(n-1);
      const int32_t v=soft[i]*(((code>>k)&1u)?-1:1);
      d[t]=v;energy+=v*v;
    }
    for(unsigned step=1;step<n;step*=2)
      for(unsigned p=0;p<n;p+=2*step)
        for(unsigned q=p;q<p+step;++q){
          const int32_t a=d[q],b=d[q+step];d[q]=a+b;d[q+step]=b-a;
        }
    int32_t peak=0;unsigned at=0;
    for(unsigned t=0;t<n;++t)if(std::abs(d[t])>std::abs(peak)){peak=d[t];at=t;}
    const unsigned c=at+(peak<0?n:0);
    result.packed|=static_cast<uint32_t>(c)<<(8*fb);
    const float p=static_cast<float>(std::abs(peak));
    const float nz=std::max(0.0f,(static_cast<float>(energy)*n-p*p)/static_cast<float>(n-1));
    result.signal+=p/kBits;result.noise+=nz/kBits;
    result.minQuality=std::min(result.minQuality,p/std::sqrt(std::max(nz,1.0f)));
  }
  return result;
}
inline char printable(Mode mode,uint8_t c){
  if(mode==Mode::Contestia){
    if(c==0||c>=61)return 0; // idle/backspace/reserved: no invented text
    if(c==59)return ' ';
    if(c==60)return '\n';
    c=static_cast<uint8_t>(c+32);
  }
  if(c=='\r'||c=='\n')return '\n';
  return c>=32&&c<127?static_cast<char>(c):0;
}
using CharSink=void (*)(void*,char);

class Receiver {
public:
  bool configure(float centre,CharSink sink,void* context,Mode mode=Mode::Olivia){
    if(!sink||!validMode(mode)||!std::isfinite(centre)||centre<400||centre>1700)return false;
    centre_=centre;sink_=sink;context_=context;mode_=mode;
    const float w=2*kPi*centre/kSampleRate;rotR_=std::cos(w);rotI_=-std::sin(w);
    for(unsigned i=0;i<kFft/2;++i){
      const float phase=2*kPi*i/kFft;cos_[i]=std::cos(phase);sin_[i]=std::sin(phase);
    }
    for(unsigned i=0;i<kFft;++i)win_[i]=0.5f-0.5f*std::cos(2*kPi*i/kFft);
    reset();return true;
  }
  void reset(){
    // Avoid a temporary 24-KiB object on the ESP32 worker's stack.
    std::memset(ringR_,0,sizeof(ringR_));std::memset(ringI_,0,sizeof(ringI_));
    std::memset(soft_,0,sizeof(soft_));std::memset(cells_,0,sizeof(cells_));
    std::memset(present_,0,sizeof(present_));
    softPos_[0]=softPos_[1]=seen_[0]=seen_[1]=0;
    ringPos_=filled_=hop_=phase_=slice_=bestPhase_=bestOffset_=0;
    bestSignal_=quality_=0;oscR_=1;oscI_=0;dc_=0;haveDc_=false;
    active_=false;hops_=lastGood_=lastOutput_=0;goodCount_=0;goodPhase_=goodOffset_=0;
    emitted_=0;
  }
  Mode mode()const{return mode_;}
  bool locked()const{return active_;}
  float quality()const{return quality_;} // Walsh-peak/noise RMS; not RF SNR dB
  float frequencyErrorHz()const{return (static_cast<int>(bestOffset_)-kMargin)*kBinHz;}
  uint32_t emitted()const{return emitted_;}
  void consume(const int16_t* samples,size_t count){
    if(!sink_||!samples)return;
    for(size_t n=0;n<count;++n){
      const float x=static_cast<float>(samples[n])/2048.0f;
      if(!haveDc_){haveDc_=true;dc_=x;}
      const float v=x-dc_;dc_+=0.002f*v;
      ringR_[ringPos_]=v*oscR_;ringI_[ringPos_]=v*oscI_;
      const float next=oscR_*rotR_-oscI_*rotI_;
      oscI_=oscR_*rotI_+oscI_*rotR_;oscR_=next;
      if(++ringPos_==kFft)ringPos_=0;
      if(filled_<kFft)++filled_;
      if(++hop_==kHop){
        hop_=0;
        const float norm=std::sqrt(oscR_*oscR_+oscI_*oscI_);
        if(norm>0){oscR_/=norm;oscI_/=norm;}
        if(filled_==kFft)spectrum();
      }
    }
  }
private:
  struct Cell{float signal,noise,blockQuality,minQuality;uint32_t packed;bool ready;};
  float ringR_[kFft]{},ringI_[kFft]{},fr_[kFft]{},fi_[kFft]{},win_[kFft]{};
  float cos_[kFft/2]{},sin_[kFft/2]{};
  int8_t soft_[2][kOffsets][kMaxSymbols*kBits]{};
  uint8_t present_[2][kMaxSymbols]{};
  Cell cells_[2*kMaxSymbols][kOffsets]{};
  unsigned softPos_[2]{},seen_[2]{},ringPos_=0,filled_=0,hop_=0,phase_=0,slice_=0;
  unsigned bestPhase_=0,bestOffset_=0,goodPhase_=0,goodOffset_=0,goodCount_=0;
  uint64_t hops_=0,lastGood_=0,lastOutput_=0;
  uint32_t emitted_=0;
  Mode mode_=Mode::Olivia;
  float centre_=1500,rotR_=1,rotI_=0,oscR_=1,oscI_=0,dc_=0,bestSignal_=0,quality_=0;
  bool haveDc_=false,active_=false;
  CharSink sink_=nullptr;void* context_=nullptr;

  void fft(){
    for(unsigned i=1,j=0;i<kFft;++i){
      unsigned bit=kFft>>1;
      for(;j&bit;bit>>=1)j^=bit;
      j^=bit;
      if(i<j){std::swap(fr_[i],fr_[j]);std::swap(fi_[i],fi_[j]);}
    }
    for(unsigned len=2;len<=kFft;len*=2){
      const unsigned h=len/2,step=kFft/len;
      for(unsigned i=0;i<kFft;i+=len)for(unsigned k=0;k<h;++k){
        const unsigned a=i+k,b=a+h;
        const float wr=cos_[k*step],wi=-sin_[k*step];
        const float tr=fr_[b]*wr-fi_[b]*wi,ti=fr_[b]*wi+fi_[b]*wr;
        fr_[b]=fr_[a]-tr;fi_[b]=fi_[a]-ti;fr_[a]+=tr;fi_[a]+=ti;
      }
    }
  }
  static unsigned phaseDistance(unsigned a,unsigned b,unsigned n){
    const unsigned d=a>b?a-b:b-a;return std::min(d,n-d);
  }
  void spectrum(){
    ++hops_;
    for(unsigned k=0;k<kFft;++k){
      const unsigned j=(ringPos_+k)&(kFft-1);
      fr_[k]=ringR_[j]*win_[k];fi_[k]=ringI_[j]*win_[k];
    }
    fft();
    float power[kTones*2+2*kMargin-1]{},bandPower=0;
    constexpr int first=-static_cast<int>(kTones)+1-kMargin;
    for(unsigned i=0;i<sizeof(power)/sizeof(power[0]);++i){
      const unsigned k=(first+static_cast<int>(i)+kFft)%kFft;
      const float p=fr_[k]*fr_[k]+fi_[k]*fi_[k];power[i]=p;bandPower+=p;
    }
    const unsigned n=symbolsPerBlock(mode_),phases=2*n;
    present_[slice_][softPos_[slice_]]=bandPower>0.0001f?1:0;
    seen_[slice_]=std::min(seen_[slice_]+1,n);
    unsigned presence=0;
    for(unsigned j=0;j<n;++j)presence+=present_[slice_][j];
    const unsigned oldest=(softPos_[slice_]+1)%n;
    float sliceBest=-1.0f;unsigned sliceOffset=0;
    for(unsigned o=0;o<kOffsets;++o){
      float a[kBits]{},total=0;
      for(unsigned t=0;t<kTones;++t){
        const float p=power[o+2*t];const float v=p*p;total+=v;
        const uint8_t b=grayDecode(static_cast<uint8_t>(t));
        for(unsigned bit=0;bit<kBits;++bit)a[bit]+=((b>>bit)&1u)?-v:v;
      }
      const float scale=total>1e-12f?127.0f/total:0.0f;
      int8_t* d=soft_[slice_][o];
      for(unsigned b=0;b<kBits;++b){
        const float v=std::max(-127.0f,std::min(127.0f,a[b]*scale));
        d[softPos_[slice_]*kBits+b]=static_cast<int8_t>(std::lround(v));
      }
      if(seen_[slice_]<n)continue;
      Cell& cell=cells_[phase_][o];
      const FecResult r=decodeBlock(d,oldest,mode_);
      cell.signal+=0.25f*(r.signal-cell.signal);
      cell.noise+=0.25f*(r.noise-cell.noise);
      cell.blockQuality=r.quality();cell.minQuality=r.minQuality;cell.packed=r.packed;
      cell.ready=presence*10u>=n*9u;
      if(cell.ready&&cell.signal>sliceBest){sliceBest=cell.signal;sliceOffset=o;}
    }
    softPos_[slice_]=oldest;
    if(phase_==bestPhase_){bestSignal_=std::max(0.0f,sliceBest);bestOffset_=sliceOffset;}
    else if(sliceBest>bestSignal_){bestSignal_=sliceBest;bestPhase_=phase_;bestOffset_=sliceOffset;}
    const unsigned dist=(phase_+phases-bestPhase_)%phases;
    if(dist==phases/2){
      const Cell& c=cells_[bestPhase_][bestOffset_];
      quality_=c.signal/std::sqrt(std::max(c.noise,1.0f));
      const bool confident=c.ready&&quality_>=3.4f&&c.blockQuality>=3.6f&&c.minQuality>=2.4f;
      if(confident){
        // Acquisition requires two plausible consecutive blocks near the
        // same timing/tuning. Olivia/Contestia have no payload CRC.
        const bool same=lastGood_&&hops_-lastGood_>=phases/2&&hops_-lastGood_<=phases+phases/2&&
          phaseDistance(bestPhase_,goodPhase_,phases)<=2&&
          std::abs(static_cast<int>(bestOffset_)-static_cast<int>(goodOffset_))<=1;
        goodCount_=same?std::min(goodCount_+1,3u):1u;
        goodPhase_=bestPhase_;goodOffset_=bestOffset_;lastGood_=hops_;
        active_=goodCount_>=2;
        if(active_&&(!lastOutput_||hops_-lastOutput_>=3*phases/4)){
          lastOutput_=hops_;
          for(unsigned b=0;b<kBits;++b){
            const char ch=printable(mode_,static_cast<uint8_t>((c.packed>>(8*b))&0xffu));
            if(ch){sink_(context_,ch);++emitted_;}
          }
        }
      }else{goodCount_=0;lastGood_=0;active_=false;}
    }
    if(++phase_==phases)phase_=0;
    slice_^=1u;
  }
};
static_assert(sizeof(Receiver)<=32*1024,"Olivia/Contestia fixed RX state budget");
} // namespace olivia
