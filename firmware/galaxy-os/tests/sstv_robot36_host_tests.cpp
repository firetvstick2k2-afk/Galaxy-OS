#include "../src/digital/sstv/SstvRobot36Decoder.h"
#include "../src/digital/sstv/SstvMode.h"
#include "../src/digital/sstv/SstvBmp.h"
#include "../src/storage/StorageBudget.h"
#include <cstring>
#include <initializer_list>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <array>

// Independent sender timing fixture: no decoder constants used to generate
// durations or RGB expectations. Synthetic technical vectors only.
namespace {
constexpr int kRate=6000,kColumns=320,kRows=240;
constexpr double kTau=6.2831853071795864769;
struct Capture {
  unsigned starts=0,ends=0,rows=0;
  bool full=false;
  float offset=0;
  int tolerance=0;
  static uint8_t component(unsigned row,unsigned c,unsigned bar){
    // ITU-R BT.601 limited-range nominal Y/Cr/Cb colour vectors.
    // Luminance changes on the second row to prove pair reconstruction,
    // chroma always belongs to the two-row pair.
    static constexpr uint8_t colors[4][3]={{81,240,90},{145,34,54},{41,110,240},{128,128,128}};
    const auto& color=colors[(bar+row/2)%4];
    return static_cast<uint8_t>(color[c]+(c==0&&row%2?25:0));
  }
  static uint8_t expected(unsigned row,unsigned c,unsigned bar){
    const double y=component(row,0,bar)-16.0,cr=component(row,1,bar)-128.0,cb=component(row,2,bar)-128.0;
    const double result=c==0?1.164383*y+1.596027*cr:c==1?1.164383*y-.812968*cr-.391762*cb:1.164383*y+2.017232*cb;
    return result<=0?0:result>=255?255:static_cast<uint8_t>(std::lround(result));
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
  robot36::Sink sink(){return {this,start,row,end};}
};

// Segment end is accumulated in integral microseconds and sampled on the
// 6-kHz absolute grid. A second path tests the real PCM/FM frontend with
// continuous phase, DC, controlled off-tuning and deterministic low noise.
struct Source {
  robot36::Receiver& receiver;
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
  void header(uint8_t code=8,bool badParity=false,bool badBreak=false,bool badStart=false,bool badStop=false){
    tone(1900,300000);tone(badBreak?1900:1200,10000);tone(1900,300000);
    tone(badStart?1500:1200,30000);
    unsigned ones=0;
    for(unsigned i=0;i<7;++i){const bool one=(code>>i)&1u;ones+=one;tone(one?1100:1300,30000);}
    const bool parity=((ones&1u)!=0)!=badParity;
    tone(parity?1100:1300,30000);tone(badStop?1900:1200,30000);
  }
  void line(unsigned row,bool noSync=false,bool gap=false,bool wrongSeparator=false){
    tone(noSync?1900:1200,9000);tone(1500,3000);
    for(unsigned bar=0;bar<4;++bar){
      const unsigned color=Capture::component(row,0,bar);
      const unsigned f=1500+(800*color+127)/255;
      tone(gap&&bar==2?0:f,22000);
    }
    const bool odd=((row&1u)!=0)!=wrongSeparator;
    tone(odd?2300:1500,4500);tone(1900,1500);
    for(unsigned bar=0;bar<4;++bar){
      const unsigned color=Capture::component(row,row%2?2:1,bar);
      const unsigned f=1500+(800*color+127)/255;
      tone(f,11000);
    }
  }
};

void fullFrame(bool audio,int offset){
  robot36::Receiver receiver;
  Capture c;c.tolerance=audio?6:1;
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
  robot36::Receiver receiver;Capture c;assert(receiver.configure(c.sink()));
  Source src{receiver};src.header(code,parity,missingBreak,wrongStart,wrongStop);
  src.line(0);src.tone(0,100000);src.flush();
  assert(c.starts==0&&c.rows==0&&c.ends==0&&!receiver.receiving()&&!receiver.complete());
}
void incomplete(bool noSync,bool gap,bool reset,bool wrongSeparator){
  robot36::Receiver receiver;Capture c;
  // Same one-RGB565-code quantization allowance as the direct full-frame
  // vectors: integer-Hz conversion and fixed vs floating BT.601 rounding
  // can land on adjacent codes. Pair count/end/absence remain exact.
  c.tolerance=1;
  assert(receiver.configure(c.sink()));
  Source src{receiver};src.header();src.line(0);assert(c.starts==1&&c.rows==0&&receiver.receiving());
  src.line(1);assert(c.rows==2&&receiver.receiving());
  src.line(2);assert(c.rows==2&&receiver.receiving()); // unpaired Y/Cr not published
  if(reset)receiver.reset();
  else src.line(3,noSync,gap,wrongSeparator);
  src.tone(0,100000);src.flush();
  assert(c.ends==1&&!c.full&&c.rows==2&&!receiver.receiving()&&!receiver.complete());
}
void modeGeometry(){
  using namespace SstvMode;
  static_assert(height(Mode::MartinM1)==256&&imageBytes(Mode::MartinM1)==163840,"Martin image unchanged");
  static_assert(height(Mode::Robot36)==240&&imageBytes(Mode::Robot36)==153600,"Robot36 image");
  static_assert(alternate(alternate(Mode::MartinM1))==Mode::MartinM1,"round trip");
  static_assert(alternate(Mode::MartinM1)==Mode::Robot36&&alternate(Mode::Robot36)==Mode::MartinM1,"mode switches");
  assert(!valid(static_cast<Mode>(255))&&!height(static_cast<Mode>(255)));
  std::printf("SSTV mode geometry: default Martin M1, separate Robot 36 and correct image bounds passed.\n");
}
uint32_t get32(const uint8_t* b){return static_cast<uint32_t>(b[0])|(static_cast<uint32_t>(b[1])<<8)|(static_cast<uint32_t>(b[2])<<16)|(static_cast<uint32_t>(b[3])<<24);}
void bmpExport(){
  using SstvMode::Mode;
  uint8_t header[66]{};
  for(auto mode:{Mode::MartinM1,Mode::Robot36}){
    const uint32_t height=mode==Mode::MartinM1?256:240,body=320*height*2,total=body+66;
    assert(SstvBmp::fileBytes(mode)==total&&SstvBmp::header(mode,header,sizeof(header)));
    assert(header[0]=='B'&&header[1]=='M'&&get32(header+2)==total);
    assert(get32(header+6)==0&&get32(header+10)==66&&get32(header+14)==40);
    assert(get32(header+18)==320&&get32(header+22)==height);
    assert(header[26]==1&&header[27]==0&&header[28]==16&&header[29]==0);
    assert(get32(header+30)==3&&get32(header+34)==body&&get32(header+46)==0);
    assert(get32(header+54)==0xF800&&get32(header+58)==0x07E0&&get32(header+62)==0x001F);
    for(uint16_t y=0;y<height;++y)assert(SstvBmp::sourceRow(mode,y)==height-1-y);
    assert(SstvBmp::sourceRow(mode,static_cast<uint16_t>(height))==UINT16_MAX);
    const size_t available=StorageBudget::kRecoveryReserve+StorageBudget::kWriteMargin+total;
    assert(StorageBudget::canWrite(available,0,total));
    assert(!StorageBudget::canWrite(available-1,0,total));
    assert(StorageBudget::reserveIntact(available,total));
    assert(!StorageBudget::reserveIntact(StorageBudget::kRecoveryReserve-1,0));
    assert(!StorageBudget::canWrite(1,2,total));
  }
  assert(!SstvBmp::header(static_cast<Mode>(255),header,66));
  assert(!SstvBmp::header(Mode::MartinM1,header,65));
  uint16_t pixels[320]{};pixels[0]=0xf800;pixels[1]=0x07e0;pixels[2]=0x001f;pixels[319]=0x1234;
  uint8_t bytes[640]{};SstvBmp::encodeRow(pixels,bytes);
  assert(bytes[0]==0&&bytes[1]==0xf8&&bytes[2]==0xe0&&bytes[3]==7&&bytes[4]==0x1f&&bytes[5]==0&&bytes[638]==0x34&&bytes[639]==0x12);
  SstvBmp::encodeRow(pixels,reinterpret_cast<uint8_t*>(pixels));
  assert(std::memcmp(pixels,bytes,sizeof(bytes))==0);
  const uint8_t check[]={'1','2','3','4','5','6','7','8','9'};
  const uint32_t crc=SstvBmp::crc32Update(0xffffffffu,check,sizeof(check))^0xffffffffu;
  assert(crc==0xcbf43926u);
  const uint32_t split=SstvBmp::crc32Update(SstvBmp::crc32Update(0xffffffffu,check,4),check+4,5)^0xffffffffu;
  assert(split==crc);
  std::printf("SSTV BMP export: 16-bit RGB565 masks, little endian, bottom-up rows, exact sizes, CRC32 and DBFM reserve boundary passed.\n");
}
void testColor(){
  assert(robot36::rgb565(16,128,128)==0x0000);
  assert(robot36::rgb565(235,128,128)==0xffff);
  assert(robot36::rgb565(81,240,90)==0xf800);
  assert(robot36::rgb565(145,34,54)==0x07e0);
  assert(robot36::rgb565(41,110,240)==0x001f);
}
}
int main(){
  modeGeometry();bmpExport();testColor();fullFrame(false,0);fullFrame(false,-75);
  fullFrame(true,35);fullFrame(true,-35);
  rejectHeader(44,false,false,false,false); // Martin M1 belongs to its separate receiver
  rejectHeader(8,true,false,false,false);  // Invalid parity
  rejectHeader(8,false,true,false,false);  // Missing break
  rejectHeader(8,false,false,true,false);  // Wrong start
  rejectHeader(8,false,false,false,true);  // Wrong stop
  incomplete(true,false,false,false);incomplete(false,true,false,false);incomplete(false,false,true,false);incomplete(false,false,false,true);
  {
    robot36::Receiver noFirstSync;Capture missing;assert(noFirstSync.configure(missing.sink()));
    Source bad{noFirstSync};bad.header();bad.line(0,true);bad.tone(0,100000);
    assert(missing.starts==1&&missing.ends==1&&!missing.full&&missing.rows==0);
  }
  robot36::Receiver receiver;Capture c;assert(receiver.configure(c.sink()));
  Source src{receiver};src.audio=true;src.tone(0,1200000);src.tone(1900,1200000);src.flush();
  assert(c.starts==0&&!receiver.receiving());
  std::printf("Robot 36 SSTV host vectors: 320x240 RGB565, 36-second Y/Cr/Cb paired 4:2:0, BT.601 colors, strict VIS/parity and alternating separators, -75 Hz tone and +/-35 Hz PCM DC/noise, chunk boundaries, missing sync/video rejection, unpaired row suppression, reset and silence/carrier passed. Core %zu bytes.\n",sizeof(robot36::Receiver));
}
