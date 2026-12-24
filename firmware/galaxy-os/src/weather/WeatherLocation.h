#pragma once
#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <cmath>

namespace WeatherLocation {
constexpr size_t kBytes=96;
struct Query {
  char country[3]{};
  char place[kBytes]{};
  bool coordinates=false;
  bool germanPostal=false;
  double latitude=0,longitude=0;
};
inline bool letter(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z');}
inline char upper(char c){return c>='a'&&c<='z'?char(c-'a'+'A'):c;}
inline bool fiveDigits(const char* x){
  if(std::strlen(x)!=5)return false;
  for(size_t i=0;i<5;++i)if(x[i]<'0'||x[i]>'9')return false;
  return true;
}
// Legacy unqualified five-digit values are German postcodes.
// Optional ISO country prefix (US:90210, GB:SW1A 1AA), city/admin area,
// or explicit coordinates (@latitude,longitude) avoid ambiguity.
inline bool parse(const char* input,Query& out){
  out=Query{};
  if(!input)return false;
  const size_t len=std::strlen(input);
  if(len==0||len>=kBytes)return false;
  const char* begin=input;const char* end=input+len;
  while(begin<end&&*begin==' ')++begin;
  while(end>begin&&end[-1]==' ')--end;
  if(end-begin<2)return false;
  char value[kBytes]{};
  std::memcpy(value,begin,size_t(end-begin));
  for(const unsigned char* p=reinterpret_cast<const unsigned char*>(value);*p;++p)
    if(*p<0x20||*p==0x7f)return false;
  if(value[0]=='@'){
    char* split=nullptr;
    const double lat=std::strtod(value+1,&split);
    if(split==value+1||*split!=',')return false;
    const char* lonStart=split+1;char* tail=nullptr;
    const double lon=std::strtod(lonStart,&tail);
    if(tail==lonStart||*tail||!std::isfinite(lat)||!std::isfinite(lon)||
       lat<-90||lat>90||lon<-180||lon>180)return false;
    out.coordinates=true;out.latitude=lat;out.longitude=lon;return true;
  }
  const char* place=value;
  const char* colon=std::strchr(value,':');
  if(colon){
    if(colon!=value+2||!letter(value[0])||!letter(value[1]))return false;
    out.country[0]=upper(value[0]);out.country[1]=upper(value[1]);
    place=colon+1;
    while(*place==' ')++place;
  }
  if(std::strlen(place)<2||std::strchr(place,':'))return false;
  if(!out.country[0]&&fiveDigits(place))std::memcpy(out.country,"DE",3);
  out.germanPostal=std::strcmp(out.country,"DE")==0&&fiveDigits(place);
  std::memcpy(out.place,place,std::strlen(place)+1);
  return true;
}
inline int civilDayNumber(int year,unsigned month,unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yearOfEra = static_cast<unsigned>(year - era * 400);
  const unsigned adjustedMonth = month > 2 ? month - 3 : month + 9;
  const unsigned dayOfYear = (153 * adjustedMonth + 2) / 5 + day - 1;
  const unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
  return era * 146097 + static_cast<int>(dayOfEra) - 719468;
}
inline bool validDate(int year,int month,int day){
  if(year<1970||year>2100||month<1||month>12||day<1)return false;
  constexpr int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  int maxDay=days[month-1];
  if(month==2&&(year%4==0&&(year%100!=0||year%400==0)))++maxDay;
  return day<=maxDay;
}
inline int weekday(int year,int month,int day){
  if(!validDate(year,month,day))return -1;
  return (civilDayNumber(year,unsigned(month),unsigned(day))+4)%7;
}
}
