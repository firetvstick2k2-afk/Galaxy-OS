// Synthetic protocol validation only. No audio files, RF transmission or network.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#define bit(b) (1UL << (b))
#include "../src/digital/aprs/HfAprsDecoder.h"
#undef bit

using Bytes=std::vector<uint8_t>;
using Bits=std::vector<bool>;
constexpr double pi=3.14159265358979323846;

struct Result {
  std::string source,destination,via;
  Bytes payload;
  bool aprs=false;
  unsigned frames=0;
};
static void capture(void* opaque,const hfaprs::FrameView& f){
  auto& r=*static_cast<Result*>(opaque);
  r.source=f.source;r.destination=f.destination;r.via=f.via;r.aprs=f.aprsUi;
  r.payload.clear();
  if(f.info&&f.infoLength)r.payload.assign(f.info,f.info+f.infoLength);
  ++r.frames;
}

// Independent MSB-shift polynomial implementation, reversing bits at input
// and output rather than using the production reflected right-shift algorithm.
static unsigned reverseBits(unsigned v,unsigned width){
  unsigned r=0;for(unsigned i=0;i<width;++i){r=(r<<1)|(v&1u);v>>=1;}return r;
}
static uint16_t testFcs(const Bytes& data){
  unsigned c=0xffff;
  for(uint8_t v:data){
    c^=reverseBits(v,8)<<8;
    for(unsigned b=0;b<8;++b)c=((c<<1)^((c&0x8000)?0x1021u:0u))&0xffffu;
  }
  return static_cast<uint16_t>(reverseBits(c,16)^0xffffu);
}
static void addFcs(Bytes& v){
  const uint16_t f=testFcs(v);
  v.push_back(static_cast<uint8_t>(f&0xff));v.push_back(static_cast<uint8_t>(f>>8));
}
static void address(Bytes& v,const std::string& call,unsigned ssid,bool end,bool repeated=false){
  assert(call.size()<=6&&ssid<=15);
  for(unsigned i=0;i<6;++i)v.push_back(static_cast<uint8_t>((i<call.size()?call[i]:' ')<<1));
  v.push_back(static_cast<uint8_t>(0x60u|(ssid<<1)|(end?1u:0u)|(repeated?0x80u:0u)));
}
static Bytes createUi(const Bytes& payload,bool path=true){
  Bytes v;address(v,"APRS",0,false);
  address(v,"N0CALL",9,!path);
  if(path)address(v,"WIDE1",1,true,true);
  v.push_back(0x03);v.push_back(0xf0);
  v.insert(v.end(),payload.begin(),payload.end());addFcs(v);return v;
}
static void flag(Bits& bits){
  for(unsigned i=0;i<8;++i)bits.push_back(((0x7eu>>i)&1u)!=0);
}
static void appendData(Bits& bits,const Bytes& v){
  unsigned ones=0;
  for(uint8_t octet:v)for(unsigned b=0;b<8;++b){
    const bool one=((octet>>b)&1u)!=0;
    bits.push_back(one);
    if(one){
      if(++ones==5){bits.push_back(false);ones=0;}
    }else ones=0;
  }
}
static Bits frameBits(const Bytes& frame,unsigned preamble=32){
  Bits bits;
  for(unsigned i=0;i<preamble;++i)flag(bits);
  appendData(bits,frame);
  for(unsigned i=0;i<8;++i)flag(bits);
  return bits;
}
static void feedBits(hfaprs::HdlcReceiver& rx,const Bits& bits){for(bool b:bits)rx.pushRawBit(b);}
static const Bytes testPayload={'>','T','E','S','T',' ',0x7e,0xff,0xf8,'!'};
static void check(const Result& got,unsigned count,const Bytes& data=testPayload){
  assert(got.frames==count);
  assert(got.source=="N0CALL-9"&&got.destination=="APRS"&&got.via=="WIDE1-1*");
  assert(got.aprs&&got.payload==data);
}

