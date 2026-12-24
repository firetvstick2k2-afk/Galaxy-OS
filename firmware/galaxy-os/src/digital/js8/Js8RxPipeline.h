#pragma once
#include "Js8NormalBlind.h"
#include "Js8NormalReceiver.h"
#include "Js8NormalFec.h"
#include "Js8DataParser.h"

// One selected-mode window -> parity-and-CRC-validated RX frame list.
class Js8RxPipeline {
public:
  static constexpr size_t kMaxFrames=8;
  enum class Kind:uint8_t{Directed,Heartbeat,Compound,Data,Unsupported};
  struct Frame{
    Kind kind=Kind::Unsupported;
    Js8Mode::Mode mode=Js8Mode::Mode::Normal;
    char text[256]{};
    char from[16]{},to[16]{};
    uint8_t flags=0;
    uint8_t payload[75]{};
    size_t start=0;
    float firstToneHz=0;
    bool textReady=false,dictionaryRequired=false;
  };
  struct Config{
    Js8Mode::Mode mode=Js8Mode::Mode::Normal;
    uint8_t candidateLimit=8;
    size_t startStep=20;
    float frequencyStep=0.5f;
    Js8NormalBlind::Progress progress=nullptr;
    void* progressContext=nullptr;
  };
  struct Workspace{
    Js8NormalBlind::Workspace blind;
    Js8NormalFec::Workspace fec;
    Js8NormalReceiver::Result receiver;
  };
  struct Result{
    Frame frames[kMaxFrames]{};
    size_t count=0,candidateCount=0;
  };
  static bool decode(const int16_t* samples,size_t count,const Config& cfg,const Js8DataParser::Dictionary& dictionary,Workspace& workspace,Result& result);
};
