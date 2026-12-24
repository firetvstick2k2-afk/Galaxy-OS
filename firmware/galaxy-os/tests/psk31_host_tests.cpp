// Host-only synthetic protocol vectors, no input/output audio files or TX path.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

// The ESP32 Arduino header defines bit(b). Require this core to coexist with it.
#define bit(b) (1UL << (b))
#include "../src/digital/psk/Psk31Decoder.h"
#undef bit

using psk31::Decoder;
constexpr double pi=3.14159265358979323846;

static void collect(void* ctx,char ch) { static_cast<std::string*>(ctx)->push_back(ch); }
static void bits(psk31::VaricodeRx& parser,const std::string& data,std::string& out) {
  for (char b:data) {
    const int c=parser.pushDecodedBit(b=='1');
    if(c>=0) out.push_back(static_cast<char>(c));
  }
}
static void parserTests() {
  psk31::VaricodeRx parser;
  std::string out;
  // Known independent codewords: space, e, t, A, CR and LF.
  bits(parser,"00010011001010011111010011111001110100",out);
  assert(out==" etA\r\n");
  parser.reset(); out.clear();
  bits(parser,"111111111111100100",out); // malformed overlong word, then space
  assert(out==" ");
  parser.reset(); out.clear();
  for(unsigned n=0;n<128;++n) {
    const auto code=psk31::kVaricode[n];
    int bit=9; while(bit>0 && !(code&(1u<<bit))) --bit;
    std::string s;
    for(;bit>=0;--bit) s+=((code>>bit)&1u)?'1':'0';
    assert(s.front()=='1' && s.back()=='1' && s.find("00")==std::string::npos);
    bits(parser,s+"00",out);
    assert(out.size()==n+1 && static_cast<unsigned char>(out.back())==n);
  }
  parser.reset(); out.clear();
  bits(parser,"1011",out); parser.invalidate(); bits(parser,"100100",out);
  assert(out==" ");
}

struct Source {
  double phase=0;
  uint32_t rng=0x9ae86111u;
  std::vector<int16_t> data;
  void sample(double tone,double envelope,double amp,double noise,double dc) {
    rng=rng*1664525u+1013904223u;
    const double n=(static_cast<double>(rng>>8)/16777216.0-0.5)*2*noise;
    const double v=dc+amp*envelope*std::cos(phase)+n;
    data.push_back(static_cast<int16_t>(std::lround(std::max(0.0,std::min(4095.0,v)))));
    phase+=2*pi*tone/4000.0;
    if(phase>=2*pi) phase-=2*pi;
  }
  void signal(const std::string& message,double tone,double amplitude,double noise,double dc) {
    double sign=1;
    for(char bit:message) {
      // Cosine-shaped 180-degree reversal, constant phase for logical one.
      for(unsigned n=0;n<128;++n) {
        const double shape=bit=='0'?std::cos(pi*(n+0.5)/128.0):1.0;
        sample(tone,sign*shape,amplitude,noise,dc);
      }
      if(bit=='0') sign=-sign;
    }
  }
};
static std::string frame() {
  // Explicit, independent codewords for C Q SPACE T E S T SPACE 1 2 3 LF.
  const std::string payload="1010110100111011101001001101101001110111001101111001101101001001011110100111011010011111111001110100";
  return std::string(48,'0')+payload+std::string(10,'0')+std::string(32,'1');
}
static void feed(Decoder& rx,const std::vector<int16_t>& data) {
  size_t offset=0;
  while(offset<data.size()) {
    const size_t count=std::min(data.size()-offset,1+offset%53);
    rx.consume(data.data()+offset,count);
    offset+=count;
  }
}

static void receive(double tone,double noise,double dc,unsigned prefix) {
  Source src;
  for(unsigned i=0;i<prefix;++i) src.sample(tone,0,0,noise,dc);
  src.signal(frame(),tone,440,noise,dc);
  std::string out;
  Decoder rx;
  assert(rx.configure(1000,collect,&out));
  feed(rx,src.data);
  if(out!="CQ TEST 123\n") std::cerr<<"Decoded ["<<out<<"] at "<<tone<<" Hz\n";
  assert(out=="CQ TEST 123\n");
  assert(!rx.locked()); // carrier-only postamble closes squelch
}
static void squelch() {
  Decoder rx;
  std::string out;
  assert(!rx.configure(2000,collect,&out));
  assert(rx.configure(1000,collect,&out));
  Source src;
  for(unsigned i=0;i<16000;++i) src.sample(1000,0,0,0,2048);
  feed(rx,src.data);
  assert(!rx.locked() && out.empty());
  src.data.clear();
  for(unsigned i=0;i<24000;++i) src.sample(1000,0,0,350,2048);
  feed(rx,src.data);
  assert(!rx.locked() && out.empty());
  src.data.clear();
  src.signal(std::string(128,'1'),1000,500,40,2048);
  feed(rx,src.data);
  assert(!rx.locked() && out.empty());
  rx.reset();
  src.data.clear();
  src.signal(frame(),1000,500,20,1800);
  feed(rx,src.data);
  assert(out=="CQ TEST 123\n" && !rx.locked());
}
int main() {
  parserTests();
  receive(1000,0,2048,0);
  receive(1000,60,1720,37);
  receive(1003,70,2300,83);
  receive(997,70,2000,111);
  squelch();
  std::cout<<"PSK31 host vectors: Varicode ASCII, malformed delimiters, cosine-shaped BPSK31, chunk boundaries, +/-3 Hz offsets, DC/noise, silence/carrier squelch and reset passed. Core "<<sizeof(Decoder)<<" bytes.\n";
}
