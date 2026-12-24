#pragma once
#include <cstddef>
#include <cstdint>
// Block-indexed Latin-1 dictionary; no resident dictionary or heap.
class Js8JscDictionary {
public:
  static constexpr uint32_t kEntries=262144,kBlockEntries=128,kBlocks=2048;
  static constexpr size_t kPackedCapacity=800,kPlainCapacity=1536,kWordCapacity=27;
  using ReadAt=bool(*)(void*,uint32_t,uint8_t*,size_t);
  using Inflate=bool(*)(void*,const uint8_t*,size_t,uint8_t*,size_t,size_t&);
  struct Source {void* context=nullptr;ReadAt read=nullptr;Inflate inflate=nullptr;uint32_t fileBytes=0;};
  struct Workspace {
    uint8_t packed[kPackedCapacity],plain[kPlainCapacity];
    uint32_t cachedBlock=kBlocks;
    size_t plainBytes=0;
  };
  static bool validate(const Source& source);
  static bool lookup(const Source& source,Workspace& workspace,uint32_t index,char* word,size_t capacity);
};
