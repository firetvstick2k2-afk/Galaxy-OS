// Independently implemented bounded FFT/Costas coarse acquisition.
// Host-only. No on-device allocation or worker added.
#include "Js8NormalBlind.h"
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
#include <algorithm>
#include <cmath>

namespace {
constexpr float pi=3.14159265358979323846f;
constexpr uint8_t blocks[]={0,36,72};
using Blind=Js8NormalBlind;
static_assert(Blind::kFft==2048&&Blind::kWindow==640&&Blind::kHop==160,"NORMAL geometry");
static_assert(sizeof(Blind::Workspace)<540000,"bounded shared scratch allocation");
void init(Blind::Workspace& w,size_t fftSize,size_t windowSize){
  for(size_t i=0;i<windowSize;++i)
    w.window[i]=0.5f-0.5f*std::cos(2*pi*float(i)/float(windowSize-1));
  for(size_t i=0;i<fftSize/2;++i){
    const float a=-2*pi*float(i)/float(fftSize);
    w.cosTable[i]=std::cos(a);w.sinTable[i]=std::sin(a);
  }
  for(size_t i=0,r=0;i<fftSize;++i){
    w.bitReverse[i]=static_cast<uint16_t>(r);
    size_t z=fftSize/2;
    while(z&&(r&z)){r^=z;z>>=1;}
    r^=z;
  }
}
void rowSpectrum(const int16_t* pcm,Blind::Workspace& w,uint8_t* output,size_t fftSize,size_t windowSize,size_t bins,float grid){
  float mean=0;
  for(size_t i=0;i<windowSize;++i)mean+=pcm[i];
  mean/=float(windowSize);
  for(size_t i=0;i<fftSize;++i){
    const size_t r=w.bitReverse[i];
    w.real[r]=i<windowSize?(float(pcm[i])-mean)*w.window[i]:0.0f;
    w.imag[r]=0.0f;
  }
  for(size_t m=2;m<=fftSize;m*=2){
    for(size_t j=0;j<m/2;++j){
      const size_t p=j*(fftSize/m);
      const float c=w.cosTable[p],s=w.sinTable[p];
      for(size_t k=j;k<fftSize;k+=m){
        const size_t l=k+m/2;
        const float re=c*w.real[l]-s*w.imag[l],im=s*w.real[l]+c*w.imag[l];
        w.real[l]=w.real[k]-re;w.imag[l]=w.imag[k]-im;
        w.real[k]+=re;w.imag[k]+=im;
      }
    }
  }
  const float scale=1.0f/float(windowSize*windowSize);
  for(size_t f=0;f<bins;++f){
    // 3.125 Hz grid; FFT bins 1.953125 Hz. Interpolated power.
    const float bin=float(f)*grid*float(fftSize)/4000.0f;
    const size_t k=static_cast<size_t>(bin);
    const float a=bin-float(k);
    const float pu=w.real[k]*w.real[k]+w.imag[k]*w.imag[k];
    const float pv=w.real[k+1]*w.real[k+1]+w.imag[k+1]*w.imag[k+1];
    const float power=((1-a)*pu+a*pv)*scale;
    output[f]=static_cast<uint8_t>(std::clamp(std::lround(4*std::log2(1+power)),0L,255L));
  }
}
bool close(const Blind::Candidate& a,const Blind::Candidate& b,Js8Mode::Mode mode){
  const size_t dt=a.start>b.start?a.start-b.start:b.start-a.start;
  return dt<=Js8Mode::symbolSamples(mode)&&std::fabs(a.firstToneHz-b.firstToneHz)<=Js8Mode::spacing(mode)*3.2f;
}
void retain(Blind::Result& out,const Blind::Candidate& c,Js8Mode::Mode mode){
  for(size_t i=0;i<out.count;++i){
    if(close(out.candidates[i],c,mode)&&out.candidates[i].score>=c.score)return;
  }
  size_t n=0;
  for(size_t i=0;i<out.count;++i)if(!close(out.candidates[i],c,mode))out.candidates[n++]=out.candidates[i];
  out.count=n;
  if(n<Blind::kMaxCandidates)out.candidates[out.count++]=c;
  else if(c.score>out.candidates[n-1].score)out.candidates[n-1]=c;
  for(size_t i=1;i<out.count;++i){
    size_t j=i;
    while(j&&out.candidates[j].score>out.candidates[j-1].score){
      std::swap(out.candidates[j],out.candidates[j-1]);--j;
    }
  }
}
}
bool Js8NormalBlind::discover(const int16_t* samples,size_t count,Workspace& w,Result& out,Progress progress,void* context,Js8Mode::Mode mode){
  out.count=0;
  if(!Js8Mode::valid(mode)||!samples||count!=Js8Mode::slotSamples(mode))return false;
  const size_t fftSize=Js8Mode::fft(mode),windowSize=Js8Mode::symbolSamples(mode),hop=Js8Mode::hop(mode),bins=Js8Mode::bins(mode);
  const float grid=Js8Mode::grid(mode);
  const size_t rows=(count-windowSize)/hop+1;
  if(rows*bins>sizeof(w.spectrum))return false;
  init(w,fftSize,windowSize);
  for(size_t r=0;r<rows;++r){
    if(progress&&!progress(context))return false;
    rowSpectrum(samples+r*hop,w,w.spectrum+r*bins,fftSize,windowSize,bins,grid);
  }
  // 79 symbols, four time slices per symbol, all three Costas blocks.
  // Search 200..1896.875 Hz without using a fixture-specific frequency.
  for(size_t r=0;r+78u*4u<rows;++r){
    if(progress&&!progress(context)){out.count=0;return false;}
    const size_t first=static_cast<size_t>(std::ceil(200.0f/grid));
    const size_t last=std::min(static_cast<size_t>(1900.0f/grid),bins-14u);
    for(size_t f=first;f<last;++f){
      int32_t score=0,energy=0;
      uint8_t matched=0,goodBlocks=0;
      for(uint8_t b=0;b<3;++b){
        const uint8_t block=blocks[b];uint8_t blockMatches=0;
        for(size_t s=0;s<7;++s){
          const uint8_t* p=w.spectrum+(r+(block+s)*4u)*bins+f;
          const int ex=p[Js8Mode::pilot(mode,b,static_cast<uint8_t>(s))*2u];
          int best=0,total=0;
          for(size_t k=0;k<8;++k){const int v=p[k*2];best=std::max(best,v);total+=v;}
          if(ex>=best-2&&(!Js8Mode::modifiedPilots(mode)||ex>8)){++matched;++blockMatches;}
          energy+=ex;
          score+=8*ex-total;
        }
        if(blockMatches>=5)++goodBlocks;
      }
      // SLOW reference may have the start clipped; allow strong agreement
      // in two blocks only, with full FEC+CRC still mandatory downstream.
      if(matched>=Js8Mode::minimumPilots(mode)&&energy>21*8&&(!Js8Mode::modifiedPilots(mode)||goodBlocks>=2))
        retain(out,Candidate{r*hop,float(f)*grid,score,matched},mode);
    }
  }
  return true;
}
#endif
