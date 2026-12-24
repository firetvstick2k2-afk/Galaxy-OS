#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>

// Independent audio visualization only. No RF scan, decoder or audio-driver state.
namespace LiveWaterfall {
constexpr size_t kFftSize=512, kBins=256, kRows=64;
constexpr uint32_t kSampleRate=4000, kHopSamples=120; // target 33.3 measured rows/s
constexpr float kBinHz=static_cast<float>(kSampleRate)/kFftSize;
inline float clamp(float x,float low,float high){return x<low?low:x>high?high:x;}
inline void window(float* real) {
  float mean=0.0f;
  for(size_t i=0;i<kFftSize;++i)mean+=real[i];
  mean/=static_cast<float>(kFftSize);
  for(size_t i=0;i<kFftSize;++i)
    real[i]=(real[i]-mean)*(0.5f-0.5f*cosf(6.28318530718f*static_cast<float>(i)/(kFftSize-1)));
}
inline void transform(float* real,float* imag) {
  size_t j=0;
  for(size_t i=1;i<kFftSize;++i){
    size_t bit=kFftSize>>1;
    for(;j&bit;bit>>=1)j^=bit;
    j^=bit;
    if(i<j){const float tr=real[i],ti=imag[i];real[i]=real[j];imag[i]=imag[j];real[j]=tr;imag[j]=ti;}
  }
  for(size_t len=2;len<=kFftSize;len<<=1){
    const float angle=-6.28318530718f/static_cast<float>(len);
    const float stepR=cosf(angle),stepI=sinf(angle);
    for(size_t base=0;base<kFftSize;base+=len){
      float wr=1.0f,wi=0.0f;
      for(size_t k=0;k<len/2;++k){
        const size_t even=base+k,odd=even+len/2;
        const float tr=wr*real[odd]-wi*imag[odd],ti=wr*imag[odd]+wi*real[odd];
        real[odd]=real[even]-tr;imag[odd]=imag[even]-ti;
        real[even]+=tr;imag[even]+=ti;
        const float nextWr=wr*stepR-wi*stepI;wi=wr*stepI+wi*stepR;wr=nextWr;
      }
    }
  }
}
struct Contrast {
  float floorDb=-84.0f;
  bool ready=false;
  int16_t db[kBins]{};
  uint16_t hist[101]{};
  // Use the 40th percentile to avoid hiding weaker components in busy
  // audio; retain a small noise margin and a fixed absolute silence floor.
  void consume(const float* real,const float* imag,uint8_t* out){
    memset(hist,0,sizeof(hist));
    for(size_t b=0;b<kBins;++b){
      const size_t a=1+b; // one true FFT bin per displayed column, no peak broadening
      const float power=real[a]*real[a]+imag[a]*imag[a];
      const float mag=sqrtf(power)/(static_cast<float>(kFftSize)*0.25f*2048.0f);
      db[b]=static_cast<int16_t>(lroundf(clamp(20.0f*log10f(mag+0.000003f),-100.0f,0.0f)));
      ++hist[db[b]+100];
    }
    unsigned count=0;int q=0;
    for(;q<100;++q){count+=hist[q];if(count>=kBins*2/5)break;}
    const float floor=clamp(static_cast<float>(q-100),-86.0f,-22.0f);
    if(!ready){floorDb=floor;ready=true;}
    else floorDb+=(floor-floorDb)*0.12f;
    for(size_t b=0;b<kBins;++b)
      out[b]=static_cast<uint8_t>(clamp((static_cast<float>(db[b])-floorDb-1.0f)*(255.0f/34.0f),0.0f,255.0f)+0.5f);
  }
};
struct History {
  uint8_t rows[kRows][kBins]{};
  uint8_t write=0,count=0;
  uint32_t generation=0;
  uint16_t measuredRowsPerSec=0;
  void add(const uint8_t* row){memcpy(rows[write],row,kBins);write=(write+1)%kRows;if(count<kRows)++count;++generation;}
  const uint8_t* newest(size_t age)const{return age<count?rows[(write+kRows-1-age)%kRows]:nullptr;}
};
inline uint16_t blend(uint16_t a,uint16_t b,unsigned n){
  return static_cast<uint16_t>((((a>>11)&31)+((static_cast<int>((b>>11)&31)-static_cast<int>((a>>11)&31))*static_cast<int>(n))/255)<<11 |
    ((((a>>5)&63)+((static_cast<int>((b>>5)&63)-static_cast<int>((a>>5)&63))*static_cast<int>(n))/255)<<5) |
    ((a&31)+((static_cast<int>(b&31)-static_cast<int>(a&31))*static_cast<int>(n))/255));
}
inline uint16_t color(uint8_t v){
  // Weak blue/cyan, stronger warm yellow, strongest white; pale cyan
  // before yellow avoids a saturated green transition.
  constexpr uint8_t stops[]={0,24,60,115,145,190,255};
  constexpr uint16_t colors[]={0x0005,0x0015,0x01BF,0x07FF,0xBFFF,0xFFE0,0xFFFF};
  for(unsigned i=0;i<6;++i)if(v<=stops[i+1])return blend(colors[i],colors[i+1],static_cast<unsigned>(v-stops[i])*255/(stops[i+1]-stops[i]));
  return colors[6];
}
}
