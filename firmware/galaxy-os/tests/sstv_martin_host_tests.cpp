#include "../src/digital/sstv/SstvMartinDecoder.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <array>

// Independent sender timing fixture: no decoder constants used to generate
// durations or RGB expectations. Synthetic technical vectors only.
namespace {
constexpr int kRate=6000,kColumns=320,kRows=256;
constexpr double kTau=6.2831853071795864769;
struct Capture {
  unsigned starts=0,ends=0,rows=0;
  bool full=false;
  float offset=0;
  int tolerance=0;
  static uint8_t expected(unsigned row,unsigned channel,unsigned bar){
    static constexpr uint8_t colors[4][3]={{255,0,0},{0,255,0},{0,0,255},{128,64,192}};
    return colors[(bar+row%4)%4][channel];
  }
  static void start(void* ctx,float off){
    auto& c=*static_cast<Capture*>(ctx);
    ++c.starts;c.rows=0;c.full=false;c.offset=off;
  }
  static void row(void* ctx,uint16_t y,const uint16_t* pixels,size_t count){
    auto& c=*static_cast<Capture*>(ctx);
    assert(y==c.rows&&count==kColumns&&pixels);
    for(unsigned bar=0;bar<4;++bar){
      const uint16_t pixel=pixels[bar*80+40];
      const int got[]={static_cast<int>((pixel>>11)&31),static_cast<int>((pixel>>5)&63),static_cast<int>(pixel&31)};
      for(unsigned ch=0;ch<3;++ch){
        const int expectedValue=expected(y,ch,bar)>>(ch==1?2:3);
        if(std::abs(got[ch]-expectedValue)>c.tolerance){
          std::fprintf(stderr,"SSTV row %u bar %u ch %u got=%d want=%d tolerance=%d\n",
            static_cast<unsigned>(y),bar,ch,got[ch],expectedValue,c.tolerance);
          assert(false);
        }
      }
    }
    ++c.rows;
  }
  static void end(void* ctx,bool full,uint16_t rows){
    auto& c=*static_cast<Capture*>(ctx);
    ++c.ends;c.full=full;assert(rows==c.rows);
  }
  sstv::Sink sink(){return {this,start,row,end};}
};

// Segment end is accumulated in integral microseconds and sampled on the
// 6-kHz absolute grid. A second path tests the real PCM/FM frontend with
// continuous phase, DC, controlled off-tuning and deterministic low noise.
struct Source {
  sstv::MartinReceiver& receiver;
  bool audio=false;
  int offset=0;
  uint64_t deadline=0,sent=0;
  double phase=0;
  uint32_t rng=0x9e3779b9u;
  std::array<int16_t,79> block{};
  size_t used=0,chunks=0;
  void flush(){if(used){receiver.consume(block.data(),used);used=0;++chunks;}}
  void tone(unsigned hz,uint32_t duration){
    deadline+=duration;
    while(sent*1000000ULL<deadline*kRate){
      if(audio){
        rng=1664525u*rng+1013904223u;
        int noise=static_cast<int>((rng>>24)&15)-8;
        if(hz){
          phase+=kTau*(static_cast<double>(hz)+offset)/kRate;
          if(phase>=kTau)phase-=kTau;
          block[used++]=static_cast<int16_t>(1700+840*std::sin(phase)+noise);
        }else block[used++]=1700;
        const size_t limit=1+(chunks*37)%block.size();
        if(used>=limit)flush();
      }else receiver.consumeTone(hz?static_cast<uint16_t>(static_cast<int>(hz)+offset):0);
      ++sent;
    }
  }
  void header(uint8_t code=44,bool badParity=false,bool badBreak=false,bool badStart=false,bool badStop=false){
    tone(1900,300000);tone(badBreak?1900:1200,10000);tone(1900,300000);
    tone(badStart?1500:1200,30000);
    unsigned ones=0;
    for(unsigned i=0;i<7;++i){const bool one=(code>>i)&1u;ones+=one;tone(one?1100:1300,30000);}
    const bool parity=((ones&1u)!=0)!=badParity;
    tone(parity?1100:1300,30000);tone(badStop?1900:1200,30000);
  }
  void line(unsigned row,bool noSync=false,bool gap=false){
    tone(noSync?1900:1200,4862);tone(1500,572);
    const unsigned channelOrder[]={1,2,0};
    for(unsigned channel:channelOrder){
      for(unsigned bar=0;bar<4;++bar){
        const unsigned color=Capture::expected(row,channel,bar);
        const unsigned f=1500+(800*color+127)/255;
        tone(gap&&channel==1&&bar==2?0:f,36608);
      }
      tone(1500,572);
    }
  }
};

void fullFrame(bool audio,int offset){
  sstv::MartinReceiver receiver;
  Capture c;c.tolerance=audio?5:1;
  assert(receiver.configure(c.sink()));
  Source src{receiver};src.audio=audio;src.offset=offset;
  src.tone(0,25000);src.header();
  for(unsigned y=0;y<kRows;++y)src.line(y);
  src.tone(0,50000);src.flush();
  if(!(c.starts==1&&c.ends==1&&c.full&&c.rows==kRows))
    std::fprintf(stderr,"SSTV full frame audio=%d off=%d starts=%u ends=%u rows=%u full=%d decoder offset=%.2f\n",
      audio,offset,c.starts,c.ends,c.rows,c.full,receiver.offsetHz());
  assert(c.starts==1&&c.ends==1&&c.full&&c.rows==kRows);
  assert(receiver.complete()&&!receiver.receiving()&&receiver.rows()==kRows);
  assert(std::fabs(c.offset-offset)<(audio?20.0f:2.0f));
}
void rejectHeader(uint8_t code,bool parity,bool missingBreak,bool wrongStart,bool wrongStop){
  sstv::MartinReceiver receiver;Capture c;assert(receiver.configure(c.sink()));
  Source src{receiver};src.header(code,parity,missingBreak,wrongStart,wrongStop);
  src.line(0);src.tone(0,100000);src.flush();
  assert(c.starts==0&&c.rows==0&&c.ends==0&&!receiver.receiving()&&!receiver.complete());
}
void incomplete(bool noSync,bool gap,bool reset){
  sstv::MartinReceiver receiver;Capture c;assert(receiver.configure(c.sink()));
  Source src{receiver};src.header();src.line(0);
  assert(c.starts==1&&c.rows==1&&receiver.receiving());
  if(reset)receiver.reset();
  else src.line(1,noSync,gap);
  src.tone(0,100000);src.flush();
  assert(c.ends==1&&!c.full&&c.rows==1&&!receiver.receiving()&&!receiver.complete());
}
}
int main(){
  fullFrame(false,0);fullFrame(false,-75);
  fullFrame(true,35);fullFrame(true,-35);
  rejectHeader(40,false,false,false,false); // Unsupported Martin M2
  rejectHeader(44,true,false,false,false);  // Invalid parity
  rejectHeader(44,false,true,false,false);  // Missing break
  rejectHeader(44,false,false,true,false);  // Wrong start
  rejectHeader(44,false,false,false,true);  // Wrong stop
  incomplete(true,false,false);incomplete(false,true,false);incomplete(false,false,true);
  {
    sstv::MartinReceiver noFirstSync;Capture missing;assert(noFirstSync.configure(missing.sink()));
    Source bad{noFirstSync};bad.header();bad.line(0,true);bad.tone(0,100000);
    assert(missing.starts==1&&missing.ends==1&&!missing.full&&missing.rows==0);
  }
  sstv::MartinReceiver receiver;Capture c;assert(receiver.configure(c.sink()));
  Source src{receiver};src.audio=true;src.tone(0,1200000);src.tone(1900,1200000);src.flush();
  assert(c.starts==0&&!receiver.receiving());
  std::printf("Martin M1 SSTV host vectors: 320x256 RGB565, G/B/R scan order, absolute fractional line grid, strict VIS/parity, +/-75 Hz tone and +/-35 Hz PCM DC/noise, chunk boundaries, missing sync/video rejection, reset and silence/carrier passed. Core %zu bytes.\n",sizeof(sstv::MartinReceiver));
}
