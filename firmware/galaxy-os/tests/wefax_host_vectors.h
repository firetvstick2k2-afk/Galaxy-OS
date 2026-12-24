#pragma once
// Synthetic receive-only WEFAX validation: the exact ATS DSP must rebuild
// a known four-level raster and detect phasing/start/stop automatically.
#include "../src/digital/wefax/WefaxDecoder.cpp"
#include <vector>
#include <array>
namespace WefaxHostRegression {
struct Image {
  std::vector<std::array<uint8_t,wefax::WIDTH>> rows;
  int starts=0,ends=0,drop=0;
};
static void onStart(void* p){++static_cast<Image*>(p)->starts;}
static void onRow(void* p,const uint8_t* grey){
  std::array<uint8_t,wefax::WIDTH> row{};memcpy(row.data(),grey,row.size());
  static_cast<Image*>(p)->rows.push_back(row);
}
static void onEnd(void* p,int drop){auto& im=*static_cast<Image*>(p);++im.ends;im.drop+=drop;while(drop-->0&&!im.rows.empty())im.rows.pop_back();}
static double phase=0;
static void sample(wefax::Decoder& d,float hz){
  phase+=6.28318530718*hz/6000.0;if(phase>=6.28318530718)phase-=6.28318530718;
  const int16_t pcm=static_cast<int16_t>(12000.0*sin(phase));d.process(&pcm,1);
}
static void line(wefax::Decoder& d){
  for(int n=0;n<wefax::LINE_SAMPLES;++n){const int band=n*4/wefax::LINE_SAMPLES;sample(d,1500.0f+800.0f*band/3.0f);}
}
static void setup(wefax::Decoder& d,Image& im){
  phase=0;d.ctx=&im;d.onStart=onStart;d.onRow=onRow;d.onEnd=onEnd;d.begin();
}
static void run(){
  wefax::Decoder decoder;Image image;
  setup(decoder,image);decoder.startNow();
  for(int i=0;i<12;++i)line(decoder);
  decoder.stopNow();
  assert(image.starts==1&&image.ends==1&&image.rows.size()>=5);
  const auto& row=image.rows[2];
  int levels[4]{};
  for(int j=0;j<4;++j){int sum=0;constexpr int n=16;const int center=(2*j+1)*wefax::WIDTH/8;for(int x=center-n;x<center+n;++x)sum+=row[x];levels[j]=sum/(2*n);}
  printf("WEFAX manual %zu rows: levels %d %d %d %d\n",image.rows.size(),levels[0],levels[1],levels[2],levels[3]);
  assert(levels[0]<25&&abs(levels[1]-85)<25&&abs(levels[2]-170)<25&&levels[3]>230);
  Image automatic;setup(decoder,automatic);
  bool sawStart=false,sawPhasing=false,sawImage=false;
  for(int i=0;i<4*6000;++i){sample(decoder,((i/10)&1)?2300:1500);sawStart|=decoder.state()==wefax::START;}
  for(int j=0;j<22;++j){
    for(int n=0;n<wefax::LINE_SAMPLES;++n){sample(decoder,n<150?2300:1500);sawPhasing|=decoder.state()==wefax::PHASING;}
  }
  for(int j=0;j<18;++j){line(decoder);sawImage|=decoder.state()==wefax::IMAGE;}
  // A 450 Hz black/white stop tone has alternating half periods of 6/7 samples.
  for(int i=0;i<4*6000;++i)sample(decoder,((i*900/6000)&1)?2300:1500);
  int contrast=0;
  for(const auto& r:automatic.rows){auto mm=std::minmax_element(r.begin(),r.end());const int span=*mm.second-*mm.first;if(span>contrast)contrast=span;}
  printf("WEFAX automatic: START %d PHASING %d IMAGE %d rows %zu stop %d contrast %d drop %d\n",sawStart,sawPhasing,sawImage,automatic.rows.size(),automatic.ends,contrast,automatic.drop);
  assert(sawStart&&sawPhasing&&sawImage&&automatic.starts==1&&automatic.ends>=1&&automatic.rows.size()>=3&&contrast>200);
}
}
