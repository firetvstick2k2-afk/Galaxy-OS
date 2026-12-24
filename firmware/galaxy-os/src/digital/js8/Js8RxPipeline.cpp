// Original Galaxy OS RX-only orchestration. Verified frames only.
#include "Js8RxPipeline.h"
#include "Js8MessageParser.h"
#include "Js8CompoundParser.h"
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
namespace {
void interpret(Js8RxPipeline::Frame& f,const Js8DataParser::Dictionary& dict){
  const auto* bits=f.payload;
  if((f.flags&4u)||bits[0]){
    f.kind=Js8RxPipeline::Kind::Data;
    Js8DataParser::Result data{};
    f.dictionaryRequired=((f.flags&4u)||bits[1])&&!dict.lookup;
    if(Js8DataParser::parse(bits,75,dict,data)){
      std::memcpy(f.text,data.text,sizeof(f.text));
      f.textReady=true;
    }
    return;
  }
  Js8MessageParser::Result d{};
  if(Js8MessageParser::parseDirectedDiagnostic(bits,75,d)){
    f.kind=Js8RxPipeline::Kind::Directed;
    std::memcpy(f.from,d.from,sizeof(f.from));std::memcpy(f.to,d.to,sizeof(f.to));
    if(d.hasExtra)std::snprintf(f.text,sizeof(f.text),"%s > %s %s %d",d.from,d.to,d.command,int(d.extraValue));
    else std::snprintf(f.text,sizeof(f.text),"%s > %s %s",d.from,d.to,d.command);
    f.textReady=true;return;
  }
  Js8CompoundParser::Result c{};
  if(Js8CompoundParser::parse(bits,75,c)){
    f.kind=c.type==0?Js8RxPipeline::Kind::Heartbeat:Js8RxPipeline::Kind::Compound;
    std::memcpy(f.from,c.call,sizeof(f.from));
    if(c.hasSnr)std::snprintf(f.text,sizeof(f.text),"%s %s %d",c.call,c.label,int(c.snr));
    else std::snprintf(f.text,sizeof(f.text),"%s %s%s%s",c.call,c.label,c.grid[0]?" ":"",c.grid);
    f.textReady=true;
  }
}
}
bool Js8RxPipeline::decode(const int16_t* samples,size_t count,const Config& cfg,const Js8DataParser::Dictionary& dict,Workspace& w,Result& out){
  out.count=0;out.candidateCount=0;
  if(!Js8Mode::valid(cfg.mode)||!samples||count!=Js8Mode::slotSamples(cfg.mode)||!cfg.candidateLimit||
     cfg.candidateLimit>kMaxFrames||cfg.startStep<20||cfg.startStep>160||
     !std::isfinite(cfg.frequencyStep)||cfg.frequencyStep<0.5f||cfg.frequencyStep>3.125f)return false;
  Js8NormalBlind::Result blind{};
  if(!Js8NormalBlind::discover(samples,count,w.blind,blind,cfg.progress,cfg.progressContext,cfg.mode))return false;
  out.candidateCount=blind.count;
  for(size_t i=0;i<blind.count&&i<cfg.candidateLimit;++i){
    if(cfg.progress&&!cfg.progress(cfg.progressContext)){out.count=0;out.candidateCount=0;return false;}
    const auto c=blind.candidates[i];
    Js8NormalAcquire::Search local;
    local.mode=cfg.mode;
    const size_t radius=Js8Mode::hop(cfg.mode);
    local.firstStart=c.start>=radius?c.start-radius:0;
    local.lastStart=std::min(c.start+radius,count-Js8Mode::frameSamples(cfg.mode));
    local.startStep=std::max(size_t(1),cfg.startStep*Js8Mode::symbolSamples(cfg.mode)/Js8NormalSync::kSymbolSamples);local.firstToneHz=c.firstToneHz;
    local.minFrequencyOffsetHz=-Js8Mode::grid(cfg.mode);local.maxFrequencyOffsetHz=Js8Mode::grid(cfg.mode);
    local.frequencyStepHz=cfg.frequencyStep*Js8Mode::spacing(cfg.mode)/Js8NormalSync::kToneSpacingHz;local.maxCandidates=256;
    local.minimumMatchedPilots=Js8Mode::minimumPilots(cfg.mode);local.minimumMeanExpectedToBest=0.55f;local.minimumMeanExpectedToTotal=0.25f;
    local.progress=cfg.progress;local.progressContext=cfg.progressContext;
    if(!Js8NormalReceiver::receive(samples,count,local,w.receiver)||!w.receiver.softBitsReady)continue;
    Js8NormalFec::Result fec{};
    if(!Js8NormalFec::decode(w.receiver.channelLlr,174,w.fec,fec)||!fec.verified)continue;
    Frame f{};
    f.mode=cfg.mode;f.flags=fec.flags;std::memcpy(f.payload,fec.payload,sizeof(f.payload));
    f.start=w.receiver.acquisition.frameStart;
    f.firstToneHz=local.firstToneHz+w.receiver.acquisition.frequencyOffsetHz;
    interpret(f,dict);out.frames[out.count++]=f;
    if(out.count>=kMaxFrames)break;
  }
  return true;
}
#endif
