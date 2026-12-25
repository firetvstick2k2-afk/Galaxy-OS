#include "../src/digital/wspr/WsprDecoder.h"
#include "../src/digital/wspr/WsprSlotClock.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <array>

namespace {
// Published WSPRcode example, K1JT WSPR 2.0 User's Guide Appendix B p14:
// K1ABC FN42 37, source bytes F7 0C 23 8B 0D 19 40; actual channel symbols.
constexpr char reference[]="330020001020131222100323133220200032012322002232110233210221321222033030301210212032132003323032203020201023021112330231212221332000010320132222202332323320031222";
static_assert(sizeof(reference)==163,"published vector length");
constexpr uint64_t payload=0xF70C238B0D1940ULL>>6;
bool odd(uint32_t x){bool b=false;while(x){b=!b;x&=x-1;}return b;}
unsigned reverse(unsigned n){unsigned out=0;for(unsigned i=0;i<8;++i){out=out*2+n%2;n/=2;}return out;}
std::array<uint8_t,162> symbols(uint64_t bits){
  std::array<uint8_t,162> convolution{},tones{};uint32_t shift=0;
  for(unsigned i=0;i<81;++i){
    const uint32_t bit=i<50?static_cast<uint32_t>((bits>>(49-i))&1u):0u;
    shift=shift*2+bit;
    convolution[2*i]=odd(shift&0xf2d05351u);
    convolution[2*i+1]=odd(shift&0xe4613c47u);
  }
  unsigned p=0;for(unsigned i=0;i<256;++i){const unsigned j=reverse(i);if(j<162)tones[j]=static_cast<uint8_t>((reference[j]-'0')%2+2*convolution[p++]);}
  assert(p==162);return tones;
}
uint64_t pack(const char* six,const char* grid,int power){
  const char* codes="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ ";
  const auto code=[&](char c){return static_cast<unsigned>(std::strchr(codes,c)-codes);};
  uint32_t n=code(six[0]);n=36*n+code(six[1]);n=10*n+code(six[2]);
  for(unsigned i=3;i<6;++i)n=27*n+(six[i]==' '?26u:static_cast<unsigned>(six[i]-'A'));
  const uint32_t a=static_cast<uint32_t>(179-10*(grid[0]-'A')-(grid[2]-'0'));
  const uint32_t b=static_cast<uint32_t>(10*(grid[1]-'A')+(grid[3]-'0'));
  return (static_cast<uint64_t>(n)<<22)|((a*180+b)*128+power+64);
}
void check(const wspr::Message& m,const char* call,const char* grid,unsigned dbm){
  if(std::strcmp(m.call,call)||std::strcmp(m.grid,grid)||m.dbm!=dbm)
    std::fprintf(stderr,"decoded %s %s %u expected %s %s %u\n",m.call,m.grid,static_cast<unsigned>(m.dbm),call,grid,dbm);
  assert(!std::strcmp(m.call,call)&&!std::strcmp(m.grid,grid)&&m.dbm==dbm);
}
void fecVectors(){
  const auto wire=symbols(payload);for(unsigned i=0;i<162;++i)assert(wire[i]==reference[i]-'0'&&(wire[i]&1u)==wspr::kSync[i]);
  assert(pack(" K1ABC","FN42",37)==payload);
  wspr::Fec fec;wspr::Message m{};int8_t soft[162]{};
  const auto run=[&](uint64_t data,const char* call,const char* grid,unsigned dbm){
    const auto tone=symbols(data);
    for(unsigned i=0;i<162;++i)soft[i]=tone[i]>=2?110:-110;
    // Low-confidence wrong decisions plus erased symbols at fixed locations.
    for(unsigned i:{5u,29u,73u,124u})soft[i]=static_cast<int8_t>(-soft[i]/4);
    for(unsigned i:{15u,65u,120u})soft[i]=0;
    assert(fec.decode(soft,m));check(m,call,grid,dbm);
  };
  run(payload,"K1ABC","FN42",37);
  run(pack("DL2AB ","JO31",20),"DL2AB","JO31",20);
  run(pack(" M0XYZ","IO91",30),"M0XYZ","IO91",30);
  std::memset(soft,0,sizeof(soft));assert(!fec.decode(soft,m));
  assert(!wspr::unpack(pack("DL2AB ","JO31",21),m));
  assert(!wspr::unpack((0xfffffffULL<<22)|64,m)); // invalid call range
}
static wspr::Receiver rx; // never put 190+ KiB on a task stack
void waveform(uint64_t data,double offset,double startSec,int noise,bool carrier=false,bool silence=false){
  const auto tone=symbols(data);rx.start();
  double phase=0;uint32_t rnd=0x8e994531u;
  std::array<int16_t,211> chunk{};unsigned used=0,limit=1;
  const unsigned start=static_cast<unsigned>(std::lround(6000*startSec));
  for(unsigned i=0;i<720000;++i){
    rnd=rnd*1664525u+1013904223u;
    const int dither=static_cast<int>((rnd>>16)%static_cast<unsigned>(2*noise+1))-noise;
    const bool live=i>=start&&(i-start)/4096<162;
    const unsigned row=live?(i-start)/4096:0;
    double v=0;
    if(carrier||(!silence&&live)){
      const double freq=1500+offset+(carrier?0.0:(tone[row]-1.5)*(12000.0/8192));
      phase+=2*3.14159265358979323846*freq/6000;v=260*std::cos(phase);
    }
    chunk[used++]=static_cast<int16_t>(1800+v+dither);
    if(used==limit){rx.consume(chunk.data(),used);used=0;limit=1+(rnd%211);}
  }
  if(used)rx.consume(chunk.data(),used);
  assert(rx.captured()==45000&&rx.stage()==wspr::Receiver::Stage::Search);
  unsigned calls=0;
  while(rx.stage()==wspr::Receiver::Stage::Search||rx.stage()==wspr::Receiver::Stage::Extract){
    rx.step(4);assert(++calls<500);
  }
  if(carrier||silence){assert(rx.stage()==wspr::Receiver::Stage::Rejected);return;}
  if(rx.stage()!=wspr::Receiver::Stage::Done)std::fprintf(stderr,"WSPR RX rejected offset %.2f timing %.2f noise %d\n",offset,startSec,noise);
  assert(rx.stage()==wspr::Receiver::Stage::Done);
  const auto& m=rx.message();assert(std::abs(m.audioHz-(1500+offset))<1.6f);
  assert(std::abs(m.dt-(startSec-1))<0.3f);
}
}
int main(){
  // Absolute UTC boundary planning, late-start skip and clock-step rejection.
  wspr::SlotPlan plan{};const int64_t base=1700000040000000LL;
  static_assert(base%wspr::kSlotUs==0,"even-minute test epoch");
  assert(!wspr::planSlot({1000000,500},plan));
  assert(wspr::planSlot({base+17000000,4000000},plan));
  assert(plan.utcUs==base+120000000&&plan.monoUs==107000000);
  assert(wspr::secondsToSlot(plan,4000000)==103&&wspr::secondsToSlot(plan,plan.monoUs)==0);
  assert(wspr::clockStable(plan,{base+18000000,5000000}));
  assert(!wspr::clockStable(plan,{base+18200000,5000000}));
  assert(!wspr::clockStable(plan,{base+17800000,5000000}));
  assert(wspr::planSlot({base+119000000,9000000},plan)&&plan.utcUs==base+240000000);
  std::printf("WSPR UTC slot host vectors: even minute, lead time, countdown and clock jumps passed.\n");
  fecVectors();
  waveform(payload,0.0,1.0,0);check(rx.message(),"K1ABC","FN42",37);
  waveform(pack("DL2AB ","JO31",20),72.4,1.25,380);check(rx.message(),"DL2AB","JO31",20);
  waveform(pack(" M0XYZ","IO91",30),-83.2,0.5,300);check(rx.message(),"M0XYZ","IO91",30);
  waveform(payload,23,1,100,true);waveform(payload,0,1,350,false,true);
  rx.start();rx.cancel();assert(rx.stage()==wspr::Receiver::Stage::Idle);
  std::printf("WSPR type-1 RX host vectors: K1JT published K1ABC FN42 37 wire vector, soft FEC errors/erasures, bounded 6kHz capture/CIC/FFT search, three full UTC slots, offsets/timing/DC/noise, carrier/noise rejection and cancellation passed. Receiver %zu bytes, FEC %zu bytes.\n",sizeof(wspr::Receiver),sizeof(wspr::Fec));
}
