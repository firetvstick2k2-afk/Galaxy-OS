#include "../src/digital/js8/Js8NormalReceiver.h"
#include "../src/digital/js8/Js8SparseLdpc.h"
#include "../src/digital/js8/Js8MessageParser.h"
#include "../src/digital/js8/Js8NormalBlind.h"
#include "../src/digital/js8/Js8NormalFec.h"
#include "../src/digital/js8/Js8JscDictionary.h"
#include "../src/digital/js8/Js8DataParser.h"
#include "../src/digital/js8/Js8CompoundParser.h"
#include "../src/digital/js8/Js8RxPipeline.h"
#include "../src/digital/js8/Js8AutoRx.h"
#include "../src/digital/js8/Js8Presets.h"
#include "../src/storage/StorageBudget.h"
#include <zlib.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <complex>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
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
static std::vector<int16_t> readMono12k(const char* path,size_t expectedSamples=180000){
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
  assert(pcm.size()==expectedSamples);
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
// Test-only transformation of the pinned official SLOW waveform. Translate to
// baseband, lowpass away the negative-frequency image, then play the same
// waveform samples at the target symbol rate and shift to 1 kHz. No new
// payload/tones are generated and no RF recording or original FAST fixture
// is claimed. This checks geometry/interoperability, not real FAST channel noise.
static std::vector<int16_t> retimeReference(const std::vector<int16_t>& slow,Js8Mode::Mode mode){
  constexpr double pi=3.14159265358979323846,rate=4000.0,base=1291.0,target=1000.0,cutoff=65.0;
  constexpr int radius=128;
  std::array<double,2*radius+1> h{};double norm=0;
  for(int k=-radius;k<=radius;++k){
    const double sinc=k?std::sin(2*pi*cutoff*k/rate)/(pi*k):2*cutoff/rate;
    h[k+radius]=sinc*(0.54+0.46*std::cos(pi*k/radius));norm+=h[k+radius];
  }
  std::vector<std::complex<double>> mixed(slow.size()),filtered(slow.size());
  for(size_t i=0;i<slow.size();++i){
    const double phase=-2*pi*base*double(i)/rate;
    mixed[i]=double(slow[i])*std::complex<double>(std::cos(phase),std::sin(phase));
  }
  for(size_t i=0;i<slow.size();++i){
    std::complex<double> sum{};
    for(int k=-radius;k<=radius;++k){
      const int j=static_cast<int>(i)+k;
      if(j>=0&&size_t(j)<mixed.size())sum+=mixed[j]*h[k+radius];
    }
    filtered[i]=sum/norm;
  }
  const double speed=double(Js8Mode::symbolSamples(Js8Mode::Mode::Slow))/double(Js8Mode::symbolSamples(mode));
  std::vector<int16_t> out(Js8Mode::slotSamples(mode),0);
  for(size_t i=0;i<out.size();++i){
    const double pos=double(i)*speed;const size_t j=static_cast<size_t>(pos);
    if(j+1>=filtered.size())break;
    const auto sample=filtered[j]*(1.0-(pos-double(j)))+filtered[j+1]*(pos-double(j));
    const double phase=2*pi*target*double(i)/rate;
    out[i]=static_cast<int16_t>(std::clamp(std::lround(2.0*(sample*std::complex<double>(std::cos(phase),std::sin(phase))).real()),-32768L,32767L));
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
static void checkObservedParity(const char* path){
  std::ifstream in(path);
  assert(in.good());
  std::string line;
  size_t records=0;
  while(std::getline(in,line)){
    if(line.empty()||line[0]=='#')continue;
    assert(line.size()==174);
    uint8_t bits[174]{};
    for(size_t i=0;i<174;++i){assert(line[i]=='0'||line[i]=='1');bits[i]=static_cast<uint8_t>(line[i]-'0');}
    uint16_t failures=87;
    assert(Js8NormalFec::syndrome(bits,174,failures)&&failures==0);
    bits[records%174]^=1;
    assert(Js8NormalFec::syndrome(bits,174,failures)&&failures==3);
    ++records;
  }
  assert(records==566);
  std::printf("JS8 independently inferred parity: %zu numeric reference codewords, single-bit syndrome weight 3.\n",records);
}
struct HostDict{
  std::vector<uint8_t> bytes;
  Js8JscDictionary::Source source{};
  Js8JscDictionary::Workspace workspace{};
  static bool read(void* ctx,uint32_t offset,uint8_t* out,size_t n){
    auto& h=*static_cast<HostDict*>(ctx);
    if(offset>h.bytes.size()||n>h.bytes.size()-offset)return false;
    std::memcpy(out,h.bytes.data()+offset,n);return true;
  }
  static bool inflate(void*,const uint8_t* packed,size_t n,uint8_t* plain,size_t cap,size_t& written){
    uLongf len=cap;
    const int rc=uncompress(plain,&len,packed,n);written=len;
    return rc==Z_OK;
  }
  static bool lookup(void* ctx,uint32_t index,char* word,size_t capacity){
    auto& h=*static_cast<HostDict*>(ctx);
    return Js8JscDictionary::lookup(h.source,h.workspace,index,word,capacity);
  }
  explicit HostDict(const char* path){
    std::ifstream in(path,std::ios::binary);
    assert(in.good());
    bytes.assign(std::istreambuf_iterator<char>(in),{});
    assert(bytes.size()<1250000);
    source={this,read,inflate,static_cast<uint32_t>(bytes.size())};
  }
};
static void checkDictionary(HostDict& dict){
  assert(Js8JscDictionary::validate(dict.source));
  char word[27]{};
  assert(HostDict::lookup(&dict,0,word,sizeof(word))&&std::strcmp(word,"E")==0);
  assert(HostDict::lookup(&dict,37644,word,sizeof(word))&&std::strcmp(word,"HIDING")==0);
  assert(HostDict::lookup(&dict,262143,word,sizeof(word)));
  assert(!HostDict::lookup(&dict,262144,word,sizeof(word)));
  assert(!HostDict::lookup(&dict,37644,word,2));
  Js8DataParser::Result data{};
  uint8_t bits[75]{};
  const char huff[]="10" "00011" "100" "110011" "110011" "11111" "0";
  for(size_t i=0;i<72;++i)bits[i]=i<sizeof(huff)-1?static_cast<uint8_t>(huff[i]-'0'):1;
  bits[73]=bits[74]=1;
  assert(Js8DataParser::parse(bits,75,{},data)&&std::strcmp(data.text,"HELLO")==0&&!data.compressed);
  // Fast-data flag, compressed index zero, separator and terminator.
  for(size_t i=0;i<72;++i)bits[i]=i<4?0:i==5?0:1;
  bits[72]=1;bits[73]=bits[74]=0;
  assert(Js8DataParser::parse(bits,75,{&dict,HostDict::lookup},data)&&std::strcmp(data.text,"E ")==0);
  assert(!Js8DataParser::parse(bits,75,{},data)&&data.text[0]==0);
  assert(!Js8DataParser::parse(bits,74,{&dict,HostDict::lookup},data));
}
static void putBits(uint8_t* bits,size_t start,size_t n,uint64_t value){
  for(size_t i=0;i<n;++i)bits[start+n-1-i]=static_cast<uint8_t>((value>>i)&1u);
}
static void checkCompound(){
  uint8_t bits[75]{};
  const char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /@";
  const char call[]="K1A BC     ";
  static_assert(sizeof(call)==12,"eleven-character compound field");
  uint64_t value=0;
  for(size_t i=0;i<11;++i){
    if(i==3||i==7)value=value*2+(call[i]=='/'?1:0);
    else value=value*(i==0?39:38)+static_cast<uint64_t>(std::strchr(alphabet,call[i])-alphabet);
  }
  putBits(bits,3,50,value);
  putBits(bits,53,16,23883);
  putBits(bits,72,3,3);
  Js8CompoundParser::Result c{};
  assert(Js8CompoundParser::parse(bits,75,c)&&std::strcmp(c.call,"K1ABC")==0&&std::strcmp(c.grid,"EM73")==0);
  assert(std::strcmp(c.label,"HB")==0&&c.type==0);
  putBits(bits,53,16,23883|32768);putBits(bits,69,3,1);
  assert(Js8CompoundParser::parse(bits,75,c)&&std::strcmp(c.label,"CQ DX")==0);
  putBits(bits,0,3,2);putBits(bits,53,16,32410+128+64+17);
  assert(Js8CompoundParser::parse(bits,75,c)&&std::strcmp(c.label,"HEARTBEAT SNR")==0&&c.hasSnr&&c.snr==-14);
  bits[72]=1;
  assert(!Js8CompoundParser::parse(bits,75,c)&&!c.label);
}
static bool abortImmediately(void*){return false;}
int main(int argc,char** argv){
  checkCompound();
  static_assert(Js8Presets::count==11,"HF/CB only");
  assert(Js8Presets::entries[8].kHz==27235&&Js8Presets::entries[9].kHz==27245);
  constexpr size_t reserve=StorageBudget::kRecoveryReserve,margin=StorageBudget::kWriteMargin,file=1123572;
  assert(StorageBudget::canWrite(reserve+margin+file,0,file));
  assert(!StorageBudget::canWrite(reserve+margin+file,1,file));
  assert(!StorageBudget::canWrite(1000,2000,file));
  assert(StorageBudget::reserveIntact(reserve,0)&&!StorageBudget::reserveIntact(reserve,1));
  assert(argc==7);
  checkObservedParity(argv[4]);
  HostDict dictionary(argv[5]);checkDictionary(dictionary);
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
  auto fecScratch=std::make_unique<Js8NormalFec::Workspace>();
  Js8NormalFec::Result fec{};
  assert(Js8NormalFec::decode(result.channelLlr,174,*fecScratch,fec));
  assert(fec.verified&&fec.parityPassed&&fec.crcPassed&&fec.unsatisfiedChecks==0);
  assert(fec.flags==3&&std::memcmp(fec.payload,result.diagnosticPayload,75)==0);
  Js8MessageParser::Result verifiedMessage{};
  assert(Js8MessageParser::parseDirectedDiagnostic(fec.payload,75,verifiedMessage));
  assert(std::strcmp(verifiedMessage.from,"KG9B")==0&&std::strcmp(verifiedMessage.to,"KN4CRD")==0);
  assert(verifiedMessage.commandId==29&&verifiedMessage.extraValue==-14);
  float damaged[174]{};
  for(size_t i=0;i<174;++i)damaged[i]=result.channelLlr[i]<0?-5.0f:5.0f;
  damaged[20]=damaged[20]<0?0.25f:-0.25f;
  damaged[102]=damaged[102]<0?0.25f:-0.25f;
  assert(Js8NormalFec::decode(damaged,174,*fecScratch,fec));
  assert(fec.verified&&fec.iterations>0&&fec.changedBits>=2);
  assert(std::memcmp(fec.payload,result.diagnosticPayload,75)==0);
  std::printf("JS8 FEC original A_1_4: full parity + CRC; two damaged channel bits corrected in %u iterations.\n",unsigned(fec.iterations));
  float zeroLlr[174]{};
  assert(Js8NormalFec::decode(zeroLlr,174,*fecScratch,fec)&&!fec.verified);
  zeroLlr[0]=std::numeric_limits<float>::quiet_NaN();
  assert(!Js8NormalFec::decode(zeroLlr,174,*fecScratch,fec));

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
  std::printf("JS8 NORMAL official A_1_4.wav: 21/21 pilots, 58 tones, exact 75-bit payload, CRC %u; start=%zu, first tone=%.2f Hz. Raw diagnostic (separate FEC checks above).\n",
      unsigned(crc),result.acquisition.frameStart,cfg.firstToneHz+result.acquisition.frequencyOffsetHz);
  // A second independent official WAV, not a byte-identical duplicate.
  const auto pcm2=decimateTo4k(readMono12k(argv[2]));
  assert(Js8NormalBlind::discover(pcm2.data(),pcm2.size(),*scratch,blind));
  assert(blind.count&&std::fabs(blind.candidates[0].firstToneHz-556.25f)<6.3f);
  assert(blind.candidates[0].matched>=17);
  std::printf("JS8 blind A_2_1: %.3f Hz @ %zu samples (candidate only, not a decoded frame).\n",blind.candidates[0].firstToneHz,blind.candidates[0].start);
  // Third independent official WAV contains another fully verified strong frame.
  const auto pcm3=decimateTo4k(readMono12k(argv[3]));
  assert(Js8NormalBlind::discover(pcm3.data(),pcm3.size(),*scratch,blind));
  assert(blind.count);
  bool foundThird=false;
  for(size_t i=0;i<blind.count;++i){
    const auto c=blind.candidates[i];
    Js8NormalAcquire::Search local;
    local.firstStart=c.start>=160?c.start-160:0;
    local.lastStart=std::min(c.start+160,pcm3.size()-Js8NormalSync::kFrameSamples);
    local.startStep=20;local.firstToneHz=c.firstToneHz;
    local.minFrequencyOffsetHz=-3.125f;local.maxFrequencyOffsetHz=3.125f;local.frequencyStepHz=0.5f;
    local.maxCandidates=256;local.minimumMatchedPilots=17;local.minimumMeanExpectedToBest=0.60f;
    local.minimumMeanExpectedToTotal=0.25f;
    Js8NormalReceiver::Result r{};
    if(!Js8NormalReceiver::receive(pcm3.data(),pcm3.size(),local,r)||!r.softBitsReady)continue;
    if(!Js8NormalFec::decode(r.channelLlr,174,*fecScratch,fec)||!fec.verified)continue;
    uint16_t ccrc=0;
    if(!Js8NormalCrc12::compute(fec.payload,75,ccrc))continue;
    if(ccrc==1302&&fec.flags==0){
      std::printf("JS8 FEC A_2_6: independently received full parity and CRC %u.\n",unsigned(ccrc));
      Js8DataParser::Result decodedText{};
      assert(Js8DataParser::parse(fec.payload,75,{&dictionary,HostDict::lookup},decodedText));
      assert(decodedText.compressed&&std::strcmp(decodedText.text,"W HIDING OUT IN A ")==0);
      std::printf("MIT JSC original A_2_6 compressed text: [%s]\n",decodedText.text);
      foundThird=true;break;
    }
  }
  assert(foundThird);
  // Device-style common RX pipeline: actual whole-slot search, FEC, then parsing.
  auto pipeline=std::make_unique<Js8RxPipeline::Workspace>();
  Js8RxPipeline::Result decoded{};
  Js8RxPipeline::Config config{};
  config.candidateLimit=4;
  assert(Js8RxPipeline::decode(pcm.data(),pcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded));
  bool hadDirected=false;
  for(size_t i=0;i<decoded.count;++i){
    const auto& f=decoded.frames[i];
    if(f.textReady&&std::strcmp(f.from,"KG9B")==0&&std::strcmp(f.to,"KN4CRD")==0)hadDirected=true;
  }
  assert(hadDirected);
  assert(Js8RxPipeline::decode(pcm3.data(),pcm3.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded));
  bool hadText=false;
  for(size_t i=0;i<decoded.count;++i)if(std::strcmp(decoded.frames[i].text,"W HIDING OUT IN A ")==0)hadText=true;
  assert(hadText);
  config.progress=abortImmediately;
  assert(!Js8RxPipeline::decode(pcm.data(),pcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  std::puts("JS8 common RX pipeline: verified directed and compressed real recordings, bounded cancellation, heartbeat/compound checks passed.");
  std::vector<int16_t> silence(60000,0);
  assert(Js8NormalBlind::discover(silence.data(),silence.size(),*scratch,blind)&&blind.count==0);
  assert(!Js8NormalBlind::discover(pcm.data(),100,*scratch,blind));
  assert(Js8NormalReceiver::receive(silence.data(),silence.size(),cfg,result));
  assert(!result.synchronized&&!result.softBitsReady&&!result.crcMatched);
  assert(!Js8NormalReceiver::receive(pcm.data(),100,cfg,result));
  // The upstream E (SLOW) test vector is 30 s; its first two seconds
  // are silent in the provided file. Expected payload and
  // CRC were independently measured from the remaining 8-FSK tones.
  const auto slowPcm=decimateTo4k(readMono12k(argv[6],360000));
  assert(slowPcm.size()==120000);
  config.progress=nullptr;
  config.mode=Js8Mode::Mode::Slow;
  config.startStep=40;config.frequencyStep=0.75f; // actual device budget
  assert(!Js8RxPipeline::decode(pcm.data(),pcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded));
  assert(Js8RxPipeline::decode(slowPcm.data(),slowPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded));
  constexpr char slowPayload[]="011101110101010110100110011101001000111111111111111111111111111111111111111";
  bool foundSlow=false;
  for(size_t j=0;j<decoded.count;++j){
    const auto& frame=decoded.frames[j];bool exact=frame.flags==7;
    for(size_t k=0;k<75;++k)exact=exact&&frame.payload[k]==static_cast<uint8_t>(slowPayload[k]-'0');
    if(exact){uint16_t crc=0;assert(Js8NormalCrc12::compute(frame.payload,75,crc)&&crc==3660);
      assert(std::fabs(frame.firstToneHz-1291.0f)<4.0f);
      std::printf("JS8 SLOW E_1_1: full parity + CRC %u, exact 75-bit payload, first tone %.2f Hz, text [%s].\n",unsigned(crc),frame.firstToneHz,frame.text);
      foundSlow=true;break;}
  }
  std::printf("JS8 SLOW: %zu coarse candidates, %zu verified frames.\n",decoded.candidateCount,decoded.count);
  assert(foundSlow);
  std::vector<int16_t> slowSilence(120000,0);
  assert(Js8RxPipeline::decode(slowSilence.data(),slowSilence.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  config.progress=abortImmediately;
  assert(!Js8RxPipeline::decode(slowPcm.data(),slowPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  config.progress=nullptr;config.mode=Js8Mode::Mode::Fast;
  const auto fastPcm=retimeReference(slowPcm,config.mode);
  assert(fastPcm.size()==40000);
  assert(Js8RxPipeline::decode(fastPcm.data(),fastPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded));
  bool foundFast=false;
  for(size_t j=0;j<decoded.count;++j){
    const auto& frame=decoded.frames[j];bool exact=frame.flags==7;
    for(size_t k=0;k<75;++k)exact=exact&&frame.payload[k]==static_cast<uint8_t>(slowPayload[k]-'0');
    if(exact){uint16_t crc=0;assert(Js8NormalCrc12::compute(frame.payload,75,crc)&&crc==3660);
      assert(std::fabs(frame.firstToneHz-1000.0f)<4.0f);
      assert(std::strcmp(frame.text,"KN4CRD: TEST")==0);
      std::printf("JS8 FAST (retimed official E waveform): full parity + CRC %u, text [%s].\n",unsigned(crc),frame.text);
      foundFast=true;break;}
  }
  std::printf("JS8 FAST: %zu coarse candidates, %zu verified frames.\n",decoded.candidateCount,decoded.count);
  assert(foundFast);
  std::vector<int16_t> fastSilence(40000,0);
  assert(Js8RxPipeline::decode(fastSilence.data(),fastSilence.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  config.progress=abortImmediately;
  assert(!Js8RxPipeline::decode(fastPcm.data(),fastPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  config.progress=nullptr;config.mode=Js8Mode::Mode::Turbo;
  const auto turboPcm=retimeReference(slowPcm,config.mode);
  assert(turboPcm.size()==24000);
  assert(Js8RxPipeline::decode(turboPcm.data(),turboPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded));
  bool foundTurbo=false;
  for(size_t j=0;j<decoded.count;++j){
    const auto& frame=decoded.frames[j];bool exact=frame.flags==7;
    for(size_t k=0;k<75;++k)exact=exact&&frame.payload[k]==static_cast<uint8_t>(slowPayload[k]-'0');
    if(exact){uint16_t crc=0;assert(Js8NormalCrc12::compute(frame.payload,75,crc)&&crc==3660);
      assert(std::fabs(frame.firstToneHz-1000.0f)<4.0f);
      assert(std::strcmp(frame.text,"KN4CRD: TEST")==0);
      std::printf("JS8 TURBO (retimed official E waveform): full parity + CRC %u, text [%s].\n",unsigned(crc),frame.text);
      foundTurbo=true;break;}
  }
  std::printf("JS8 TURBO: %zu coarse candidates, %zu verified frames.\n",decoded.candidateCount,decoded.count);
  assert(foundTurbo);
  std::vector<int16_t> turboSilence(24000,0);
  assert(Js8RxPipeline::decode(turboSilence.data(),turboSilence.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  config.progress=abortImmediately;
  assert(!Js8RxPipeline::decode(turboPcm.data(),turboPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  config.progress=nullptr;config.mode=Js8Mode::Mode::Ultra;
  const auto ultraPcm=retimeReference(slowPcm,config.mode);
  assert(ultraPcm.size()==16000);
  assert(Js8RxPipeline::decode(ultraPcm.data(),ultraPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded));
  bool foundUltra=false;
  for(size_t j=0;j<decoded.count;++j){
    const auto& frame=decoded.frames[j];bool exact=frame.flags==7;
    for(size_t k=0;k<75;++k)exact=exact&&frame.payload[k]==static_cast<uint8_t>(slowPayload[k]-'0');
    if(exact){uint16_t crc=0;assert(Js8NormalCrc12::compute(frame.payload,75,crc)&&crc==3660);
      assert(std::fabs(frame.firstToneHz-1000.0f)<4.0f);
      assert(std::strcmp(frame.text,"KN4CRD: TEST")==0);
      std::printf("JS8 ULTRA (retimed official E waveform): full parity + CRC %u, text [%s].\n",unsigned(crc),frame.text);
      foundUltra=true;break;}
  }
  std::printf("JS8 ULTRA: %zu coarse candidates, %zu verified frames.\n",decoded.candidateCount,decoded.count);
  assert(foundUltra);
  std::vector<int16_t> ultraSilence(16000,0);
  assert(Js8RxPipeline::decode(ultraSilence.data(),ultraSilence.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  config.progress=abortImmediately;
  assert(!Js8RxPipeline::decode(ultraPcm.data(),ultraPcm.size(),config,{&dictionary,HostDict::lookup},*pipeline,decoded)&&decoded.count==0);
  // AUTO sees the same 30-s audio block and must identify the actual mode
  // through successful physical decoding, not from a fixture hint.
  auto autoResult=std::make_unique<Js8RxPipeline::Result>();
  const std::vector<int16_t>* vectors[]={&pcm,&slowPcm,&fastPcm,&turboPcm,&ultraPcm};
  const size_t offsets[]={0,0,80000,48000,32000};
  std::vector<int16_t> autoPcm(Js8AutoRx::kSamples,0);
  config.progress=nullptr;config.mode=Js8Mode::Mode::Auto;
  for(uint8_t m=0;m<Js8Mode::physicalCount;++m){
    std::fill(autoPcm.begin(),autoPcm.end(),0);
    const auto& input=*vectors[m];
    assert(offsets[m]+input.size()<=autoPcm.size());
    std::copy(input.begin(),input.end(),autoPcm.begin()+offsets[m]);
    Js8AutoRx::State state{};Js8AutoRx::Stats stats{};
    assert(Js8AutoRx::scan(autoPcm.data(),autoPcm.size(),true,0,state,config,{&dictionary,HostDict::lookup},*pipeline,decoded,*autoResult,stats));
    bool correct=false;
    for(size_t j=0;j<autoResult->count;++j){
      const auto& actual=autoResult->frames[j];
      if(actual.mode!=static_cast<Js8Mode::Mode>(m))continue;
      if(m==0)correct=correct||(std::strcmp(actual.from,"KG9B")==0&&std::strcmp(actual.to,"KN4CRD")==0);
      else correct=correct||std::strcmp(actual.text,"KN4CRD: TEST")==0;
    }
    std::printf("JS8 AUTO reference: %s %zu verified total, tried %u.\n",Js8Mode::label(static_cast<Js8Mode::Mode>(m)),autoResult->count,unsigned(stats.tried));
    assert(correct&&stats.tried<=Js8Mode::physicalCount&&stats.completed<=stats.tried);
  }
  std::fill(autoPcm.begin(),autoPcm.end(),0);
  Js8AutoRx::State autoState{};Js8AutoRx::Stats autoStats{};
  // UTC offset for the 4-s grid at an odd 30-s boundary is 2 s.
  assert(Js8AutoRx::chooseWindow(autoPcm.data(),autoPcm.size(),Js8Mode::Mode::Ultra,true,30000000u,0)==8000);
  assert(Js8AutoRx::scan(autoPcm.data(),autoPcm.size(),false,0,autoState,config,{&dictionary,HostDict::lookup},*pipeline,decoded,*autoResult,autoStats)&&autoResult->count==0);
  config.progress=abortImmediately;
  assert(!Js8AutoRx::scan(autoPcm.data(),autoPcm.size(),false,0,autoState,config,{&dictionary,HostDict::lookup},*pipeline,decoded,*autoResult,autoStats)&&autoResult->count==0&&autoStats.interrupted);
  std::puts("JS8 host checks: five manual modes and AUTO mode recognition, corrupted CRC, silence, bounded window and cancellation passed.");
}
