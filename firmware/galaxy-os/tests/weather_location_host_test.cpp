#include "../src/weather/WeatherLocation.h"
#include <cassert>
#include <cstring>
#include <iostream>

int main(){
  using namespace WeatherLocation;
  Query q;
  assert(parse("48143",q)&&q.germanPostal&&!strcmp(q.country,"DE")&&!strcmp(q.place,"48143"));
  assert(parse("DE:01067",q)&&q.germanPostal&&!strcmp(q.place,"01067"));
  assert(parse("us:90210",q)&&!q.germanPostal&&!strcmp(q.country,"US"));
  assert(parse("GB:SW1A 1AA",q)&&!strcmp(q.place,"SW1A 1AA"));
  assert(parse("IT:Roma",q)&&!strcmp(q.country,"IT"));
  assert(parse("RU:Москва",q)&&!strcmp(q.country,"RU"));
  assert(parse("Paris, France",q)&&!q.country[0]&&!q.coordinates);
  assert(parse(" @0,0 ",q)&&q.coordinates&&q.latitude==0&&q.longitude==0);
  assert(parse("@-33.8688,151.2093",q)&&q.coordinates&&q.latitude<0&&q.longitude>0);
  assert(!parse("@91,0",q)&&!parse("@0,-181",q)&&!parse("@nan,0",q)&&!parse("@0,",q));
  assert(!parse("DE:",q)&&!parse("D:Berlin",q)&&!parse("DE:Ber:lin",q));
  assert(!parse("",q)&&!parse("A",q)&&!parse("DE:\nBerlin",q));
  char over[kBytes+1];memset(over,'a',kBytes);over[kBytes]=0;assert(!parse(over,q));
  assert(weekday(2026,12,24)==4&&weekday(2027,1,1)==5&&weekday(2024,2,29)==4);
  assert(!validDate(2025,2,29)&&!validDate(2026,13,1)&&!validDate(2026,4,31));
  assert(civilDayNumber(2027,1,1)==civilDayNumber(2026,12,31)+1);
  std::cout<<"Worldwide weather location and local calendar cases passed\n";
}
