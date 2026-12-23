#pragma once
#include "EiBiTime.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// ATS MiniDev EIBI.cpp / EIBI.h format adapted to Galaxy (MIT).
namespace EiBiV2 {
constexpr char kSchedulePath[]="/sked2.bin";
constexpr char kBackupPath[]="/sked2.bak";
constexpr char kTempPath[]="/sked2.tmp";
constexpr char kSource[]="http://eibispace.de/dx/sked-b26.csv";
struct Entry {
  uint16_t frequencyKHz;
  int8_t startHour,startMinute,endHour,endMinute;
  char name[32];
  uint8_t days;
  char itu[4],lang[4];
};
static_assert(sizeof(Entry)==48,"EiBi v2 record layout");
inline void field(const char* a,const char* b,char* out,size_t cap){
  while(a<b&&(*a==' '||*a=='\t'))++a;
  while(b>a&&(b[-1]==' '||b[-1]=='\t'||b[-1]=='\r'))--b;
  size_t n=0;while(a<b&&n+1<cap){unsigned char ch=*a++;out[n++]=(ch>=32&&ch<127)?static_cast<char>(ch):'?';}out[n]=0;
}
inline bool parse(const char* line,Entry& e){
  const char* f[8]={};f[0]=line;size_t n=1;
  for(const char* p=line;*p&&n<8;++p)if(*p==';')f[n++]=p+1;
  if(n<6)return false;
  e={};
  char freq[20]={},tm[16]={},days[24]={};
  field(f[0],f[1]-1,freq,sizeof(freq));field(f[1],f[2]-1,tm,sizeof(tm));
  field(f[2],f[3]-1,days,sizeof(days));field(f[3],f[4]-1,e.itu,sizeof(e.itu));
  field(f[4],f[5]-1,e.name,sizeof(e.name));
  field(f[5],n>6?f[6]-1:f[5]+strlen(f[5]),e.lang,sizeof(e.lang));
  char* end=nullptr;double khz=strtod(freq,&end);
  if(!end||end==freq||*end||!(khz>=100&&khz<=60000))return false;
  int sh,sm,eh,em;char tail=0;
  if(sscanf(tm,"%2d%2d-%2d%2d%c",&sh,&sm,&eh,&em,&tail)!=4||
    sh<0||sh>23||sm<0||sm>59||eh<0||eh>24||em<0||em>59||(eh==24&&em!=0))return false;
  if(!e.name[0]||strstr(e.name,"Jammer"))return false;
  e.frequencyKHz=static_cast<uint16_t>(khz);e.startHour=sh;e.startMinute=sm;
  e.endHour=eh;e.endMinute=em;e.days=eibiParseDays(days);return true;
}
inline bool onAir(const Entry& e,uint8_t day,uint16_t minute){
  return minute<1440&&eibiOnAir(e.days,e.startHour,e.startMinute,e.endHour,e.endMinute,day,minute);
}
}
