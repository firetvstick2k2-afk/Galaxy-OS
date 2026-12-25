#include "../src/digital/olivia/OliviaDecoder.h"
#include "../src/digital/olivia/OliviaSampleQueue.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <array>

namespace {
constexpr unsigned kRate=4000,kStep=128,kLength=256;
constexpr double kTau=6.2831853071795864769;
bool odd(unsigned x){bool parity=false;while(x){parity=!parity;x&=x-1;}return parity;}

// Independent Walsh row generator (closed-form parity; no transform used).
// Wire bit rotation and scramble constants taken from the Olivia protocol
// and the MIT Contestia reference, not from the decoder's helper methods.
std::vector<uint8_t> blockSymbols(const uint8_t chars[3],bool contestia){
  const unsigned n=contestia?32:64,shift=contestia?5:13;
  const uint64_t scramble=contestia?0xEDB88320ULL:0xE257E6D0291574ECULL;
  std::vector<uint8_t> symbols(n,0);
  for(unsigned c=0;c<3;++c){
    for(unsigned t=0;t<n;++t){
      bool negative=odd((chars[c]&(n-1))&((n-1)^t))!=(chars[c]>=n);
      negative=negative!=((scramble>>((t+c*shift)%n))&1u);
      if(negative)symbols[t]|=static_cast<uint8_t>(1u<<((c+t)%3));
    }
  }
  return symbols;
}
void fecVectors(bool contestia){
  const auto mode=contestia?olivia::Mode::Contestia:olivia::Mode::Olivia;
  const unsigned n=contestia?32:64;
  for(unsigned c=0;c<2*n;++c){
    const uint8_t chars[]={static_cast<uint8_t>(c),static_cast<uint8_t>((c+17)%(2*n)),static_cast<uint8_t>((c+29)%(2*n))};
    const auto symbols=blockSymbols(chars,contestia);
    int8_t soft[64*3]{};
    constexpr unsigned oldest=17;
    for(unsigned t=0;t<n;++t)for(unsigned b=0;b<3;++b){
      // Flip several complete tone symbols, exercising diagonal interleave
      // and the independent per-character FEC. Put them into a circular block.
      const unsigned flipped=(t==2||t==7||t==13||t==21)?(symbols[t]^7u):symbols[t];
      soft[((oldest+t)%n)*3+b]=((flipped>>b)&1u)?-127:127;
    }
    const auto r=olivia::decodeBlock(soft,oldest,mode);
    for(unsigned i=0;i<3;++i)assert(r.character(i)==chars[i]);
    assert(r.quality()>3.0f);
  }
  int8_t blank[64*3]{};
  const auto invalid=olivia::decodeBlock(blank,0,mode);assert(invalid.signal==0&&invalid.quality()==0);
}
uint8_t contestiaChar(char c){
  if(c==' ')return 59;
  if(c=='\r'||c=='\n')return 60;
  if(c>=33&&c<=90)return static_cast<uint8_t>(c-32);
  return 0;
}
std::vector<uint8_t> streamSymbols(bool ct,const std::string& msg){
  // Idle blocks provide the acquisition period, followed by message and
  // tail. No known-block preamble is supplied to the receiver.
  std::vector<uint8_t> chars(3*5,0);
  for(char c:msg)chars.push_back(ct?contestiaChar(c):static_cast<uint8_t>(c));
  while(chars.size()%3)chars.push_back(0);
  chars.insert(chars.end(),3*5,0);
  std::vector<uint8_t> out;
  for(size_t i=0;i<chars.size();i+=3){
    auto b=blockSymbols(chars.data()+i,ct);out.insert(out.end(),b.begin(),b.end());
  }
  return out;
}
struct Capture{
  std::string text;
  static void put(void* p,char c){static_cast<Capture*>(p)->text.push_back(c);}
};
struct Feed{
  olivia::Receiver& rx;
  std::array<int16_t,79> block{};
  size_t used=0,chunks=0;
  uint32_t rng=0x9e3779b9u;
  int noise(int range){
    rng=rng*1664525u+1013904223u;
    return (static_cast<int>(rng>>16)*2*range/65535)-range;
  }
  void put(int16_t x){
    block[used++]=x;
    const size_t limit=1+(chunks*37)%block.size();
    if(used>=limit)flush();
  }
  void flush(){if(used){rx.consume(block.data(),used);used=0;++chunks;}}
  void silence(unsigned samples){for(unsigned i=0;i<samples;++i)put(1700);}
};
void signalVector(olivia::Receiver& rx,Capture& c,bool ct,double centre,double offset,int noise){
  const auto mode=ct?olivia::Mode::Contestia:olivia::Mode::Olivia;
  c.text.clear();assert(rx.configure(static_cast<float>(centre),Capture::put,&c,mode));
  const std::string msg=ct?"CQ DE GALAXY OS 73\r":"CQ de Galaxy OS 73\r";
  auto symbols=streamSymbols(ct,msg);
  std::vector<double> freq,phase;
  double ph=0;
  uint32_t rng=113;
  for(uint8_t sym:symbols){
    const unsigned tone=sym^(sym>>1);
    const double f=centre+offset-125.0+15.625+31.25*tone;
    if(!freq.empty())ph+=kTau*freq.back()*kStep/kRate;
    rng=rng*1664525u+1013904223u;ph+=(rng>>31)?kTau/4:-kTau/4;
    ph=std::fmod(ph,kTau);
    freq.push_back(f);phase.push_back(ph);
  }
  Feed feed{rx};
  feed.silence(211); // arbitrary non-symbol-aligned acquisition start
  for(size_t s=0;s<=symbols.size();++s)for(unsigned k=0;k<kStep;++k){
    double sample=0;
    // Two-symbol Hann tone pulse, half-overlapped, random quarter-turn
    // phase, generated directly from the independent wire symbols.
    if(s<symbols.size()){
      const double w=0.5-0.5*std::cos(kTau*k/kLength);
      sample+=w*std::cos(phase[s]+kTau*freq[s]*k/kRate);
    }
    if(s>0){
      const unsigned j=k+kStep;
      const double w=0.5-0.5*std::cos(kTau*j/kLength);
      sample+=w*std::cos(phase[s-1]+kTau*freq[s-1]*j/kRate);
    }
    feed.put(static_cast<int16_t>(1700+800*sample+feed.noise(noise)));
  }
  feed.silence(3*kRate);feed.flush();
  std::string expected=msg;expected.back()='\n';
  if(c.text!=expected)std::fprintf(stderr,"%s centre=%.1f offset=%+.1f noise=%d got='%s' expected='%s' q=%.2f\n",
    ct?"Contestia":"Olivia",centre,offset,noise,c.text.c_str(),expected.c_str(),rx.quality());
  assert(c.text==expected);
}
void falseSignal(olivia::Receiver& rx,Capture& c,bool ct){
  const auto mode=ct?olivia::Mode::Contestia:olivia::Mode::Olivia;
  c.text.clear();assert(rx.configure(1500,Capture::put,&c,mode));Feed feed{rx};
  for(unsigned i=0;i<45*kRate;++i)feed.put(static_cast<int16_t>(1700+feed.noise(500)));
  feed.flush();assert(c.text.empty());
  rx.reset();feed.silence(3*kRate);feed.flush();assert(c.text.empty()&&!rx.locked());
  for(unsigned i=0;i<20*kRate;++i){
    const double phase=kTau*1609.375*i/kRate;
    feed.put(static_cast<int16_t>(1700+800*std::sin(phase)));
  }
  feed.flush();assert(c.text.empty());
}
}
int main(){
  // Repeated wraparound, FIFO content and generation markers, full queue
  // rejects the newest block without modifying any unread samples.
  olivia::SampleQueue queue;olivia::SampleBlock block{},out{};
  assert(!queue.pop(out));
  for(uint32_t round=0;round<128;++round){
    const uint32_t first=round*olivia::SampleQueue::kCapacity;
    for(uint32_t i=0;i<olivia::SampleQueue::kCapacity;++i){
      block.epoch=first+i;
      for(size_t j=0;j<olivia::SampleBlock::kSamples;++j)block.samples[j]=static_cast<int16_t>(block.epoch+j);
      assert(queue.push(block));
    }
    block.epoch=0xffffffffu;assert(!queue.push(block));
    for(uint32_t i=0;i<olivia::SampleQueue::kCapacity;++i){
      assert(queue.pop(out)&&out.epoch==first+i);
      for(size_t j=0;j<olivia::SampleBlock::kSamples;++j)assert(out.samples[j]==static_cast<int16_t>(out.epoch+j));
    }
    assert(!queue.pop(out));
  }
  std::printf("Olivia ADC queue host vectors: FIFO, repeated wrap, epoch markers and non-overwriting overflow passed. Queue %zu bytes.\n",sizeof(olivia::SampleQueue));
  fecVectors(false);fecVectors(true);
  assert(olivia::printable(olivia::Mode::Contestia,59)==' '&&olivia::printable(olivia::Mode::Contestia,60)=='\n');
  assert(!olivia::printable(olivia::Mode::Contestia,61)&&!olivia::printable(olivia::Mode::Olivia,0));
  olivia::Receiver receiver;Capture capture;
  signalVector(receiver,capture,false,1500,0,0);
  signalVector(receiver,capture,false,1325,25,200);
  signalVector(receiver,capture,true,1500,-25,180);
  signalVector(receiver,capture,true,1175,0,0);
  falseSignal(receiver,capture,false);falseSignal(receiver,capture,true);
  receiver.reset();assert(!receiver.locked()&&receiver.emitted()==0);
  std::printf("Olivia/Contestia 8/250 host vectors: closed-form independent Walsh rows (all 128/64 code points with corrupted symbols), Gray/interleave/scramble, 4-kHz Hann pulses, +/-25 Hz, DC/noise, arbitrary timing/chunks, exact text, silence/noise/carrier rejection and mode/reset passed. Core %zu bytes.\n",sizeof(olivia::Receiver));
}
