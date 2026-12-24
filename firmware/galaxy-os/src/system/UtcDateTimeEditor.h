#pragma once
#include <stdint.h>

// Explicit, staged UTC date/time edit. No system time changes are made
// by this pure model; the caller must validate and confirm before using
// ClockService's existing UTC setter.
namespace UtcDateTimeEditor {
enum class Field:uint8_t { Year,Month,Day,Hour,Minute,Second,Save,Back };
constexpr uint16_t kMinYear=2024,kMaxYear=2105;
inline bool leap(uint16_t year){return year%4==0 && (year%100!=0 || year%400==0);}
inline uint8_t days(uint16_t year,uint8_t month){
  constexpr uint8_t lengths[]={31,28,31,30,31,30,31,31,30,31,30,31};
  return month>=1&&month<=12?static_cast<uint8_t>(lengths[month-1]+(month==2&&leap(year))):0;
}
struct State {
  uint16_t year=kMinYear;
  uint8_t month=1,day=1,hour=0,minute=0,second=0;
  Field field=Field::Year;
  bool blocked=false,error=false;
};
inline bool valid(const State& s){
  return s.year>=kMinYear&&s.year<=kMaxYear&&s.month>=1&&s.month<=12&&s.day>=1&&s.day<=days(s.year,s.month)&&s.hour<24&&s.minute<60&&s.second<60;
}
inline int wrap(int value,int delta,int lo,int hi){
  const int count=hi-lo+1;
  int result=(value-lo+delta)%count;
  return lo+(result<0?result+count:result);
}
inline void adjust(State& s,int delta) {
  if(s.blocked||!delta) return;
  s.error=false;
  switch(s.field){
    case Field::Year:{int y=static_cast<int>(s.year)+delta;s.year=y<kMinYear?kMinYear:(y>kMaxYear?kMaxYear:y);break;}
    case Field::Month:s.month=wrap(s.month,delta,1,12);break;
    case Field::Day:s.day=wrap(s.day,delta,1,days(s.year,s.month));break;
    case Field::Hour:s.hour=wrap(s.hour,delta,0,23);break;
    case Field::Minute:s.minute=wrap(s.minute,delta,0,59);break;
    case Field::Second:s.second=wrap(s.second,delta,0,59);break;
    case Field::Save:case Field::Back:if(delta%2)s.field=s.field==Field::Save?Field::Back:Field::Save;break;
  }
  if(s.day>days(s.year,s.month))s.day=days(s.year,s.month);
}
inline void next(State& s){
  if(static_cast<uint8_t>(s.field)<static_cast<uint8_t>(Field::Save))
    s.field=static_cast<Field>(static_cast<uint8_t>(s.field)+1);
}
inline bool epoch(const State& s,int64_t& result){
  if(!valid(s))return false;
  int64_t dayCount=0;
  for(uint16_t y=1970;y<s.year;++y)dayCount+=leap(y)?366:365;
  for(uint8_t m=1;m<s.month;++m)dayCount+=days(s.year,m);
  dayCount+=s.day-1;
  result=dayCount*86400+static_cast<int64_t>(s.hour)*3600+s.minute*60+s.second;
  return true;
}
}
