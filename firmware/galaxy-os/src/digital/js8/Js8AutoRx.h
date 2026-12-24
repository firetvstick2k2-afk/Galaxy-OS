#pragma once
#include "Js8RxPipeline.h"
#include <algorithm>
#include <cstdint>

// Bounded AUTO over one common 30-second capture. Each physical mode
// gets at most one complete slot hypothesis per pass, sharing one workspace;
// actual Costas, FEC and CRC decide the mode, never the amplitude heuristic.
namespace Js8AutoRx {
constexpr size_t kSamples=120000;
constexpr uint32_t kBudgetMs=18000;
struct State {uint8_t cursor=0;uint32_t round=0;};
struct Stats {uint8_t tried=0,completed=0;bool interrupted=false;};

// With UTC, choose a legal slot boundary within the captured block. The
// block starts within one sample of the 30 s boundary, so tolerate a tiny
// leading fractional offset. Without UTC, rotate over complete windows.
// Prefer a window with actual audio energy; ties rotate for fairness.
inline size_t chooseWindow(const int16_t* pcm,size_t count,Js8Mode::Mode mode,bool utc,uint64_t startUs,uint32_t round){
  const size_t n=Js8Mode::slotSamples(mode);
  if(!pcm||!Js8Mode::valid(mode)||n>count)return count;
  size_t first=0;
  if(utc){
    const uint64_t period=Js8Mode::slotUs(mode),phase=startUs%period;
    if(phase>500u)first=static_cast<size_t>((period-phase+125u)/250u);
  }
  if(first>count-n)return count;
  const size_t windows=1+(count-n-first)/n;
  const size_t initial=round%windows;
  size_t chosen=first+initial*n;uint64_t best=0;
  // 1/32 sample energy estimate is intentionally cheap; it only prioritizes
  // a subwindow, and cannot by itself produce a decoded signal.
  for(size_t k=0;k<windows;++k){
    const size_t offset=first+((initial+k)%windows)*n;
    uint64_t energy=0;
    for(size_t i=0;i<n;i+=32u){
      const int32_t x=pcm[offset+i];energy+=static_cast<uint64_t>(x*x);
    }
    if(!k||energy>best+best/10u){best=energy;chosen=offset;}
  }
  return chosen;
}

// Retain verified frames from completed trials even when the time budget
// expires part-way through another trial. The caller must discard everything
// on an epoch change / cancellation. No large stack buffers or second DSP.
inline bool scan(const int16_t* pcm,size_t count,bool utc,uint64_t startUs,State& state,
                 const Js8RxPipeline::Config& base,const Js8DataParser::Dictionary& dictionary,
                 Js8RxPipeline::Workspace& workspace,Js8RxPipeline::Result& scratch,
                 Js8RxPipeline::Result& out,Stats& stats){
  out.count=out.candidateCount=0;stats=Stats{};
  if(!pcm||count!=kSamples||!base.candidateLimit||&out==&scratch)return false;
  const uint8_t initial=state.cursor%Js8Mode::physicalCount;
  for(uint8_t n=0;n<Js8Mode::physicalCount;++n){
    if(base.progress&&!base.progress(base.progressContext)){stats.interrupted=true;break;}
    const auto mode=static_cast<Js8Mode::Mode>((initial+n)%Js8Mode::physicalCount);
    ++stats.tried;
    const size_t offset=chooseWindow(pcm,count,mode,utc,startUs,state.round);
    if(offset>=count)continue;
    auto cfg=base;cfg.mode=mode;cfg.candidateLimit=std::min(uint8_t(2),base.candidateLimit);
    if(!Js8RxPipeline::decode(pcm+offset,Js8Mode::slotSamples(mode),cfg,dictionary,workspace,scratch)){
      stats.interrupted=true;break;
    }
    ++stats.completed;out.candidateCount+=scratch.candidateCount;
    for(size_t i=0;i<scratch.count&&out.count<Js8RxPipeline::kMaxFrames;++i){
      out.frames[out.count]=scratch.frames[i];out.frames[out.count].start+=offset;++out.count;
    }
    if(out.count>=Js8RxPipeline::kMaxFrames)break;
  }
  // Start after the last attempted mode, rotate even after a full pass.
  const uint8_t advance=stats.tried==Js8Mode::physicalCount?1u:std::max(uint8_t(1),stats.tried);
  state.cursor=static_cast<uint8_t>((initial+advance)%Js8Mode::physicalCount);++state.round;
  return stats.completed>0;
}
}
