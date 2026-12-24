#include "../src/digital/js8/Js8NormalReceiver.h"
#include "../src/digital/js8/Js8SparseLdpc.h"
#include "../src/digital/js8/Js8MessageParser.h"
#include "../src/digital/js8/Js8NormalBlind.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <vector>

// Official NORMAL reference WAV, not an internally generated waveform.
// First milestone: one independently measured strong signal, no FEC claim (text checked separately).
static uint32_t le32(const std::vector<uint8_t>& v,size_t i){
  return uint32_t(v.at(i))|(uint32_t(v.at(i+1))<<8)|(uint32_t(v.at(i+2))<<16)|(uint32_t(v.at(i+3))<<24);
}
static uint16_t le16(const std::vector<uint8_t>& v,size_t i){
  return uint16_t(v.at(i))|(uint16_t(v.at(i+1))<<8);
}
static bool chunk(const std::vector<uint8_t>& v,size_t i,const char id[5]){
  return i+4<=v.size()&&std::memcmp(v.data()+i,id,4)==0;
}
static std::vector<int16_t> readMono12k(const char* path){
  std::ifstream in(path,std::ios::binary);
  assert(in.good());
  std::vector<uint8_t> v((std::istreambuf_iterator<char>(in)),{});
  assert(v.size()>=44&&chunk(v,0,"RIFF")&&chunk(v,8,"WAVE"));
  bool fmt=false;
  std::vector<int16_t> pcm;
  for(size_t p=12;p+8<=v.size();){
    const size_t n=le32(v,p+4),start=p+8;
    assert(n<=v.size()-start);
    if(chunk(v,p,"fmt ")){
      assert(n>=16&&le16(v,start)==1&&le16(v,start+2)==1&&le32(v,start+4)==12000&&le16(v,start+14)==16);
      fmt=true;
    }else if(chunk(v,p,"data")){
      assert(fmt&&n%2==0&&n<=720000);
      pcm.reserve(n/2);
      for(size_t i=0;i<n;i+=2){
        const uint16_t x=le16(v,start+i);
        const int32_t signedValue=x>=32768?int32_t(x)-65536:int32_t(x);
        pcm.push_back(static_cast<int16_t>(signedValue));
      }
      break;
    }
    p=start+n+(n&1);
  }
  assert(pcm.size()==180000);
  return pcm;
}
static std::vector<int16_t> decimateTo4k(const std::vector<int16_t>& pcm){
  constexpr double pi=3.14159265358979323846;
  constexpr int radius=48;
  constexpr double cutoff=1700.0,rate=12000.0;
  std::array<double,2*radius+1> h{};
  double norm=0.0;
  for(int k=-radius;k<=radius;++k){
    const double sinc=k?std::sin(2*pi*cutoff*k/rate)/(pi*k):2*cutoff/rate;
    h[k+radius]=sinc*(0.54+0.46*std::cos(pi*k/radius));
    norm+=h[k+radius];
  }
  std::vector<int16_t> out(pcm.size()/3);
  for(size_t n=0;n<out.size();++n){
    double sum=0;
    for(int k=-radius;k<=radius;++k){
      const int i=static_cast<int>(3*n)+k;
      if(i>=0&&static_cast<size_t>(i)<pcm.size())sum+=pcm[i]*h[k+radius]/norm;
    }
    out[n]=static_cast<int16_t>(std::clamp(std::lround(sum),-32768L,32767L));
  }
  return out;
}
static void checkGenericLdpc(){
  // Toy repetition constraints, explicitly NOT the JS8 174/87 matrix.
  const uint16_t checks[]={0,2,4},nodes[]={0,1,1,2};
  Js8SparseLdpc::Graph graph{checks,nodes,3,2,4};
  Js8SparseLdpc::Workspace workspace;
  Js8SparseLdpc::Result result;
  const float llr[]={4,-0.5f,4};
  uint8_t bits[3]{};
  assert(Js8SparseLdpc::decode(graph,llr,12,workspace,bits,result));
  assert(result.validGraph&&result.converged&&result.unsatisfiedChecks==0);
  assert(bits[0]==0&&bits[1]==0&&bits[2]==0);
  const uint16_t invalidNodes[]={0,0,1,2};
  graph.variableNodes=invalidNodes;
  assert(!Js8SparseLdpc::decode(graph,llr,12,workspace,bits,result));
  graph.variableNodes=nodes;
  const float bad[]={4,std::numeric_limits<float>::quiet_NaN(),4};
  assert(!Js8SparseLdpc::decode(graph,bad,12,workspace,bits,result));
}
int main(int argc,char** argv){
  assert(argc==3);
  checkGenericLdpc();
  const auto pcm=decimateTo4k(readMono12k(argv[1]));
  assert(pcm.size()==60000);
  auto scratch=std::make_unique<Js8NormalBlind::Workspace>();
  Js8NormalBlind::Result blind{};
  assert(Js8NormalBlind::discover(pcm.data(),pcm.size(),*scratch,blind));
  assert(blind.count>0);
  const auto top=blind.candidates[0];
  assert(std::fabs(top.firstToneHz-521.875f)<3.2f&&top.matched>=20);
  assert(top.start>=2400&&top.start<=2720);
  std::printf("JS8 blind A_1_4: %zu candidates; first %.3f Hz @ %zu samples.\n",blind.count,top.firstToneHz,top.start);
  Js8NormalAcquire::Search cfg;
  // Only runtime coarse candidates seed fine search, not fixture hints.
  cfg.firstStart=top.start>=160?top.start-160:0;
  cfg.lastStart=std::min(top.start+160,pcm.size()-Js8NormalSync::kFrameSamples);
  cfg.startStep=20;
  cfg.firstToneHz=top.firstToneHz;cfg.minFrequencyOffsetHz=-3.125f;
  cfg.maxFrequencyOffsetHz=3.125f;cfg.frequencyStepHz=0.5f;
  cfg.maxCandidates=256;cfg.minimumMatchedPilots=21;
  cfg.minimumMeanExpectedToBest=0.90f;cfg.minimumMeanExpectedToTotal=0.50f;
  Js8NormalReceiver::Result result{};
  assert(Js8NormalReceiver::receive(pcm.data(),pcm.size(),cfg,result));
  assert(result.synchronized&&result.softBitsReady&&result.crcMatched);
  assert(result.acquisition.sync.matchedPilots==21&&result.demodulation.dataSymbols==58);
  const char expected[]="011100010100101001101111110110010001011100010111111010111101110100010001011";
  static_assert(sizeof(expected)==76,"75 raw information bits");
  for(size_t i=0;i<75;++i)assert(result.diagnosticPayload[i]==static_cast<uint8_t>(expected[i]-'0'));
  assert(result.flags==3);
  // Interpret only this CRC-matched diagnostic; no corrected-frame claim.
  Js8MessageParser::Result message{};
  assert(Js8MessageParser::parseDirectedDiagnostic(result.diagnosticPayload,75,message));
  assert(std::strcmp(message.from,"KG9B")==0&&std::strcmp(message.to,"KN4CRD")==0);
  assert(message.commandId==29&&std::strcmp(message.command,"HEARTBEAT SNR")==0);
  assert(message.flags==3&&message.hasExtra&&message.extraValue==-14);
  std::printf("JS8 MIT directed diagnostic: %s -> %s : %s %d (FEC pending).\n",message.from,message.to,message.command,int(message.extraValue));
  uint8_t invalid[75]{};
  std::memcpy(invalid,result.diagnosticPayload,sizeof(invalid));
  invalid[72]=1; // data flag, must not interpret a directed prefix
  assert(!Js8MessageParser::parseDirectedDiagnostic(invalid,75,message));
  assert(message.command==nullptr);
  invalid[72]=0;invalid[10]=2;
  assert(!Js8MessageParser::parseDirectedDiagnostic(invalid,75,message));
  assert(!Js8MessageParser::parseDirectedDiagnostic(result.diagnosticPayload,74,message));
  assert(!Js8MessageParser::parseDirectedDiagnostic(nullptr,75,message));

  uint16_t crc=0;
  assert(Js8NormalCrc12::compute(result.diagnosticPayload,75,crc)&&crc==910);
  uint8_t hard[174]{};
  for(size_t i=0;i<174;++i)hard[i]=result.channelLlr[i]<0?1:0;
  hard[90]^=1;
  uint8_t payload[75]{},flags=0;
  assert(!Js8NormalCrc12::extractAndVerify(hard,174,payload,flags));
  std::printf("JS8 NORMAL official A_1_4.wav: 21/21 pilots, 58 tones, exact 75-bit payload, CRC %u; start=%zu, first tone=%.2f Hz. Hard decision only; no FEC claim (text checked separately).\n",
      unsigned(crc),result.acquisition.frameStart,cfg.firstToneHz+result.acquisition.frequencyOffsetHz);
  // A second independent official WAV, not a byte-identical duplicate.
  const auto pcm2=decimateTo4k(readMono12k(argv[2]));
  assert(Js8NormalBlind::discover(pcm2.data(),pcm2.size(),*scratch,blind));
  assert(blind.count&&std::fabs(blind.candidates[0].firstToneHz-556.25f)<6.3f);
  assert(blind.candidates[0].matched>=17);
  std::printf("JS8 blind A_2_1: %.3f Hz @ %zu samples (candidate only, not a decoded frame).\n",blind.candidates[0].firstToneHz,blind.candidates[0].start);
  std::vector<int16_t> silence(60000,0);
  assert(Js8NormalBlind::discover(silence.data(),silence.size(),*scratch,blind)&&blind.count==0);
  assert(!Js8NormalBlind::discover(pcm.data(),100,*scratch,blind));
  assert(Js8NormalReceiver::receive(silence.data(),silence.size(),cfg,result));
  assert(!result.synchronized&&!result.softBitsReady&&!result.crcMatched);
  assert(!Js8NormalReceiver::receive(pcm.data(),100,cfg,result));
  std::puts("JS8 host checks: official recording, corrupted CRC, silence, bounded window and generic LDPC toy graph passed.");
}
