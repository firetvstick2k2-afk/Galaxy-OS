#pragma once
#include "Js8SparseLdpc.h"
#include "Js8NormalCrc12.h"

// JS8's interoperable (174,87) receive-only error correction.
// Fixed scratch allocated by caller, host-only until hardware validation.
class Js8NormalFec {
public:
  struct Result {
    uint8_t payload[Js8NormalCrc12::kPayloadBits]{};
    uint8_t flags=0;
    uint16_t unsatisfiedChecks=0;
    uint16_t changedBits=0;
    uint8_t iterations=0;
    bool parityPassed=false;
    bool crcPassed=false;
    bool verified=false;
  };
  struct Workspace {
    Js8SparseLdpc::Workspace ldpc;
    float boundedLlr[Js8NormalCrc12::kCodewordBits];
    uint8_t bits[Js8NormalCrc12::kCodewordBits];
  };
  static bool syndrome(const uint8_t* bits,size_t count,uint16_t& failures);
  static bool decode(const float* llr,size_t count,Workspace& workspace,Result& result);
};
