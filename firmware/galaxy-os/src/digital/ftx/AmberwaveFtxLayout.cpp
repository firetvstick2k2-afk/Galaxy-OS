#include "AmberwaveFtxLayout.h"
#include "../../locale/DecoderText.h"
#include "../../locale/LocaleFont.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "AmberwaveFtxFlags.h"
#include "Ft8MapBits.h"
#include <Arduino.h>
#include <LovyanGFX.hpp>
namespace {
constexpr uint16_t kBg=0x0000,kPanel=0x0861,kGrid=0x2124,kText=0xFFFF,kMuted=0x7BEF,kCyan=0x07FF,kGreen=0x07E0,kYellow=0xFFE0;
AmberwaveFtxView selectedView=AmberwaveFtxView::Split;
uint16_t waterfallColor(uint8_t v){if(v>=224)return 0xFFFF;if(v>=192)return static_cast<uint16_t>(0xF800|(0x07E0&((v-192)<<3)));if(v<48)return static_cast<uint16_t>((v>>2)&0x1F);if(v<112){uint8_t n=v-48;return static_cast<uint16_t>(((n>>1)<<11)|((n>>1)<<5)|0x001F);}uint8_t n=v-112;return static_cast<uint16_t>(0xF800|((n>>1)<<5));}
template <typename Canvas> void drawHeader(Canvas& canvas,const char* name,const AmberwaveFtxPresentation::Snapshot&s,uint32_t frequencyKHz){char f[20],st[28];snprintf(f,sizeof(f),"%u.%03u",frequencyKHz/1000,frequencyKHz%1000);snprintf(st,sizeof(st),"DEC %lu  SNR %u",static_cast<unsigned long>(s.decodedSlots),s.audioLevel);canvas.fillScreen(kBg);canvas.setFont(&lgfx::fonts::Orbitron_Light_24);canvas.setTextDatum(TL_DATUM);canvas.setTextColor(kText,kBg);canvas.drawString(f,7,3);canvas.setFont(&lgfx::fonts::Font2);canvas.setTextColor(kCyan,kBg);canvas.setTextDatum(BL_DATUM);canvas.drawString("kHz",127,27);GalaxyLocale::Font::drawFit(canvas,name,166,27,64,&lgfx::fonts::Font2);canvas.setFont(&lgfx::fonts::Font2);canvas.setTextDatum(BR_DATUM);canvas.setTextColor(kMuted,kBg);canvas.drawString(st,313,27);canvas.drawFastHLine(7,31,306,kGrid);}
template <typename Canvas> void drawWaterfall(Canvas& canvas,const AmberwaveFtxPresentation::Snapshot&s,int x,int y,int w,int h){canvas.fillRect(x,y,w,h,kBg);if(!s.waterfallRows||!s.waterfallBins){canvas.setTextDatum(MC_DATUM);canvas.setTextColor(kMuted,kBg);GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::DecoderText::FtxWaitWaterfall,x+w/2,y+h/2,w-4,&lgfx::fonts::Font2);return;}uint16_t rows=s.waterfallRows>AmberwaveFtxPresentation::kWaterfallRows?AmberwaveFtxPresentation::kWaterfallRows:s.waterfallRows,bins=s.waterfallBins>AmberwaveFtxPresentation::kWaterfallBins?AmberwaveFtxPresentation::kWaterfallBins:s.waterfallBins;for(int py=0;py<h;++py){uint16_t row=static_cast<uint16_t>((static_cast<uint32_t>(py)*rows)/h);for(int px=0;px<w;++px){uint16_t bin=static_cast<uint16_t>((static_cast<uint32_t>(px)*bins)/w);const uint8_t level=s.waterfall[row*AmberwaveFtxPresentation::kWaterfallBins+bin];const uint16_t color=waterfallColor(level);canvas.drawPixel(x+px,y+py,color);if(level>=224&&px+1<w)canvas.drawPixel(x+px+1,y+py,color);}}}
bool validLocator(const char*v){if(!v)return false;size_t n=strlen(v);if(n!=4&&n!=6)return false;char a=toupper(static_cast<unsigned char>(v[0])),b=toupper(static_cast<unsigned char>(v[1]));if(a<'A'||a>'R'||b<'A'||b>'R'||!isdigit(static_cast<unsigned char>(v[2]))||!isdigit(static_cast<unsigned char>(v[3])))return false;return n==4||(toupper(static_cast<unsigned char>(v[4]))>='A'&&toupper(static_cast<unsigned char>(v[4]))<='X'&&toupper(static_cast<unsigned char>(v[5]))>='A'&&toupper(static_cast<unsigned char>(v[5]))<='X');}
bool toLatLon(const char*v,double&lat,double&lon){if(!validLocator(v))return false;lon=-180.0+(toupper(v[0])-'A')*20.0+(v[2]-'0')*2.0+1.0;lat=-90.0+(toupper(v[1])-'A')*10.0+(v[3]-'0')+0.5;if(strlen(v)==6){lon+=(toupper(v[4])-'A'-11.5)*(2.0/24.0);lat+=(toupper(v[5])-'A'-11.5)*(1.0/24.0);}return true;}
bool findLocator(const char*m,char*out,size_t cap){out[0]=0;char cp[FTX_MAX_MESSAGE_LENGTH+1]={};strncpy(cp,m,sizeof(cp)-1);char*save=nullptr;for(char*t=strtok_r(cp," ",&save);t;t=strtok_r(nullptr," ",&save))if(validLocator(t)){strncpy(out,t,cap-1);out[cap-1]=0;return true;}return false;}
void findCall(const char*m,char*out,size_t cap){out[0]=0;char cp[FTX_MAX_MESSAGE_LENGTH+1]={};strncpy(cp,m,sizeof(cp)-1);char*save=nullptr;for(char*t=strtok_r(cp," ",&save);t;t=strtok_r(nullptr," ",&save)){bool d=false,a=false;size_t n=strlen(t);if(n<3||n>12)continue;for(const char*p=t;*p;++p){d|=isdigit(static_cast<unsigned char>(*p));a|=isalpha(static_cast<unsigned char>(*p));}if(d&&a){strncpy(out,t,cap-1);out[cap-1]=0;return;}}}
int distanceKm(double a,double b,double c,double d){const double r=0.017453292519943295,dl=(a-c)*r,dn=(b-d)*r;const double q=sin(dl/2)*sin(dl/2)+cos(a*r)*cos(c*r)*sin(dn/2)*sin(dn/2);return static_cast<int>(6371.0*2.0*atan2(sqrt(q),sqrt(1.0-q))+0.5);}

