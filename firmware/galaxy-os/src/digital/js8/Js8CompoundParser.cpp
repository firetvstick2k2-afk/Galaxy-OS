// Adapted receive-only from MIT-relicensed js8call/jsc varicode.cpp.
// Copyright (c) 2018 Jordan Sherer; Copyright (c) 2026 JS8Call (Official).
// See JSC-MIT.LICENSE.txt. No command execution or transmit path.
#include "Js8CompoundParser.h"
#include "Js8MessageParser.h"
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
namespace {
constexpr char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /@";
constexpr const char* cq[]={"CQ CQ CQ","CQ DX","CQ QRP","CQ CONTEST","CQ FIELD","CQ FD","CQ CQ","CQ"};
uint64_t readBits(const uint8_t* p,size_t start,size_t n){uint64_t v=0;while(n--)v=(v<<1)|p[start++];return v;}
bool unpackCall(uint64_t packed,char (&out)[16]){
  char raw[11]{};
  for(int i=10;i>=0;--i){
    if(i==7||i==3){raw[i]=(packed%2)?'/':' ';packed/=2;}
    else{
      const uint32_t radix=i==0?39u:38u;
      raw[i]=alphabet[packed%radix];packed/=radix;
    }
  }
  if(packed)return false;
  size_t n=0;for(char c:raw)if(c!=' ')out[n++]=c;
  out[n]=0;return n>0;
}
bool grid(uint16_t value,char (&out)[5]){
  if(value==32767)return true;
  if(value>32400)return false;
  // Integer equivalent of JSC's four-character Maidenhead mapping.
  const unsigned lon=179u-(value/180u)%180u,lat=value%180u;
  out[0]=char('A'+lon/10);out[1]=char('A'+lat/10);
  out[2]=char('0'+lon%10);out[3]=char('0'+lat%10);out[4]=0;return true;
}
}
bool Js8CompoundParser::parse(const uint8_t* b,size_t count,Result& out){
  out=Result{};
  if(!b||count!=75)return false;
  for(size_t i=0;i<count;++i)if(b[i]>1)return false;
  Result r{};r.flags=static_cast<uint8_t>(readBits(b,72,3));
  r.type=static_cast<uint8_t>(readBits(b,0,3));
  if((r.flags&4u)||r.type>2)return false;
  if(!unpackCall(readBits(b,3,50),r.call))return false;
  const uint16_t value=static_cast<uint16_t>(readBits(b,53,16));
  r.subtype=static_cast<uint8_t>(readBits(b,69,3));
  if(r.type==0){
    r.label=(value&0x8000u)?cq[r.subtype]:"HB";
    if(!grid(value&0x7fffu,r.grid))return false;
  }else if(value<=32400||value==32767){
    r.label="CALLSIGN";if(!grid(value,r.grid))return false;
  }else if(value>=32410&&value-32410<256){
    const uint8_t command=static_cast<uint8_t>(value-32410);
    if(command&128u){
      r.label=(command&64u)?"HEARTBEAT SNR":"SNR";
      r.hasSnr=true;r.snr=static_cast<int8_t>(int(command&63u)-31);
    }else{
      r.label=Js8MessageParser::commandName(command);
      if(!r.label)return false;
    }
  }else return false;
  out=r;return true;
}
#endif
