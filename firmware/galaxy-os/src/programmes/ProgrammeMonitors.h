#pragma once
#include "../radio/RadioCore.h"
#include "../system/MemoryManager.h"
#include <new>

// Main-loop-only adapters. No additional worker, capture subscriber or raw tuner access.
namespace ProgrammeMonitors {
constexpr uint8_t kFmDxPage=68, kHistoryPage=69;
constexpr uint16_t kHistoryCapacity=120;
struct Point { uint32_t time=0; int16_t rssi=-1,snr=-1; };
struct View {
  const Point* points=nullptr;
  uint16_t head=0,count=0;
  bool dxActive=false,dxError=false,historyError=false;
  uint8_t bandwidth=0;
  uint32_t now=0;
};
class Service {
  Point* points_=nullptr;
  uint16_t head_=0,count_=0;
  uint32_t lastHistorySample_=0,historyFrequency_=0,lastDxSample_=0,lastDxChange_=0;
  RadioModulation historyMode_=RadioModulation::FM;
  bool dxActive_=false,dxError_=false,historyError_=false;
  uint8_t oldBandwidth_=0,appliedBandwidth_=0,dxBand_=0,weak_=0,strong_=0,normal_=0;
  void resetDxSamples(){weak_=strong_=normal_=0;}
  void apply(RadioCore& radio,uint8_t next,uint32_t now) {
    if(next==appliedBandwidth_) return;
    if(radio.setBandwidthChoice(next)){appliedBandwidth_=next;lastDxChange_=now;resetDxSamples();}
    else {dxError_=true;resetDxSamples();lastDxChange_=now;}
  }
public:
  bool startDx(RadioCore& radio,uint32_t now) {
    if(dxActive_) return true;
    dxError_=false;
    if(!radio.isReady() || radio.snapshot().modulation!=RadioModulation::FM) return false;
    oldBandwidth_=radio.bandwidthChoice(); dxBand_=radio.currentBandIndex();
    if(!radio.setBandwidthChoice(3)){dxError_=true;return false;}
    appliedBandwidth_=3;dxActive_=true;lastDxSample_=lastDxChange_=now;resetDxSamples();return true;
  }
  void stopDx(RadioCore& radio) {
    if(!dxActive_) return;
    // Do not write a FM bandwidth into AM/SSB or overwrite an external user's change.
    if(radio.snapshot().modulation==RadioModulation::FM && radio.currentBandIndex()==dxBand_ &&
       radio.bandwidthChoice()==appliedBandwidth_ && !radio.setBandwidthChoice(oldBandwidth_)) dxError_=true;
    dxActive_=false;resetDxSamples();
  }
  void openHistory(const RadioSnapshot& s,uint32_t now) {
    closeHistory();
    // Exactly one small PSRAM allocation on page entry; no internal-RAM fallback or unused RF-image.
    points_=static_cast<Point*>(MemoryManager::allocate(kHistoryCapacity*sizeof(Point),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"RfHistory"));
    historyError_=!points_;
    if(points_) for(uint16_t i=0;i<kHistoryCapacity;++i) new(points_+i) Point{};
    resetHistory(s,now);
    MemoryManager::logStage(points_?"RF history entered":"RF history allocation failed");
  }
  void closeHistory() {
    if(points_) {MemoryManager::deallocate(points_);points_=nullptr;MemoryManager::logStage("RF history released");}
    head_=count_=0;historyError_=false;
  }
  void resetHistory(const RadioSnapshot& s,uint32_t now) {
    head_=count_=0;historyFrequency_=s.frequencyKHz;historyMode_=s.modulation;lastHistorySample_=now;
  }
  bool dxActive() const{return dxActive_;}
  void update(RadioCore& radio,bool dxPage,bool historyPage,bool allowed,uint32_t now) {
    const auto& s=radio.snapshot();
    if(!allowed){dxActive_=false;resetDxSamples();closeHistory();return;} // do not touch tuner while another owner is active
    if(!dxPage||s.modulation!=RadioModulation::FM||radio.currentBandIndex()!=dxBand_) stopDx(radio);
    if(dxActive_ && radio.bandwidthChoice()!=appliedBandwidth_){dxActive_=false;resetDxSamples();}
    if(dxActive_ && now-lastDxSample_>=500) {
      lastDxSample_=now;
      // Original ATS 6-second dwell, 3 consecutive valid samples; 40/60/84 kHz.
      if(now-lastDxChange_>=6000 && s.rssi>=0 && s.snr>=0) {
        if(s.rssi>=25&&s.snr>=18){if(strong_<3)++strong_;weak_=normal_=0;if(strong_>=3)apply(radio,4,now);}
        else if(s.rssi<=15||s.snr<=8){if(weak_<3)++weak_;strong_=normal_=0;if(weak_>=3)apply(radio,2,now);}
        else if(s.rssi>=20&&s.snr>=13){if(normal_<3)++normal_;strong_=weak_=0;if(normal_>=3)apply(radio,3,now);}
        else resetDxSamples();
      } else if(s.rssi<0||s.snr<0) resetDxSamples();
    }
    if(!historyPage||!allowed){closeHistory();return;}
    if(!points_) return;
    if(historyFrequency_!=s.frequencyKHz||historyMode_!=s.modulation) resetHistory(s,now);
    // Galaxy RadioCore refreshes RSSI/SNR every 500ms, never force a second tuner poll.
    if(now-lastHistorySample_>=500){lastHistorySample_=now;if(s.rssi>=0&&s.snr>=0){
      points_[head_]={now,s.rssi,s.snr};head_=(head_+1)%kHistoryCapacity;
      if(count_<kHistoryCapacity)++count_;
    }}
  }
  View view(const RadioCore& radio,uint32_t now) const {
    return {points_,head_,count_,dxActive_,dxError_,historyError_,radio.bandwidthChoice(),now};
  }
};
}
