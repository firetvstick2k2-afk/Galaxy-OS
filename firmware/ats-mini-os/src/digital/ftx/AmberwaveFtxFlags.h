#pragma once
#include <LovyanGFX.hpp>
#include <string.h>
#include <string.h>
const char* amberwaveCountryForCall(const char* callsign);

// ATS Mini Dev flag artwork, kept as a canvas template for Mini_OS sprites
// and direct-display rendering. Artwork geometry/colors are preserved.
template <typename Canvas>
inline void amberwaveDrawFlag(Canvas& canvas, const char* country, int x, int y)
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
