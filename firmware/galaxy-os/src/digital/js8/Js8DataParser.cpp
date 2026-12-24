// Adapted receive-only from MIT-relicensed js8call/jsc varicode.cpp and jsc.cpp.
// Copyright (c) 2018 Jordan Sherer; Copyright (c) 2026 JS8Call (Official).
// See JSC-MIT.LICENSE.txt. No Qt, TX, command execution or partial invented output.
#include "Js8DataParser.h"
#include "Js8JscDictionary.h"
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
namespace {
struct Huff {const char* text;uint16_t code;uint8_t width;};
constexpr Huff huff[]={
  {" ", 0b01, 2},
  {"E", 0b100, 3},
  {"T", 0b1101, 4},
  {"A", 0b0011, 4},
  {"O", 0b11111, 5},
  {"I", 0b11100, 5},
  {"N", 0b10111, 5},
  {"S", 0b10100, 5},
  {"H", 0b00011, 5},
  {"R", 0b00000, 5},
  {"D", 0b111011, 6},
  {"L", 0b110011, 6},
  {"C", 0b110001, 6},
  {"U", 0b101101, 6},
  {"M", 0b101011, 6},
  {"W", 0b001011, 6},
  {"F", 0b001001, 6},
  {"G", 0b000101, 6},
  {"Y", 0b000011, 6},
  {"P", 0b1111011, 7},
  {"B", 0b1111001, 7},
  {".", 0b1110100, 7},
  {"V", 0b1100101, 7},
  {"K", 0b1100100, 7},
  {"-", 0b1100001, 7},
  {"+", 0b1100000, 7},
  {"?", 0b1011001, 7},
  {"!", 0b1011000, 7},
  {"\"", 0b1010101, 7},
  {"X", 0b1010100, 7},
  {"0", 0b0010101, 7},
  {"J", 0b0010100, 7},
  {"1", 0b0010001, 7},
  {"Q", 0b0010000, 7},
  {"2", 0b0001001, 7},
  {"Z", 0b0001000, 7},
  {"3", 0b0000101, 7},
  {"5", 0b0000100, 7},
  {"4", 0b11110101, 8},
  {"9", 0b11110100, 8},
  {"8", 0b11110001, 8},
  {"6", 0b11110000, 8},
  {"7", 0b11101011, 8},
  {"/", 0b11101010, 8}
};
uint32_t readBits(const uint8_t* b,size_t at,size_t n){
  uint32_t v=0;while(n--)v=(v<<1)|b[at++];
  return v;
}
bool appendLatin1(char (&out)[256],size_t& used,const char* src,size_t limit){
  for(size_t i=0;i<limit;++i){
    const uint8_t c=static_cast<uint8_t>(src[i]);
    if(!c){out[used]=0;return true;}
    if(c<32&&c!='\n')return false;
    if(c<128){if(used+1>=sizeof(out))return false;out[used++]=char(c);}
    else {if(used+2>=sizeof(out))return false;out[used++]=char(0xC0u|(c>>6));out[used++]=char(0x80u|(c&63));}
  }
  return false;
}
}
bool Js8DataParser::parse(const uint8_t* bits,size_t count,const Dictionary& dict,Result& result){
  result=Result{};
  if(!bits||count!=75)return false;
  for(size_t i=0;i<count;++i)if(bits[i]>1)return false;
  Result r{};r.flags=static_cast<uint8_t>(readBits(bits,72,3));
  size_t pos=0;
  if(r.flags&4u){r.compressed=true;}
  else{
    if(!bits[0])return false;
    r.compressed=bits[1]!=0;pos=2;
  }
  size_t end=72;
  while(end>pos&&bits[end-1])--end;
  if(end<=pos)return false;
  --end;
  size_t used=0;
  if(r.compressed){
    if(!dict.lookup)return false;
    while(pos<end){
      uint32_t base=0,power=7,j=0;
      bool terminal=false;
      while(pos+4<=end){
        const uint32_t d=readBits(bits,pos,4);pos+=4;
        if(d<7){
          if(pos>=end)return false;
          const uint32_t index=j*7+d+base;
          if(index>=Js8JscDictionary::kEntries)return false;
          char word[Js8JscDictionary::kWordCapacity]{};
          if(!dict.lookup(dict.context,index,word,sizeof(word))||
             !appendLatin1(r.text,used,word,sizeof(word)))return false;
          if(bits[pos++]&&!appendLatin1(r.text,used," ",2))return false;
          terminal=true;break;
        }
        if(j>=Js8JscDictionary::kEntries||base>=Js8JscDictionary::kEntries||
           power>=Js8JscDictionary::kEntries)return false;
        j=j*9+d-7;base+=power;power*=9;
      }
      if(!terminal)return false;
    }
  }else{
    while(pos<end){
      bool matched=false;
      for(const auto& item:huff){
        if(pos+item.width<=end&&readBits(bits,pos,item.width)==item.code){
          if(!appendLatin1(r.text,used,item.text,2))return false;
          pos+=item.width;matched=true;break;
        }
      }
      if(!matched)return false;
    }
  }
  if(!used)return false;
  result=r;return true;
}
#endif
