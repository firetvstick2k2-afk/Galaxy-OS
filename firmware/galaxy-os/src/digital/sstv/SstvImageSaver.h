#pragma once
#include <Arduino.h>
#include <FS.h>
#include "SstvService.h"
#include "SstvBmp.h"

class SstvImageSaver {
public:
  enum class State:uint8_t{Idle,Writing,Verifying,Saved,NoImage,Unavailable,LowSpace,Failed};
  State state()const{return state_;}
  bool busy()const{return state_==State::Writing||state_==State::Verifying;}
  unsigned percent()const;
  const char* path()const{return path_;}
  void begin(SstvService& service);
  void tick(SstvService& service);
  void cancel();
private:
  File file_{};
  State state_=State::Idle;
  SstvMode::Mode mode_=SstvMode::Mode::MartinM1;
  uint32_t generation_=0,writeCrc_=0xffffffffu,readCrc_=0xffffffffu;
  uint16_t written_=0;
  size_t checked_=0;
  bool ownsTemp_=false;
  char path_[72]{},tmp_[80]{};
  void stop(State result);
  bool newPath();
  bool startVerify();
};
