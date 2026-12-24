// Adapted receive-only from MIT-relicensed js8call/jsc varicode.cpp.
// Copyright (c) 2018 Jordan Sherer
// Copyright (c) 2026 JS8Call (Official)
// See JSC-MIT.LICENSE.txt. No Qt, dictionary, CRC++ or TX code.
#include "Js8MessageParser.h"
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
#include <cstring>

namespace {
constexpr uint32_t baseCall=37u*36u*10u*27u*27u*27u;
constexpr char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /@";
constexpr const char* groups[]={nullptr,
  "<....>",
  "@ALLCALL",
  "@JS8NET",
  "@DX/NA",
  "@DX/SA",
  "@DX/EU",
  "@DX/AS",
  "@DX/AF",
  "@DX/OC",
  "@DX/AN",
  "@REGION/1",
  "@REGION/2",
  "@REGION/3",
  "@GROUP/0",
  "@GROUP/1",
  "@GROUP/2",
  "@GROUP/3",
  "@GROUP/4",
  "@GROUP/5",
  "@GROUP/6",
  "@GROUP/7",
  "@GROUP/8",
  "@GROUP/9",
  "@COMMAND",
  "@CONTROL",
  "@NET",
  "@NTS",
  "@RESERVE/0",
  "@RESERVE/1",
  "@RESERVE/2",
  "@RESERVE/3",
  "@RESERVE/4",
  "@APRSIS",
  "@RAGCHEW",
  "@JS8",
  "@EMCOMM",
  "@ARES",
  "@MARS",
  "@AMRRON",
  "@RACES",
  "@RAYNET",
  "@RADAR",
  "@SKYWARN",
  "@CQ",
  "@HB",
  "@QSO",
  "@QSOPARTY",
  "@CONTEST",
  "@FIELDDAY",
  "@SOTA",
  "@IOTA",
  "@POTA",
  "@QRP",
  "@QRO"
};
constexpr const char* commands[]={
  "SNR?", "DIT DIT", "NACK", "HEARING?", "GRID?", ">", "STATUS?", "STATUS",
  "HEARING", "MSG", "MSG TO:", "QUERY", "QUERY MSGS", "QUERY CALL", "ACK", "GRID",
  "INFO?", "INFO", "FB", "HW CPY?", "SK", "RR", "QSL?", "QSL",
  "CMD", "SNR", "NO", "YES", "73", "HEARTBEAT SNR", "AGN?", "TEXT"
};
static_assert(sizeof(groups)/sizeof(groups[0])==55,"group table");
static_assert(sizeof(commands)/sizeof(commands[0])==32,"command table");

uint32_t readBits(const uint8_t* bits,size_t offset,size_t n){
  uint32_t value=0;
  for(size_t i=0;i<n;++i)value=(value<<1)|bits[offset+i];
  return value;
}
bool unpackCall(uint32_t value,bool portable,char (&out)[16]){
  if(value>=baseCall){
    const uint32_t i=value-baseCall;
    if(i==0||i>=sizeof(groups)/sizeof(groups[0]))return false;
    std::strcpy(out,groups[i]);
    return true;
  }
  char raw[7]{};
  for(int i=5;i>=3;--i){raw[i]=alphabet[value%27+10];value/=27;}
  raw[2]=alphabet[value%10];value/=10;
  raw[1]=alphabet[value%36];value/=36;
  if(value>=37)return false;
  raw[0]=alphabet[value];
  const char* start=raw;
  char corrected[9]{};
  if(std::strncmp(raw,"3D0",3)==0){
    std::strcpy(corrected,"3DA0");std::strcat(corrected,raw+3);start=corrected;
  }else if(raw[0]=='Q'&&raw[1]>='A'&&raw[1]<='Z'){
    std::strcpy(corrected,"3X");std::strcat(corrected,raw+1);start=corrected;
  }
  while(*start==' ')++start;
  size_t n=std::strlen(start);
  while(n&&start[n-1]==' ')--n;
  if(!n||n+3*static_cast<size_t>(portable)>=sizeof(out))return false;
  // Reject malformed interior spaces instead of displaying a guessed callsign.
  for(size_t i=0;i<n;++i)if(start[i]==' ')return false;
  std::memcpy(out,start,n);out[n]='\0';
  if(portable)std::strcat(out,"/P");
  return true;
}
}
const char* Js8MessageParser::commandName(uint8_t commandId){
  return commandId<32?commands[commandId]:nullptr;
}
bool Js8MessageParser::parseDirectedDiagnostic(const uint8_t* bits,size_t count,Result& result){
  result=Result{};
  if(!bits||count!=75)return false;
  for(size_t i=0;i<count;++i)if(bits[i]>1)return false;
  const uint8_t flags=static_cast<uint8_t>(readBits(bits,72,3));
  if((flags&4u)||readBits(bits,0,3)!=3u)return false;
  const uint8_t extra=static_cast<uint8_t>(readBits(bits,64,8));
  Result r{};
  if(!unpackCall(readBits(bits,3,28),(extra&128u)!=0,r.from)||
     !unpackCall(readBits(bits,31,28),(extra&64u)!=0,r.to))return false;
  r.commandId=static_cast<uint8_t>(readBits(bits,59,5));
  r.command=commandName(r.commandId);
  r.flags=flags;
  r.hasExtra=(extra&63u)!=0;
  if(r.hasExtra)r.extraValue=static_cast<int8_t>(int(extra&63u)-31);
  result=r;
  return true;
}
#endif
