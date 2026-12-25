#pragma once
#include "SstvMode.h"
#include <cstddef>
#include <cstdint>
namespace SstvBmp {
// BITMAPFILEHEADER + BITMAPINFOHEADER + three BI_BITFIELDS masks.
// https://learn.microsoft.com/windows/win32/gdi/bitmap-header-types
// https://learn.microsoft.com/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader
inline constexpr size_t kHeaderBytes=66,kRowBytes=SstvMode::width*2;
static_assert(kRowBytes%4==0,"BMP rows DWORD aligned");
inline constexpr size_t fileBytes(SstvMode::Mode mode){return SstvMode::valid(mode)?kHeaderBytes+SstvMode::imageBytes(mode):0;}
inline void le16(uint8_t* out,uint16_t v){out[0]=static_cast<uint8_t>(v);out[1]=static_cast<uint8_t>(v>>8);}
inline void le32(uint8_t* out,uint32_t v){le16(out,static_cast<uint16_t>(v));le16(out+2,static_cast<uint16_t>(v>>16));}
inline bool header(SstvMode::Mode mode,uint8_t* out,size_t capacity){
  if(!out||capacity<kHeaderBytes||!SstvMode::valid(mode))return false;
  for(size_t n=0;n<kHeaderBytes;++n)out[n]=0;
  out[0]='B';out[1]='M';le32(out+2,static_cast<uint32_t>(fileBytes(mode)));
  le32(out+10,kHeaderBytes);le32(out+14,40);
  le32(out+18,SstvMode::width);le32(out+22,SstvMode::height(mode)); // positive, bottom-up
  le16(out+26,1);le16(out+28,16);le32(out+30,3); // BI_BITFIELDS
  le32(out+34,static_cast<uint32_t>(SstvMode::imageBytes(mode)));
  le32(out+54,0xF800);le32(out+58,0x07E0);le32(out+62,0x001F);
  return true;
}
inline uint16_t sourceRow(SstvMode::Mode mode,uint16_t written){
  return written<SstvMode::height(mode)?static_cast<uint16_t>(SstvMode::height(mode)-1-written):UINT16_MAX;
}
inline void encodeRow(const uint16_t* pixels,uint8_t* bytes){
  // Works in place: read each pixel before writing its two bytes.
  for(size_t x=0;x<SstvMode::width;++x){const uint16_t v=pixels[x];le16(bytes+2*x,v);}
}
inline uint32_t crc32Update(uint32_t crc,const uint8_t* data,size_t n){
  while(n--){
    crc^=*data++;
    for(unsigned bit=0;bit<8;++bit)crc=(crc>>1)^(0xEDB88320u&(0u-(crc&1u)));
  }
  return crc;
}
}