bool countryCenter(const char* code,double& lat,double& lon){
  struct Center{const char* code;double lat,lon;};
  static const Center centers[]={
    {"DE",51.1,10.4},{"GB",54.0,-2.5},{"FR",46.6,2.5},{"IT",42.8,12.8},
    {"ES",40.2,-3.5},{"PT",39.6,-8.0},{"NL",52.2,5.3},{"BE",50.6,4.7},
    {"CH",46.8,8.2},{"AT",47.6,14.1},{"CZ",49.8,15.5},{"SK",48.7,19.5},
    {"PL",52.1,19.4},{"SE",62.0,15.0},{"DK",56.0,9.5},{"NO",64.5,11.0},
    {"FI",64.0,26.0},{"IE",53.2,-8.0},{"IS",65.0,-18.0},{"GR",39.0,22.0},
    {"TR",39.0,35.0},{"RU",60.0,100.0},{"UA",49.0,32.0},{"BY",53.5,28.0},
    {"RO",45.8,24.9},{"BG",42.7,25.5},{"HU",47.2,19.5},{"RS",44.0,21.0},
    {"HR",45.2,15.5},{"SI",46.1,14.9},{"BA",44.0,17.8},{"ME",42.7,19.2},
    {"MK",41.6,21.7},{"AL",41.2,20.0},{"EE",58.7,25.5},{"LV",56.9,24.6},
    {"LT",55.2,23.9},{"MD",47.0,28.5},{"LU",49.8,6.1},{"MT",35.9,14.4},
    {"CY",35.1,33.2},{"GI",36.1,-5.3},{"US",39.8,-98.6},{"CA",56.0,-106.0},
    {"MX",23.6,-102.5},{"BR",-10.8,-52.9},{"AR",-38.4,-63.6},{"CL",-30.0,-71.0},
    {"UY",-32.8,-56.0},{"PY",-23.4,-58.4},{"BO",-16.7,-64.7},{"PE",-9.2,-75.0},
    {"EC",-1.4,-78.4},{"CO",4.6,-74.1},{"VE",7.0,-66.0},{"CU",21.5,-79.5},
    {"JM",18.1,-77.3},{"BS",24.2,-76.0},{"BB",13.2,-59.5},{"TT",10.7,-61.2},
    {"PR",18.2,-66.5},{"VI",18.3,-64.9},{"BM",32.3,-64.7},{"AI",18.2,-63.1},
    {"MS",16.7,-62.2},{"VG",18.4,-64.6},{"CW",12.2,-69.0},{"BQ",12.2,-68.3},
    {"SX",18.0,-63.1},{"AW",12.5,-69.9},{"GP",16.2,-61.6},{"MQ",14.6,-61.0},
    {"GF",4.0,-53.0},{"JP",36.2,138.3},{"CN",35.9,104.2},{"KR",36.5,127.9},
    {"TW",23.7,121.0},{"HK",22.3,114.2},{"MO",22.2,113.5},{"IN",22.8,79.0},
    {"PK",30.4,69.3},{"BD",23.7,90.4},{"LK",7.9,80.7},{"NP",28.3,84.1},
    {"TH",15.0,101.0},{"VN",16.2,107.8},{"MY",4.2,102.0},{"SG",1.35,103.8},
    {"ID",-2.5,118.0},{"PH",12.9,122.0},{"KH",12.6,104.9},{"LA",19.8,102.6},
    {"MM",21.9,95.9},{"AU",-25.3,133.8},{"NZ",-41.0,174.0},{"FJ",-17.8,178.1},
    {"PG",-6.3,145.0},{"NC",-21.3,165.5},{"PF",-17.7,-149.4},{"ZA",-29.0,24.0},
    {"EG",26.8,30.8},{"MA",31.8,-6.0},{"DZ",28.0,1.7},{"TN",34.0,9.0},
    {"LY",26.3,17.2},{"SD",12.9,30.2},{"ET",9.1,40.5},{"KE",0.5,37.8},
    {"TZ",-6.3,34.9},{"UG",1.4,32.3},{"GH",7.9,-1.0},{"NG",9.1,8.7},
    {"SN",14.4,-14.5},{"CI",7.5,-5.5},{"CM",5.7,12.7},{"AO",-11.2,17.9},
    {"MZ",-18.7,35.5},{"ZW",-19.0,29.9},{"NA",-22.1,17.2},{"BW",-22.2,24.0},
    {"MU",-20.3,57.6},{"RE",-21.1,55.5},{"SH",-15.9,-5.7},{"BM",32.3,-64.7},
    {"KH",12.6,104.9},{"SA",23.9,45.1},{"AE",24.2,54.3},{"QA",25.3,51.2},
    {"BH",26.0,50.5},{"OM",20.6,56.0},{"IL",31.0,34.9},{"JO",31.2,36.4},
    {"LB",33.9,35.9},{"IR",32.4,53.7},{"IQ",33.0,44.0},{"AZ",40.1,47.6},
    {"AM",40.1,45.0},{"GE",42.0,43.5}
  };
  if(!code||!*code)return false;
  for(const auto& c:centers)if(!strcmp(code,c.code)){lat=c.lat;lon=c.lon;return true;}
  return false;
}
bool resolveDistance(const AmberwaveFtxPresentation::Message&m,double qlat,double qlon,char*out,size_t cap){
  char loc[8]={};
  if(findLocator(m.text,loc,sizeof(loc))){double lat=0,lon=0;if(toLatLon(loc,lat,lon)){snprintf(out,cap,"%d KM",distanceKm(qlat,qlon,lat,lon));return true;}}
  char call[16]={};findCall(m.text,call,sizeof(call));
  const char* country=call[0]?amberwaveCountryForCall(call):"";
  double lat=0,lon=0;
  if(countryCenter(country,lat,lon)){snprintf(out,cap,"~%d KM",distanceKm(qlat,qlon,lat,lon));return true;}
  out[0]=0;return false;
}

