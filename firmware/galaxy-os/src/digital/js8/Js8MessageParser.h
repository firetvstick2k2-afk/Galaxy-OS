#pragma once
#include <cstddef>
#include <cstdint>

// RX-only fixed-size diagnostic parsing from CRC-matched raw information.
// Not FEC validation; no commands are executed or forwarded.
class Js8MessageParser {
public:
  struct Result {
    char from[16]{};
    char to[16]{};
    const char* command=nullptr;
    uint8_t commandId=0;
    uint8_t flags=0;
    int8_t extraValue=0;
    bool hasExtra=false;
  };
  static const char* commandName(uint8_t commandId);
  static bool parseDirectedDiagnostic(const uint8_t* bits, size_t count, Result& result);
};
