#pragma once
#include <cstddef>
#include <cstdint>
// MIT-derived RX-only HB/CQ and compound-call payload parsing.
class Js8CompoundParser {
public:
  struct Result{
    char call[16]{},grid[5]{};
    const char* label=nullptr;
    uint8_t type=0,flags=0,subtype=0;
    bool hasSnr=false;
    int8_t snr=0;
  };
  static bool parse(const uint8_t* bits,size_t count,Result& result);
};