static void linkLayerTests(){
  const Bytes standard={'1','2','3','4','5','6','7','8','9'};
  assert(testFcs(standard)==0x906e);
  assert(hfaprs::frameFcs(standard.data(),standard.size())==0x906e);
  const Bytes good=createUi(testPayload);
  Result result;hfaprs::HdlcReceiver rx;rx.configure(capture,&result);
  feedBits(rx,frameBits(good));check(result,1);
  assert(rx.validFrames()==1&&rx.crcErrors()==0&&rx.malformedFrames()==0);

  Bytes bad=good;bad[bad.size()-3]^=0x10;
  feedBits(rx,frameBits(bad));check(result,1);
  assert(rx.crcErrors()==1);
  // A CRC-valid frame with invalid shifted address, and a short frame.
  bad=good;bad.resize(bad.size()-2);bad[0]|=1;addFcs(bad);
  feedBits(rx,frameBits(bad));check(result,1);
  assert(rx.malformedFrames()==1);
  feedBits(rx,frameBits(Bytes{0x12,0x34}));check(result,1);
  assert(rx.malformedFrames()==2);
  Bits unaligned;flag(unaligned);unaligned.push_back(true);unaligned.push_back(false);flag(unaligned);
  feedBits(rx,unaligned);check(result,1);
  assert(rx.malformedFrames()==3);
  Bits abort;flag(abort);for(unsigned n=0;n<12;++n)abort.push_back(true);flag(abort);
  feedBits(rx,abort);check(result,1);
  assert(rx.malformedFrames()>=4);
  feedBits(rx,frameBits(Bytes(hfaprs::kMaxFrame+20,0x55)));check(result,1);
  assert(rx.overflows()==1);
  // Maximum info + eight digipeater calls. Validate bounded path and payload.
  Bytes maximal;address(maximal,"APRS",0,false);address(maximal,"N0CALL",9,false);
  for(unsigned n=0;n<8;++n)address(maximal,"D12345",15,n==7,true);
  maximal.push_back(0x03);maximal.push_back(0xf0);
  maximal.insert(maximal.end(),256,0xff);addFcs(maximal);
  feedBits(rx,frameBits(maximal));assert(result.frames==2&&result.payload.size()==256);
  assert(result.via.size()==87);
  // Non-UI link frame: expose only validated address/control metadata.
  Bytes other;address(other,"APRS",0,false);address(other,"N0CALL",9,true);
  other.push_back(0x2f);addFcs(other);
  feedBits(rx,frameBits(other));
  assert(result.frames==3&&!result.aprs&&result.payload.empty()&&result.source=="N0CALL-9");
  rx.resetSync();feedBits(rx,frameBits(good));check(result,4);
  assert(rx.validFrames()==4);
}

struct Signal {
  double phase=0.0;uint32_t random=7;std::vector<int16_t> pcm;
  void sample(double tone,double amplitude,double noise,double dc){
    random=random*1664525u+1013904223u;
    const double n=(static_cast<double>(random>>8)/16777216.0-0.5)*2*noise;
    const double x=dc+amplitude*std::cos(phase)+n;
    pcm.push_back(static_cast<int16_t>(std::lround(std::max(0.0,std::min(4095.0,x)))));
    phase+=2*pi*tone/6000.0;
    if(phase>=2*pi)phase-=2*pi;
  }
  void afsk(const Bits& bits,double offset,double noise,double dc){
    bool mark=true;
    for(bool one:bits){
      if(!one)mark=!mark; // NRZI
      for(unsigned n=0;n<20;++n)
        sample((mark?1600.0:1800.0)+offset,500,noise,dc);
    }
  }
};
static void feedSamples(hfaprs::Receiver& rx,const std::vector<int16_t>& pcm){
  size_t offset=0;
  while(offset<pcm.size()){
    const size_t count=std::min(pcm.size()-offset,1+offset%79);
    rx.consume(pcm.data()+offset,count);offset+=count;
  }
}
static void audioTests(double offset,double noise,double dc,size_t prefix){
  Result result;hfaprs::Receiver rx;
  assert(!rx.configure(2800,capture,&result));
  assert(rx.configure(1700,capture,&result));
  Signal sig;
  for(size_t n=0;n<prefix;++n)sig.sample(1600,0,noise,dc);
  sig.afsk(frameBits(createUi(testPayload)),offset,noise,dc);
  feedSamples(rx,sig.pcm);
  if(result.frames!=1)std::cerr<<"HF APRS decoded "<<result.frames<<" frames at offset "<<offset<<" Hz, CRC errors "<<rx.crcErrors()<<" malformed "<<rx.malformedFrames()<<"\n";
  check(result,1);
  assert(rx.validFrames()==1);
  // A corrupted audio frame must not be surfaced, independent of tone lock.
  Bytes corrupt=createUi(testPayload);corrupt[corrupt.size()-3]^=0x04;
  sig.pcm.clear();sig.afsk(frameBits(corrupt),offset,noise,dc);
  feedSamples(rx,sig.pcm);check(result,1);
  assert(rx.crcErrors()>=1);
}
static void silenceAndReset(){
  Result result;hfaprs::Receiver rx;assert(rx.configure(1700,capture,&result));
  Signal sig;
  for(unsigned n=0;n<12000;++n)sig.sample(1600,0,0,2048);
  feedSamples(rx,sig.pcm);assert(result.frames==0&&!rx.signal());
  sig.pcm.clear();
  for(unsigned n=0;n<12000;++n)sig.sample(1600,500,40,2048);
  feedSamples(rx,sig.pcm);assert(result.frames==0);
  rx.reset();sig.pcm.clear();sig.afsk(frameBits(createUi(testPayload)),0,20,1900);
  feedSamples(rx,sig.pcm);check(result,1);
}
int main(){
  linkLayerTests();
  audioTests(0,0,2048,0);
  audioTests(0,60,1800,37);
  audioTests(20,45,2300,73);
  audioTests(-20,45,2000,111);
  silenceAndReset();
  std::cout<<"HF APRS host vectors: CRC-16/X25 check, flags/NRZI/bit stuffing, bad CRC/address, non-octet/abort/overflow, maximum UI payload, AX.25 metadata, 300 Bd AFSK with +/-20 Hz, DC/noise/chunk boundaries and silence/reset passed. Core "<<sizeof(hfaprs::Receiver)<<" bytes.\n";
}