template <typename Canvas> void drawFitText(Canvas& canvas,const char* text,int x,int y,int maxWidth){
  char fit[FTX_MAX_MESSAGE_LENGTH+1];strncpy(fit,text,sizeof(fit)-1);fit[sizeof(fit)-1]=0;
  while(fit[0]&&canvas.textWidth(fit,(&lgfx::fonts::Font0))>maxWidth)fit[strlen(fit)-1]=0;
  canvas.setTextDatum(TL_DATUM);canvas.setFont(&lgfx::fonts::Font0);canvas.setTextColor(kText,kBg);canvas.drawString(fit,x,y);
}
template <typename Canvas> void drawSplit(Canvas& canvas,const AmberwaveFtxPresentation::Snapshot&s,int x,int y,int w,int rows,int rh){
  size_t n=s.messageCount<static_cast<size_t>(rows)?s.messageCount:static_cast<size_t>(rows);
  double qlat=0,qlon=0;bool have=toLatLon(s.qthLocator,qlat,qlon);
  for(size_t i=0;i<n;++i){
    const auto&m=s.messages[s.messageCount-n+i];int yy=y+static_cast<int>(i)*rh;
    char km[16]={};
    if(have)resolveDistance(m,qlat,qlon,km,sizeof(km));
    int kmWidth=km[0]?canvas.textWidth(km,(&lgfx::fonts::Font0))+2:0;
    drawFitText(canvas,m.text,x,yy,w-kmWidth-5);
    if(km[0]){canvas.setTextDatum(TR_DATUM);canvas.setFont(&lgfx::fonts::Font0);canvas.setTextColor(kCyan,kBg);canvas.drawString(km,x+w,yy);}
  }
  if(!n){canvas.setTextDatum(TL_DATUM);canvas.setTextColor(kMuted,kBg);GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::DecoderText::FtxWaitStations,x,y,w,&lgfx::fonts::Font0);}
}
const char* countryDisplayName(const char* code){
  struct CountryName{const char* code;const char* name;};
  static const CountryName names[]={
    {"DE",GalaxyLocale::DecoderText::CountryDE},{"GB",GalaxyLocale::DecoderText::CountryGB},{"FR",GalaxyLocale::DecoderText::CountryFR},{"IT",GalaxyLocale::DecoderText::CountryIT},
    {"ES",GalaxyLocale::DecoderText::CountryES},{"PT",GalaxyLocale::DecoderText::CountryPT},{"NL",GalaxyLocale::DecoderText::CountryNL},{"BE",GalaxyLocale::DecoderText::CountryBE},
    {"CH",GalaxyLocale::DecoderText::CountryCH},{"AT",GalaxyLocale::DecoderText::CountryAT},{"CZ",GalaxyLocale::DecoderText::CountryCZ},{"SK",GalaxyLocale::DecoderText::CountrySK},
    {"PL",GalaxyLocale::DecoderText::CountryPL},{"SE",GalaxyLocale::DecoderText::CountrySE},{"DK",GalaxyLocale::DecoderText::CountryDK},{"NO",GalaxyLocale::DecoderText::CountryNO},
    {"FI",GalaxyLocale::DecoderText::CountryFI},{"IE",GalaxyLocale::DecoderText::CountryIE},{"IS",GalaxyLocale::DecoderText::CountryIS},{"GR",GalaxyLocale::DecoderText::CountryGR},
    {"TR",GalaxyLocale::DecoderText::CountryTR},{"RU",GalaxyLocale::DecoderText::CountryRU},{"UA",GalaxyLocale::DecoderText::CountryUA},{"BY",GalaxyLocale::DecoderText::CountryBY},
    {"RO",GalaxyLocale::DecoderText::CountryRO},{"BG",GalaxyLocale::DecoderText::CountryBG},{"HU",GalaxyLocale::DecoderText::CountryHU},{"RS",GalaxyLocale::DecoderText::CountryRS},
    {"HR",GalaxyLocale::DecoderText::CountryHR},{"SI",GalaxyLocale::DecoderText::CountrySI},{"BA",GalaxyLocale::DecoderText::CountryBA},{"ME",GalaxyLocale::DecoderText::CountryME},
    {"MK",GalaxyLocale::DecoderText::CountryMK},{"AL",GalaxyLocale::DecoderText::CountryAL},{"EE",GalaxyLocale::DecoderText::CountryEE},{"LV",GalaxyLocale::DecoderText::CountryLV},
    {"LT",GalaxyLocale::DecoderText::CountryLT},{"MD",GalaxyLocale::DecoderText::CountryMD},{"LU",GalaxyLocale::DecoderText::CountryLU},{"MT",GalaxyLocale::DecoderText::CountryMT},
    {"CY",GalaxyLocale::DecoderText::CountryCY},{"US",GalaxyLocale::DecoderText::CountryUS},{"CA",GalaxyLocale::DecoderText::CountryCA},{"MX",GalaxyLocale::DecoderText::CountryMX},
    {"BR",GalaxyLocale::DecoderText::CountryBR},{"AR",GalaxyLocale::DecoderText::CountryAR},{"CL",GalaxyLocale::DecoderText::CountryCL},{"UY",GalaxyLocale::DecoderText::CountryUY},
    {"PE",GalaxyLocale::DecoderText::CountryPE},{"CO",GalaxyLocale::DecoderText::CountryCO},{"VE",GalaxyLocale::DecoderText::CountryVE},{"JP",GalaxyLocale::DecoderText::CountryJP},
    {"CN",GalaxyLocale::DecoderText::CountryCN},{"KR",GalaxyLocale::DecoderText::CountryKR},{"TW",GalaxyLocale::DecoderText::CountryTW},{"IN",GalaxyLocale::DecoderText::CountryIN},
    {"PK",GalaxyLocale::DecoderText::CountryPK},{"BD",GalaxyLocale::DecoderText::CountryBD},{"TH",GalaxyLocale::DecoderText::CountryTH},{"VN",GalaxyLocale::DecoderText::CountryVN},
    {"MY",GalaxyLocale::DecoderText::CountryMY},{"SG",GalaxyLocale::DecoderText::CountrySG},{"ID",GalaxyLocale::DecoderText::CountryID},{"PH",GalaxyLocale::DecoderText::CountryPH},
    {"AU",GalaxyLocale::DecoderText::CountryAU},{"NZ",GalaxyLocale::DecoderText::CountryNZ},{"ZA",GalaxyLocale::DecoderText::CountryZA},{"EG",GalaxyLocale::DecoderText::CountryEG},
    {"MA",GalaxyLocale::DecoderText::CountryMA},{"DZ",GalaxyLocale::DecoderText::CountryDZ},{"TN",GalaxyLocale::DecoderText::CountryTN},{"ET",GalaxyLocale::DecoderText::CountryET},
    {"KE",GalaxyLocale::DecoderText::CountryKE},{"NG",GalaxyLocale::DecoderText::CountryNG},{"GH",GalaxyLocale::DecoderText::CountryGH},{"SA",GalaxyLocale::DecoderText::CountrySA},
    {"AE",GalaxyLocale::DecoderText::CountryAE},{"IL",GalaxyLocale::DecoderText::CountryIL},{"IR",GalaxyLocale::DecoderText::CountryIR},{"IQ",GalaxyLocale::DecoderText::CountryIQ},
    {"PR",GalaxyLocale::DecoderText::CountryPR},{"VI",GalaxyLocale::DecoderText::CountryVI},{"BM",GalaxyLocale::DecoderText::CountryBM},
    {"AI",GalaxyLocale::DecoderText::CountryAI},{"MS",GalaxyLocale::DecoderText::CountryMS},{"VG",GalaxyLocale::DecoderText::CountryVG},
    {"CW",GalaxyLocale::DecoderText::CountryCW},{"BQ",GalaxyLocale::DecoderText::CountryBQ},{"SX",GalaxyLocale::DecoderText::CountrySX},{"AW",GalaxyLocale::DecoderText::CountryAW},
    {"GI",GalaxyLocale::DecoderText::CountryGI},{"SH",GalaxyLocale::DecoderText::CountrySH},{"MU",GalaxyLocale::DecoderText::CountryMU},{"FJ",GalaxyLocale::DecoderText::CountryFJ},
    {"PN",GalaxyLocale::DecoderText::CountryPN},{"NF",GalaxyLocale::DecoderText::CountryNF},{"CC",GalaxyLocale::DecoderText::CountryCC},{"CX",GalaxyLocale::DecoderText::CountryCX}
  };
  if(!code||!*code)return GalaxyLocale::DecoderText::FtxUnknown;
  for(const auto& item:names)if(!strcmp(code,item.code))return item.name;
  return code;
}
template <typename Canvas> void drawLog(Canvas& canvas,const AmberwaveFtxPresentation::Snapshot&s,int x,int y,int w,int rows,int rh){
  double qlat=0,qlon=0;bool have=toLatLon(s.qthLocator,qlat,qlon);
  const int landTextX=x+26;
  const int decodedX=x+111;
  const int hzRight=x+w-48;
  canvas.setFont(&lgfx::fonts::Font2);canvas.setTextColor(kCyan,kBg);
  canvas.setTextDatum(TL_DATUM);GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::DecoderText::FtxCountry,x,y,100,&lgfx::fonts::Font2);
  canvas.setTextDatum(TC_DATUM);GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::DecoderText::FtxDecoded,decodedX+65,y,116,&lgfx::fonts::Font2);canvas.setFont(&lgfx::fonts::Font2);
  canvas.setTextDatum(TR_DATUM);canvas.drawString("Hz",hzRight,y);canvas.drawString("KM",x+w,y);
  // Keep the divider below the full header glyphs; leave a clear gap to the rows.
  canvas.drawFastHLine(x,y+17,w,kGrid);
  size_t n=s.messageCount<static_cast<size_t>(rows)?s.messageCount:static_cast<size_t>(rows);
  for(size_t i=0;i<n;++i){
    const auto&m=s.messages[s.messageCount-n+i];int yy=y+23+static_cast<int>(i)*rh;
    char call[16]={},country[4]={},dist[16]="---",hz[12]={};
    findCall(m.text,call,sizeof(call));
    if(call[0])strncpy(country,amberwaveCountryForCall(call),sizeof(country)-1);
    if(!country[0] && have) {
      char loc[8]={};
      if(findLocator(m.text,loc,sizeof(loc))) {
        double lat=0,lon=0;
        if(toLatLon(loc,lat,lon)) {
          static const char* nearbyCodes[]={"DE","GB","FR","NL","BE","LU","CH","AT","CZ","DK","PL","IE","GI","ES","PT","IT","NO","SE","FI"};
          int best=1000000; const char* bestCode="";
          for(const char* code:nearbyCodes) {
            double clat=0,clon=0;
            if(countryCenter(code,clat,clon)) {
              int d=distanceKm(lat,lon,clat,clon);
              if(d<best){best=d;bestCode=code;}
            }
          }
          if(best<=80)strncpy(country,bestCode,sizeof(country)-1);
        }
      }
    }
    if(have)resolveDistance(m,qlat,qlon,dist,sizeof(dist));
    snprintf(hz,sizeof(hz),"%.0f",m.audioFrequencyHz);
    amberwaveDrawFlag(canvas,country,x,yy);
    canvas.setFont(&lgfx::fonts::Font2);canvas.setTextDatum(TL_DATUM);canvas.setTextColor(kText,kBg);
    GalaxyLocale::Font::drawFit(canvas,countryDisplayName(country),landTextX,yy+2,decodedX-landTextX-5,&lgfx::fonts::Font2);
    drawFitText(canvas,m.text,decodedX,yy+2,hzRight-decodedX-8);
    canvas.setTextDatum(TR_DATUM);canvas.setFont(&lgfx::fonts::Font0);canvas.setTextColor(kCyan,kBg);
    canvas.drawString(hz,hzRight,yy+3);canvas.drawString(dist,x+w,yy+3);
  }
  if(!n){canvas.setTextDatum(TL_DATUM);canvas.setTextColor(kMuted,kBg);GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::DecoderText::FtxWaitStations,x,y+27,w,&lgfx::fonts::Font2);}
}
template <typename Canvas> void drawMap(Canvas& canvas,const AmberwaveFtxPresentation::Snapshot&s){
  const int y0=38,h=119;double qlat=0,qlon=0;bool have=toLatLon(s.qthLocator,qlat,qlon);
  const uint16_t colors[4]={0x0000,0x39E7,0x7BEF,0xFFFF};
  float centerLon=have?static_cast<float>(qlon):0.0f;
  int shift=((static_cast<int>(lroundf(centerLon*(FT8MAP_W/360.0f)))%FT8MAP_W)+FT8MAP_W)%FT8MAP_W;
  for(int y=0;y<h;++y){
    int from=y*FT8MAP_H/h,to=max(from+1,(y+1)*FT8MAP_H/h),runStart=0,last=0;
    for(int x=0;x<=FT8MAP_W;++x){
      int value=0;
      if(x<FT8MAP_W){int sx=x+shift;if(sx>=FT8MAP_W)sx-=FT8MAP_W;
        for(int r=from;r<to;++r){const uint8_t*row=FT8MAP_BITS+r*(FT8MAP_W/4);value=max(value,(pgm_read_byte(row+(sx>>2))>>((sx&3)*2))&3);}
      }
      if(value!=last||x==FT8MAP_W){if(last)canvas.drawFastHLine(x==FT8MAP_W?runStart:runStart,y0+y,x-runStart,colors[last]);runStart=x;last=value;}
    }
  }
  auto mapX=[&](double lon){double dx=lon-centerLon;while(dx>180)dx-=360;while(dx< -180)dx+=360;return FT8MAP_W/2+static_cast<int>(dx*(FT8MAP_W/360.0));};
  auto mapY=[&](double lat){return y0+constrain(static_cast<int>((FT8MAP_NORTH-lat)*(h/(FT8MAP_NORTH-FT8MAP_SOUTH))),0,h-1);};
  if(have){int hx=mapX(qlon),hy=mapY(qlat);canvas.drawCircle(hx,hy,5,kYellow);canvas.drawFastHLine(hx-7,hy,15,kYellow);canvas.drawFastVLine(hx,hy-7,15,kYellow);}
  size_t plotted=0;
  for(size_t i=0;i<s.messageCount;++i){char loc[8]={};if(!findLocator(s.messages[i].text,loc,sizeof(loc)))continue;double lat=0,lon=0;if(!toLatLon(loc,lat,lon))continue;
    int px=mapX(lon),py=mapY(lat);if(px<1||px>=FT8MAP_W-1)continue;
    canvas.fillCircle(px,py,3,kGreen);++plotted;
  }
  canvas.setFont(&lgfx::fonts::Font2);canvas.setTextDatum(TL_DATUM);canvas.setTextColor(kCyan,kBg);
  char label[32];snprintf(label,sizeof(label),"QTH %s",s.qthLocator);canvas.drawString(label,7,40);
  canvas.setTextDatum(BR_DATUM);canvas.setTextColor(kMuted,kBg);snprintf(label,sizeof(label),"%u DX",static_cast<unsigned>(plotted));canvas.drawString(label,313,168);
  if(!plotted){canvas.setTextDatum(MC_DATUM);GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::DecoderText::FtxWaitLocators,160,145,306,&lgfx::fonts::Font2);}
}

}
void amberwaveFtxLayoutReset(){selectedView=AmberwaveFtxView::Split;}
void amberwaveFtxLayoutSetView(AmberwaveFtxView view){selectedView=view;}
void amberwaveFtxLayoutRotate(int steps){while(steps>0){selectedView=static_cast<AmberwaveFtxView>((static_cast<uint8_t>(selectedView)+1)%4);--steps;}while(steps<0){selectedView=static_cast<AmberwaveFtxView>((static_cast<uint8_t>(selectedView)+3)%4);++steps;}}
AmberwaveFtxView amberwaveFtxLayoutView(){return selectedView;}
template <typename Canvas>
void drawAmberwaveFtxLayoutImpl(Canvas& canvas,const AmberwaveFtxPresentation::Snapshot&s,uint32_t frequencyKHz){
  switch(selectedView){
    case AmberwaveFtxView::Waterfall: drawHeader(canvas,"",s,frequencyKHz);drawWaterfall(canvas,s,7,38,306,119);break;
    case AmberwaveFtxView::Log: drawHeader(canvas,GalaxyLocale::DecoderText::FtxLog,s,frequencyKHz);drawLog(canvas,s,9,37,302,8,14);break;
    case AmberwaveFtxView::Map: drawHeader(canvas,GalaxyLocale::DecoderText::FtxMap,s,frequencyKHz);drawMap(canvas,s);break;
    case AmberwaveFtxView::Split:
    default: drawHeader(canvas,GalaxyLocale::DecoderText::FtxSplit,s,frequencyKHz);drawWaterfall(canvas,s,7,38,132,119);canvas.drawFastVLine(145,38,119,kGrid);drawSplit(canvas,s,152,40,160,7,16);break;
  }
  canvas.setTextDatum(BL_DATUM);canvas.setTextColor(kMuted,kBg);canvas.setFont(&lgfx::fonts::Font0);
  GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::DecoderText::FtxFooter,8,168,250,&lgfx::fonts::Font0);
}
void drawAmberwaveFtxLayout(lgfx::LGFX_Device& canvas,const AmberwaveFtxPresentation::Snapshot&s,uint32_t frequencyKHz){
  drawAmberwaveFtxLayoutImpl(canvas,s,frequencyKHz);
}
void drawAmberwaveFtxLayout(lgfx::LGFX_Sprite& canvas,const AmberwaveFtxPresentation::Snapshot&s,uint32_t frequencyKHz){
  drawAmberwaveFtxLayoutImpl(canvas,s,frequencyKHz);
}
