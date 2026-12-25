#include "../src/digital/hell/FeldHellRaster.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <array>
#include <cmath>

using namespace feldhell;
namespace {
constexpr double pi=3.14159265358979323846;
struct Raster {
  std::vector<uint8_t> pixels;
  static void push(void* ctx,const Column& column){
    auto& out=static_cast<Raster*>(ctx)->pixels;
    for(uint8_t v:column.ink)out.push_back(v);
  }
};
// Independent protocol fixture: hard-coded column patterns with both
// whole-dot pairs and odd half-row offsets. No decoder-side font,
// oscillator, symbol clock or character model is used.
constexpr uint16_t pattern[]={
  0x0000,0x0ffc,0x0180,0x0180,0x0ffc,0x0000,0x0000,
  0x0ffc,0x0ccc,0x0ccc,0x0c0c,0x0c0c,0x0000,0x0000,
  0x1ff8,0x0038,0x0038,0x0038,0x0038,0x0000,0x0000,
  0x0ff0,0x180c,0x180c,0x180c,0x0ff0,0x0000,0x0000
};
constexpr unsigned patternPixels=sizeof(pattern)/sizeof(pattern[0])*14;
bool wirePixel(int index){
  if(index<0)return false;
  const unsigned bit=static_cast<unsigned>(index)%patternPixels;
  return (pattern[bit/14]>>(bit%14))&1;
}
uint32_t randomState=0x1d0f1835u;
int noise(unsigned range){
  randomState=randomState*1664525u+1013904223u;
  return static_cast<int>((randomState>>12)%(2u*range+1))-static_cast<int>(range);
}
std::vector<int16_t> waveform(double hz,double amplitude,int dc,unsigned noiseRange,double lead,double duration){
  std::vector<int16_t> out(static_cast<size_t>(duration*4000.0));
  for(size_t n=0;n<out.size();++n){
    const double position=(static_cast<double>(n)/4000.0-lead)*245.0;
    const int bit=static_cast<int>(std::floor(position));
    const double fraction=position-bit;
    double envelope=wirePixel(bit)?1:0;
    // 0.8-ms shaped transitions; actual timing is based on 245 half-pixels/s.
    constexpr double edge=.196;
    if(fraction<edge&&wirePixel(bit)!=wirePixel(bit-1)){
      const double weight=.5-.5*std::cos(pi*fraction/edge);
      envelope=wirePixel(bit-1)?1-weight:weight;
    }
    const double x=dc+amplitude*envelope*std::sin(2*pi*hz*n/4000.0+.61)+noise(noiseRange);
    out[n]=static_cast<int16_t>(std::lround(x));
  }
  return out;
}
void chunks(Receiver& r,const std::vector<int16_t>& data){
  constexpr size_t sizes[]={1,19,63,7,128,3,101};
  for(size_t at=0,part=0;at<data.size();++part){
    const size_t count=std::min(data.size()-at,sizes[part%7]);
    r.consume(data.data()+at,count);at+=count;
  }
}
void raster(float center,double offset,double lead,int dc,unsigned noiseRange){
  const auto pcm=waveform(center+offset,1800,dc,noiseRange,lead,8.0);
  Receiver r;Raster a,b;
  assert(r.configure(center,Raster::push,&a));
  chunks(r,pcm);
  assert(r.pixels()==pcm.size()*245/4000);
  assert(r.columns()==r.pixels()/14);
  assert(a.pixels.size()==r.columns()*14);
  assert(r.configure(center,Raster::push,&b));
  r.consume(pcm.data(),pcm.size());assert(a.pixels==b.pixels);
  unsigned correct=0,total=0,clearCorrect=0,clearTotal=0,ink=0,paper=0;
  // Sliding coherent window contributes a fixed ~9.5-sample group delay.
  // Compare the known wire pixel at that actual time, not invented letters.
  for(size_t i=28;i+28<a.pixels.size();++i){
    const double position=(static_cast<double>(i)+.5)-9.5*245.0/4000.0-lead*245.0;
    const int bit=static_cast<int>(std::floor(position));
    const bool expected=wirePixel(bit),actual=a.pixels[i]>=96;
    ++total;if(actual==expected)++correct;
    if(expected)++ink;else ++paper;
    if(wirePixel(bit-1)==expected&&wirePixel(bit+1)==expected){
      ++clearTotal;if(actual==expected)++clearCorrect;
    }
  }
  std::printf("Feld-Hell raster %.1f Hz offset %+.1f Hz: %u/%u all, %u/%u interior\n",
    center,offset,correct,total,clearCorrect,clearTotal);
  assert(ink>200&&paper>200&&clearTotal>200);
  assert(correct*100>=88*total);
  assert(clearCorrect*100>=96*clearTotal);
}
void quietAndCarrier(){
  Receiver r;Raster out;
  assert(!r.configure(200,Raster::push,&out));
  assert(!r.configure(1800,Raster::push,&out));
  assert(r.configure(1500,Raster::push,&out));
  std::vector<int16_t> pcm(4*4000,2048);
  chunks(r,pcm);assert(!r.activity());for(auto v:out.pixels)assert(v==0);
  r.reset();out.pixels.clear();
  for(auto& x:pcm)x=static_cast<int16_t>(1800+noise(500));
  chunks(r,pcm);
  unsigned falseInk=0;for(auto v:out.pixels)if(v>=96)++falseInk;
  assert(falseInk*100<out.pixels.size()); // isolated noise speckles allowed, not text
  r.reset();out.pixels.clear();
  for(size_t n=0;n<pcm.size();++n)pcm[n]=static_cast<int16_t>(2048+1800*std::sin(2*pi*1900*n/4000.0));
  chunks(r,pcm);
  for(size_t i=14;i<out.pixels.size();++i)assert(out.pixels[i]<96);
  r.reset();out.pixels.clear();
  for(size_t n=0;n<pcm.size();++n)pcm[n]=static_cast<int16_t>(2048+1800*std::sin(2*pi*1500*n/4000.0));
  chunks(r,pcm);assert(r.activity());
  // A continuous in-band carrier is only a continuous ink stripe.
  for(size_t i=14;i<out.pixels.size();++i)assert(out.pixels[i]>=96);
  r.reset();out.pixels.clear();assert(r.pixels()==0&&r.columns()==0&&!r.activity());
  std::fill(pcm.begin(),pcm.end(),2048);
  chunks(r,pcm);for(auto v:out.pixels)assert(v==0);
}
void rollingRaster(){
  feldhell::Raster ring;assert(ring.count()==0&&!ring.at(0));ring.markGap();
  Column c{};
  for(unsigned i=0;i<kRasterColumns+37;++i){c.ink[0]=static_cast<uint8_t>(i);ring.append(c);}
  assert(ring.count()==kRasterColumns&&ring.at(0)->pixels.ink[0]==37);
  assert(ring.at(kRasterColumns-1)->pixels.ink[0]==kRasterColumns+36);
  ring.markGap();ring.markGap();
  assert(ring.count()==kRasterColumns&&ring.at(kRasterColumns-1)->discontinuity);
  assert(ring.at(kRasterColumns-2)->pixels.ink[0]==kRasterColumns+36);
  const auto snapshot=ring;c.ink[0]=255;ring.append(c);
  assert(snapshot.at(kRasterColumns-1)->discontinuity);
  assert(!ring.at(kRasterColumns-1)->discontinuity&&ring.at(kRasterColumns-1)->pixels.ink[0]==255);
  ring.clear();assert(ring.count()==0&&!ring.at(0));ring.markGap();assert(!ring.count());
  std::printf("Feld-Hell rolling raster: wrap, explicit discontinuity, stable snapshot and clear passed. Raster %zu bytes.\n",sizeof(ring));
}
void longClock(){
  Receiver r;assert(r.configure(1500,nullptr,nullptr));
  std::array<int16_t,79> pcm{};constexpr uint32_t samples=4000*120+73;
  for(uint32_t at=0;at<samples;){
    const size_t n=std::min<size_t>(pcm.size(),samples-at);r.consume(pcm.data(),n);at+=n;
  }
  assert(r.pixels()==static_cast<uint64_t>(samples)*245/4000);
  assert(r.columns()==r.pixels()/14);
  assert(!r.activity());r.reset();assert(r.columns()==0&&r.pixels()==0);
}
}
int main(){
  raster(1500,0,0.023,2048,80);
  raster(1200,65,0.037,-620,200);
  raster(1600,-70,0.051,3100,260);
  quietAndCarrier();longClock();rollingRaster();
  std::printf("Feld-Hell RX host vectors: 245 half-pixels/s, 14 bottom-up rows, three shaped OOK rasters, offsets/DC/noise, chunk invariance, silence/out-of-band/carrier/reset and 120-second clock passed. Receiver %zu bytes.\n",sizeof(Receiver));
}
