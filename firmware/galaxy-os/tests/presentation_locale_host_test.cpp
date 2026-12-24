#include "../src/display/RdsViewOptions.h"
#include "../src/eibi/EiBiStatusPresentation.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
  using namespace GalaxyLocale::ProgramText;
  for (uint8_t type=0; type<32; ++type) {
    assert(bool(*RdsViewOptions::programType(type,false)) == (type!=0));
    assert(bool(*RdsViewOptions::programType(type,true)) == (type!=0 && type!=27 && type!=28));
  }
  assert(!*RdsViewOptions::programType(32,false) && !*RdsViewOptions::programType(255,true));
  assert(!strcmp(RdsViewOptions::programType(4,false),PtyRdsSport));
  assert(!strcmp(RdsViewOptions::programType(4,true),PtyRbdsTalk));
  assert(!strcmp(RdsViewOptions::programType(16,false),PtyRdsWeather));
  assert(!strcmp(RdsViewOptions::programType(29,true),PtyRbdsWeather));
  assert(!strcmp(RdsViewOptions::programType(31,false),PtyRdsAlert));
  assert(!strcmp(RdsViewOptions::programType(31,true),PtyRbdsAlert));
  char out[96],expected[96];
  RdsViewOptions::text(7,0x1234,4,true,"RDS Test",9999,out,sizeof(out));
  assert(!strcmp(out,"RDS Test"));
  RdsViewOptions::text(7,0x1234,4,true,"RDS Test",10000,out,sizeof(out));
  snprintf(expected,sizeof(expected),"PI:1234  %s",PtyRdsSport);
  assert(!strcmp(out,expected));
  RdsViewOptions::text(8,0x1234,4,true,"RDS Test",10000,out,sizeof(out));
  snprintf(expected,sizeof(expected),"PI:1234  %s",PtyRbdsTalk);
  assert(!strcmp(out,expected));
  RdsViewOptions::text(7,0x1234,4,false,"",10000,out,sizeof(out));
  assert(!strcmp(out,"PI:1234"));

  assert(!strcmp(EiBiStatusPresentation::text("EiBi: WLAN lost",out,sizeof(out)),EiBiWifiLost));
  assert(!strcmp(EiBiStatusPresentation::text("EiBi: incomplete or invalid CSV",out,sizeof(out)),EiBiInvalidCsv));
  snprintf(expected,sizeof(expected),EiBiHttpError,-2);
  assert(!strcmp(EiBiStatusPresentation::text("EiBi: HTTP error -2",out,sizeof(out)),expected));
  snprintf(expected,sizeof(expected),EiBiDownloadPercent,75U);
  assert(!strcmp(EiBiStatusPresentation::text("Downloading EiBi Schedules 75%",out,sizeof(out)),expected));
  assert(!strcmp(EiBiStatusPresentation::text("Unexpected diagnostic",out,sizeof(out)),"Unexpected diagnostic"));
  puts("Localized RDS/RBDS PTY and EiBi status mappings passed");
}
