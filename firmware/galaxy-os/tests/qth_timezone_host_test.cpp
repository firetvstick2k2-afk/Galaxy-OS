#include "../src/display/QthPresentation.h"
#include "../src/system/ClockZoneOptions.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

int main() {
  using namespace QthPresentation;
  double lat=0,lon=0;
  assert(locatorCenter("AA00AA",lat,lon));
  assert(fabs(lat-(-90.0+1.0/48.0))<1e-8);
  assert(fabs(lon-(-180.0+1.0/24.0))<1e-8);
  assert(locatorCenter("RR99XX",lat,lon));
  assert(fabs(lat-(90.0-1.0/48.0))<1e-8 && fabs(lon-(180.0-1.0/24.0))<1e-8);
  assert(locatorCenter("JO31tv",lat,lon));
  assert(lat>51.0 && lat<52.0 && lon>6.0 && lon<8.0);
  assert(locatorCenter("JO31",lat,lon) && lat==51.5 && lon==7.0);
  int nearKm=-1, farKm=-1;
  assert(distanceFromLocator("JO31TV","JO31TV",nearKm) && nearKm==0);
  assert(distanceFromLocator("FN31PR","JO31TV",farKm) && farKm>5000);
  assert(distanceFromLocator("JO31TV","FN31PR",nearKm) && nearKm==farKm);
  assert(!distanceFromLocator(nullptr,"JO31TV",nearKm));
  assert(!distanceFromLocator("ZZ99XX","JO31TV",nearKm));
  assert(!distanceFromLocator("JO31TV","RR73",nearKm));
  assert(!distanceFromPoint("",51.2,10.4,nearKm));
  assert(distanceFromPoint("JO31TV",51.2,10.4,nearKm) && nearKm<400);
  assert(distanceKm(0,0,0,180)>20000);

  using namespace ClockZoneOptions;
  char tz[64];
  assert(formatPosix(kAutomatic,tz,sizeof(tz)) && !strcmp(tz,kAutomaticTz));
  for (const int q:kFixedQuarters) {
    const uint8_t code=static_cast<uint8_t>(q+kBias);
    assert(valid(code)&&quarterHours(code)==q&&formatPosix(code,tz,sizeof(tz)));
    assert(setenv("TZ",tz,1)==0); tzset();
    time_t epoch=1704110400; // 2024-01-01 12:00 UTC
    struct tm utc{},local{};
    assert(gmtime_r(&epoch,&utc) && localtime_r(&epoch,&local));
    assert(utc.tm_hour==12 && utc.tm_min==0 && utc.tm_mday==1);
    const int minutes=(720+q*15+1440)%1440;
    assert(local.tm_hour*60+local.tm_min==minutes);
    assert(mktime(&local)==epoch);
  }
  assert(!valid(255) && !formatPosix(255,tz,sizeof(tz)));
  assert(formatPosix(kAutomatic,tz,sizeof(tz)));
  assert(setenv("TZ",tz,1)==0); tzset();
  time_t winter=1704110400,summer=1719835200;
  struct tm local{};
  assert(localtime_r(&winter,&local)&&local.tm_hour==13);
  assert(localtime_r(&summer,&local)&&local.tm_hour==14);
  puts("QTH cell centres, local/remote distance and independent UTC/local zone cases passed");
}
