#include "AmberwaveFtxFlags.h"
#include <ctype.h>
#include <string.h>
#include <LovyanGFX.hpp>
namespace {
const char* countryForCall(const char* call)
{
  if(!call || !*call) return "";
  // DXCC entities with a three-character prefix must be checked before the
  // generic two-character parser (for example 3B8, VP9, PJ2 and ZD7).
  char dxcc3[4] = {};
  for(size_t i=0; i<3 && call[i]; ++i)
    dxcc3[i] = static_cast<char>(toupper(static_cast<unsigned char>(call[i])));
  if(!strcmp(dxcc3,"3B8") || !strcmp(dxcc3,"3B9")) return "MU";
  if(!strcmp(dxcc3,"VP9")) return "BM";
  if(!strcmp(dxcc3,"PJ2")) return "CW";
  if(!strcmp(dxcc3,"PJ4")) return "BQ";
  if(!strcmp(dxcc3,"PJ5") || !strcmp(dxcc3,"PJ7")) return "SX";
  if(!strcmp(dxcc3,"VP5")) return "TC";
  if(!strcmp(dxcc3,"ZD7") || !strcmp(dxcc3,"ZD8")) return "SH";
  if(!strcmp(dxcc3,"3D2")) return "FJ"; // Fiji
  if(!strcmp(dxcc3,"3W")) return "VN";
  if(!strncmp(call,"EA8",3) || !strncmp(call,"EA9",3)) return "ES";
  if(!strncmp(call,"EA6",3)) return "ES";
  if(!strncmp(call,"KP4",3) || !strncmp(call,"KP3",3)) return "PR";
  if(!strncmp(call,"KP2",3)) return "VI";
  if(!strncmp(call,"KH6",3) || !strncmp(call,"KH7",3) || !strncmp(call,"KL7",3)) return "US";
  if(!strncmp(call,"9M2",3) || !strncmp(call,"9M4",3) ||
     !strncmp(call,"9M6",3) || !strncmp(call,"9M8",3)) return "MY";
  if(!strncmp(call,"VP2E",4)) return "AI";
  if(!strncmp(call,"VP2M",4)) return "MS";
  if(!strncmp(call,"VP2V",4)) return "VG";
  if(!strncmp(call,"VP6",3)) return "PN";
  if(!strncmp(call,"VP8",3)) return "FK";
  if(!strncmp(call,"ZL7",3) || !strncmp(call,"ZL8",3) || !strncmp(call,"ZL9",3)) return "NZ";
  if(!strncmp(call,"VK9C",4)) return "CC";
  if(!strncmp(call,"VK9N",4)) return "NF";
  if(!strncmp(call,"VK9W",4) || !strncmp(call,"VK9X",4)) return "CX";
  if(!strncmp(call,"YB",2) || !strncmp(call,"YC",2) || !strncmp(call,"YD",2) ||
     !strncmp(call,"YE",2) || !strncmp(call,"YF",2) || !strncmp(call,"YG",2) ||
     !strncmp(call,"YH",2)) return "ID";
  char prefix[4] = {};
  size_t n = 0;
  while(call[n] && !isdigit(static_cast<unsigned char>(call[n])) && n < 3) {
    prefix[n] = static_cast<char>(toupper(static_cast<unsigned char>(call[n])));
    ++n;
  }
  if(!n && isdigit(static_cast<unsigned char>(call[0]))) {
    prefix[0] = call[0];
    prefix[1] = call[1] ? static_cast<char>(toupper(static_cast<unsigned char>(call[1]))) : 0;
  }
  // Common amateur-radio prefixes. Unknown/ambiguous calls deliberately have no flag.
  if(!strcmp(prefix,"DL") || !strcmp(prefix,"DA") || !strcmp(prefix,"DB") ||
     !strcmp(prefix,"DC") || !strcmp(prefix,"DD") || !strcmp(prefix,"DF") ||
     !strcmp(prefix,"DG") || !strcmp(prefix,"DH") || !strcmp(prefix,"DJ") ||
     !strcmp(prefix,"DK") || !strcmp(prefix,"DM") || !strcmp(prefix,"DO") ||
     !strcmp(prefix,"DP") || !strcmp(prefix,"DQ") || !strcmp(prefix,"DR")) return "DE";
  if(!strcmp(prefix,"G") || !strcmp(prefix,"M") || !strcmp(prefix,"GM") ||
     !strcmp(prefix,"GW") || !strcmp(prefix,"GI") || !strcmp(prefix,"2E") ||
     !strcmp(prefix,"2I") || !strcmp(prefix,"2M") || !strcmp(prefix,"2W")) return "GB";
  if(!strcmp(prefix,"F") || !strcmp(prefix,"TM") || !strcmp(prefix,"TO")) return "FR";
  if(!strcmp(prefix,"I") || !strcmp(prefix,"IK") || !strcmp(prefix,"IZ")) return "IT";
  if(!strcmp(prefix,"EA") || !strcmp(prefix,"EB") || !strcmp(prefix,"EC") ||
     !strcmp(prefix,"ED") || !strcmp(prefix,"EE") || !strcmp(prefix,"EF") ||
     !strcmp(prefix,"EG") || !strcmp(prefix,"EH")) return "ES";
  if(!strcmp(prefix,"CT") || !strcmp(prefix,"CS")) return "PT";
  if(!strcmp(prefix,"ON")) return "BE";
  if(!strcmp(prefix,"PA") || !strcmp(prefix,"PB") || !strcmp(prefix,"PC") ||
     !strcmp(prefix,"PD") || !strcmp(prefix,"PE") || !strcmp(prefix,"PF") ||
     !strcmp(prefix,"PG") || !strcmp(prefix,"PH") || !strcmp(prefix,"PI")) return "NL";
  if(!strcmp(prefix,"HB") || !strcmp(prefix,"HE")) return "CH";
  if(!strcmp(prefix,"OE")) return "AT";
  if(!strcmp(prefix,"OK") || !strcmp(prefix,"OL")) return "CZ";
  if(!strcmp(prefix,"OM")) return "SK";
  if(!strcmp(prefix,"SP") || !strcmp(prefix,"SQ") || !strcmp(prefix,"SR")) return "PL";
  if(!strcmp(prefix,"SM") || !strcmp(prefix,"SA") || !strcmp(prefix,"SB") ||
     !strcmp(prefix,"SC") || !strcmp(prefix,"SD") || !strcmp(prefix,"SE") ||
     !strcmp(prefix,"SF") || !strcmp(prefix,"SG") || !strcmp(prefix,"SH") ||
     !strcmp(prefix,"SI") || !strcmp(prefix,"SJ") || !strcmp(prefix,"SK") ||
     !strcmp(prefix,"SL") || !strcmp(prefix,"7S") || !strcmp(prefix,"8S")) return "SE";
  if(!strcmp(prefix,"OZ")) return "DK";
  if(!strcmp(prefix,"LA") || !strcmp(prefix,"LB") || !strcmp(prefix,"LC") ||
     !strcmp(prefix,"LD") || !strcmp(prefix,"LE") || !strcmp(prefix,"LF") ||
     !strcmp(prefix,"LG") || !strcmp(prefix,"LH") || !strcmp(prefix,"LI") ||
     !strcmp(prefix,"LJ") || !strcmp(prefix,"LK") || !strcmp(prefix,"LL") ||
     !strcmp(prefix,"LM") || !strcmp(prefix,"LN")) return "NO";
  if(!strcmp(prefix,"OH") || !strcmp(prefix,"OF") || !strcmp(prefix,"OG")) return "FI";
  if(!strcmp(prefix,"K") || !strcmp(prefix,"W") || !strcmp(prefix,"N") ||
     (prefix[0]=='A' && prefix[1]>='A' && prefix[1]<='L')) return "US";
  if(!strcmp(prefix,"VE") || !strcmp(prefix,"VA") || !strcmp(prefix,"VO") ||
     !strcmp(prefix,"VY")) return "CA";
  if(!strcmp(prefix,"VK")) return "AU";
  if(!strcmp(prefix,"JA") || !strcmp(prefix,"JE") || !strcmp(prefix,"JF") ||
     !strcmp(prefix,"JG") || !strcmp(prefix,"JH") || !strcmp(prefix,"JI") ||
     !strcmp(prefix,"JJ") || !strcmp(prefix,"JK") || !strcmp(prefix,"JL") ||
     !strcmp(prefix,"JM") || !strcmp(prefix,"JN") || !strcmp(prefix,"JO") ||
     !strcmp(prefix,"JP") || !strcmp(prefix,"JQ") || !strcmp(prefix,"JR")) return "JP";
  if(!strcmp(prefix,"ZL")) return "NZ";
  if(!strcmp(prefix,"PY") || !strcmp(prefix,"PP") || !strcmp(prefix,"PQ") ||
     !strcmp(prefix,"PR") || !strcmp(prefix,"PS") || !strcmp(prefix,"PT") ||
     !strcmp(prefix,"PU") || !strcmp(prefix,"PV") || !strcmp(prefix,"PW") ||
     !strcmp(prefix,"PX")) return "BR";
  if(!strcmp(prefix,"LU") || !strcmp(prefix,"LO") || !strcmp(prefix,"LP") ||
     !strcmp(prefix,"LQ") || !strcmp(prefix,"LR") || !strcmp(prefix,"LS") ||
     !strcmp(prefix,"LT") || !strcmp(prefix,"LW")) return "AR";
  if(!strcmp(prefix,"XE") || !strcmp(prefix,"XF") || !strcmp(prefix,"4A") ||
     !strcmp(prefix,"4B") || !strcmp(prefix,"4C")) return "MX";
  if(!strcmp(prefix,"HL") || !strcmp(prefix,"DS") || !strcmp(prefix,"DT")) return "KR";
  if(!strcmp(prefix,"BY") || !strcmp(prefix,"BA") || !strcmp(prefix,"BD") ||
     !strcmp(prefix,"BG") || !strcmp(prefix,"BH") || !strcmp(prefix,"BI") ||
     !strcmp(prefix,"BJ") || !strcmp(prefix,"BL") || !strcmp(prefix,"BT") ||
     !strcmp(prefix,"BU") || !strcmp(prefix,"BV") || !strcmp(prefix,"BW") ||
     !strcmp(prefix,"BX") || !strcmp(prefix,"BZ")) return "CN";
  // Common additional DXCC prefixes. If a country has no dedicated
  // flag drawing below, drawFlag() displays its two-letter ISO code instead.
  if(!strcmp(prefix,"LZ")) return "BG"; // Bulgaria
  if(!strcmp(prefix,"R") || !strcmp(prefix,"RA") || !strcmp(prefix,"RC") ||
     !strcmp(prefix,"RD") || !strcmp(prefix,"RE") || !strcmp(prefix,"RF") ||
     !strcmp(prefix,"RG") || !strcmp(prefix,"RH") || !strcmp(prefix,"RI") ||
     !strcmp(prefix,"RJ") || !strcmp(prefix,"RK") || !strcmp(prefix,"RL") ||
     !strcmp(prefix,"RM") || !strcmp(prefix,"RN") || !strcmp(prefix,"RO") ||
     !strcmp(prefix,"RP") || !strcmp(prefix,"RQ") || !strcmp(prefix,"RR") ||
     !strcmp(prefix,"RT") || !strcmp(prefix,"RU") || !strcmp(prefix,"RV") ||
     !strcmp(prefix,"RW") || !strcmp(prefix,"RX") || !strcmp(prefix,"RY") ||
     !strcmp(prefix,"RZ")) return "RU"; // Russia
  if(!strcmp(prefix,"UR") || !strcmp(prefix,"US") || !strcmp(prefix,"UT") ||
     !strcmp(prefix,"UU") || !strcmp(prefix,"UV") || !strcmp(prefix,"UW") ||
     !strcmp(prefix,"UX") || !strcmp(prefix,"UY") || !strcmp(prefix,"UZ")) return "UA"; // Ukraine
  if(!strcmp(prefix,"YO") || !strcmp(prefix,"YP") || !strcmp(prefix,"YQ") ||
     !strcmp(prefix,"YR")) return "RO"; // Romania
  if(!strcmp(prefix,"HA") || !strcmp(prefix,"HG")) return "HU"; // Hungary
  if(!strcmp(prefix,"YU") || !strcmp(prefix,"YT")) return "RS"; // Serbia
  if(!strcmp(prefix,"9A")) return "HR"; // Croatia
  if(!strcmp(prefix,"S5")) return "SI"; // Slovenia
  if(!strcmp(prefix,"4O")) return "ME"; // Montenegro
  if(!strcmp(prefix,"ER")) return "MD"; // Moldova
  if(!strcmp(prefix,"ES")) return "EE"; // Estonia
  if(!strcmp(prefix,"YL")) return "LV"; // Latvia
  if(!strcmp(prefix,"LY")) return "LT"; // Lithuania
  if(!strcmp(prefix,"EW")) return "BY"; // Belarus
  if(!strcmp(prefix,"4X") || !strcmp(prefix,"4Z")) return "IL"; // Israel
  if(!strcmp(prefix,"SV") || !strcmp(prefix,"SX") || !strcmp(prefix,"J4")) return "GR"; // Greece
  if(!strcmp(prefix,"9H")) return "MT"; // Malta
  if(!strcmp(prefix,"9M") || !strcmp(prefix,"9W")) return "MY"; // Malaysia
  if(!strcmp(prefix,"VU") || !strcmp(prefix,"AT")) return "IN"; // India
  if(!strcmp(prefix,"4S")) return "LK"; // Sri Lanka
  if(!strcmp(prefix,"9V")) return "SG"; // Singapore
  if(!strcmp(prefix,"HS") || !strcmp(prefix,"E2")) return "TH"; // Thailand
  if(!strcmp(prefix,"BV") || !strcmp(prefix,"BM") || !strcmp(prefix,"BN")) return "TW"; // Taiwan
  if(!strcmp(prefix,"DU") || !strcmp(prefix,"DV") || !strcmp(prefix,"DW") ||
     !strcmp(prefix,"DX") || !strcmp(prefix,"DY") || !strcmp(prefix,"DZ")) return "PH"; // Philippines
  if(!strcmp(prefix,"A4")) return "OM"; // Oman
  if(!strcmp(prefix,"A6")) return "AE"; // UAE
  if(!strcmp(prefix,"A7")) return "QA"; // Qatar
  if(!strcmp(prefix,"A9")) return "BH"; // Bahrain
  if(!strcmp(prefix,"HZ")) return "SA"; // Saudi Arabia
  if(!strcmp(prefix,"5B")) return "CY"; // Cyprus
  if(!strcmp(prefix,"Z3")) return "MK"; // North Macedonia
  if(!strcmp(prefix,"TA") || !strcmp(prefix,"TB") || !strcmp(prefix,"TC")) return "TR"; // Turkey
  if(!strcmp(prefix,"CN")) return "MA"; // Morocco
  if(!strcmp(prefix,"9G")) return "GH"; // Ghana
  if(!strcmp(prefix,"5Z")) return "KE"; // Kenya
  if(!strcmp(prefix,"ZS") || !strcmp(prefix,"ZT") || !strcmp(prefix,"ZU")) return "ZA"; // South Africa
  if(!strcmp(prefix,"D4")) return "CV"; // Cape Verde
  if(!strcmp(prefix,"C5")) return "GM"; // Gambia
  if(!strcmp(prefix,"5A")) return "LY"; // Libya
  if(!strcmp(prefix,"3V")) return "TN"; // Tunisia
  if(!strcmp(prefix,"7X")) return "DZ"; // Algeria
  if(!strcmp(prefix,"7Q")) return "MW"; // Malawi
  if(!strcmp(prefix,"9J")) return "ZM"; // Zambia
  if(!strcmp(prefix,"5H")) return "TZ"; // Tanzania
  if(!strcmp(prefix,"JY")) return "JO"; // Jordan
  if(!strcmp(prefix,"YK")) return "SY"; // Syria
  if(!strcmp(prefix,"EP") || !strcmp(prefix,"EQ")) return "IR"; // Iran
  if(!strcmp(prefix,"AP")) return "PK"; // Pakistan
  if(!strcmp(prefix,"9K")) return "KW"; // Kuwait
  if(!strcmp(prefix,"9L")) return "SL"; // Sierra Leone
  if(!strcmp(prefix,"7P")) return "LS"; // Lesotho
  if(!strcmp(prefix,"YV") || !strcmp(prefix,"YY")) return "VE"; // Venezuela
  if(!strcmp(prefix,"HC") || !strcmp(prefix,"HD")) return "EC"; // Ecuador
  if(!strcmp(prefix,"OA")) return "PE"; // Peru
  if(!strcmp(prefix,"CP")) return "BO"; // Bolivia
  if(!strcmp(prefix,"CE")) return "CL"; // Chile
  if(!strcmp(prefix,"CX")) return "UY"; // Uruguay
  if(!strcmp(prefix,"HK")) return "CO"; // Colombia
  if(!strcmp(prefix,"TI") || !strcmp(prefix,"TE")) return "CR"; // Costa Rica
  if(!strcmp(prefix,"HP")) return "PA"; // Panama
  if(!strcmp(prefix,"TG")) return "GT"; // Guatemala
  if(!strcmp(prefix,"YS")) return "SV"; // El Salvador
  if(!strcmp(prefix,"HR")) return "HN"; // Honduras
  if(!strcmp(prefix,"YN")) return "NI"; // Nicaragua
  if(!strcmp(prefix,"ZP")) return "PY"; // Paraguay
  if(!strcmp(prefix,"AX")) return "AU"; // Australia
  if(!strcmp(prefix,"FK")) return "NC"; // New Caledonia
  if(!strcmp(prefix,"FO")) return "PF"; // French Polynesia
  if(!strcmp(prefix,"V6")) return "FM"; // Micronesia
  if(!strcmp(prefix,"T8")) return "PW"; // Palau
  if(!strcmp(prefix,"YJ")) return "VU"; // Vanuatu
  if(!strcmp(prefix,"P2")) return "PG"; // Papua New Guinea
  if(!strcmp(prefix,"A3")) return "TO"; // Tonga
  if(!strcmp(prefix,"5W")) return "WS"; // Samoa
  if(!strcmp(prefix,"ZK")) return "CK"; // Cook Islands
  if(!strcmp(prefix,"V8")) return "BN"; // Brunei
  if(!strcmp(prefix,"P4")) return "AW"; // Aruba
  if(!strcmp(prefix,"V3")) return "BZ"; // Belize
  if(!strcmp(prefix,"C6")) return "BS"; // Bahamas
  if(!strcmp(prefix,"ZF")) return "KY"; // Cayman Islands
  if(!strcmp(prefix,"6Y")) return "JM"; // Jamaica
  if(!strcmp(prefix,"HI")) return "DO"; // Dominican Republic
  if(!strcmp(prefix,"CO") || !strcmp(prefix,"CM")) return "CU"; // Cuba
  if(!strcmp(prefix,"8P")) return "BB"; // Barbados
  if(!strcmp(prefix,"8R")) return "GY"; // Guyana
  if(!strcmp(prefix,"PZ")) return "SR"; // Suriname
  if(!strcmp(prefix,"YI")) return "IQ"; // Iraq
  if(!strcmp(prefix,"XU")) return "KH"; // Cambodia
  if(!strcmp(prefix,"XW")) return "LA"; // Laos
  if(!strcmp(prefix,"A5")) return "BT"; // Bhutan
  if(!strcmp(prefix,"S2")) return "BD"; // Bangladesh
  if(!strcmp(prefix,"9N")) return "NP"; // Nepal
  if(!strcmp(prefix,"5T")) return "MR"; // Mauritania
  if(!strcmp(prefix,"5U")) return "NE"; // Niger
  if(!strcmp(prefix,"5V")) return "TG"; // Togo
  if(!strcmp(prefix,"TR")) return "GA"; // Gabon
  if(!strcmp(prefix,"TU")) return "CI"; // Cote d'Ivoire
  if(!strcmp(prefix,"TY")) return "BJ"; // Benin
  if(!strcmp(prefix,"TZ")) return "ML"; // Mali
  if(!strcmp(prefix,"XT")) return "BF"; // Burkina Faso
  if(!strcmp(prefix,"3X")) return "GN"; // Guinea
  if(!strcmp(prefix,"9U")) return "BI"; // Burundi
  if(!strcmp(prefix,"9X")) return "RW"; // Rwanda
  if(!strcmp(prefix,"ET")) return "ET"; // Ethiopia
  if(!strcmp(prefix,"ST")) return "SD"; // Sudan
  if(!strcmp(prefix,"SU")) return "EG"; // Egypt
  if(!strcmp(prefix,"5R")) return "MG"; // Madagascar
  if(!strcmp(prefix,"V5")) return "NA"; // Namibia
  if(!strcmp(prefix,"A2")) return "BW"; // Botswana
  if(!strcmp(prefix,"C9")) return "MZ"; // Mozambique
  if(!strcmp(prefix,"D2")) return "AO"; // Angola
  if(!strcmp(prefix,"D6")) return "KM"; // Comoros
  if(!strcmp(prefix,"EL")) return "LR"; // Liberia
  if(!strcmp(prefix,"J5")) return "GW"; // Guinea-Bissau
  if(!strcmp(prefix,"J2")) return "DJ"; // Djibouti
  if(!strcmp(prefix,"S9")) return "ST"; // Sao Tome and Principe
  if(!strcmp(prefix,"TL")) return "CF"; // Central African Republic
  if(!strcmp(prefix,"TN")) return "CG"; // Republic of the Congo
  if(!strcmp(prefix,"TT")) return "TD"; // Chad
  if(!strcmp(prefix,"5X")) return "UG"; // Uganda
  if(!strcmp(prefix,"9Y")) return "TT"; // Trinidad and Tobago
  if(!strcmp(prefix,"VP9")) return "BM"; // Bermuda
  if(!strcmp(prefix,"V2")) return "AG"; // Antigua and Barbuda
  if(!strcmp(prefix,"J3")) return "GD"; // Grenada
  if(!strcmp(prefix,"J6")) return "LC"; // Saint Lucia
  if(!strcmp(prefix,"J7")) return "DM"; // Dominica
  if(!strcmp(prefix,"J8")) return "VC"; // Saint Vincent
  if(!strcmp(prefix,"PJ2")) return "CW"; // Curacao
  if(!strcmp(prefix,"PJ4")) return "BQ"; // Bonaire
  if(!strcmp(prefix,"PJ5") || !strcmp(prefix,"PJ7")) return "SX"; // Sint Maarten
  if(!strcmp(prefix,"VP5")) return "TC"; // Turks and Caicos
  if(!strcmp(prefix,"FG")) return "GP"; // Guadeloupe
  if(!strcmp(prefix,"FM")) return "MQ"; // Martinique
  if(!strcmp(prefix,"FY")) return "GF"; // French Guiana
  if(!strcmp(prefix,"3B8") || !strcmp(prefix,"3B9")) return "MU"; // Mauritius
  if(!strcmp(prefix,"ZB")) return "GI"; // Gibraltar
  if(!strcmp(prefix,"ZD7") || !strcmp(prefix,"ZD8")) return "SH"; // Saint Helena / Ascension
  // Additional frequently heard DXCC prefixes and territories.
  if(!strcmp(prefix,"EA8") || !strcmp(prefix,"EA9")) return "ES"; // Canary Islands / Ceuta-Melilla
  if(!strcmp(prefix,"EA6")) return "ES"; // Balearic Islands
  if(!strcmp(prefix,"KP4") || !strcmp(prefix,"KP3")) return "PR"; // Puerto Rico
  if(!strcmp(prefix,"KP2")) return "VI"; // US Virgin Islands
  if(!strcmp(prefix,"KH6") || !strcmp(prefix,"KH7")) return "US"; // Hawaii
  if(!strcmp(prefix,"KL7")) return "US"; // Alaska
  if(!strcmp(prefix,"V7")) return "MH"; // Marshall Islands
  if(!strcmp(prefix,"V4")) return "KN"; // Saint Kitts and Nevis
  if(!strcmp(prefix,"VP2E")) return "AI"; // Anguilla
  if(!strcmp(prefix,"VP2M")) return "MS"; // Montserrat
  if(!strcmp(prefix,"VP2V")) return "VG"; // British Virgin Islands
  if(!strcmp(prefix,"VP8")) return "FK"; // Falkland Islands
  if(!strcmp(prefix,"VP6")) return "PN"; // Pitcairn Islands
  if(!strcmp(prefix,"ZL7")) return "NZ"; // Chatham Islands
  if(!strcmp(prefix,"ZL8") || !strcmp(prefix,"ZL9")) return "NZ"; // Kermadec / Subantarctic Islands
  if(!strcmp(prefix,"3D2")) return "FJ"; // Fiji
  if(!strcmp(prefix,"3W")) return "VN"; // Vietnam
  if(!strcmp(prefix,"4D") || !strcmp(prefix,"4E") || !strcmp(prefix,"4F") ||
     !strcmp(prefix,"4G") || !strcmp(prefix,"4H") || !strcmp(prefix,"4I")) return "PH";
  if(!strcmp(prefix,"5N") || !strcmp(prefix,"5O")) return "NG"; // Nigeria
  if(!strcmp(prefix,"5R")) return "MG"; // Madagascar
  if(!strcmp(prefix,"9M2") || !strcmp(prefix,"9M6")) return "MY";
  if(!strcmp(prefix,"9M8")) return "MY"; // East Malaysia
  if(!strcmp(prefix,"9M4")) return "MY"; // West Malaysia islands
  if(!strcmp(prefix,"9Q")) return "CD"; // DR Congo
  if(!strcmp(prefix,"9S")) return "CD";
  if(!strcmp(prefix,"D7") || !strcmp(prefix,"D8")) return "KR";
  if(!strcmp(prefix,"E7")) return "BA"; // Bosnia and Herzegovina
  if(!strcmp(prefix,"FJ")) return "FJ"; // Fiji
  if(!strcmp(prefix,"H4")) return "SB"; // Solomon Islands
  if(!strcmp(prefix,"H6") || !strcmp(prefix,"H7")) return "NI"; // Nicaragua
  if(!strcmp(prefix,"J8")) return "VC";
  if(!strcmp(prefix,"P3")) return "CY"; // Cyprus
  if(!strcmp(prefix,"S0")) return "EH"; // Western Sahara
  if(!strcmp(prefix,"T2")) return "TV"; // Tuvalu
  if(!strcmp(prefix,"T3")) return "KI"; // Kiribati
  if(!strcmp(prefix,"T5")) return "SO"; // Somalia
  if(!strcmp(prefix,"T7")) return "SM"; // San Marino
  if(!strcmp(prefix,"T9")) return "BA"; // Bosnia and Herzegovina
  if(!strcmp(prefix,"V5")) return "NA";
  if(!strcmp(prefix,"VK9C")) return "CC"; // Cocos (Keeling) Islands
  if(!strcmp(prefix,"VK9N")) return "NF"; // Norfolk Island
  if(!strcmp(prefix,"VK9W")) return "CX"; // Christmas Island
  if(!strcmp(prefix,"VK9X")) return "CX";
  if(!strcmp(prefix,"YB") || !strcmp(prefix,"YC") || !strcmp(prefix,"YD") ||
     !strcmp(prefix,"YE") || !strcmp(prefix,"YF") || !strcmp(prefix,"YG") ||
     !strcmp(prefix,"YH")) return "ID"; // Indonesia
  if(!strcmp(prefix,"ZC4")) return "CY"; // UK Sovereign Base Areas
  return "";
}
}
const char* amberwaveCountryForCall(const char* callsign) { return countryForCall(callsign); }
void amberwaveDrawFlag(lgfx::LGFX_Device& canvas, const char* country, int x, int y)
{
  const uint16_t white=0xFFFF, black=0x0000, red=0xF800, gold=0xFEA0;
  const uint16_t blue=0x001F, navy=0x0010, green=0x07E0;
  canvas.drawRect(x, y, 22, 14, 0x7BEF);
  if(!strcmp(country,"DE")) {
    canvas.fillRect(x+1,y+1,20,4,black); canvas.fillRect(x+1,y+5,20,4,red); canvas.fillRect(x+1,y+9,20,4,gold);
  } else if(!strcmp(country,"FR")) {
    canvas.fillRect(x+1,y+1,7,12,blue); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"IT")) {
    canvas.fillRect(x+1,y+1,7,12,green); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"NL")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,blue);
  } else if(!strcmp(country,"BE")) {
    canvas.fillRect(x+1,y+1,7,12,black); canvas.fillRect(x+8,y+1,6,12,gold); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"JP")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillCircle(x+11,y+7,3,red);
  } else if(!strcmp(country,"US")) {
    for(int i=0;i<6;++i) canvas.fillRect(x+1,y+1+i*2,20,1,(i&1)?white:red);
    canvas.fillRect(x+1,y+1,9,6,navy);
  } else if(!strcmp(country,"GB")) {
    canvas.fillRect(x+1,y+1,20,12,blue);
    canvas.drawLine(x+2,y+2,x+20,y+12,white); canvas.drawLine(x+20,y+2,x+2,y+12,white);
    canvas.fillRect(x+9,y+1,4,12,white); canvas.fillRect(x+1,y+5,20,4,white);
    canvas.fillRect(x+10,y+1,2,12,red); canvas.fillRect(x+1,y+6,20,2,red);
  } else if(!strcmp(country,"ES")) {
    canvas.fillRect(x+1,y+1,20,3,red); canvas.fillRect(x+1,y+4,20,6,gold); canvas.fillRect(x+1,y+10,20,3,red);
  } else if(!strcmp(country,"CA")) {
    canvas.fillRect(x+1,y+1,5,12,red); canvas.fillRect(x+6,y+1,10,12,white); canvas.fillRect(x+16,y+1,5,12,red);
    canvas.fillTriangle(x+11,y+3,x+9,y+7,x+13,y+7,red); canvas.fillTriangle(x+11,y+6,x+9,y+10,x+13,y+10,red);
  } else if(!strcmp(country,"CH")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+9,y+3,4,8,white); canvas.fillRect(x+7,y+5,8,4,white);
  } else if(!strcmp(country,"RU")) {
    canvas.fillRect(x+1,y+1,20,4,white); canvas.fillRect(x+1,y+5,20,4,blue); canvas.fillRect(x+1,y+9,20,4,red);
  } else if(!strcmp(country,"UA")) {
    canvas.fillRect(x+1,y+1,20,6,blue); canvas.fillRect(x+1,y+7,20,6,0xFFE0);
  } else if(!strcmp(country,"BG")) {
    canvas.fillRect(x+1,y+1,20,4,white); canvas.fillRect(x+1,y+5,20,4,green); canvas.fillRect(x+1,y+9,20,4,red);
  } else if(!strcmp(country,"IE")) {
    canvas.fillRect(x+1,y+1,7,12,green); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,0xFD20);
  } else if(!strcmp(country,"LU")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,0x867D);
  } else if(!strcmp(country,"GR")) {
    canvas.fillRect(x+1,y+1,20,12,blue);
    for(int i=0;i<4;++i) canvas.fillRect(x+1,y+2+i*3,20,1,white);
    canvas.fillRect(x+1,y+1,8,7,blue); canvas.fillRect(x+4,y+1,2,7,white); canvas.fillRect(x+1,y+3,8,2,white);
  } else if(!strcmp(country,"PT")) {
    canvas.fillRect(x+1,y+1,8,12,green); canvas.fillRect(x+9,y+1,12,12,red); canvas.drawCircle(x+9,y+7,3,gold);
  } else if(!strcmp(country,"RO")) {
    canvas.fillRect(x+1,y+1,7,12,blue); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"HU")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,green);
  } else if(!strcmp(country,"RS")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,blue); canvas.fillRect(x+1,y+9,20,4,white);
  } else if(!strcmp(country,"HR")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,blue);
  } else if(!strcmp(country,"SI")) {
    canvas.fillRect(x+1,y+1,20,4,white); canvas.fillRect(x+1,y+5,20,4,blue); canvas.fillRect(x+1,y+9,20,4,red);
    canvas.fillTriangle(x+3,y+2,x+8,y+2,x+3,y+7,blue);
  } else if(!strcmp(country,"EE")) {
    canvas.fillRect(x+1,y+1,20,4,blue); canvas.fillRect(x+1,y+5,20,4,black); canvas.fillRect(x+1,y+9,20,4,white);
  } else if(!strcmp(country,"LV")) {
    canvas.fillRect(x+1,y+1,20,5,0x8000); canvas.fillRect(x+1,y+6,20,2,white); canvas.fillRect(x+1,y+8,20,5,0x8000);
  } else if(!strcmp(country,"LT")) {
    canvas.fillRect(x+1,y+1,20,4,0xFFE0); canvas.fillRect(x+1,y+5,20,4,green); canvas.fillRect(x+1,y+9,20,4,red);
  } else if(!strcmp(country,"BY")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,8,green); canvas.fillRect(x+1,y+1,4,12,white);
  } else if(!strcmp(country,"IL")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillRect(x+1,y+3,20,2,blue); canvas.fillRect(x+1,y+9,20,2,blue);
    canvas.drawLine(x+9,y+5,x+13,y+9,blue); canvas.drawLine(x+13,y+5,x+9,y+9,blue);
  } else if(!strcmp(country,"TR")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillCircle(x+9,y+7,4,white); canvas.fillCircle(x+11,y+6,3,red); canvas.fillCircle(x+15,y+7,1,white);
  } else if(!strcmp(country,"IN")) {
    canvas.fillRect(x+1,y+1,20,4,0xFD20); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,green); canvas.drawCircle(x+11,y+7,2,blue);
  } else if(!strcmp(country,"BR")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillTriangle(x+11,y+2,x+20,y+7,x+11,y+12,0xFFE0); canvas.fillTriangle(x+11,y+2,x+2,y+7,x+11,y+12,0xFFE0); canvas.fillCircle(x+11,y+7,3,blue);
  } else if(!strcmp(country,"AR")) {
    canvas.fillRect(x+1,y+1,20,4,0x7DFF); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,0x7DFF); canvas.fillCircle(x+11,y+7,2,gold);
  } else if(!strcmp(country,"CO")) {
    canvas.fillRect(x+1,y+1,20,6,0xFFE0); canvas.fillRect(x+1,y+7,20,3,blue); canvas.fillRect(x+1,y+10,20,3,red);
  } else if(!strcmp(country,"CL")) {
    canvas.fillRect(x+1,y+1,20,6,white); canvas.fillRect(x+1,y+7,20,6,red); canvas.fillRect(x+1,y+1,7,6,blue); canvas.drawCircle(x+4,y+4,1,white);
  } else if(!strcmp(country,"PE")) {
    canvas.fillRect(x+1,y+1,7,12,red); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"ID")) {
    canvas.fillRect(x+1,y+1,20,6,red); canvas.fillRect(x+1,y+7,20,6,white);
  } else if(!strcmp(country,"TH")) {
    canvas.fillRect(x+1,y+1,20,2,red); canvas.fillRect(x+1,y+3,20,2,white); canvas.fillRect(x+1,y+5,20,4,blue); canvas.fillRect(x+1,y+9,20,2,white); canvas.fillRect(x+1,y+11,20,2,red);
  } else if(!strcmp(country,"SG")) {
    canvas.fillRect(x+1,y+1,20,6,red); canvas.fillRect(x+1,y+7,20,6,white); canvas.fillCircle(x+6,y+4,2,white); canvas.fillCircle(x+7,y+4,2,red);
  } else if(!strcmp(country,"PK")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillRect(x+1,y+1,5,12,white); canvas.fillCircle(x+14,y+7,4,white); canvas.fillCircle(x+16,y+6,4,green);
  } else if(!strcmp(country,"BD")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillCircle(x+11,y+7,4,red);
  } else if(!strcmp(country,"PH")) {
    canvas.fillRect(x+1,y+1,20,6,blue); canvas.fillRect(x+1,y+7,20,6,red); canvas.fillTriangle(x+1,y+1,x+11,y+7,x+1,y+13,white); canvas.fillCircle(x+4,y+7,1,gold);
  } else if(!strcmp(country,"MY")) {
    canvas.fillRect(x+1,y+1,20,12,white); for(int i=0;i<6;++i) canvas.fillRect(x+1,y+1+i*2,20,1,red); canvas.fillRect(x+1,y+1,9,6,blue); canvas.fillCircle(x+5,y+4,2,gold);
  } else if(!strcmp(country,"ZA")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+7,20,6,red); canvas.fillTriangle(x+1,y+1,x+12,y+7,x+1,y+13,green); canvas.fillTriangle(x+1,y+2,x+10,y+7,x+1,y+12,white);
  } else if(!strcmp(country,"NZ") || !strcmp(country,"AU")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.drawLine(x+9,y+1,x+1,y+7,red); canvas.fillRect(x+4,y+1,2,6,white); canvas.fillRect(x+1,y+3,8,2,white); canvas.fillCircle(x+16,y+5,1,white); canvas.fillCircle(x+13,y+10,1,white); canvas.fillCircle(x+19,y+10,1,white);
  } else if(!strcmp(country,"CN")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillCircle(x+5,y+4,2,0xFFE0); canvas.fillCircle(x+10,y+3,1,0xFFE0); canvas.fillCircle(x+13,y+6,1,0xFFE0); canvas.fillCircle(x+10,y+10,1,0xFFE0);
  } else if(!strcmp(country,"TW")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+1,y+1,9,7,blue); canvas.fillCircle(x+5,y+4,2,white);
  } else if(!strcmp(country,"KR")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillCircle(x+11,y+7,3,red); canvas.fillCircle(x+11,y+8,2,blue);
    canvas.drawLine(x+3,y+3,x+6,y+5,black); canvas.drawLine(x+3,y+5,x+6,y+3,black); canvas.drawLine(x+16,y+9,x+19,y+11,black);
  } else if(!strcmp(country,"SA")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.drawLine(x+5,y+9,x+17,y+9,white); canvas.drawLine(x+7,y+11,x+17,y+11,white);
  } else if(!strcmp(country,"EG")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,black); canvas.fillRect(x+10,y+6,3,2,gold);
  } else if(!strcmp(country,"AE")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,black); canvas.fillRect(x+1,y+1,5,12,red);
  } else if(!strcmp(country,"IR")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,red);
  } else if(!strcmp(country,"MA")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.drawLine(x+8,y+4,x+14,y+10,green); canvas.drawLine(x+14,y+4,x+8,y+10,green); canvas.drawLine(x+8,y+4,x+14,y+4,green);
  } else if(!strcmp(country,"NG")) {
    canvas.fillRect(x+1,y+1,7,12,green); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,green);
  } else if(!strcmp(country,"KE")) {
    canvas.fillRect(x+1,y+1,20,3,black); canvas.fillRect(x+1,y+4,20,2,white); canvas.fillRect(x+1,y+6,20,3,red); canvas.fillRect(x+1,y+9,20,2,white); canvas.fillRect(x+1,y+11,20,2,green);
  } else if(!strcmp(country,"GH")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,0xFFE0); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillCircle(x+11,y+7,1,black);
  } else if(!strcmp(country,"DZ")) {
    canvas.fillRect(x+1,y+1,10,12,green); canvas.fillRect(x+11,y+1,10,12,white); canvas.fillCircle(x+10,y+7,3,red); canvas.fillCircle(x+12,y+6,3,white);
  } else if(!strcmp(country,"TN")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillCircle(x+11,y+7,4,white); canvas.fillCircle(x+10,y+7,2,red); canvas.fillCircle(x+13,y+7,1,red);
  } else if(!strcmp(country,"JO")) {
    canvas.fillRect(x+1,y+1,20,4,black); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillTriangle(x+1,y+1,x+9,y+7,x+1,y+13,red);
  } else if(!strcmp(country,"IQ")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,black); canvas.fillRect(x+7,y+6,8,2,green);
  } else if(!strcmp(country,"BA")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillTriangle(x+9,y+1,x+20,y+1,x+20,y+13,0xFFE0);
  } else if(!strcmp(country,"FJ")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.drawLine(x+9,y+1,x+1,y+7,red); canvas.fillRect(x+4,y+1,2,6,white);
  } else if(!strcmp(country,"VN")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillCircle(x+11,y+7,3,0xFFE0);
  } else if(!strcmp(country,"SM")) {
    canvas.fillRect(x+1,y+1,20,6,white); canvas.fillRect(x+1,y+7,20,6,0xD69A);
  } else if(!strcmp(country,"AT")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,red);
  } else if(!strcmp(country,"PL")) {
    canvas.fillRect(x+1,y+1,20,6,white); canvas.fillRect(x+1,y+7,20,6,red);
  } else if(!strcmp(country,"DK")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+6,y+1,2,12,white); canvas.fillRect(x+1,y+6,20,2,white);
  } else if(!strcmp(country,"NO")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+6,y+1,4,12,white); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+7,y+1,2,12,blue); canvas.fillRect(x+1,y+6,20,2,blue);
  } else if(!strcmp(country,"FI")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillRect(x+6,y+1,3,12,blue); canvas.fillRect(x+1,y+6,20,3,blue);
  } else if(!strcmp(country,"SE")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+6,y+1,2,12,0xFFE0); canvas.fillRect(x+1,y+6,20,2,0xFFE0);
  } else if(!strcmp(country,"CZ")) {
    canvas.fillRect(x+1,y+1,20,6,white); canvas.fillRect(x+1,y+7,20,6,red); canvas.fillTriangle(x+1,y+1,x+12,y+7,x+1,y+13,blue);
  } else if(!strcmp(country,"SK")) {
    canvas.fillRect(x+1,y+1,20,4,white); canvas.fillRect(x+1,y+5,20,4,blue); canvas.fillRect(x+1,y+9,20,4,red); canvas.fillRect(x+4,y+4,4,6,red); canvas.drawRect(x+4,y+4,4,6,white);
  } else if(!strcmp(country,"IS")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+6,y+1,4,12,white); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+7,y+1,2,12,red); canvas.fillRect(x+1,y+6,20,2,red);
  } else if(!strcmp(country,"CY")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillCircle(x+11,y+7,3,0xDDA0); canvas.drawLine(x+8,y+9,x+14,y+5,green);
  } else if(!strcmp(country,"MT")) {
    canvas.fillRect(x+1,y+1,10,12,white); canvas.fillRect(x+11,y+1,10,12,red); canvas.drawRect(x+3,y+3,3,3,0x7BEF);
  } else if(!strcmp(country,"GE")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillRect(x+10,y+1,2,12,red); canvas.fillRect(x+1,y+6,20,2,red); canvas.fillRect(x+4,y+3,1,3,red); canvas.fillRect(x+16,y+8,1,3,red);
  } else if(!strcmp(country,"AM")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,blue); canvas.fillRect(x+1,y+9,20,4,0xFD20);
  } else if(!strcmp(country,"AZ")) {
    canvas.fillRect(x+1,y+1,20,4,blue); canvas.fillRect(x+1,y+5,20,4,red); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillCircle(x+11,y+7,2,white);
  } else if(!strcmp(country,"KZ")) {
    canvas.fillRect(x+1,y+1,20,12,0x5DFF); canvas.fillCircle(x+11,y+6,2,0xFFE0); canvas.drawLine(x+11,y+2,x+11,y+11,0xFFE0);
  } else if(!strcmp(country,"UZ")) {
    canvas.fillRect(x+1,y+1,20,4,blue); canvas.fillRect(x+1,y+5,20,1,red); canvas.fillRect(x+1,y+6,20,3,white); canvas.fillRect(x+1,y+9,20,1,red); canvas.fillRect(x+1,y+10,20,3,green);
  } else if(!strcmp(country,"LK")) {
    canvas.fillRect(x+1,y+1,20,12,0xFFE0); canvas.fillRect(x+3,y+2,16,10,0xA800); canvas.fillRect(x+1,y+1,3,12,green);
  } else if(!strcmp(country,"MM")) {
    canvas.fillRect(x+1,y+1,20,4,0xFFE0); canvas.fillRect(x+1,y+5,20,4,green); canvas.fillRect(x+1,y+9,20,4,red); canvas.fillCircle(x+11,y+7,2,white);
  } else if(!strcmp(country,"KH")) {
    canvas.fillRect(x+1,y+1,20,3,blue); canvas.fillRect(x+1,y+4,20,6,red); canvas.fillRect(x+1,y+10,20,3,blue); canvas.fillRect(x+8,y+5,6,4,white);
  } else if(!strcmp(country,"LA")) {
    canvas.fillRect(x+1,y+1,20,3,red); canvas.fillRect(x+1,y+4,20,6,blue); canvas.fillRect(x+1,y+10,20,3,red); canvas.fillCircle(x+11,y+7,3,white);
  } else if(!strcmp(country,"NP")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillTriangle(x+3,y+2,x+16,y+8,x+3,y+8,red); canvas.fillTriangle(x+3,y+6,x+16,y+12,x+3,y+12,red); canvas.fillCircle(x+6,y+5,1,white);
  } else if(!strcmp(country,"BT")) {
    canvas.fillRect(x+1,y+1,20,12,0xFD20); canvas.fillTriangle(x+1,y+1,x+21,y+1,x+1,y+13,0xFFE0); canvas.drawCircle(x+13,y+7,2,white);
  } else if(!strcmp(country,"BN")) {
    canvas.fillRect(x+1,y+1,20,12,0xFFE0); canvas.drawLine(x+2,y+2,x+20,y+12,white); canvas.drawLine(x+2,y+4,x+18,y+13,black); canvas.fillRect(x+10,y+5,5,4,red);
  } else if(!strcmp(country,"PG")) {
    canvas.fillRect(x+1,y+1,20,12,black); canvas.fillTriangle(x+1,y+1,x+21,y+1,x+21,y+13,red); canvas.fillCircle(x+6,y+4,1,white); canvas.fillCircle(x+10,y+8,1,white); canvas.fillCircle(x+5,y+10,1,white);
  } else if(!strcmp(country,"SB")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillTriangle(x+1,y+1,x+21,y+1,x+1,y+13,green); canvas.drawLine(x+1,y+1,x+21,y+13,0xFFE0); canvas.fillCircle(x+5,y+4,1,white); canvas.fillCircle(x+9,y+3,1,white);
  } else if(!strcmp(country,"VU")) {
    canvas.fillRect(x+1,y+1,20,6,red); canvas.fillRect(x+1,y+7,20,6,green); canvas.fillTriangle(x+1,y+1,x+10,y+7,x+1,y+13,black); canvas.fillRect(x+1,y+6,20,2,0xFFE0);
  } else if(!strcmp(country,"WS")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+1,y+1,9,6,blue); canvas.fillCircle(x+4,y+3,1,white); canvas.fillCircle(x+7,y+5,1,white);
  } else if(!strcmp(country,"TO")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+4,y+4,8,6,white); canvas.fillRect(x+7,y+4,2,6,red); canvas.fillRect(x+4,y+6,8,2,red);
  } else if(!strcmp(country,"TV")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.fillCircle(x+15,y+4,1,white); canvas.fillCircle(x+18,y+8,1,white);
  } else if(!strcmp(country,"KI")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+1,20,4,red); canvas.drawLine(x+1,y+7,x+21,y+7,white); canvas.drawLine(x+1,y+10,x+21,y+10,white); canvas.fillCircle(x+16,y+4,2,0xFFE0);
  } else if(!strcmp(country,"MH")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillTriangle(x+1,y+13,x+21,y+1,x+21,y+13,0xFD20); canvas.fillTriangle(x+1,y+13,x+17,y+1,x+21,y+1,white);
  } else if(!strcmp(country,"PW")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillCircle(x+12,y+7,4,0xFFE0);
  } else if(!strcmp(country,"AO")) {
    canvas.fillRect(x+1,y+1,20,6,red); canvas.fillRect(x+1,y+7,20,6,black); canvas.fillCircle(x+11,y+7,2,0xFFE0);
  } else if(!strcmp(country,"MZ")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,black); canvas.fillRect(x+1,y+9,20,4,0xFFE0); canvas.fillRect(x+1,y+1,4,12,red);
  } else if(!strcmp(country,"NA")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillTriangle(x+1,y+1,x+21,y+1,x+1,y+13,green); canvas.drawLine(x+1,y+1,x+21,y+13,red);
  } else if(!strcmp(country,"BW")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillRect(x+1,y+5,20,4,black); canvas.fillRect(x+1,y+4,20,1,white); canvas.fillRect(x+1,y+9,20,1,white);
  } else if(!strcmp(country,"LS")) {
    canvas.fillRect(x+1,y+1,20,4,blue); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillRect(x+9,y+6,4,2,black);
  } else if(!strcmp(country,"SZ")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+4,20,6,red); canvas.fillRect(x+1,y+5,20,1,white); canvas.fillRect(x+1,y+8,20,1,white);
  } else if(!strcmp(country,"SN")) {
    canvas.fillRect(x+1,y+1,7,12,green); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,red); canvas.fillCircle(x+11,y+7,1,green);
  } else if(!strcmp(country,"CI")) {
    canvas.fillRect(x+1,y+1,7,12,0xFD20); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,green);
  } else if(!strcmp(country,"TG")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillRect(x+1,y+1,8,5,red); canvas.fillRect(x+3,y+2,4,3,white);
  } else if(!strcmp(country,"BJ")) {
    canvas.fillRect(x+1,y+1,8,12,green); canvas.fillRect(x+9,y+1,12,6,0xFFE0); canvas.fillRect(x+9,y+7,12,6,red);
  } else if(!strcmp(country,"CM")) {
    canvas.fillRect(x+1,y+1,7,12,green); canvas.fillRect(x+8,y+1,6,12,red); canvas.fillRect(x+14,y+1,7,12,0xFFE0); canvas.fillCircle(x+11,y+7,1,0xFFE0);
  } else if(!strcmp(country,"GA")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,0xFFE0); canvas.fillRect(x+1,y+9,20,4,blue);
  } else if(!strcmp(country,"ML")) {
    canvas.fillRect(x+1,y+1,7,12,green); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"NE")) {
    canvas.fillRect(x+1,y+1,20,4,0xFD20); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillCircle(x+11,y+7,2,0xFD20);
  } else if(!strcmp(country,"SL")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,blue);
  } else if(!strcmp(country,"LR")) {
    canvas.fillRect(x+1,y+1,20,12,white); for(int i=0;i<5;++i) canvas.fillRect(x+1,y+1+i*2,20,1,red); canvas.fillRect(x+1,y+1,8,6,blue); canvas.fillCircle(x+5,y+4,1,white);
  } else if(!strcmp(country,"ZW")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillTriangle(x+1,y+1,x+8,y+7,x+1,y+13,white); canvas.fillTriangle(x+1,y+1,x+6,y+7,x+1,y+13,0xFFE0);
  } else if(!strcmp(country,"UY")) {
    canvas.fillRect(x+1,y+1,20,12,white); for(int i=0;i<4;++i) canvas.fillRect(x+1,y+2+i*3,20,1,blue); canvas.fillRect(x+1,y+1,7,5,white); canvas.fillCircle(x+4,y+3,1,0xFFE0);
  } else if(!strcmp(country,"VE")) {
    canvas.fillRect(x+1,y+1,20,4,0xFFE0); canvas.fillRect(x+1,y+5,20,4,blue); canvas.fillRect(x+1,y+9,20,4,red); for(int i=0;i<5;++i) canvas.fillCircle(x+7+i*2,y+7,1,white);
  } else if(!strcmp(country,"BO")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,0xFFE0); canvas.fillRect(x+1,y+9,20,4,green);
  } else if(!strcmp(country,"EC")) {
    canvas.fillRect(x+1,y+1,20,6,0xFFE0); canvas.fillRect(x+1,y+7,20,3,blue); canvas.fillRect(x+1,y+10,20,3,red);
  } else if(!strcmp(country,"PY")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,blue); canvas.fillCircle(x+11,y+7,1,blue);
  } else if(!strcmp(country,"CU")) {
    canvas.fillRect(x+1,y+1,20,12,blue); for(int i=0;i<3;++i) canvas.fillRect(x+1,y+2+i*4,20,2,white); canvas.fillTriangle(x+1,y+1,x+9,y+7,x+1,y+13,red); canvas.fillCircle(x+4,y+7,1,white);
  } else if(!strcmp(country,"BB")) {
    canvas.fillRect(x+1,y+1,7,12,blue); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,blue); canvas.fillTriangle(x+10,y+3,x+12,y+7,x+10,y+11,black);
  } else if(!strcmp(country,"BS")) {
    canvas.fillRect(x+1,y+1,20,4,0x7DFF); canvas.fillRect(x+1,y+5,20,4,0xFFE0); canvas.fillRect(x+1,y+9,20,4,0x7DFF); canvas.fillTriangle(x+1,y+1,x+10,y+7,x+1,y+13,black);
  } else if(!strcmp(country,"BZ")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+2,20,2,red); canvas.fillRect(x+1,y+10,20,2,red); canvas.fillCircle(x+11,y+7,3,white);
  } else if(!strcmp(country,"DO")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+1,y+1,9,5,blue); canvas.fillRect(x+10,y+7,11,6,blue); canvas.fillRect(x+10,y+1,2,12,white); canvas.fillRect(x+1,y+6,20,2,white);
  } else if(!strcmp(country,"HT")) {
    canvas.fillRect(x+1,y+1,20,6,blue); canvas.fillRect(x+1,y+7,20,6,red); canvas.fillRect(x+9,y+5,4,4,white);
  } else if(!strcmp(country,"TT")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.drawLine(x+4,y+1,x+18,y+13,white); canvas.drawLine(x+6,y+1,x+20,y+13,black);
  } else if(!strcmp(country,"GY")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillTriangle(x+1,y+1,x+18,y+7,x+1,y+13,white); canvas.fillTriangle(x+1,y+2,x+15,y+7,x+1,y+12,0xFFE0); canvas.fillTriangle(x+1,y+3,x+10,y+7,x+1,y+11,black);
  } else if(!strcmp(country,"SR")) {
    canvas.fillRect(x+1,y+1,20,3,green); canvas.fillRect(x+1,y+4,20,2,white); canvas.fillRect(x+1,y+6,20,3,red); canvas.fillRect(x+1,y+9,20,1,white); canvas.fillRect(x+1,y+10,20,3,green); canvas.fillCircle(x+11,y+7,1,0xFFE0);
  } else if(!strcmp(country,"CR")) {
    canvas.fillRect(x+1,y+1,20,2,blue); canvas.fillRect(x+1,y+3,20,2,white); canvas.fillRect(x+1,y+5,20,4,red); canvas.fillRect(x+1,y+9,20,2,white); canvas.fillRect(x+1,y+11,20,2,blue);
  } else if(!strcmp(country,"PA")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillRect(x+1,y+1,10,6,white); canvas.fillRect(x+11,y+7,10,6,white); canvas.fillRect(x+11,y+1,10,6,red); canvas.fillRect(x+1,y+7,10,6,blue);
  } else if(!strcmp(country,"GT")) {
    canvas.fillRect(x+1,y+1,7,12,0x7DFF); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,0x7DFF); canvas.fillRect(x+10,y+5,3,4,green);
  } else if(!strcmp(country,"SV")) {
    canvas.fillRect(x+1,y+1,20,4,blue); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,blue);
  } else if(!strcmp(country,"HN")) {
    canvas.fillRect(x+1,y+1,20,4,blue); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,blue); canvas.fillCircle(x+8,y+6,1,blue); canvas.fillCircle(x+14,y+8,1,blue);
  } else if(!strcmp(country,"NI")) {
    canvas.fillRect(x+1,y+1,20,4,blue); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,blue); canvas.fillTriangle(x+8,y+5,x+14,y+5,x+11,y+9,blue);
  } else if(!strcmp(country,"MX")) {
    canvas.fillRect(x+1,y+1,7,12,green); canvas.fillRect(x+8,y+1,6,12,white); canvas.fillRect(x+14,y+1,7,12,red); canvas.fillCircle(x+11,y+7,1,0x867D);
  } else if(!strcmp(country,"QA")) {
    canvas.fillRect(x+1,y+1,20,12,0x8010); canvas.fillTriangle(x+1,y+1,x+7,y+3,x+1,y+5,white); canvas.fillTriangle(x+1,y+5,x+7,y+7,x+1,y+9,white); canvas.fillTriangle(x+1,y+9,x+7,y+11,x+1,y+13,white);
  } else if(!strcmp(country,"KW")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,red); canvas.fillTriangle(x+1,y+1,x+7,y+4,x+7,y+10,black); canvas.fillTriangle(x+1,y+13,x+7,y+10,x+7,y+4,black);
  } else if(!strcmp(country,"BH")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillTriangle(x+1,y+1,x+7,y+3,x+1,y+5,white); canvas.fillTriangle(x+1,y+5,x+7,y+7,x+1,y+9,white); canvas.fillTriangle(x+1,y+9,x+7,y+11,x+1,y+13,white);
  } else if(!strcmp(country,"OM")) {
    canvas.fillRect(x+1,y+1,20,4,white); canvas.fillRect(x+1,y+5,20,4,red); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillRect(x+1,y+1,5,12,white);
  } else if(!strcmp(country,"LY")) {
    canvas.fillRect(x+1,y+1,20,3,red); canvas.fillRect(x+1,y+4,20,6,black); canvas.fillRect(x+1,y+10,20,3,green); canvas.fillCircle(x+11,y+7,2,white); canvas.fillCircle(x+12,y+7,2,black);
  } else if(!strcmp(country,"SD")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,black); canvas.fillTriangle(x+1,y+1,x+9,y+7,x+1,y+13,green);
  } else if(!strcmp(country,"UG")) {
    canvas.fillRect(x+1,y+1,20,2,black); canvas.fillRect(x+1,y+3,20,2,0xFFE0); canvas.fillRect(x+1,y+5,20,2,red); canvas.fillRect(x+1,y+7,20,2,black); canvas.fillRect(x+1,y+9,20,2,0xFFE0); canvas.fillRect(x+1,y+11,20,2,red); canvas.fillCircle(x+11,y+7,2,white);
  } else if(!strcmp(country,"TZ")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillTriangle(x+1,y+1,x+21,y+1,x+1,y+13,black); canvas.drawLine(x+1,y+1,x+21,y+13,0xFFE0); canvas.drawLine(x+1,y+2,x+20,y+13,blue);
  } else if(!strcmp(country,"RW")) {
    canvas.fillRect(x+1,y+1,20,6,0x7DFF); canvas.fillRect(x+1,y+7,20,3,0xFFE0); canvas.fillRect(x+1,y+10,20,3,green); canvas.fillCircle(x+16,y+4,2,0xFFE0);
  } else if(!strcmp(country,"BI")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillTriangle(x+1,y+1,x+11,y+7,x+1,y+13,red); canvas.fillTriangle(x+21,y+1,x+11,y+7,x+21,y+13,green); canvas.fillCircle(x+11,y+7,2,red);
  } else if(!strcmp(country,"CD")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.drawLine(x+1,y+11,x+20,y+1,red); canvas.drawLine(x+1,y+13,x+20,y+3,0xFFE0);
  } else if(!strcmp(country,"ET")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,0xFFE0); canvas.fillRect(x+1,y+9,20,4,red); canvas.fillCircle(x+11,y+7,3,blue); canvas.fillCircle(x+11,y+7,1,0xFFE0);
  } else if(!strcmp(country,"GM")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,1,white); canvas.fillRect(x+1,y+6,20,2,blue); canvas.fillRect(x+1,y+8,20,1,white); canvas.fillRect(x+1,y+9,20,4,green);
  } else if(!strcmp(country,"MW")) {
    canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,black); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillCircle(x+11,y+3,2,red);
  } else if(!strcmp(country,"ZM")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillRect(x+13,y+8,2,5,red); canvas.fillRect(x+15,y+8,2,5,black); canvas.fillRect(x+17,y+8,2,5,0xFFE0);
  } else if(!strcmp(country,"CV")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+6,20,1,white); canvas.fillRect(x+1,y+8,20,1,red); canvas.drawCircle(x+7,y+7,3,0xFFE0);
  } else if(!strcmp(country,"ST")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,0xFFE0); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillTriangle(x+1,y+1,x+8,y+7,x+1,y+13,red); canvas.fillCircle(x+12,y+4,1,black); canvas.fillCircle(x+16,y+4,1,black);
  } else if(!strcmp(country,"CF")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+1,20,3,white); canvas.fillRect(x+1,y+4,20,3,green); canvas.fillRect(x+1,y+7,20,3,0xFFE0); canvas.fillRect(x+1,y+10,20,3,red); canvas.fillRect(x+10,y+1,2,12,0xFFE0);
  } else if(!strcmp(country,"CG")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillTriangle(x+1,y+1,x+21,y+1,x+1,y+13,0xFFE0); canvas.fillTriangle(x+21,y+1,x+21,y+13,x+1,y+13,red);
  } else if(!strcmp(country,"TD")) {
    canvas.fillRect(x+1,y+1,7,12,blue); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"KM")) {
    canvas.fillRect(x+1,y+1,20,3,0xFFE0); canvas.fillRect(x+1,y+4,20,3,white); canvas.fillRect(x+1,y+7,20,3,red); canvas.fillRect(x+1,y+10,20,3,blue); canvas.fillTriangle(x+1,y+1,x+9,y+7,x+1,y+13,green);
  } else if(!strcmp(country,"GW")) {
    canvas.fillRect(x+1,y+1,7,12,red); canvas.fillRect(x+8,y+1,13,6,0xFFE0); canvas.fillRect(x+8,y+7,13,6,green); canvas.fillCircle(x+4,y+7,1,black);
  } else if(!strcmp(country,"DJ")) {
    canvas.fillRect(x+1,y+1,10,12,0x7DFF); canvas.fillRect(x+11,y+1,10,12,green); canvas.fillTriangle(x+1,y+1,x+11,y+7,x+1,y+13,white);
  } else if(!strcmp(country,"SO")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillCircle(x+11,y+7,3,white);
  } else if(!strcmp(country,"EH")) {
    canvas.fillRect(x+1,y+1,20,4,black); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillTriangle(x+1,y+1,x+9,y+7,x+1,y+13,red);
  } else if(!strcmp(country,"MD")) {
    canvas.fillRect(x+1,y+1,7,12,blue); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,red); canvas.fillRect(x+10,y+5,3,4,0x867D);
  } else if(!strcmp(country,"ME")) {
    canvas.fillRect(x+1,y+1,20,12,0xDDA0); canvas.fillRect(x+3,y+3,16,8,0xFFE0); canvas.fillRect(x+4,y+4,14,6,red);
  } else if(!strcmp(country,"MK")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillTriangle(x+1,y+1,x+21,y+7,x+1,y+13,0xFFE0); canvas.fillTriangle(x+21,y+1,x+21,y+13,x+1,y+7,0xFFE0);
  } else if(!strcmp(country,"AL")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillCircle(x+11,y+7,3,black);
  } else if(!strcmp(country,"AD")) {
    canvas.fillRect(x+1,y+1,7,12,blue); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,red);
  } else if(!strcmp(country,"AI") || !strcmp(country,"MS") || !strcmp(country,"VG")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.drawLine(x+9,y+1,x+1,y+7,red);
  } else if(!strcmp(country,"PR") || !strcmp(country,"VI")) {
    canvas.fillRect(x+1,y+1,20,12,white); canvas.fillTriangle(x+1,y+1,x+11,y+7,x+1,y+13,red); canvas.fillRect(x+1,y+5,20,1,red); canvas.fillRect(x+1,y+9,20,1,red);
  } else if(!strcmp(country,"FK") || !strcmp(country,"GI") || !strcmp(country,"PN") || !strcmp(country,"NF") || !strcmp(country,"CC") || !strcmp(country,"CX")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.drawLine(x+9,y+1,x+1,y+7,red); canvas.fillRect(x+4,y+1,2,6,white);
  } else if(!strcmp(country,"AW") || !strcmp(country,"CW") || !strcmp(country,"BQ") || !strcmp(country,"SX") || !strcmp(country,"TC") || !strcmp(country,"KY") || !strcmp(country,"GP") || !strcmp(country,"MQ") || !strcmp(country,"GF")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillRect(x+1,y+1,20,2,white); canvas.fillRect(x+1,y+11,20,2,white); canvas.fillRect(x+1,y+1,8,6,red);
  } else if(!strcmp(country,"AG") || !strcmp(country,"KN") || !strcmp(country,"GD") || !strcmp(country,"LC") || !strcmp(country,"DM") || !strcmp(country,"VC")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillTriangle(x+1,y+1,x+11,y+7,x+1,y+13,0xFFE0); canvas.fillCircle(x+11,y+7,2,black);
  } else if(!strcmp(country,"JM")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.drawLine(x+1,y+1,x+21,y+13,0xFFE0); canvas.drawLine(x+1,y+13,x+21,y+1,0xFFE0);
  } else if(!strcmp(country,"BF")) {
    canvas.fillRect(x+1,y+1,20,6,red); canvas.fillRect(x+1,y+7,20,6,green); canvas.fillCircle(x+11,y+7,2,0xFFE0);
  } else if(!strcmp(country,"BM")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.drawLine(x+9,y+1,x+1,y+7,red); canvas.fillRect(x+16,y+5,4,5,0xDDA0);
  } else if(!strcmp(country,"CK")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.drawLine(x+9,y+1,x+1,y+7,red);
  } else if(!strcmp(country,"FM")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillCircle(x+11,y+7,1,white); canvas.fillCircle(x+7,y+5,1,white); canvas.fillCircle(x+15,y+9,1,white);
  } else if(!strcmp(country,"GN")) {
    canvas.fillRect(x+1,y+1,7,12,red); canvas.fillRect(x+8,y+1,6,12,0xFFE0); canvas.fillRect(x+14,y+1,7,12,green);
  } else if(!strcmp(country,"MG")) {
    canvas.fillRect(x+1,y+1,7,12,white); canvas.fillRect(x+8,y+1,13,6,red); canvas.fillRect(x+8,y+7,13,6,green);
  } else if(!strcmp(country,"MR")) {
    canvas.fillRect(x+1,y+1,20,12,green); canvas.fillRect(x+1,y+3,20,1,0xFFE0); canvas.fillRect(x+1,y+8,20,1,0xFFE0); canvas.fillCircle(x+11,y+7,2,0xFFE0);
  } else if(!strcmp(country,"MU")) {
    canvas.fillRect(x+1,y+1,20,3,red); canvas.fillRect(x+1,y+4,20,3,blue); canvas.fillRect(x+1,y+7,20,3,0xFFE0); canvas.fillRect(x+1,y+10,20,3,green);
  } else if(!strcmp(country,"NC")) {
    canvas.fillRect(x+1,y+1,20,12,blue); canvas.fillRect(x+1,y+1,20,4,red); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,green); canvas.fillCircle(x+11,y+7,2,0xDDA0);
  } else if(!strcmp(country,"PF")) {
    canvas.fillRect(x+1,y+1,20,12,red); canvas.fillRect(x+1,y+4,20,6,white); canvas.fillCircle(x+11,y+7,2,red);
  } else if(!strcmp(country,"SH")) {
    canvas.fillRect(x+1,y+1,20,12,0x7DFF); canvas.fillRect(x+1,y+1,8,6,white); canvas.drawLine(x+1,y+1,x+9,y+7,red); canvas.drawLine(x+9,y+1,x+1,y+7,red); canvas.fillRect(x+15,y+5,4,5,white);
  } else if(!strcmp(country,"SY")) {
    canvas.fillRect(x+1,y+1,20,4,green); canvas.fillRect(x+1,y+5,20,4,white); canvas.fillRect(x+1,y+9,20,4,black); canvas.fillCircle(x+7,y+7,1,red); canvas.fillCircle(x+15,y+7,1,red);
  } else {
    // Jolly Roger for callsigns that cannot be resolved.
    canvas.fillRect(x,y,22,14,0x0000);
    canvas.drawFastHLine(x+3,y+10,16,0xFFFF);
    canvas.drawLine(x+5,y+11,x+17,y+3,0xFFFF);
    canvas.drawLine(x+5,y+3,x+17,y+11,0xFFFF);
    canvas.fillCircle(x+11,y+5,4,0xFFFF);
    canvas.fillCircle(x+9,y+5,1,0x0000);
    canvas.fillCircle(x+13,y+5,1,0x0000);
    canvas.drawFastHLine(x+9,y+8,4,0x0000);
  }
}
