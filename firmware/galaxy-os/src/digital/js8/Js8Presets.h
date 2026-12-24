#pragma once
#include <cstddef>
#include <cstdint>
// User-requested RX-only USB dial frequencies within ATS Mini's HF range.
namespace Js8Presets {
struct Entry{const char* label;uint32_t kHz;};
constexpr Entry entries[]={
  {"160 m",1842},{"80 m",3578},{"40 m",7078},{"30 m",10130},
  {"20 m",14078},{"17 m",18104},{"15 m",21078},{"12 m",24922},
  {"CB 24",27235},{"CB 25",27245},{"10 m",28078}
};
constexpr size_t count=sizeof(entries)/sizeof(entries[0]);
}
