// MIT JSC data, block format and reader independently implemented.
#include "Js8JscDictionary.h"
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
#include <cstring>
namespace {
constexpr uint32_t headerBytes=16;
constexpr uint32_t tableEnd=headerBytes+4*(Js8JscDictionary::kBlocks+1);
constexpr uint32_t maxFileBytes=1250000;
uint32_t le32(const uint8_t* p){
  return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
}
bool Js8JscDictionary::validate(const Source& s){
  uint8_t h[16]{},edge[4]{};
  if(!s.read||!s.inflate||s.fileBytes<=tableEnd||s.fileBytes>maxFileBytes)return false;
  if(!s.read(s.context,0,h,sizeof(h))||std::memcmp(h,"JSC1",4)!=0)return false;
  if(le32(h+4)!=kEntries||le32(h+8)!=kBlockEntries||le32(h+12)!=kBlocks)return false;
  if(!s.read(s.context,headerBytes,edge,4)||le32(edge)!=tableEnd)return false;
  if(!s.read(s.context,tableEnd-4,edge,4)||le32(edge)!=s.fileBytes)return false;
  return true;
}
bool Js8JscDictionary::lookup(const Source& s,Workspace& w,uint32_t index,char* word,size_t capacity){
  if(!word||!capacity)return false;
  word[0]='\0';
  if(index>=kEntries||!s.read||!s.inflate||s.fileBytes<=tableEnd||s.fileBytes>maxFileBytes)return false;
  const uint32_t block=index/kBlockEntries,within=index%kBlockEntries;
  if(w.cachedBlock!=block){
    w.cachedBlock=kBlocks;w.plainBytes=0;
    uint8_t offsets[8]{};
    if(!s.read(s.context,headerBytes+4*block,offsets,sizeof(offsets)))return false;
    const uint32_t start=le32(offsets),end=le32(offsets+4);
    if(start<tableEnd||end<=start||end>s.fileBytes||end-start>kPackedCapacity)return false;
    if(!s.read(s.context,start,w.packed,end-start))return false;
    size_t output=0;
    if(!s.inflate(s.context,w.packed,end-start,w.plain,sizeof(w.plain),output)||
        !output||output>sizeof(w.plain)||w.plain[output-1]!=0)return false;
    size_t count=0,length=0;
    for(size_t i=0;i<output;++i){
      if(w.plain[i]==0){if(length>=kWordCapacity)return false;length=0;++count;}
      else if(++length>=kWordCapacity)return false;
    }
    if(count!=kBlockEntries)return false;
    w.plainBytes=output;w.cachedBlock=block;
  }
  size_t start=0;
  for(uint32_t i=0;i<within;++i){
    while(start<w.plainBytes&&w.plain[start])++start;
    if(start>=w.plainBytes)return false;
    ++start;
  }
  size_t end=start;while(end<w.plainBytes&&w.plain[end])++end;
  if(end>=w.plainBytes||end-start>=capacity)return false;
  std::memcpy(word,w.plain+start,end-start);word[end-start]='\0';
  return true;
}
#endif
