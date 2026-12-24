#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace FrequencyDigits {
static constexpr const char* keys[16]={"1","2","3","BS","4","5","6","0","7","8","9",".","OK","UNIT","","BACK"};
struct Input {
  char text[12]={};
  uint8_t index=5;
  bool mhz=false,error=false;
  void reset(bool inMHz){text[0]=0;index=5;mhz=inMHz;error=false;}
  void rotate(int16_t delta){
    if(!delta)return;const int dir=delta>0?1:-1;int next=(index+dir+16)%16;
    if(next==14)next=(next+dir+16)%16;index=static_cast<uint8_t>(next);
  }
  enum class Result:uint8_t { Editing,Ok,Back };
  Result click(){
    error=false;const char* key=keys[index];const size_t n=strlen(text);
    if(index==15)return Result::Back;if(index==12)return Result::Ok;
    if(index==3){if(n)text[n-1]=0;return Result::Editing;}
    if(index==13||index==14)return Result::Editing;
    if(index==11&&(!mhz||strchr(text,'.'))){error=true;return Result::Editing;}
    if(n<sizeof(text)-1){text[n]=key[0];text[n+1]=0;}return Result::Editing;
  }
};
inline bool parse(const char* text,bool mhz,uint32_t& result){
  if(!text||!*text)return false;
  uint64_t whole=0,fraction=0;uint8_t decimals=0;bool dot=false,haveDigit=false;
  for(const char* p=text;*p;++p){
    if(*p=='.'&&mhz&&!dot){dot=true;continue;}
    if(*p<'0'||*p>'9')return false;
    haveDigit=true;
    if(!dot){whole=whole*10+(*p-'0');if(whole>UINT32_MAX)return false;}
    else{if(++decimals>2)return false;fraction=fraction*10+(*p-'0');}
  }
  if(!haveDigit||dot&&!decimals)return false;
  if(mhz){while(decimals<3){fraction*=10;++decimals;}whole=whole*1000+fraction;}
  if(!whole||whole>UINT32_MAX)return false;
  result=static_cast<uint32_t>(whole);return true;
}
}
