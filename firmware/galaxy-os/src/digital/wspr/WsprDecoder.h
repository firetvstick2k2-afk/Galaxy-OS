#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wspr {
// Receive-only WSPR type 1, independent implementation from protocol facts:
// Joe Taylor K1JT, WSPR 2.0 User's Guide, Appendix B (published test vector);
// https://www.zaarc.org/WSPR_2.0_User.pdf
// https://www.arrl.org/wspr ; https://wsjtx.github.io/wsjtx/guide-full.html
// K=32, rate 1/2 Layland-Lushbaugh polynomials and bit-reversal interleave.
inline constexpr unsigned kSymbols=162,kBits=50,kTail=31,kSteps=kBits+kTail;
inline constexpr uint32_t kPoly0=0xf2d05351u,kPoly1=0xe4613c47u;
inline constexpr unsigned kInputRate=6000,kRate=375,kDecimation=16,kSamples=120*kRate;
inline constexpr unsigned kSymbolSamples=256,kFft=512,kLagCount=9,kBeam=128;
inline constexpr float kSpacing=375.0f/256.0f,kBinHz=375.0f/512.0f,kPi=3.14159265358979323846f;
inline constexpr int kFirstBin=-142,kLastBin=136,kCandidates=kLastBin-kFirstBin+1;
inline constexpr uint8_t kSync[kSymbols]={1,1,0,0,0,0,0,0,1,0,0,0,1,1,1,0,0,0,1,0,0,1,0,1,1,1,1,0,0,0,0,0,0,0,1,0,0,1,0,1,0,0,0,0,0,0,1,0,1,1,0,0,1,1,0,1,0,0,0,1,1,0,1,0,0,0,0,1,1,0,1,0,1,0,1,0,1,0,0,1,0,0,1,0,1,1,0,0,0,1,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,0,1,0,0,1,1,1,0,1,1,0,0,1,1,0,1,0,0,0,1,1,1,0,0,0,0,0,1,0,1,0,0,1,1,0,0,0,0,0,0,0,1,1,0,1,0,1,1,0,0,0,1,1,0,0,0};
inline uint8_t parity(uint32_t x){x^=x>>16;x^=x>>8;x^=x>>4;return static_cast<uint8_t>((0x6996u>>(x&15u))&1u);}
inline uint8_t reverse8(uint8_t x){uint8_t y=0;for(unsigned i=0;i<8;++i){y=static_cast<uint8_t>((y<<1)|(x&1u));x>>=1;}return y;}
struct Message {
  char call[7]{},grid[5]{};
  uint8_t dbm=0;
  float quality=0,audioHz=0,dt=0,sync=0;
  uint8_t disagreements=0;
};
inline bool unpack(uint64_t bits,Message& out){
  if(bits>>50)return false;
  uint32_t n=static_cast<uint32_t>(bits>>22),m=static_cast<uint32_t>(bits&0x3fffff);
  if(n>=37u*36u*10u*27u*27u*27u)return false;
  const int power=static_cast<int>(m&127u)-64;
  if(power<0||power>60||(power%10!=0&&power%10!=3&&power%10!=7))return false;
  unsigned grid=m>>7;if(grid>=32400)return false;
  char call[7]{};
  for(int i=5;i>=3;--i){const unsigned v=n%27;n/=27;call[i]=v==26?' ':static_cast<char>('A'+v);}
  call[2]=static_cast<char>('0'+n%10);n/=10;
  constexpr char chars[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ ";
  call[1]=chars[n%36];n/=36;call[0]=chars[n];
  size_t first=call[0]==' '?1:0,last=6;
  while(last>first&&call[last-1]==' ')--last;
  // A standard call has a digit in the normalized third position and
  // a nonempty alphabetic suffix; embedded spaces are not a type-1 call.
  if(last<=3)return false;
  for(size_t i=first;i<last;++i)if(call[i]==' ')return false;
  Message decoded{};
  std::memcpy(decoded.call,call+first,last-first);
  const unsigned lon=179-grid/180,lat=grid%180;
  decoded.grid[0]=static_cast<char>('A'+lon/10);decoded.grid[1]=static_cast<char>('A'+lat/10);
  decoded.grid[2]=static_cast<char>('0'+lon%10);decoded.grid[3]=static_cast<char>('0'+lat%10);
  decoded.dbm=static_cast<uint8_t>(power);out=decoded;return true;
}

// Limited-width soft tree search, not an unrestricted Viterbi/Fano search.
// The tail is forced to zero. Metrics are signed channel confidences;
// retaining only kBeam paths makes the worst-case memory/work explicit.
class Fec {
public:
  bool decode(const int8_t* interleaved,Message& out){
    if(!interleaved)return false;
    unsigned p=0;int strength=0;
    for(unsigned i=0;i<256;++i){const unsigned j=reverse8(static_cast<uint8_t>(i));if(j<kSymbols){soft_[p++]=interleaved[j];strength+=std::abs(static_cast<int>(interleaved[j]));}}
    if(p!=kSymbols||strength<static_cast<int>(kSymbols)*8)return false;
    beam_[0]={};unsigned count=1;
    for(unsigned step=0;step<kSteps;++step){
      unsigned generated=0;
      for(unsigned i=0;i<count;++i)for(unsigned b=0;b<(step<kBits?2u:1u);++b){
        const auto& base=beam_[i];Path v{};
        v.state=(base.state<<1)|b;
        v.bits=step<kBits?(base.bits<<1)|b:base.bits;
        v.metric=base.metric+(parity(v.state&kPoly0)?soft_[2*step]:-soft_[2*step])+
          (parity(v.state&kPoly1)?soft_[2*step+1]:-soft_[2*step+1]);
        next_[generated++]=v;
      }
      const auto higher=[](const Path& a,const Path& b){return a.metric>b.metric||(a.metric==b.metric&&a.bits<b.bits);};
      count=std::min<unsigned>(generated,kBeam);
      std::partial_sort(next_,next_+count,next_+generated,higher);
      std::copy(next_,next_+count,beam_);
    }
    const Path& best=beam_[0];
    // Do not search lower-ranked paths for conveniently valid callsigns:
    // WSPR has no payload CRC. Require strong re-encoding agreement and
    // a metric margin to the next independent payload.
    if(best.metric<strength*6/10||(count>1&&best.metric-beam_[1].metric<16))return false;
    Message msg{};if(!unpack(best.bits,msg))return false;
    uint32_t state=0;unsigned errors=0;
    for(unsigned step=0;step<kSteps;++step){
      const uint32_t bit=step<kBits?static_cast<uint32_t>((best.bits>>(kBits-1-step))&1u):0;
      state=(state<<1)|bit;
      const uint32_t polynomials[]={kPoly0,kPoly1};
      for(unsigned j=0;j<2;++j){const int8_t v=soft_[2*step+j];if(v&&((v>0)!=static_cast<bool>(parity(state&polynomials[j]))))++errors;}
    }
    if(errors>24)return false;
    msg.quality=static_cast<float>(best.metric)/strength;msg.disagreements=static_cast<uint8_t>(errors);out=msg;return true;
  }
private:
  struct Path{uint64_t bits=0;uint32_t state=0;int metric=0;};
  Path beam_[kBeam]{},next_[2*kBeam]{};
  int8_t soft_[kSymbols]{};
};

// 1500 Hz quarter-rate mixer and 3rd-order CIC decimator to complex 375 Hz.
// Unsigned wrapping arithmetic is intentional (integrators and combs).
// No full-rate PCM storage. RX slot starts at even UTC minute; offsets
// 0...2 s around the nominal +1 s symbol start are searched after capture.
class Receiver {
public:
  enum class Stage:uint8_t{Idle,Capturing,Search,Extract,Done,Rejected};
  void start(){
    count_=phase_=0;std::memset(integrator_,0,sizeof(integrator_));std::memset(delay_,0,sizeof(delay_));
    std::memset(score_,0,sizeof(score_));std::memset(energy_,0,sizeof(energy_));
    lag_=symbol_=bestLag_=0;bestBin_=0;bestRank_=bestSync_=0;message_={};
    for(unsigned i=0;i<kFft/2;++i){const float a=2*kPi*i/kFft;cos_[i]=std::cos(a);sin_[i]=-std::sin(a);}
    stage_=Stage::Capturing;
  }
  void cancel(){stage_=Stage::Idle;count_=0;}
  Stage stage()const{return stage_;}
  size_t captured()const{return count_;}
  const Message& message()const{return message_;}
  unsigned searched()const{return stage_==Stage::Search?lag_*kSymbols+symbol_:kLagCount*kSymbols;}
  void consume(const int16_t* samples,size_t n){
    if(!samples||stage_!=Stage::Capturing)return;
    for(size_t j=0;j<n&&count_<kSamples;++j){
      const int32_t x=samples[j];int32_t i=0,q=0;
      switch(phase_&3u){case 0:i=x;break;case 1:q=-x;break;case 2:i=-x;break;default:q=x;break;}
      const int32_t v[]={i,q};
      for(unsigned c=0;c<2;++c){integrator_[c][0]+=static_cast<uint32_t>(v[c]);integrator_[c][1]+=integrator_[c][0];integrator_[c][2]+=integrator_[c][1];}
      if(++phase_==kDecimation){
        phase_=0;
        for(unsigned c=0;c<2;++c){
          uint32_t z=integrator_[c][2];
          for(unsigned k=0;k<3;++k){const uint32_t old=z;z-=delay_[c][k];delay_[c][k]=old;}
          const int64_t signedValue=z<=0x7fffffffu?static_cast<int64_t>(z):static_cast<int64_t>(z)-0x100000000LL;
          // 16^3 CIC gain; analytic mixer divides signal amplitude by 2.
          const int32_t val=static_cast<int32_t>(signedValue/2048);
          iq_[count_][c]=static_cast<int16_t>(std::max<int32_t>(-32768,std::min<int32_t>(32767,val)));
        }
        ++count_;
      }
    }
    if(count_==kSamples){stage_=Stage::Search;symbol_=lag_=0;}
  }
  // Bounded work per call. Caller can yield/cancel between FFTs.
  Stage step(unsigned budget=4){
    budget=std::min<unsigned>(budget,8);
    while(budget--&&(stage_==Stage::Search||stage_==Stage::Extract)){
      const unsigned lag=stage_==Stage::Search?lag_:bestLag_;
      const unsigned start=(lag*kRate+2)/4+symbol_*kSymbolSamples;
      spectrum(start);
      if(stage_==Stage::Search){
        for(int bin=kFirstBin;bin<=kLastBin;++bin){
          const float p0=power(bin),p1=power(bin+2),p2=power(bin+4),p3=power(bin+6);
          const float sum=p0+p1+p2+p3,diff=p0+p2-p1-p3;
          const unsigned c=static_cast<unsigned>(bin-kFirstBin);
          energy_[c]+=sum;score_[c]+=kSync[symbol_]?-diff:diff;
        }
        if(++symbol_==kSymbols){
          for(int bin=kFirstBin;bin<=kLastBin;++bin){
            const unsigned c=static_cast<unsigned>(bin-kFirstBin);
            const float total=energy_[c],quality=total>1.0f?score_[c]/total:0;
            const float rank=quality*std::sqrt(total);
            // Reject pure noise/carriers rather than attempt all possible
            // messages. Not a calibrated RF SNR or a sensitivity claim.
            if(quality>=0.25f&&rank>bestRank_){bestRank_=rank;bestSync_=quality;bestBin_=bin;bestLag_=lag_;}
          }
          symbol_=0;std::memset(score_,0,sizeof(score_));std::memset(energy_,0,sizeof(energy_));
          if(++lag_==kLagCount)stage_=bestRank_>0?Stage::Extract:Stage::Rejected;
        }
      }else{
        const int lo=bestBin_+2*kSync[symbol_],hi=lo+4;
        const float p0=power(lo),p1=power(hi);
        const float wrong=power(bestBin_+2*(1-kSync[symbol_]))+power(bestBin_+4+2*(1-kSync[symbol_]));
        const float total=p0+p1+wrong;
        channel_[symbol_]=static_cast<int8_t>(total>1?std::lround(127*(p1-p0)/total):0);
        if(++symbol_==kSymbols){
          if(fec_.decode(channel_,message_)){
            message_.audioHz=1500+(bestBin_+3)*kBinHz;
            message_.dt=bestLag_/4.0f-1;message_.sync=bestSync_;
            stage_=Stage::Done;
          }else stage_=Stage::Rejected;
        }
      }
    }
    return stage_;
  }
private:
  int16_t iq_[kSamples][2]{};
  uint32_t integrator_[2][3]{},delay_[2][3]{};
  unsigned count_=0,phase_=0,lag_=0,symbol_=0,bestLag_=0;
  int bestBin_=0;
  Stage stage_=Stage::Idle;
  float bestRank_=0,bestSync_=0;
  float re_[kFft]{},im_[kFft]{},cos_[kFft/2]{},sin_[kFft/2]{};
  float score_[kCandidates]{},energy_[kCandidates]{};
  int8_t channel_[kSymbols]{};
  Message message_{};
  Fec fec_;
  void spectrum(unsigned start){
    for(unsigned i=0;i<kFft;++i){
      re_[i]=i<kSymbolSamples?iq_[start+i][0]:0;
      im_[i]=i<kSymbolSamples?iq_[start+i][1]:0;
    }
    for(unsigned i=1,j=0;i<kFft;++i){
      unsigned b=kFft>>1;for(;j&b;b>>=1)j^=b;j^=b;
      if(i<j){std::swap(re_[i],re_[j]);std::swap(im_[i],im_[j]);}
    }
    for(unsigned len=2;len<=kFft;len*=2){
      const unsigned h=len/2,step=kFft/len;
      for(unsigned i=0;i<kFft;i+=len)for(unsigned j=0;j<h;++j){
        const unsigned a=i+j,b=a+h;
        const float wr=cos_[j*step],wi=sin_[j*step];
        const float tr=re_[b]*wr-im_[b]*wi,ti=re_[b]*wi+im_[b]*wr;
        re_[b]=re_[a]-tr;im_[b]=im_[a]-ti;re_[a]+=tr;im_[a]+=ti;
      }
    }
  }
  float power(int bin)const{const unsigned n=static_cast<unsigned>(bin+kFft)%kFft;return re_[n]*re_[n]+im_[n]*im_[n];}
};
static_assert(sizeof(Receiver)<=208*1024,"WSPR receiver fixed PSRAM budget");
static_assert(2*kRate+kSymbols*kSymbolSamples<=kSamples,"lag windows inside UTC slot");
} // namespace wspr
