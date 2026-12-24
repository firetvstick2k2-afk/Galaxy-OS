#pragma once
#include <cstddef>
#include <cstdint>
// Decode a FEC+CRC verified 75-bit RX payload. No command/TX path.
class Js8DataParser {
public:
  using Lookup=bool(*)(void*,uint32_t,char*,size_t);
  struct Dictionary{void* context=nullptr;Lookup lookup=nullptr;};
  struct Result{
    char text[256]{};
    uint8_t flags=0;
    bool compressed=false;
  };
  static bool parse(const uint8_t* payload,size_t count,const Dictionary& dict,Result& result);
};
