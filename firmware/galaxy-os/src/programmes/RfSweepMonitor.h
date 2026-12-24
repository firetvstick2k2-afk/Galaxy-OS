#pragma once
#include "RfSweepPlan.h"
#include "../radio/RadioCore.h"
#include "../system/MemoryManager.h"
#include "../system/BootDiagnostics.h"
#include <string.h>

namespace RfSweep {
constexpr uint8_t kWaterfallPage=73,kBandPage=74;
enum class Tool : uint8_t { Waterfall,Band };
enum class Error : uint8_t { None,Busy,Memory,Bounds,Radio,Restore };
enum class Action : uint8_t { Back,Speed,Span,Pause,Accept,Exit };
constexpr uint8_t kActionCount=6;
inline const char* speedName(uint8_t speed) {
  constexpr const char* names[]={"DETAIL","BALANCED","FAST","TURBO"};
  return names[speed<4?speed:0];
}
struct View {
  const uint8_t* image=nullptr;
  Plan plan{};
  Tool tool=Tool::Waterfall;
  Error error=Error::None;
  bool active=false,paused=false,settings=false,scanning=false;
  bool fm=false;
  uint8_t speed=0,span=1,action=0;
  uint16_t head=0,filled=0,index=0,cursor=0;
  uint32_t original=0,passes=0,lastSweepMs=0;
};
// Only the main loop touches this service and its image. The normal RadioCore
// quality poll supplies each measurement; this class never talks to the tuner.
class Service {
  uint8_t* image_=nullptr;
  uint8_t samples_[kMaxPoints]{};
  Plan plan_{};
  Tool tool_=Tool::Waterfall;
  Error error_=Error::None;
  bool active_=false,owns_=false,paused_=false,settings_=false,scanning_=false,waiting_=false,muted_=false;
  uint8_t speed_=0,span_=1,action_=0,band_=0;
  uint16_t head_=0,filled_=0,index_=0,cursor_=0;
  uint32_t original_=0,expected_=0,low_=0,high_=0,tunedAt_=0,passStarted_=0,nextPass_=0,passes_=0,lastSweepMs_=0;
  RadioModulation mode_=RadioModulation::FM;
  TunerAudioOutputState audio_{};
  bool fm()const{return mode_==RadioModulation::FM;}
  bool ownerMatches(const RadioCore& radio)const {
    return radio.isReady()&&radio.currentBandIndex()==band_&&radio.snapshot().modulation==mode_;
  }
  void releaseImage() {
    if(image_){MemoryManager::deallocate(image_);image_=nullptr;MemoryManager::logStage("RF sweep image released");}
    head_=filled_=0;
  }
  void resetImage() {
    if(image_)memset(image_,kEmpty,size_t(kWidth)*kHeight);
    head_=filled_=0;passes_=lastSweepMs_=0;index_=0;
  }
  bool calculate(uint32_t center) {
    plan_=makePlan(low_,high_,center,spanFor(fm(),span_),pointsFor(speed_,tool_==Tool::Band),fm()?10:1);
    cursor_=nearest(plan_,center);
    return plan_.count>=2;
  }
  // No hidden change of band, mode, filter, BFO, or tuner-specific state.
  // Restore frequency and physical audio independently even on tune failure.
  bool restore(RadioCore& radio,bool accept=false) {
    scanning_=waiting_=false;
    if(!owns_)return true;
    if(!ownerMatches(radio)) {error_=Error::Restore;return false;}
    const uint32_t target=accept&&plan_.count?plan_.frequency(cursor_):original_;
    const bool frequencyOk=radio.snapshot().frequencyKHz==target ||
      (radio.tune(target)&&radio.snapshot().frequencyKHz==target);
    const bool audioOk=!muted_||radio.restoreAudioOutputState(audio_);
    if(audioOk)muted_=false;
    if(!frequencyOk||!audioOk){error_=Error::Restore;return false;}
    expected_=target;
    return true;
  }
  void fail(RadioCore& radio,Error e) {
    error_=e;paused_=true;settings_=false;
    if(owns_)restore(radio);
    // No useless PSRAM retention after failure; restore may still be retried.
    releaseImage();
    BootDiagnostics::printf("[RF SWEEP] stopped error=%u\n",static_cast<unsigned>(error_));
  }
  bool tuneCursor(RadioCore& radio) {
    if(!owns_||!ownerMatches(radio))return false;
    const uint32_t target=plan_.frequency(cursor_);
    if(radio.snapshot().frequencyKHz!=target&&(!radio.tune(target)||radio.snapshot().frequencyKHz!=target))return false;
    expected_=target;
    return true;
  }
  void finishPass(RadioCore& radio,uint32_t now) {
    // Every displayed cell represents its nearest actually measured sample.
    // No interpolation, hidden signal extrapolation, or synthetic data.
    if(tool_==Tool::Waterfall) {
      for(uint16_t x=0;x<kWidth;++x)
        image_[size_t(head_)*kWidth+x]=samples_[pixelSample(x,kWidth,plan_.count)];
      head_=(head_+1)%kHeight;if(filled_<kHeight)++filled_;
    } else {
      for(uint16_t y=0;y<kHeight;++y)
        image_[size_t(y)*kWidth+head_]=samples_[pixelSample(kHeight-1-y,kHeight,plan_.count)];
      head_=(head_+1)%kWidth;if(filled_<kWidth)++filled_;
    }
    ++passes_;lastSweepMs_=now-passStarted_;
    if(!restore(radio)){paused_=true;releaseImage();return;}
    // A band-monitor column is one real pass (normally once/minute); if a pass
    // overruns, wait for the real completion rather than inventing time slots.
    uint32_t period=tool_==Tool::Band?60000UL:0;
    uint32_t elapsed=millis()-passStarted_;
    nextPass_=millis()+(elapsed<period?period-elapsed:1000UL);
  }
public:
  bool active()const{return active_;}
  bool ownsRadio()const{return owns_;}
  uint32_t originalFrequency()const{return original_;}
  Tool tool()const{return tool_;}
  void open(RadioCore& radio,Tool tool,bool allowed) {
    if(active_)return;
    tool_=tool;active_=true;error_=Error::None;speed_=0;span_=1;
    paused_=settings_=scanning_=waiting_=muted_=false;action_=0;
    if(!allowed||!radio.isReady()){error_=Error::Busy;return;}
    const auto& s=radio.snapshot();
    mode_=s.modulation;band_=radio.currentBandIndex();original_=expected_=s.frequencyKHz;
    low_=s.bandMinimumKHz;high_=s.bandMaximumKHz;
    if(mode_==RadioModulation::USB||mode_==RadioModulation::LSB){
      if(low_<1800)low_=1800;if(high_>30000)high_=30000;
    }
    if(!calculate(original_)){error_=Error::Bounds;return;}
    image_=static_cast<uint8_t*>(MemoryManager::allocate(size_t(kWidth)*kHeight,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"RfSweep"));
    if(!image_){error_=Error::Memory;return;}
    if(!radio.captureAudioOutputState(audio_)){releaseImage();error_=Error::Radio;return;}
    owns_=true;
    resetImage();nextPass_=millis();
    MemoryManager::logStage("RF sweep entered");
  }
  bool close(RadioCore& radio,bool accept=false) {
    if(!active_)return true;
    if(error_!=Error::None)accept=false;
    const bool ok=restore(radio,accept);
    releaseImage();settings_=false;
    if(!ok){paused_=true;error_=Error::Restore;return false;}
    active_=owns_=paused_=false;
    return true;
  }
  void rotate(RadioCore& radio,int16_t delta) {
    if(!active_||error_!=Error::None||!delta)return;
    const int direction=delta>0?1:-1;
    if(settings_) {
      action_=uint8_t((int(action_)+kActionCount+direction)%kActionCount);
      return;
    }
    const int next=int(cursor_)+delta;
    cursor_=uint16_t(next<0?0:next>=int(plan_.count)?plan_.count-1:next);
    if(paused_&&!tuneCursor(radio))fail(radio,Error::Radio);
  }
  // Returns true only after successful close; caller owns navigation.
  bool click(RadioCore& radio) {
    if(!active_)return true;
    if(error_!=Error::None)return close(radio);
    if(!settings_) {
      if(!restore(radio)){paused_=true;releaseImage();return false;}
      settings_=true;action_=0;return false;
    }
    switch(static_cast<Action>(action_)) {
      case Action::Back:
        settings_=false;nextPass_=millis();
        if(paused_&&!tuneCursor(radio))fail(radio,Error::Radio);
        break;
      case Action::Speed:
      case Action::Span: {
        const uint32_t center=plan_.frequency(cursor_);
        if(action_==uint8_t(Action::Speed))speed_=(speed_+1)%4;
        else span_=(span_+1)%3;
        if(!calculate(center)){fail(radio,Error::Bounds);return false;}
        resetImage();break;
      }
      case Action::Pause:
        paused_=!paused_;settings_=false;nextPass_=millis();
        if(paused_&&!tuneCursor(radio))fail(radio,Error::Radio);
        break;
      case Action::Accept: return close(radio,true);
      case Action::Exit: return close(radio);
    }
    return false;
  }
  void tick(RadioCore& radio,bool allowed,uint32_t now) {
    if(!active_||error_!=Error::None||!owns_)return;
    if(!allowed||!ownerMatches(radio)) {
      // Another owner must never be retuned. Normal menu/TCP arbitration
      // makes this exceptional; report rather than change the new mode/band.
      error_=Error::Restore;scanning_=waiting_=false;settings_=false;paused_=true;releaseImage();
      return;
    }
    if(paused_||settings_)return;
    if(!scanning_) {
      if(int32_t(now-nextPass_)<0)return;
      if(radio.snapshot().frequencyKHz!=original_){fail(radio,Error::Radio);return;}
      if(!radio.setAudioOutputState(false,true)){fail(radio,Error::Radio);return;}
      muted_=true;scanning_=true;waiting_=false;
      index_=0;passStarted_=millis();memset(samples_,kEmpty,sizeof(samples_));
      return;
    }
    if(!waiting_) {
      expected_=plan_.frequency(index_);
        if(!radio.tune(expected_)||radio.snapshot().frequencyKHz!=expected_){fail(radio,Error::Radio);return;}
      tunedAt_=millis();waiting_=true;return;
    }
    // RadioCore polls signal quality every 500 ms. At least 560 ms
    // AFTER the synchronous tune completed, so the existing poll is fresh.
    if(now-tunedAt_<560)return;
    const auto& s=radio.snapshot();
    if(s.frequencyKHz!=expected_){fail(radio,Error::Radio);return;}
    if(s.rssi>=0&&s.rssi<kEmpty)samples_[index_]=static_cast<uint8_t>(s.rssi);
    waiting_=false;
    if(++index_>=plan_.count)finishPass(radio,millis());
  }
  View view()const {
    View v;v.image=image_;v.plan=plan_;v.tool=tool_;v.error=error_;
    v.active=active_;v.paused=paused_;v.settings=settings_;v.scanning=scanning_;v.fm=fm();
    v.speed=speed_;v.span=span_;v.action=action_;v.head=head_;v.filled=filled_;v.index=index_;v.cursor=cursor_;
    v.original=original_;v.passes=passes_;v.lastSweepMs=lastSweepMs_;return v;
  }
};
}
