#pragma once
#include "ManualTuning.h"
#include "../settings/SettingsStore.h"
namespace VfoAB {
constexpr uint8_t kPage=78;
enum class Status:uint8_t { Idle,Switching,Rollback,Error,RestoreError };
struct View { Status status=Status::Idle;uint8_t active=0,target=0;VfoRecord::Slot a{},b{};bool enabled=false; };
class Service {
public:
  void load(SettingsStore& settings,const RadioCore& radio){
    VfoRecord::Store loaded{};
    if(settings.loadVfoSlots(loaded)&&VfoRecord::validHeader(loaded)&&
      ManualTuning::valid(loaded.slot[0],radio)&&ManualTuning::valid(loaded.slot[1],radio)){
      store_=loaded;enabled_=true;startupPending_=true;saved_=true;
    }
  }
  bool startupPending()const{return startupPending_;}
  void skipStartup(){startupPending_=false;suspendSave_=true;}
  bool ownsRadio()const{return owner_;}
  uint32_t originalFrequency()const{return original_.slot.frequency;}
  void showError(){if(!owner_)status_=Status::Error;}
  bool active()const{return status_!=Status::Idle;}
  uint8_t activeSlot()const{return store_.active;}
  bool enabled()const{return enabled_;}
  View view()const{return {status_,store_.active,target_,store_.slot[0],store_.slot[1],enabled_};}
  bool beginStartup(RadioCore& radio){
    if(!startupPending_)return false;startupPending_=false;
    if(!beginApply(radio,store_.active)){suspendSave_=true;return false;}
    return true;
  }
  bool switchSlot(RadioCore& radio){
    if(owner_||!radio.isReady()){showError();return false;}
    prepare(radio);
    if(!ManualTuning::valid(store_.slot[store_.active],radio)){showError();return false;}
    return beginApply(radio,store_.active^1);
  }
  bool copySlot(RadioCore& radio,SettingsStore& settings){
    if(owner_||!radio.isReady())return false;
    prepare(radio);
    if(!ManualTuning::valid(store_.slot[store_.active],radio))return false;
    store_.slot[store_.active^1]=store_.slot[store_.active];
    saved_=settings.saveVfoSlots(store_);dirty_=false;saveAt_=millis();
    return saved_;
  }
  // Returns true only after successful switch (including audio restore).
  bool tick(RadioCore& radio,SettingsStore& settings,bool allowed){
    if(!owner_||!allowed||status_==Status::RestoreError)return false;
    const auto result=apply_.tick(radio);
    if(result==ManualTuning::Apply::Result::Running)return false;
    if(status_==Status::Switching&&result==ManualTuning::Apply::Result::Done){
      if(radio.restoreAudioOutputState(original_.audio)){
        owner_=false;status_=Status::Idle;store_.active=target_;suspendSave_=false;
        store_.slot[store_.active]=ManualTuning::capture(radio);
        saved_=settings.saveVfoSlots(store_);dirty_=false;saveAt_=millis();
        return true;
      }
    }
    if(status_==Status::Switching){beginRollback(radio);return false;}
    if(status_==Status::Rollback){
      const bool audioOk=radio.restoreAudioOutputState(original_.audio);
      if(result==ManualTuning::Apply::Result::Done&&audioOk){owner_=false;status_=Status::Error;suspendSave_=true;}
      else status_=Status::RestoreError;
    }
    return false;
  }
  void cancelOrRetry(RadioCore& radio){
    if(status_==Status::Switching||status_==Status::RestoreError)beginRollback(radio);
    else if(status_==Status::Error)status_=Status::Idle;
  }
  void persistLive(const RadioCore& radio,SettingsStore& settings,bool allowed){
    if(!enabled_||suspendSave_||owner_||startupPending_||!allowed||!radio.isReady())return;
    const auto current=ManualTuning::capture(radio);
    if(!ManualTuning::valid(current,radio))return;
    if(!VfoRecord::same(current,store_.slot[store_.active])){
      store_.slot[store_.active]=current;dirty_=true;saveAt_=millis();
    }
    if(dirty_&&millis()-saveAt_>=2500){
      saved_=settings.saveVfoSlots(store_);dirty_=false;saveAt_=millis();
    }
  }
private:
  VfoRecord::Store store_{};
  ManualTuning::State original_{};
  ManualTuning::Apply apply_;
  Status status_=Status::Idle;
  uint8_t target_=0;
  uint32_t saveAt_=0;
  bool enabled_=false,owner_=false,startupPending_=false,suspendSave_=false,saved_=false,dirty_=false;
  void prepare(const RadioCore& radio){
    const auto live=ManualTuning::capture(radio);
    if(!enabled_){store_.slot[0]=store_.slot[1]=live;store_.active=0;enabled_=true;}
    store_.slot[store_.active]=live;suspendSave_=false;startupPending_=false;
  }
  bool beginApply(RadioCore& radio,uint8_t target){
    if(!ManualTuning::captureState(radio,original_)||!ManualTuning::valid(store_.slot[target],radio)){
      status_=Status::Error;return false;
    }
    if(!radio.setAudioOutputState(false,true)){status_=Status::Error;return false;}
    owner_=true;target_=target;status_=Status::Switching;
    apply_.begin(store_.slot[target],original_.bfo,original_.ssbBandwidth,original_.patch);
    return true;
  }
  void beginRollback(RadioCore& radio){
    if(!owner_){status_=Status::Idle;return;}
    radio.setAudioOutputState(false,true);
    apply_.begin(original_.slot,original_.bfo,original_.ssbBandwidth,original_.patch,true);
    status_=Status::Rollback;
  }
};
}
