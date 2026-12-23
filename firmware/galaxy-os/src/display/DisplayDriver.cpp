#include "DisplayDriver.h"
#include "../digital/ftx/AmberwaveFtxLayout.h"
#include "../digital/ftx/AmberwaveFtxFlags.h"
#include "../digital/ftx/DecoderMenuUi.h"
#include <esp_attr.h>
#include "ThemeManager.h"
// #include "DisplayLayoutAM.h"  // Legacy LW/MW/KW layout disabled; retained as source only.
#include "DisplayLayoutHJB.h"
#include "DisplayLayoutSW.h"
#include "DisplayLayoutFmAudioFft.h"
#include "DisplayStatusBar.h"
#include "../radio/BandManager.h"
#include "../radio/MemoryService.h"
#include "../radio/DecoderFrequencyList.h"
#include "../menus/MenuSSB.h"
#include "../menus/MenuModelCatalog.h"
#include <WiFi.h>
#include "../network/WifiClient.h"
#include "../weather/WeatherService.h"
#include "../system/MoonCalendar.h"
#include "../cw/CwDecoderService.h"
#include <LittleFS.h>
#include <math.h>
#include <ctype.h>
#include <string.h>
#include <time.h>

namespace {
#if defined(EXT_RAM_BSS_ATTR)
static EXT_RAM_BSS_ATTR AmberwaveFtxPresentation::Snapshot gAmberwaveFtxSnapshot;
#else
static AmberwaveFtxPresentation::Snapshot gAmberwaveFtxSnapshot;
#endif

uint16_t BLACK=0x0000, WHITE=0xFFFF, GREEN=0x07E0, CYAN=0x07FF, DARK_GREEN=0x0320, YELLOW=0xFFE0, MUTED=0x7BEF, FREQ_COLOR=0x07E0, UNIT_COLOR=0x07E0, RDS_COLOR=0xFFFF;
uint8_t ftxWaterfallBuffer[58 * 304];
void applyThemePalette(uint8_t index) { const ThemePalette& p=ThemeManager::at(index); BLACK=p.background; WHITE=p.text; GREEN=p.accent; CYAN=p.secondary; DARK_GREEN=p.divider; YELLOW=p.warning; MUTED=p.muted; FREQ_COLOR=p.frequency; UNIT_COLOR=p.frequencyUnit; RDS_COLOR=p.radioText; }

template <typename Canvas>
void drawQuickMenuOverlay(Canvas& canvas, uint8_t themeIndex, uint8_t selection) {
  static const char* const labels[] = {"DECODER","LAUTSTÄRKE","BAND","MODULATION","KEYPAD","EINSTELLUNGEN","BACK"};
  (void)themeIndex;
  constexpr uint16_t panelBg=0x0000, accent=0x07FF, line=0x001F, fg=0xFFFF;
  constexpr int panelW=224,panelH=162;
  const int x=(canvas.width()-panelW)/2, y=(canvas.height()-panelH)/2;
  canvas.fillRect(x,y,panelW,panelH,panelBg);
  canvas.drawRoundRect(x,y,panelW,panelH,6,accent);
  canvas.setFont(&lgfx::fonts::Font2); canvas.setTextDatum(TL_DATUM); canvas.setTextColor(accent,panelBg);
  canvas.drawString("SCHNELLMENÜ",x+10,y+8);
  canvas.drawFastHLine(x+9,y+29,panelW-18,line);
  const int first=max(0,min(4,static_cast<int>(selection)-1));
  for (int row=0;row<3;++row) {
    const int i=first+row,rowY=y+35+row*32;
    if(i==selection) canvas.drawRoundRect(x+6,rowY,panelW-12,29,3,accent);
    char number[5]; snprintf(number,sizeof(number),"%02u",static_cast<unsigned>(i+1));
    canvas.setTextColor(accent,panelBg); canvas.drawString(number,x+13,rowY+7);
    canvas.setTextColor(fg,panelBg); canvas.drawString(labels[i],x+45,rowY+7);
  }
  canvas.setFont(&lgfx::fonts::Font0); canvas.setTextColor(accent,panelBg);
  canvas.drawString("DREHEN: WÄHLEN",x+10,y+146);
  canvas.setTextDatum(TR_DATUM); canvas.drawString(selection==6?"KLICK: BACK":"KLICK: OK",x+panelW-10,y+146);
  canvas.setTextDatum(TL_DATUM);
}

void germanAscii(const char* input, char* output, size_t capacity) {
  if (!output || !capacity) return;
  size_t out=0;
  if (!input) input="";
  while (*input && out+1<capacity) {
    const uint8_t first=static_cast<uint8_t>(*input++);
    const char* replacement=nullptr;
    if (first==0xC3 && *input) {
      switch(static_cast<uint8_t>(*input)) {
        case 0x84: replacement="AE"; break;
        case 0x96: replacement="OE"; break;
        case 0x9C: replacement="UE"; break;
        case 0xA4: replacement="ae"; break;
        case 0xB6: replacement="oe"; break;
        case 0xBC: replacement="ue"; break;
        case 0x9F: replacement="ss"; break;
        default: break;
      }
      if (replacement) ++input;
      else output[out++]=static_cast<char>(first);
    } else output[out++]=static_cast<char>(first);
    if (replacement) while (*replacement && out+1<capacity) output[out++]=*replacement++;
  }
  output[out]=0;
}

template <typename Canvas>
void text(Canvas& d,const char* s,int x,int y,uint16_t c,const lgfx::IFont* f) {
  d.setTextColor(c,BLACK);
  d.setFont(f);
  d.drawString(s ? s : "",x,y);
}

template <typename Canvas>
void centered(Canvas& d,const char* s,int x,int y,uint16_t c,const lgfx::IFont* f) {
  d.setTextColor(c,BLACK);
  d.setFont(f);
  d.drawCenterString(s ? s : "",x,y);
}

// ATS Mini DEV-style digital menu text. Orbitron does not need UTF-8
// umlaut glyphs: draw the base letter and add the two dots explicitly.
// German sharp-s is rendered as "SS", matching the DEV menu renderer.
template <typename Canvas>
int drawMenuDigitalText(Canvas& d,const char* value,int x,int y,uint16_t color,const lgfx::IFont* font) {
  d.setFont(font);
  d.setTextColor(color);
  d.setTextDatum(TL_DATUM);
  int cursor=x;
  while(value && *value) {
    char glyph[2]={0,0};
    bool umlaut=false, sharpS=false;
    char ch=*value++;
    if(static_cast<uint8_t>(ch)==0xC3 && *value) {
      const uint8_t next=static_cast<uint8_t>(*value++);
      switch(next) {
        case 0x84: ch='A'; umlaut=true; break;
        case 0x96: ch='O'; umlaut=true; break;
        case 0x9C: ch='U'; umlaut=true; break;
        case 0xA4: ch='a'; umlaut=true; break;
        case 0xB6: ch='o'; umlaut=true; break;
        case 0xBC: ch='u'; umlaut=true; break;
        case 0x9F: ch='s'; sharpS=true; break;
        default: ch='?'; break;
      }
    }
    glyph[0]=ch;
    const int width=d.textWidth(glyph);
    d.drawString(glyph,cursor,y);
    d.drawString(glyph,cursor+1,y);
    if(sharpS) {
      d.drawString("s",cursor+width,y);
      d.drawString("s",cursor+width+1,y);
      cursor+=width*2;
      continue;
    }
    if(umlaut) {
      const int center=cursor+width/2;
      d.fillCircle(center-3,y-2,1,color);
      d.fillCircle(center+3,y-2,1,color);
    }
    cursor+=width;
  }
  return cursor-x;
}

// Use the same LovyanGFX font family as the ATS reference: Font0 6x8,
// Font2 16px and Font4 26px. Measure explicit umlauts/expanded sharp-s.
template <typename Canvas>
int menuTextWidth(Canvas& d, const char* text, const lgfx::IFont* font) {
  d.setFont(font);
  int width = 0;
  while (text && *text) {
    char glyph[2] = {*text++, 0};
    bool sharpS = false;
    if (static_cast<uint8_t>(glyph[0]) == 0xC3 && *text) {
      switch (static_cast<uint8_t>(*text++)) {
        case 0x84: glyph[0] = 'A'; break;
        case 0x96: glyph[0] = 'O'; break;
        case 0x9C: glyph[0] = 'U'; break;
        case 0xA4: glyph[0] = 'a'; break;
        case 0xB6: glyph[0] = 'o'; break;
        case 0xBC: glyph[0] = 'u'; break;
        case 0x9F: glyph[0] = 's'; sharpS = true; break;
        default: glyph[0] = '?'; break;
      }
    }
    width += d.textWidth(glyph) * (sharpS ? 2 : 1);
  }
  return width + (width ? 1 : 0);
}
enum class MenuTextAlign { Left, Center, Right };
template <typename Canvas>
void drawFittedMenuText(Canvas& d, const char* value, int left, int right, int y,
                        uint16_t color, const lgfx::IFont* font,
                        MenuTextAlign align = MenuTextAlign::Left) {
  if (!value || right <= left) return;
  const int limit = right - left;
  const lgfx::IFont* selected = font;
  if (menuTextWidth(d, value, selected) > limit && selected == &lgfx::fonts::Font4)
    selected = &lgfx::fonts::Font2;
  if (menuTextWidth(d, value, selected) > limit) selected = &lgfx::fonts::Font0;
  char fitted[120];
  const char* rendered = value;
  if (menuTextWidth(d, value, selected) > limit) {
    size_t bytes = 0;
    for (const char* q = value; *q;) {
      const size_t glyphBytes = (static_cast<uint8_t>(*q) == 0xC3 && q[1]) ? 2 : 1;
      if (bytes + glyphBytes + 4 >= sizeof(fitted)) break;
      memcpy(fitted + bytes, q, glyphBytes);
      memcpy(fitted + bytes + glyphBytes, "...", 4);
      if (menuTextWidth(d, fitted, selected) > limit) break;
      bytes += glyphBytes;
      q += glyphBytes;
    }
    memcpy(fitted + bytes, "...", 4);
    if (menuTextWidth(d, fitted, selected) > limit) return;
    rendered = fitted;
  }
  const int width = menuTextWidth(d, rendered, selected);
  const int x = align == MenuTextAlign::Center ? left + (limit - width) / 2 :
    (align == MenuTextAlign::Right ? right - width : left);
  drawMenuDigitalText(d, rendered, x, y, color, selected);
}
template <typename Canvas>
void drawAtsPopupHeader(Canvas& d, const char* section, const char* label) {
  char header[100], prefix[40];
  snprintf(header, sizeof(header), "%s / %s", section, label);
  const lgfx::IFont* font = &lgfx::fonts::Font2;
  if (menuTextWidth(d, header, font) > 282) font = &lgfx::fonts::Font0;
  snprintf(prefix, sizeof(prefix), "%s / ", section);
  const int width = menuTextWidth(d, prefix, font);
  drawFittedMenuText(d, prefix, 18, 300, 8, 0x07FF, font);
  drawFittedMenuText(d, label, 18 + width, 302, 8, 0xFFFF, font);
}
template <typename Canvas>
void drawAtsAbout(Canvas& d, uint8_t page) {
  const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF, muted = 0xBDF7;
  d.fillScreen(0x0000);
  d.drawRoundRect(3, 3, 314, 164, 6, blue);
  d.drawRoundRect(5, 5, 310, 160, 5, cyan);
  drawFittedMenuText(d, "GALAXY OS RECEIVER", 12, 308, 8, white, &lgfx::fonts::Font2);
  drawFittedMenuText(d, page == 0 ? "ALL BAND RECEIVER" : "OPEN-SOURCE PROJECT",
    12, 268, 29, cyan, &lgfx::fonts::Font2);
  d.drawFastHLine(12, 47, 296, blue);
  d.drawCircle(277, 111, 27, blue);
  d.drawCircle(277, 111, 25, cyan);
  d.drawFastHLine(252, 111, 50, 0x039F);
  d.drawFastHLine(257, 102, 40, 0x039F);
  d.drawFastHLine(257, 120, 40, 0x039F);
  d.drawLine(277, 63, 267, 91, white);
  d.drawLine(277, 63, 287, 91, white);
  d.drawFastHLine(270, 83, 14, cyan);
  d.drawFastHLine(273, 75, 8, cyan);
  if (page == 0) {
    drawFittedMenuText(d, "Firmware:", 13, 84, 56, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, "Development", 87, 247, 56, cyan, &lgfx::fonts::Font2);
    drawFittedMenuText(d, "Build:", 13, 84, 76, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, __DATE__, 87, 247, 76, cyan, &lgfx::fonts::Font2);
    drawFittedMenuText(d, "Device:", 13, 84, 96, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, "ATS Mini Receiver", 87, 247, 96, cyan, &lgfx::fonts::Font2);
    d.drawRoundRect(12, 121, 235, 28, 4, blue);
    drawFittedMenuText(d, "github.com/firetvstick2k2-afk", 20, 244, 129, cyan, &lgfx::fonts::Font2);
  } else {
    drawFittedMenuText(d, "Original: ATS Mini / SI4732", 13, 247, 55, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, "Max Arnold + team", 13, 247, 75, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, "Library: PU2CLR SI4735", 13, 247, 95, muted, &lgfx::fonts::Font2);
    d.drawFastHLine(12, 119, 235, blue);
    drawFittedMenuText(d, "Galaxy OS: Firetvstick2k2-afk", 13, 247, 128, cyan, &lgfx::fonts::Font2);
  }
  drawFittedMenuText(d, page == 0 ? "DREHEN: NÄCHSTE SEITE" : "DREHEN: VORHERIGE SEITE",
    12, 220, 151, muted, &lgfx::fonts::Font0);
  drawFittedMenuText(d, "KLICK: ZURÜCK", 220, 307, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
  drawFittedMenuText(d, page == 0 ? "1/2" : "2/2", 272, 307, 29, cyan, &lgfx::fonts::Font2, MenuTextAlign::Right);
}
template <typename Canvas>
void drawAtsWifiInfo(Canvas& d, uint8_t wifiMode, bool connected, const char* ssid, const char* ip) {
  const uint16_t blue = 0x001F, cyan = 0x07FF;
  // Read only: displaying information cannot activate or change Wi-Fi.
  const wifi_mode_t mode = WiFi.getMode();
  const bool ap = mode == WIFI_AP || mode == WIFI_AP_STA;
  const bool sta = mode == WIFI_STA || mode == WIFI_AP_STA;
  const char* modeText = ap ? (sta ? "AP + CLIENT" : "ACCESS POINT") : (sta ? "CLIENT" : "OFF");
  const char* status = connected ? (ap ? "CONNECTED / AP ACTIVE" : "CONNECTED") :
    (ap ? "ACCESS POINT READY" : (sta ? "NOT CONNECTED" : "DISABLED"));
  char lines[6][96];
  snprintf(lines[0], sizeof(lines[0]), "MODE: %s", modeText);
  snprintf(lines[1], sizeof(lines[1]), "STATUS: %s", status);
  snprintf(lines[2], sizeof(lines[2]), "SSID: %s", ssid && *ssid ? ssid : "-");
  snprintf(lines[3], sizeof(lines[3]), "IP: %s", ip && *ip ? ip : "-");
  if (ap) {
    const String apIp = WiFi.softAPIP().toString();
    snprintf(lines[4], sizeof(lines[4]), "AP: %s CLIENTS: %u",
      apIp.c_str(), static_cast<unsigned>(WiFi.softAPgetStationNum()));
  } else if (connected) {
    snprintf(lines[4], sizeof(lines[4]), "SIGNAL: %d dBm", static_cast<int>(WiFi.RSSI()));
  } else {
    snprintf(lines[4], sizeof(lines[4]), "LINK: -");
  }
  snprintf(lines[5], sizeof(lines[5]), "HOST: %s", ((ap || connected) && wifiMode != 4) ? WifiClient::localHostName() : "-");
  d.fillScreen(0x0000);
  d.fillRoundRect(18, 15, 284, 136, 7, 0x0841);
  d.drawRoundRect(18, 15, 284, 136, 7, cyan);
  d.drawRoundRect(19, 16, 282, 134, 6, blue);
  drawFittedMenuText(d, "WLAN INFORMATION", 30, 290, 22, cyan, &lgfx::fonts::Font2);
  d.drawFastHLine(28, 42, 264, blue);
  for (uint8_t i = 0; i < 6; ++i)
    drawFittedMenuText(d, lines[i], 31, 289, 47 + i * 16, 0xFFFF, &lgfx::fonts::Font2);
  drawFittedMenuText(d, "CLICK: BACK", 12, 308, 155, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
}


bool getLogoDimensions(const uint8_t* data, size_t length, uint16_t& width, uint16_t& height) {
  width = height = 0;
  if (!data || length < 10) return false;

  // PNG stores its dimensions as big-endian integers in the IHDR chunk.
  static const uint8_t pngSignature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (length >= 24 && memcmp(data, pngSignature, sizeof(pngSignature)) == 0) {
    const uint32_t w = (static_cast<uint32_t>(data[16]) << 24) |
                       (static_cast<uint32_t>(data[17]) << 16) |
                       (static_cast<uint32_t>(data[18]) << 8) | data[19];
    const uint32_t h = (static_cast<uint32_t>(data[20]) << 24) |
                       (static_cast<uint32_t>(data[21]) << 16) |
                       (static_cast<uint32_t>(data[22]) << 8) | data[23];
    if (!w || !h || w > 65535 || h > 65535) return false;
    width = static_cast<uint16_t>(w);
    height = static_cast<uint16_t>(h);
    return true;
  }

  // JPEG dimensions are carried by a Start Of Frame marker.
  if (length < 4 || data[0] != 0xFF || data[1] != 0xD8) return false;
  size_t pos = 2;
  while (pos + 4 <= length) {
    if (data[pos] != 0xFF) { ++pos; continue; }
    while (pos < length && data[pos] == 0xFF) ++pos;
    if (pos >= length) break;
    const uint8_t marker = data[pos++];
    if (marker == 0xD9 || marker == 0xDA) break;
    if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7)) continue;
    if (pos + 2 > length) break;
    const uint16_t segmentLength = (static_cast<uint16_t>(data[pos]) << 8) | data[pos + 1];
    if (segmentLength < 2 || pos + segmentLength > length) break;
    const bool isSof = (marker >= 0xC0 && marker <= 0xC3) ||
                       (marker >= 0xC5 && marker <= 0xC7) ||
                       (marker >= 0xC9 && marker <= 0xCB) ||
                       (marker >= 0xCD && marker <= 0xCF);
    if (isSof && segmentLength >= 7) {
      height = (static_cast<uint16_t>(data[pos + 3]) << 8) | data[pos + 4];
      width = (static_cast<uint16_t>(data[pos + 5]) << 8) | data[pos + 6];
      return width > 0 && height > 0;
    }
    pos += segmentLength;
  }
  return false;
}

template <typename Canvas>
void drawFileMenu(Canvas& c,const char* path,FileManager::Entry* entries,uint8_t count,uint8_t selection,uint8_t mode,uint8_t action,const char* selected,const char* message){
  constexpr uint16_t bg=0x0000, blue=0x001F, cyan=0x07FF, white=0xFFFF, muted=0xBDF7, yellow=0xFFE0;
  c.fillScreen(bg); c.drawRect(8,6,304,143,cyan); c.drawRect(9,7,302,141,blue);
  c.fillRect(8,7,4,22,cyan);
  const char* heading=mode==3?"ZIELORDNER":mode==1?"DATEI-AKTION":mode==2?"LÖSCHEN":mode==4?"NAME / ORDNER":"DATEIMANAGER";
  drawFittedMenuText(c,heading,18,308,8,white,&lgfx::fonts::Font2);
  char usage[32]; snprintf(usage,sizeof(usage),"%lu/%lu KB",(unsigned long)(LittleFS.usedBytes()/1024),(unsigned long)(LittleFS.totalBytes()/1024));
  drawFittedMenuText(c,(mode==1||mode==2)?selected:(path?path:"/"),12,215,27,muted,&lgfx::fonts::Font0);
  drawFittedMenuText(c,usage,218,308,27,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  c.drawFastHLine(10,38,300,blue);
  const char* left="DREHEN: WÄHLEN", *right="KLICK: OK";
  if(mode==2){
    drawFittedMenuText(c,"DATEI LÖSCHEN?",20,300,48,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,selected,20,300,72,muted,&lgfx::fonts::Font2,MenuTextAlign::Center);
    c.drawRoundRect(20,94,280,39,5,cyan);
    drawFittedMenuText(c,action?"JA":"NEIN / BACK",28,292,99,action?yellow:white,&lgfx::fonts::Font4,MenuTextAlign::Center);
    right=action?"KLICK: LÖSCHEN":"KLICK: BACK";
  } else if(mode==4){
    const bool back=action==sizeof(FileManager::Entry::name)-1;
    if(back){
      drawFittedMenuText(c,"BACK / ABBRUCH",20,300,78,cyan,&lgfx::fonts::Font4,MenuTextAlign::Center);
      right="KLICK: BACK"; left="DREHEN: WEITER BEARBEITEN";
    } else {
      const size_t len=selected?strlen(selected):0;
      const uint8_t start=action>15?action-15:0;
      char window[24]={};
      if(start<len) snprintf(window,sizeof(window),"%.22s",selected+start);
      drawFittedMenuText(c,window[0]?window:"_",18,302,58,white,&lgfx::fonts::Font2);
      char position[40]; snprintf(position,sizeof(position),"ZEICHEN %u: %c",static_cast<unsigned>(action+1),action<len?selected[action]:'_');
      drawFittedMenuText(c,position,18,302,86,cyan,&lgfx::fonts::Font2);
      drawFittedMenuText(c,"GEDRÜCKT DREHEN: BACK",18,302,116,muted,&lgfx::fonts::Font0);
      left="KLICK: WEITER"; right="LANG: SPEICHERN";
    }
  } else {
    static const char* const actions[]={"BACK","KOPIEREN","VERSCHIEBEN","UMBENENNEN","LÖSCHEN","NEUER ORDNER"};
    uint8_t total=mode==1?6:static_cast<uint8_t>(count+3);
    const uint8_t active=mode==1?action:selection;
    const int first=max(0,min(static_cast<int>(total)-3,static_cast<int>(active)-1));
    for(int row=0; row<3 && first+row<total; ++row){
      const int i=first+row,y=42+row*31; const bool chosen=i==active;
      if(chosen){ c.drawRoundRect(10,y,297,29,3,cyan); c.fillRect(10,y+3,3,23,cyan); }
      char number[5]; snprintf(number,sizeof(number),"%02u",static_cast<unsigned>(i+1));
      drawFittedMenuText(c,number,17,48,y+7,chosen?white:cyan,&lgfx::fonts::Font2);
      char line[80]; const char* label=nullptr;
      if(mode==1) label=actions[i];
      else if(i==0) label=mode==3?"DIESEN ORDNER WÄHLEN":"ORDNER HOCH";
      else if(i==count+1) label=mode==3?"ORDNER HOCH":"NEUER ORDNER";
      else if(i==count+2) label="BACK";
      else if(entries && i-1<count) {
        const auto& e=entries[i-1];
        snprintf(line,sizeof(line),"%s%.47s",e.directory?"[DIR] ":"",e.name); label=line;
      }
      drawFittedMenuText(c,label?label:"",50,302,y+7,white,&lgfx::fonts::Font2);
      c.drawFastHLine(50,y+29,254,blue);
    }
    const bool back=mode==1?active==0:active==count+2;
    right=back?"KLICK: BACK":"KLICK: OK";
  }
  if(message&&message[0]&&mode==0) drawFittedMenuText(c,message,12,308,136,yellow,&lgfx::fonts::Font0);
  drawFittedMenuText(c,left,12,160,151,cyan,&lgfx::fonts::Font0);
  drawFittedMenuText(c,right,164,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
}

template <typename Canvas>
void drawWeatherIcon(Canvas& c, int cx, int cy, uint8_t code, int scale) {
  const uint16_t cloud = 0xBDF7;
  const bool storm = code >= 95;
  const bool rain = (code >= 51 && code <= 67) || (code >= 80 && code <= 82) || (code >= 85 && code <= 86);
  const bool snow = code >= 71 && code <= 77;
  const bool fog = code == 45 || code == 48;
  if (code == 0 || code == 1 || code == 2) {
    c.fillCircle(cx, cy-8*scale, 9*scale, 0xFFE0);
    for (int a=0; a<8; ++a) {
      const float angle=a*0.785398f;
      c.drawLine(cx+static_cast<int>(cosf(angle)*13*scale),cy-8*scale+static_cast<int>(sinf(angle)*13*scale),
                 cx+static_cast<int>(cosf(angle)*18*scale),cy-8*scale+static_cast<int>(sinf(angle)*18*scale),0xFFE0);
    }
  }
  if (code != 0) {
    c.fillCircle(cx-9*scale,cy+2*scale,9*scale,cloud);
    c.fillCircle(cx+2*scale,cy-4*scale,12*scale,cloud);
    c.fillCircle(cx+13*scale,cy+3*scale,8*scale,cloud);
    c.fillRoundRect(cx-16*scale,cy,34*scale,11*scale,5*scale,cloud);
  }
  if (rain) {
    for (int i=0;i<3;++i) c.drawLine(cx-10*scale+i*10*scale,cy+15*scale,cx-14*scale+i*10*scale,cy+23*scale,0x5DDF);
  } else if (snow) {
    for (int i=0;i<3;++i) c.drawCircle(cx-10*scale+i*10*scale,cy+19*scale,2*scale,WHITE);
  } else if (storm) {
    c.fillTriangle(cx+1*scale,cy+10*scale,cx-7*scale,cy+25*scale,cx+1*scale,cy+25*scale,0xFFE0);
    c.fillTriangle(cx+1*scale,cy+20*scale,cx+10*scale,cy+20*scale,cx-1*scale,cy+34*scale,0xFFE0);
  } else if (fog) {
    for (int i=0;i<3;++i) c.drawFastHLine(cx-18*scale,cy+14*scale+i*5*scale,36*scale,0x7BEF);
  }
}

template <typename Canvas>
void drawWeatherScreen(Canvas& c, const WeatherService::Snapshot* weather, uint8_t page) {
  const int w=c.width(), h=c.height();
  constexpr uint16_t FRAME=0x001F, WHITE_TEXT=0xFFFF, MUTED_TEXT=0xA514, PANEL=0x0000;
  c.fillScreen(0x0000);
  c.fillRoundRect(3,3,w-6,h-6,7,0x0000);
  c.drawRoundRect(3,3,w-6,h-6,7,FRAME);
  c.setTextDatum(TL_DATUM);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.setTextColor(WHITE_TEXT,PANEL);
  if (!weather || !weather->valid) {
    c.drawString("WETTERBERICHT",12,12);
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    c.setTextColor(MUTED_TEXT,PANEL);
    drawFittedMenuText(c,weather && weather->fetching ? "Wetterdaten werden geladen..." : "Keine Wetterdaten vorhanden",12,w-12,66,MUTED_TEXT,&lgfx::fonts::Font2);
    drawFittedMenuText(c,"PLZ in der WLAN-Webseite einstellen",12,w-12,91,MUTED_TEXT,&lgfx::fonts::Font2);
    drawFittedMenuText(c,"KLICK: BACK",164,w-12,h-12,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
    return;
  }
  char displayLocation[sizeof(weather->location)*2+1];
  germanAscii(weather->location,displayLocation,sizeof(displayLocation));
  c.drawString(displayLocation,12,8);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(MUTED_TEXT,PANEL);
  c.drawRightString(weather->stale ? "LETZTE DATEN" : (page == 0 ? "AKTUELL 1/2" : "2/2"),w-12,12);
  c.drawFastHLine(10,27,w-20,FRAME);

  if (page == 0) {
    drawWeatherIcon(c,58,78,weather->weatherCode,2);
    char temperature[16];
    snprintf(temperature,sizeof(temperature),"%d",weather->temperatureC);
    c.setTextColor(WHITE_TEXT,PANEL);
    c.setFont(&lgfx::fonts::Font7);
    c.drawString(temperature,126,34);
    c.setFont(&lgfx::fonts::FreeSansBold18pt7b);
    c.drawString("C",235,48);
    c.drawCircle(229,48,3,WHITE_TEXT);
    c.setFont(&lgfx::fonts::FreeSans9pt7b);
    c.drawString(weather->description,126,83);
    char feels[32];
    snprintf(feels,sizeof(feels),"Gefuehlt %d C",weather->feelsLikeC);
    c.setFont(&lgfx::fonts::Font2);
    c.setTextColor(MUTED_TEXT,PANEL);
    c.drawString(feels,126,105);

    const int x0=9, y=119, gap=4, boxW=(w-18-3*gap)/4, boxH=30;
    const char* labels[]={"FEUCHTE","WIND","REGEN","DRUCK"};
    char values[4][20];
    snprintf(values[0],sizeof(values[0]),"%u%%",weather->humidity);
    snprintf(values[1],sizeof(values[1]),"%u km/h",weather->windKmh);
    snprintf(values[2],sizeof(values[2]),"%u%%",weather->precipitation);
    snprintf(values[3],sizeof(values[3]),"%u hPa",weather->pressureHpa);
    for(int i=0;i<4;++i) {
      const int x=x0+i*(boxW+gap);
      c.drawRoundRect(x,y,boxW,boxH,2,FRAME);
      c.setFont(&lgfx::fonts::Font0); c.setTextColor(MUTED_TEXT,PANEL);
      c.drawString(labels[i],x+4,y+3);
      c.setFont(&lgfx::fonts::Font2); c.setTextColor(WHITE_TEXT,PANEL);
      c.drawString(values[i],x+4,y+15);
    }
  } else {
    const int left=7, gap=3, cardW=(w-14-4*gap)/5, top=34, cardH=115;
    for(uint8_t i=0;i<WeatherService::FORECAST_DAYS;++i) {
      const int x=left+i*(cardW+gap);
      c.drawRoundRect(x,top,cardW,cardH,3,FRAME);
      c.setFont(&lgfx::fonts::Font2); c.setTextDatum(MC_DATUM);
      c.setTextColor(WHITE_TEXT,PANEL);
      c.drawCenterString(weather->weekdays[i],x+cardW/2,top+7);
      drawWeatherIcon(c,x+cardW/2,top+43,weather->days[i].weatherCode,1);
      char value[12];
      snprintf(value,sizeof(value),"%d",weather->days[i].maximumC);
      c.setFont(&lgfx::fonts::Font4); c.drawCenterString(value,x+cardW/2,top+65);
      snprintf(value,sizeof(value),"%d",weather->days[i].minimumC);
      c.setFont(&lgfx::fonts::Font2); c.setTextColor(MUTED_TEXT,PANEL);
      c.drawCenterString(value,x+cardW/2,top+94);
      snprintf(value,sizeof(value),"%u%%",weather->days[i].precipitationChance);
      c.setFont(&lgfx::fonts::Font0); c.drawCenterString(value,x+cardW/2,top+105);
      c.drawFastHLine(x+5,top+113,cardW-10,0x5DDF);
    }
  }
  drawFittedMenuText(c,"DREHEN: SEITE",12,160,h-12,0x07FF,&lgfx::fonts::Font0);
  drawFittedMenuText(c,"KLICK: BACK",164,w-12,h-12,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
}

template <typename Canvas>
void drawMoonScreen(Canvas& c, const MoonCalendar::Snapshot* moon) {
  const int w=c.width();
  constexpr uint16_t BLUE=0x001F, CYAN=0x07FF, GREEN=0x07E0;
  constexpr uint16_t WHITE_TEXT=0xFFFF, MUTED_TEXT=0x8410, MOON_GOLD=0xFFE0;
  c.fillScreen(BLACK);
  c.drawRoundRect(3,3,w-6,164,6,BLUE);
  c.setTextDatum(TL_DATUM);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.setTextColor(CYAN,BLACK);
  c.drawString("MONDKALENDER",12,8);
  c.drawFastHLine(10,28,w-20,BLUE);
  if (!moon || !moon->valid) {
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    c.setTextColor(MUTED_TEXT,BLACK);
    c.drawString("Warte auf gueltige Uhrzeit",18,65);
    c.setFont(&lgfx::fonts::Font2);
    drawFittedMenuText(c,"WLAN-Zeitsynchronisation erforderlich",18,w-12,91,MUTED_TEXT,&lgfx::fonts::Font2);
    drawFittedMenuText(c,"KLICK: BACK",164,w-12,151,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
    return;
  }

  const int cx=66, cy=87, radius=34;
  c.fillCircle(cx,cy,radius,MOON_GOLD);
  const float phase=moon->phase;
  if (phase < 0.03f || phase > 0.97f) {
    c.fillCircle(cx,cy,radius,0x2104);
  } else if (!(phase > 0.47f && phase < 0.53f)) {
    const int offset=static_cast<int>(4.0f*radius*
      (phase < 0.5f ? -phase : (1.0f-phase)));
    c.fillCircle(cx+offset,cy,radius,0x2104);
  }
  c.drawCircle(cx,cy,radius,MOON_GOLD);

  c.setTextColor(GREEN,BLACK);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.drawString(moon->phaseName,119,42);
  char value[32];
  snprintf(value,sizeof(value),"%u%% beleuchtet",moon->illuminationPercent);
  c.setTextColor(WHITE_TEXT,BLACK);
  c.setFont(&lgfx::fonts::FreeSans9pt7b);
  c.drawString(value,119,66);
  snprintf(value,sizeof(value),"Mondalter: %.1f Tage",moon->ageDays);
  c.setFont(&lgfx::fonts::Font2);
  c.setTextColor(MUTED_TEXT,BLACK);
  c.drawString(value,119,88);

  auto drawEvent = [&](const char* label, time_t epoch, int y) {
    struct tm local{};
    char dateText[28]="--";
    if (epoch > 0 && localtime_r(&epoch,&local)) {
      strftime(dateText,sizeof(dateText),"%d.%m. %H:%M", &local);
    }
    c.setFont(&lgfx::fonts::Font0);
    c.setTextColor(CYAN,BLACK);
    c.drawString(label,12,y);
    c.setTextColor(WHITE_TEXT,BLACK);
    c.drawRightString(dateText,w-12,y);
  };
  drawEvent("NAECHSTER VOLLMOND",moon->nextFullMoon,119);
  drawEvent("NAECHSTER NEUMOND",moon->nextNewMoon,139);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(MUTED_TEXT,BLACK);
  c.drawString("Zeiten: Lokalzeit",12,153);
  drawFittedMenuText(c,"KLICK: BACK",164,w-12,153,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
}

template <typename Canvas>
void drawFrequencyKeypad(Canvas& c, const FrequencyKeypad::View& view) {
  const int boxX=6, boxY=2, boxW=308, boxH=166;
  const uint16_t frameBlue=0x001F, brightBlue=0x07FF;
  c.fillRect(boxX,boxY,boxW,boxH,BLACK);
  c.drawRoundRect(boxX,boxY,boxW,boxH,4,frameBlue);
  c.drawRoundRect(boxX+1,boxY+1,boxW-2,boxH-2,3,frameBlue);

  const int displayH=26;
  c.fillRect(boxX+8,boxY+15,boxW-100,displayH,BLACK);
  c.drawRoundRect(boxX+8,boxY+15,boxW-100,displayH,2,view.rangeError?0xF800:frameBlue);
  c.setTextDatum(MC_DATUM);
  c.setTextColor(view.rangeError?0xF800:brightBlue,BLACK);
  char displayBuf[24];
  snprintf(displayBuf,sizeof(displayBuf),"%s %s",
    view.input[0]?view.input:"---",view.inputInMHz?"MHz":"kHz");
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  drawFittedMenuText(c, displayBuf, boxX+12, boxX+boxW-96, boxY+21, view.rangeError ? 0xF800 : brightBlue, &lgfx::fonts::FreeSansBold9pt7b, MenuTextAlign::Center);

  const int modeX=boxX+boxW-88, modeY=boxY+15, modeW=80, modeH=displayH;
  const bool modeSelected=view.index==16;
  if(modeSelected) {
    c.fillRoundRect(modeX,modeY,modeW,modeH,2,brightBlue);
    c.setTextColor(BLACK,brightBlue);
  } else {
    c.fillRoundRect(modeX,modeY,modeW,modeH,2,0x1084);
    c.setTextColor(brightBlue,0x1084);
  }
  c.drawRoundRect(modeX,modeY,modeW,modeH,2,frameBlue);
  static const char* const modes[]={"FM","LSB","USB","AM"};
  c.setTextDatum(MC_DATUM);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.drawString(modes[view.mode&3],modeX+modeW/2,modeY+modeH/2);

  static const char* const keys[16]={
    "1","2","3","BS","4","5","6","0",
    "7","8","9",".","OK","UNIT","","BACK"
  };
  const int startX=boxX+8,startY=boxY+45,btnW=68,btnH=27,gapX=5,gapY=2;
  for(int i=0;i<16;++i) {
    if(i==14) continue;
    const int col=i%4,row=i/4;
    const int x=startX+col*(btnW+gapX),y=startY+row*(btnH+gapY);
    const bool selected=i==view.index;
    if(selected) {
      c.fillRoundRect(x,y,btnW,btnH,3,brightBlue);
      c.drawRoundRect(x,y,btnW,btnH,3,0xFFFF);
      c.setTextColor(BLACK,brightBlue);
    } else {
      c.fillRoundRect(x,y,btnW,btnH,3,0x0841);
      c.drawRoundRect(x,y,btnW,btnH,3,frameBlue);
      c.drawRoundRect(x+1,y+1,btnW-2,btnH-2,2,frameBlue);
      c.setTextColor(brightBlue,0x0841);
    }
    c.setTextDatum(MC_DATUM);
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    const char* label=i==13?(view.inputInMHz?"MHz":"kHz"):keys[i];
    c.drawString(label,x+btnW/2,y+btnH/2);
  }
}

// The notice is driven by the existing nonblocking Wi-Fi state machine.
// It does not own timers, connections, decoder or audio resources.
template <typename Canvas>
void drawWifiNoticeOverlay(Canvas& c,const WifiNoticeView& n) {
  constexpr int w=272,h=100;
  const int x=(c.width()-w)/2,y=(c.height()-h)/2;
  constexpr uint16_t bg=0x0821,cyan=0x07FF,white=0xFFFF;
  using State=WifiClient::UiConnection;
  const auto state=static_cast<State>(n.kind);
  const char* title="WLAN";
  const char* message="";
  switch(state) {
    case State::Connecting: title="WLAN VERBINDUNG"; message="Verbindung wird aufgebaut..."; break;
    case State::Connected: title="WLAN VERBUNDEN"; message=n.ssid; break;
    case State::Setup: title="WLAN SETUP"; message=n.ssid; break;
    case State::NoProfile: title="WLAN NICHT VERBUNDEN"; message="Kein Netzwerk gespeichert"; break;
    case State::Failed: title="WLAN NICHT VERBUNDEN"; message="Verbindung fehlgeschlagen"; break;
    default: return;
  }
  c.fillRect(x,y,w,h,bg);
  c.drawRoundRect(x,y,w,h,7,cyan);
  drawFittedMenuText(c,title,x+8,x+w-8,y+9,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
  drawFittedMenuText(c,message,x+8,x+w-8,y+32,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
  if(state==State::Connected || state==State::Setup) {
    drawFittedMenuText(c,n.ip,x+8,x+w-8,y+54,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    if(n.mdns) drawFittedMenuText(c,WifiClient::localHostName(),x+8,x+w-8,y+80,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
  } else if(state==State::Connecting) {
    drawFittedMenuText(c,"BITTE WARTEN",x+8,x+w-8,y+80,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
  } else if(n.ip && n.ip[0]) {
    drawFittedMenuText(c,"SETUP-WLAN VERFÜGBAR",x+8,x+w-8,y+64,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    drawFittedMenuText(c,n.ip,x+8,x+w-8,y+80,white,&lgfx::fonts::Font0,MenuTextAlign::Center);
  }
  c.setTextDatum(TL_DATUM);
}

// Compact, opaque value panel on the current radio frame. Drawing into the
// same canvas as the radio (before the transfer) avoids intermediate frames.
template <typename Canvas>
void drawRadioValueOverlay(Canvas& c, uint8_t page, uint8_t selection, uint8_t volume,
                           uint8_t brightness, const RadioSnapshot& r, uint8_t themeIndex) {
  if (page == MiniOsMenu::kQuickOverlayPage) {
    drawQuickMenuOverlay(c, themeIndex, selection);
    return;
  }
  constexpr uint16_t bg=0x0821, cyan=0x07FF, blue=0x001F, white=0xFFFF;
  constexpr int w=272,h=100;
  const int x=(c.width()-w)/2, y=(c.height()-h)/2;
  const char* title="RADIO";
  char value[64]={}, detail[64]={};
  const char* shown=value;
  int barMax=0,barValue=0;
  bool back=selection==0;
  bool freqLine=false, squelch=false;
  if (page==1 || page==2) {
    title=page==1?"LAUTSTÄRKE":"HELLIGKEIT";
    snprintf(value,sizeof(value),"%u",static_cast<unsigned>(page==1?volume:brightness));
    barMax=page==1?63:245; barValue=page==1?volume:brightness-10;
    back=false;
  } else if (page==MiniOsMenu::kBfoPage) {
    title="BFO"; snprintf(value,sizeof(value),"%+d Hz",static_cast<int>(r.bfoOffsetHz));
    barMax=16000; barValue=abs(static_cast<int>(r.bfoOffsetHz)); back=false;
  } else if (page==MiniOsMenu::kFrequencyLinePage) {
    title="FREQUENZ-LINE"; freqLine=true; back=false;
    const bool ssb=r.modulation==RadioModulation::USB || r.modulation==RadioModulation::LSB;
    if(r.modulation==RadioModulation::FM) snprintf(value,sizeof(value),"%.3f MHz",r.frequencyKHz/1000.0f);
    else if(ssb) snprintf(value,sizeof(value),"%.3f kHz",r.frequencyKHz+r.bfoOffsetHz/1000.0f);
    else snprintf(value,sizeof(value),"%lu kHz",static_cast<unsigned long>(r.frequencyKHz));
    snprintf(detail,sizeof(detail),"SCHRITT: %lu %s",static_cast<unsigned long>(MiniOsMenu::frequencyLineStep(selection,r.modulation==RadioModulation::AM)),ssb?"Hz":"kHz");
  } else if (page==MiniOsMenu::kSquelchPage) {
    title="RAUSCHSPERRE"; squelch=true;
    if(back) shown="BACK";
    else {
      barMax=MiniOsMenu::kSquelchLimit; barValue=MiniOsMenu::squelchSelectionValue(selection);
      const char* mode=MiniOsMenu::squelchSelectionSnr(selection)?"SNR":"RSSI";
      if(barValue) snprintf(value,sizeof(value),"%u dB %s",static_cast<unsigned>(barValue),mode);
      else snprintf(value,sizeof(value),"OFF (%s)",mode);
    }
  } else if (page==8) {
    title="BAND";
    if(selection && selection<=BandManager::count()) {
      const auto& band=BandManager::at(selection-1);
      shown=band.name;
      snprintf(detail,sizeof(detail),"%lu - %lu kHz",static_cast<unsigned long>(band.minimumKHz),static_cast<unsigned long>(band.maximumKHz));
    } else shown="BACK";
  } else if (page==10 || page==17 || page==27) {
    static const char* const themes[]={"BACK","Classic","TEF Blue","Amber"};
    static const char* const cpu[]={"BACK","Auto","80 MHz","160 MHz","240 MHz"};
    static const char* const patches[]={"BACK","Standard","Experimental V1","Experimental V2"};
    if(page==10) { title="THEMEN"; shown=selection<4?themes[selection]:"BACK"; }
    else if(page==17) { title="CPU-PROFIL"; shown=selection<5?cpu[selection]:"BACK"; }
    else { title="DSP PATCHES"; shown=selection<4?patches[selection]:"BACK"; }
  } else {
    auto list=MiniOsMenu::choiceList(page);
    if(!list.count) list=MiniOsMenu::radioChoiceList(page,BandManager::current().type==RadioBandType::FM,
      r.modulation==RadioModulation::USB || r.modulation==RadioModulation::LSB,
      r.frequencyKHz>=1800 && r.frequencyKHz<=30000);
    if(list.count) {
      title=list.title; shown=selection<list.count?list.choices[selection].label:"BACK";
      if(page==MiniOsMenu::kUtcOffsetPage && selection>0)
        snprintf(detail,sizeof(detail),"Nur Ortszeit; UTC unverändert");
      else if(page==MiniOsMenu::kTcpPortPage && selection==2)
        snprintf(detail,sizeof(detail),"Nur vertrauenswürdiges WLAN");
      if(page==MiniOsMenu::kSoftMutePage && selection>0 && selection<list.count) {
        barMax=12; barValue=list.choices[selection].value;
      }
    }
  }
  // Fill the entire bounding rectangle: not even corner pixels leak the radio
  // through when the same panel is updated without a framebuffer.
  c.fillRect(x,y,w,h,bg);
  c.drawRoundRect(x,y,w,h,7,cyan);
  drawFittedMenuText(c,title,x+8,x+w-8,y+9,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
  drawFittedMenuText(c,shown,x+8,x+w-8,y+31,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
  if(barMax>0) {
    c.fillRoundRect(x+18,y+66,w-36,8,4,0x39E7);
    const int width=constrain(barValue,0,barMax)*(w-36)/barMax;
    if(width>0) c.fillRoundRect(x+18,y+66,width,8,4,white);
  } else if(detail[0]) {
    drawFittedMenuText(c,detail,x+8,x+w-8,y+62,white,&lgfx::fonts::Font0,MenuTextAlign::Center);
  } else c.drawFastHLine(x+12,y+75,w-24,blue);
  drawFittedMenuText(c,freqLine?"HALTEN+ DREHEN: STELLE":"DREHEN: ÄNDERN",x+8,x+w/2+12,y+85,cyan,&lgfx::fonts::Font0);
  drawFittedMenuText(c,back?"KLICK: BACK":(squelch?"KLICK: OK / LANG: MODUS":"KLICK: OK"),
    x+w/2+12,x+w-8,y+85,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  c.setTextDatum(TL_DATUM);
}

// Multi-field editor, not another synthetic radio menu. The only commit
// action is a deliberate click on SPEICHERN; BACK/language hint is visible.
template <typename Canvas>
void drawUtcDateTime(Canvas& c,const UtcDateTimeEditor::State& e) {
  constexpr uint16_t bg=0x0000,cyan=0x07FF,blue=0x001F,white=0xFFFF,yellow=0xFFE0;
  using Field=UtcDateTimeEditor::Field;
  c.fillScreen(bg); c.drawRect(8,6,304,143,cyan); c.drawRect(9,7,302,141,blue);
  drawFittedMenuText(c,"DATUM-ZEIT (UTC)",12,308,9,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
  c.drawFastHLine(10,34,300,blue);
  if(e.blocked) {
    drawFittedMenuText(c,"WLAN AUSSCHALTEN",18,302,55,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,"Kein aktiver Decoder",18,302,80,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,"BACK",18,302,118,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,"KLICK: BACK",12,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    return;
  }
  char date[16],time[16];
  snprintf(date,sizeof(date),"%04u-%02u-%02u",static_cast<unsigned>(e.year),static_cast<unsigned>(e.month),static_cast<unsigned>(e.day));
  snprintf(time,sizeof(time),"%02u:%02u:%02u",static_cast<unsigned>(e.hour),static_cast<unsigned>(e.minute),static_cast<unsigned>(e.second));
  drawFittedMenuText(c,date,18,302,43,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
  drawFittedMenuText(c,time,18,302,75,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
  static const char* const fields[]={"JAHR","MONAT","TAG","STUNDE","MINUTE","SEKUNDE","SPEICHERN","BACK"};
  const uint8_t field=static_cast<uint8_t>(e.field);
  if(field<6) {
    drawFittedMenuText(c,fields[field],18,302,110,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,"DREHEN: ÄNDERN",12,150,151,cyan,&lgfx::fonts::Font0);
    drawFittedMenuText(c,"KLICK: WEITER",154,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  } else {
    drawFittedMenuText(c,e.field==Field::Save?"SPEICHERN":"BACK",18,302,110,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,"DREHEN: SPEICHERN/BACK",12,180,151,cyan,&lgfx::fonts::Font0);
    drawFittedMenuText(c,"KLICK: OK",184,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  }
  drawFittedMenuText(c,e.error?"UNGÜLTIGE ZEIT":"UTC PRÜFEN (FT8) / LANG: BACK",12,308,135,e.error?yellow:cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
}

template <typename Canvas>
void drawMenu(Canvas& canvas, uint8_t page, uint8_t selection, uint8_t volume, uint8_t brightness, uint8_t layoutMode, RadioModulation modulation, uint32_t frequencyKHz, int16_t bfoOffsetHz, uint8_t themeIndex, bool sliderAdjustmentActive, uint8_t wifiMode, bool wifiConnected, const char* wifiSsid, const char* wifiIp, bool usbLoggingEnabled, const WeatherService::Snapshot* weatherSnapshot, const MoonCalendar::Snapshot* moonSnapshot) {
  const int w = canvas.width();
  const int h = canvas.height();
  const MiniOsMenu::MenuId catalogMenu = page == 0 ? MiniOsMenu::MenuId::Main :
    page == 46 ? MiniOsMenu::MenuId::Programmes : page == 47 ? MiniOsMenu::MenuId::Decoder :
    page == 48 ? MiniOsMenu::MenuId::RfMonitor : page == 49 ? MiniOsMenu::MenuId::Settings : MiniOsMenu::MenuId::Invalid;
  if (page == 18) { drawWeatherScreen(canvas, weatherSnapshot, selection); return; }
  if (page == 20) { drawMoonScreen(canvas, moonSnapshot); return; }
  if (page == MiniOsMenu::kAboutPage) { drawAtsAbout(canvas, selection); return; }
  if (page == MiniOsMenu::kWifiInfoPage) { drawAtsWifiInfo(canvas, wifiMode, wifiConnected, wifiSsid, wifiIp); return; }
  if (page == MiniOsMenu::kFrequencyLinePage) {
    constexpr uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    const bool ssb = modulation == RadioModulation::USB || modulation == RadioModulation::LSB;
    canvas.fillScreen(0x0000);
    canvas.drawRect(8,6,304,143,cyan); canvas.drawRect(9,7,302,141,blue);
    canvas.fillRect(8,7,4,22,cyan);
    drawAtsPopupHeader(canvas,"MENÜ","FREQUENZ-LINE");
    canvas.drawFastHLine(10,34,300,blue);
    canvas.drawRoundRect(20,48,280,88,8,cyan);
    char value[48], step[48];
    if (modulation == RadioModulation::FM) snprintf(value,sizeof(value),"%.3f MHz",frequencyKHz/1000.0f);
    else if (ssb) snprintf(value,sizeof(value),"%.3f kHz",frequencyKHz+bfoOffsetHz/1000.0f);
    else snprintf(value,sizeof(value),"%lu kHz",static_cast<unsigned long>(frequencyKHz));
    snprintf(step,sizeof(step),"SCHRITT: %lu %s",static_cast<unsigned long>(MiniOsMenu::frequencyLineStep(selection,modulation==RadioModulation::AM)),ssb?"Hz":"kHz");
    drawFittedMenuText(canvas,step,28,292,60,0xBDF7,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(canvas,value,28,292,88,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
    drawFittedMenuText(canvas,"GEDRÜCKT DREHEN: STELLE",12,308,135,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    drawFittedMenuText(canvas,"DREHEN: FREQUENZ",12,160,151,cyan,&lgfx::fonts::Font0);
    drawFittedMenuText(canvas,"KLICK: EXIT",164,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
    return;
  }
  if (page == MiniOsMenu::kBfoPage || page == MiniOsMenu::kSquelchPage) {
    const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    const bool bfo = page == MiniOsMenu::kBfoPage;
    const char* title = bfo ? "BFO" : "RAUSCHSPERRE";
    canvas.fillScreen(0x0000);
    canvas.drawRect(8, 6, 304, 143, cyan);
    canvas.drawRect(9, 7, 302, 141, blue);
    canvas.fillRect(8, 7, 4, 22, cyan);
    drawAtsPopupHeader(canvas, "MENÜ", title);
    canvas.drawFastHLine(10, 34, 300, blue);
    canvas.drawRoundRect(20, 48, 280, 88, 8, cyan);
    drawFittedMenuText(canvas, title, 28, 292, 60, 0xBDF7, &lgfx::fonts::Font2, MenuTextAlign::Center);
    char value[40];
    int barValue = 0, barMax = bfo ? 16000 : MiniOsMenu::kSquelchLimit;
    if (bfo) {
      snprintf(value, sizeof(value), "%+d Hz", static_cast<int>(bfoOffsetHz));
      barValue = abs(static_cast<int>(bfoOffsetHz));
    } else if (selection == 0) snprintf(value, sizeof(value), "BACK");
    else {
      barValue = MiniOsMenu::squelchSelectionValue(selection);
      const char* mode = MiniOsMenu::squelchSelectionSnr(selection) ? "SNR" : "RSSI";
      if (barValue) snprintf(value, sizeof(value), "%u dB %s", static_cast<unsigned>(barValue), mode);
      else snprintf(value, sizeof(value), "OFF (%s)", mode);
    }
    drawFittedMenuText(canvas, value, 28, 292, 86, white, &lgfx::fonts::Font4, MenuTextAlign::Center);
    if (bfo || selection) {
      canvas.fillRoundRect(42, 116, 236, 8, 4, 0x39E7);
      const int barWidth = constrain(barValue, 0, barMax) * 236 / barMax;
      if (barWidth) canvas.fillRoundRect(42, 116, barWidth, 8, 4, white);
    }
    canvas.drawFastHLine(10, 143, 300, blue);
    drawFittedMenuText(canvas, bfo ? "DREHEN: ÄNDERN" : "DREHEN: WERT/BACK", 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, bfo ? "KLICK: EXIT" : (selection ? "KLICK: OK / LANG: MODUS" : "KLICK: BACK"), 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }
  // Use one direct value view for settings, UI design and the Squelch selector.
  // Choice table controls both the encoder bounds and the applied values.
  auto choices = MiniOsMenu::choiceList(page);
  if (!choices.count) choices = MiniOsMenu::radioChoiceList(page, BandManager::current().type == RadioBandType::FM,
    modulation == RadioModulation::USB || modulation == RadioModulation::LSB,
    frequencyKHz >= 1800 && frequencyKHz <= 30000);
  if (choices.count) {
    const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    canvas.fillScreen(0x0000);
    if (!choices.settings) {
      canvas.drawRect(8, 6, 304, 143, cyan);
      canvas.drawRect(9, 7, 302, 141, blue);
    }
    canvas.fillRect(8, 7, 4, 22, cyan);
    drawAtsPopupHeader(canvas, choices.settings ? "EINSTELLUNGEN" : "MENÜ", choices.title);
    canvas.drawFastHLine(10, 34, 300, blue);
    if (choices.settings) canvas.fillRoundRect(20, 48, 280, 88, 8, 0x0821);
    canvas.drawRoundRect(20, 48, 280, 88, 8, cyan);
    drawFittedMenuText(canvas, choices.title, 28, 292, 60, 0xBDF7, &lgfx::fonts::Font2, MenuTextAlign::Center);
    drawFittedMenuText(canvas, selection < choices.count ? choices.choices[selection].label : "BACK",
      28, 292, 88, white, &lgfx::fonts::Font4, MenuTextAlign::Center);
    if (page == MiniOsMenu::kSoftMutePage && selection > 0 && selection < choices.count) {
      canvas.fillRoundRect(42, 116, 236, 8, 4, 0x39E7);
      const int width = choices.choices[selection].value * 236 / 12;
      if (width > 0) canvas.fillRoundRect(42, 116, width, 8, 4, white);
    }
    canvas.drawFastHLine(10, 143, 300, blue);
    drawFittedMenuText(canvas, "DREHEN: ÄNDERN/BACK", 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, selection == 0 ? "KLICK: BACK" : "KLICK: OK", 164, 308, 151, cyan,
      &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }
  // ATS Mini Dev main-menu order. Port-pending functions remain visible with a trailing '*'.
  static const char* const mainItems[] = {
    "LAUTSTÄRKE", "KEYPAD", "BAND", "MODULATION", "BFO", "STEPS", "SUCHE",
    "SCANNEN", "SPEICHER", "RAUSCHSPERRE", "BANDBREITE", "FREQUENZ-LINE",
    "AGC/DÄMPFUNG", "SOFT-MUTE", "DUAL RX", "VFO A/B",
    "VHF SPEKTRUM", "ALL BAND SPEKTRUM", "UI LAYOUTS", "PROGRAMME",
    "EINSTELLUNGEN", "ZURÜCK"
  };
  static const char* const programmesItems[] = {
    "DECODER", "RF-MONITOR", "CW TRAINER *", "HF BANDMONITOR *", "FM-DX *",
    "EiBi ON AIR *", "WETTERBERICHT", "MONDKALENDER", "ZURÜCK"
  };
  static const char* const decoderItems[] = {
    "ZURÜCK", "DECODER-FREQUENZEN", "CW-DECODER *", "RTTY-DECODER *",
    "FT8 ORIGINAL", "FT8 FFT", "NAVTEX *"
  };
  static const char* const rfMonitorItems[] = {
    "RF-WATERFALL *", "SIGNALHISTORIE *", "BANDMONITOR *", "ZURÜCK"
  };
  static const char* const volumeItems[] = {
    "Zurück", "Lautstärke", "Stumm (später)"
  };
  static const char* const displayItems[] = {
    "Zurück", "Display-Helligkeit", "Layout", "Farbschema"
  };
  static const char* const fmLayoutItems[] = { "Zurück", "DAB Style", "TEF6686 -FM Version", "Decoder", "Live FFT Waterfall" };
  static const char* const amLayoutItems[] = { "Zurück", "HJB", "Decoder / Wasserfall", "TinyRadio", "TEF6686 - KW/MW/LW" };
  static const char* const decoderCategoryItems[] = {
    "Zurück", kDecoderFrequencyCategories[0].nameDe, kDecoderFrequencyCategories[1].nameDe,
    kDecoderFrequencyCategories[2].nameDe, kDecoderFrequencyCategories[3].nameDe,
    kDecoderFrequencyCategories[4].nameDe, kDecoderFrequencyCategories[5].nameDe,
    kDecoderFrequencyCategories[6].nameDe, kDecoderFrequencyCategories[7].nameDe,
    kDecoderFrequencyCategories[8].nameDe, kDecoderFrequencyCategories[9].nameDe,
    kDecoderFrequencyCategories[10].nameDe, kDecoderFrequencyCategories[11].nameDe,
    kDecoderFrequencyCategories[12].nameDe
  };
  static const char* const bfoItems[] = { "Zurück", "BFO einstellen" };
  static const char* const patchProfileItems[] = { "Zurück", "Standard", "Experimental V1", "Experimental V2" };
  static const char* const radioItems[] = {
    "Zurück", "Modulation", "Band wählen", "Bandbreite", "Schrittweite",
    "Empfangseinstellungen", "SSB / BFO", "DSP-Patch"
  };
  static const char* const radioSettingsItems[] = { "Zurück", "AGC Auto", "AGC Manuell 0", "AGC Manuell 8", "AGC Manuell 16", "AGC Manuell 24", "Soft Mute 0 dB", "Soft Mute 4 dB", "Soft Mute 8 dB", "Soft Mute 12 dB" };
  // AVC menu options are intentionally disabled for now; retain the radio feature for possible later reactivation.
  static const char* const themeItems[] = { "Zurück", "Classic", "TEF Blue", "Amber" };
  static const char* const cpuProfileItems[] = { "Zurück", "Auto", "80 MHz", "160 MHz", "240 MHz" };
  static const char* const systemItems[] = {
    "Zurück", "Anzeige", "CPU-Profil", "Systeminfo (später)", "Dateimanager",
    "UTC+01:00 * (Sommer +02:00)", "UKW / FM Layouts", "KW / MW / LW Layouts",
    "EiBi Fahrplan laden", "WLAN"
  };
  const char* const* items = mainItems;
  uint8_t count = sizeof(mainItems) / sizeof(mainItems[0]);
  const char* title = "MENÜ";
  switch (page) {
    case 49: count=MiniOsMenu::menuEntryCount(MiniOsMenu::kSettingsMenuEntries); title="EINSTELLUNGEN"; break;
    case 46: items=programmesItems; count=sizeof(programmesItems)/sizeof(programmesItems[0]); title="PROGRAMME"; break;
    case 47: items=decoderItems; count=sizeof(decoderItems)/sizeof(decoderItems[0]); title="DECODER"; break;
    case 48: items=rfMonitorItems; count=sizeof(rfMonitorItems)/sizeof(rfMonitorItems[0]); title="RF-MONITOR"; break;
    case 26: items=decoderCategoryItems; count=sizeof(decoderCategoryItems)/sizeof(decoderCategoryItems[0]); title="DECODER-KATEGORIEN"; break;
    case 1: items=volumeItems; count=sizeof(volumeItems)/sizeof(volumeItems[0]); title="AUDIO"; break;
    case 2: items=displayItems; count=sizeof(displayItems)/sizeof(displayItems[0]); title="ANZEIGE"; break;
    case 14: items=fmLayoutItems; count=sizeof(fmLayoutItems)/sizeof(fmLayoutItems[0]); title="UKW / FM LAYOUTS"; break;
    case 15: items=amLayoutItems; count=sizeof(amLayoutItems)/sizeof(amLayoutItems[0]); title="KW / MW / LW LAYOUTS"; break;
    case 3: items=radioItems; count=sizeof(radioItems)/sizeof(radioItems[0]); title="RADIO"; break;
    case 4: items=MiniOsMenu::kWifiMenuLabels; count=MiniOsMenu::menuEntryCount(MiniOsMenu::kWifiMenuLabels); title="WLAN-VERBINDUNG"; break;
    case 5: items=systemItems; count=sizeof(systemItems)/sizeof(systemItems[0]); title="EINSTELLUNGEN"; break;
    case 17: items=cpuProfileItems; count=sizeof(cpuProfileItems)/sizeof(cpuProfileItems[0]); title="CPU-PROFIL"; break;
    case 8: count=static_cast<uint8_t>(BandManager::count()+1); title="BAND WÄHLEN"; break;
    case 11: items=radioSettingsItems; count=sizeof(radioSettingsItems)/sizeof(radioSettingsItems[0]); title="AGC / SOFT-MUTE"; break;
    case 12: items=bfoItems; count=sizeof(bfoItems)/sizeof(bfoItems[0]); title="SSB / BFO"; break;
    case 27: items=patchProfileItems; count=sizeof(patchProfileItems)/sizeof(patchProfileItems[0]); title="DSP PATCHES"; break;
    case 10: items=themeItems; count=sizeof(themeItems)/sizeof(themeItems[0]); title="THEMEN"; break;
    default: break;
  }

  if (const auto* catalog = MiniOsMenu::findMenuDefinition(catalogMenu))
    count = static_cast<uint8_t>(catalog->entryCount);

  // ATS-style parameter popups for the two live sliders.
  if ((page == 1 || page == 2) && selection == 1 && sliderAdjustmentActive) {
    const bool volumePopup = page == 1;
    const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    // ATS uses a complete black slider screen, never a stale radio frame.
    canvas.fillScreen(0x0000);
    canvas.fillRect(8, 7, 4, 22, cyan);
    drawFittedMenuText(canvas, volumePopup ? "MENÜ / LAUTSTÄRKE" : "EINSTELLUNGEN / HELLIGKEIT",
      18, 306, 8, white, &lgfx::fonts::Font2);
    canvas.drawFastHLine(10, 34, 300, blue);
    canvas.fillRoundRect(24, 51, 272, 78, 8, 0x0821);
    canvas.drawRoundRect(24, 51, 272, 78, 8, cyan);
    drawMenuDigitalText(canvas, volumePopup ? "Lautstärke" : "Helligkeit",
      42, 62, white, &lgfx::fonts::Font2);
    char valueText[8];
    snprintf(valueText, sizeof(valueText), "%u", static_cast<unsigned>(volumePopup ? volume : brightness));
    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(white, BLACK);
    canvas.setFont(&lgfx::fonts::Font4);
    canvas.drawString(valueText, 274, 56);
    canvas.fillRoundRect(42, 103, 236, 10, 5, 0x39E7);
    const int maximum = volumePopup ? 63 : 255;
    const int minimum = volumePopup ? 0 : 10;
    const int current = volumePopup ? volume : brightness;
    const int width = constrain(current - minimum, 0, maximum - minimum) * 236 / (maximum - minimum);
    if (width > 0) canvas.fillRoundRect(42, 103, width, 10, 5, white);
    drawFittedMenuText(canvas, "DREHEN: EINSTELLEN", 12, 160, 151, cyan, &lgfx::fonts::Font2);
    drawFittedMenuText(canvas, volumePopup ? "KLICK: BESTÄTIGEN" : "KLICK: ZURÜCK", 164, 308,
      151, cyan, &lgfx::fonts::Font2, MenuTextAlign::Right);
    return;
  }

  // ATS Mini Dev full-screen lists use three visible rows, numbered entries,
  // an outline-only selection, and a narrow right-side scroll indicator.
  const bool fullScreenList = page == 0 || page == 5 || page == 14 ||
    page == 15 || page == 26 || (page >= 46 && page <= 49);
  if (fullScreenList) {
    const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    constexpr int visibleRows = 3;
    const int first = max(0, min(static_cast<int>(count) - visibleRows, static_cast<int>(selection) - 1));
    canvas.fillScreen(0x0000);
    canvas.drawRect(8, 6, 304, 143, cyan);
    canvas.drawRect(9, 7, 302, 141, blue);
    canvas.fillRect(8, 7, 4, 22, cyan);
    drawFittedMenuText(canvas, title, 18, 162, 10, white, &lgfx::fonts::Font2);
    drawFittedMenuText(canvas, "ATS MINI", 164, 236, 14, 0xBDF7, &lgfx::fonts::Font0);
    char counter[16];
    snprintf(counter, sizeof(counter), "%02u / %02u",
      static_cast<unsigned>(selection + 1), static_cast<unsigned>(count));
    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(cyan, BLACK);
    canvas.setFont(&lgfx::fonts::Font2);
    canvas.drawString(counter, 308, 10);
    canvas.drawFastHLine(10, 34, 300, blue);

    for (int row = 0; row < visibleRows; ++row) {
      const int item = first + row;
      if (item >= count) break;
      const int y = 40 + row * 36;
      const bool active = item == selection;
      if (active) {
        canvas.drawRoundRect(9, y, 298, 31, 3, cyan);
        canvas.drawRoundRect(10, y + 1, 296, 29, 2, blue);
        canvas.fillRect(9, y + 3, 3, 25, cyan);
        canvas.fillRect(304, y + 3, 3, 25, cyan);
      }
      char number[5];
      snprintf(number, sizeof(number), "%02d", item + 1);
      drawMenuDigitalText(canvas, number, 18, y + 8, active ? white : cyan, &lgfx::fonts::Font2);
      const MiniOsMenu::MenuEntryDefinition* setting = MiniOsMenu::menuEntryAt(catalogMenu, item);
      const char* label = setting ? setting->label : ((items && item < count) ? items[item] : "");
      char settingLabel[80];
      if (setting && setting->availability == MiniOsMenu::AvailabilityId::PortPending && !strchr(label, '*')) {
        snprintf(settingLabel, sizeof(settingLabel), "%s *", label);
        label = settingLabel;
      }
      if (setting && setting->id == MiniOsMenu::MenuEntryId::SettingsUsbLogging) {
        snprintf(settingLabel, sizeof(settingLabel), "USB-LOGGING: %s", usbLoggingEnabled ? "EIN" : "AUS");
        label = settingLabel;
      }
      const bool hasSubmenu = setting && (setting->kind == MiniOsMenu::MenuEntryKind::Submenu ||
        setting->id == MiniOsMenu::MenuEntryId::DecoderFrequencies);
      char value[24] = "";
      if (page == 0) {
        switch (item) {
          case 0: snprintf(value, sizeof(value), "%u", static_cast<unsigned>(volume)); break;
          case 2: snprintf(value, sizeof(value), "%s", BandManager::current().name); break;
          case 3: snprintf(value, sizeof(value), "%s", modulation == RadioModulation::FM ? "FM" :
            (modulation == RadioModulation::LSB ? "LSB" : (modulation == RadioModulation::USB ? "USB" : "AM"))); break;
          default: break;
        }
      }
      if (hasSubmenu) snprintf(value, sizeof(value), ">");
      const int valueWidth = value[0] ? menuTextWidth(canvas, value, &lgfx::fonts::Font2) : 0;
      const int labelRight = valueWidth ? max(90, 291 - valueWidth) : 302;
      drawFittedMenuText(canvas, label, 52, labelRight, y + 8, white, &lgfx::fonts::Font2);
      if (valueWidth)
        drawFittedMenuText(canvas, value, labelRight + 3, 298, y + 8, active ? white : cyan,
          &lgfx::fonts::Font2, MenuTextAlign::Right);
      canvas.drawFastHLine(52, y + 31, 255, blue);
    }
    canvas.drawFastVLine(313, 40, 105, blue);
    const int thumbY = 40 + (count > visibleRows ? static_cast<int>(selection) * 80 / (count - 1) : 0);
    canvas.fillRoundRect(311, thumbY, 5, 25, 2, cyan);
    drawFittedMenuText(canvas, "DREHEN: WÄHLEN", 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, "KLICK: OK", 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }

  // ATS-style RadioMenuPopup and SettingsPopup adapters. These remain full-screen
  // value dialogs; the compact in-radio RadioSidebar is a separate open task.
  const bool radioPopupPage = (page == 8 || page == 12);
  const bool settingsPopupPage = (page == 4 || page == 10 || page == 17 || page == 27);
  if ((radioPopupPage || settingsPopupPage) && selection < count) {
    const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    const char* popupLabel = page == 8 ? "BACK" : items[selection];
    if (page != 4 && selection == 0) popupLabel = "BACK";
    char dynamicLabel[72];
    if (page == 8 && selection > 0) {
      const RadioBandDefinition& band = BandManager::at(static_cast<uint8_t>(selection - 1));
      snprintf(dynamicLabel, sizeof(dynamicLabel), "%s", band.name);
      popupLabel = dynamicLabel;
    } else if (page == 10 && selection > 0 && selection - 1 == themeIndex) {
      snprintf(dynamicLabel, sizeof(dynamicLabel), "* %s", items[selection]);
      popupLabel = dynamicLabel;
    }
    canvas.fillScreen(0x0000);
    if (!settingsPopupPage) {
      canvas.drawRect(8, 6, 304, 143, cyan);
      canvas.drawRect(9, 7, 302, 141, blue);
    }
    canvas.fillRect(8, 7, 4, 22, cyan);
    drawAtsPopupHeader(canvas, settingsPopupPage ? "EINSTELLUNGEN" : "MENÜ", title);
    canvas.drawFastHLine(10, 34, 300, blue);
    if (settingsPopupPage) canvas.fillRoundRect(20, 48, 280, 88, 8, 0x0821);
    canvas.drawRoundRect(20, 48, 280, 88, 8, cyan);
    // Draw the parameter name once and its selected value once.
    drawFittedMenuText(canvas, title, 28, 292, 60, 0xBDF7, &lgfx::fonts::Font2, MenuTextAlign::Center);
    if (page == 8 && selection > 0) {
      drawFittedMenuText(canvas, popupLabel, 28, 292, 78, white, &lgfx::fonts::Font2, MenuTextAlign::Center);
      const RadioBandDefinition& band = BandManager::at(static_cast<uint8_t>(selection - 1));
      char detail[56];
      if (band.maximumKHz >= 1000) {
        snprintf(detail, sizeof(detail), "%.3f - %.3f MHz", band.minimumKHz / 1000.0f, band.maximumKHz / 1000.0f);
      } else {
        snprintf(detail, sizeof(detail), "%lu - %lu kHz", static_cast<unsigned long>(band.minimumKHz), static_cast<unsigned long>(band.maximumKHz));
      }
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(white, BLACK);
      canvas.setFont(&lgfx::fonts::FreeSans9pt7b);
      canvas.drawString(detail, 160, 96);
      char frequency[40];
      if (frequencyKHz >= 1000) snprintf(frequency, sizeof(frequency), "AKTUELL %.3f MHz", frequencyKHz / 1000.0f);
      else snprintf(frequency, sizeof(frequency), "AKTUELL %lu kHz", static_cast<unsigned long>(frequencyKHz));
      canvas.setFont(&lgfx::fonts::Font0);
      canvas.drawString(frequency, 160, 119);
    } else {
      drawFittedMenuText(canvas, popupLabel, 28, 292, settingsPopupPage ? 88 : 91, white,
        &lgfx::fonts::Font4, MenuTextAlign::Center);
    }
    canvas.drawFastHLine(10, 143, 300, blue);
    drawFittedMenuText(canvas, "DREHEN: ÄNDERN/BACK", 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, ((page == 4 && selection == MiniOsMenu::kWifiBackIndex) || (page != 4 && selection == 0)) ? "KLICK: BACK" :
      (settingsPopupPage ? "KLICK: AUSWÄHLEN" : "KLICK: OK"), 164, 308,
      151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }

  // Legacy Mini_OS action dialogs remain below this ATS full-screen-list adapter.
  const uint16_t menuBlue = 0x001F;
  const uint16_t menuCyan = 0x07FF;
  canvas.fillScreen(BLACK);
  canvas.fillRoundRect(3, 3, w-6, h-6, 5, BLACK);
  canvas.drawRoundRect(3, 3, w-6, h-6, 5, menuBlue);

  canvas.setTextColor(menuCyan, BLACK);
  canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  canvas.setTextDatum(TL_DATUM);
  canvas.drawString("ATS MINI OS", 12, 8);
  const int titleWidth=canvas.textWidth(title,&lgfx::fonts::FreeSansBold9pt7b);
  drawMenuDigitalText(canvas,title,w-12-titleWidth,8,menuCyan,&lgfx::fonts::FreeSansBold9pt7b);

  char counter[16];
  snprintf(counter, sizeof(counter), "%02u / %02u",
    static_cast<unsigned>(selection + 1), static_cast<unsigned>(count));
  canvas.setTextDatum(TR_DATUM);
  canvas.setFont(&lgfx::fonts::Font0);
  canvas.drawString(counter, w-12, 27);

  // Band page builds its labels from BandManager below; `items` still points
  // to the main-menu array here, which is shorter than the band list. Never
  // index that unrelated array while rendering the band selector.
  const char* selectedLabel = (page == 8) ? "Zurück" :
    ((selection < count) ? items[selection] : "");
  char displayLabel[72];
  snprintf(displayLabel, sizeof(displayLabel), "%s", selectedLabel);
  for (size_t i=0; displayLabel[i]; ++i) {
    if (displayLabel[i] >= 'a' && displayLabel[i] <= 'z')
      displayLabel[i] = static_cast<char>(displayLabel[i] - ('a' - 'A'));
  }
  if (page == 8 && selection > 0) {
    const RadioBandDefinition& band = BandManager::at(static_cast<uint8_t>(selection-1));
    snprintf(displayLabel, sizeof(displayLabel), "%s", band.name);
  }
  if ((page == 14 || page == 15) && selection > 0) {
    // Keep the currently selected layout marked, as in the Dev menu.
    const bool active = page == 14 ?
      ((selection == 1 && layoutMode == 0) || (selection == 2 && layoutMode == 2) ||
       (selection == 3 && layoutMode == 3) || (selection == 4 && layoutMode == 4) ||
       (selection == 5 && layoutMode == 5)) :
      ((selection == 1 && layoutMode == 1) || (selection == 2 && layoutMode == 4) ||
       (selection == 3 && layoutMode == 7) || (selection == 4 && layoutMode == 8) ||
       (selection == 5 && layoutMode == 9));
    if (active) {
      char marked[72];
      snprintf(marked, sizeof(marked), "* %s", displayLabel);
      snprintf(displayLabel, sizeof(displayLabel), "%s", marked);
    }
  }

  // Match the ATS Mini DEV menu: Orbitron digital lettering plus
  // explicit UTF-8 handling for Ä/Ö/Ü/ä/ö/ü/ß.
  // Keep the band name visually prominent; all ordinary menu entries use
  // compact text to avoid the oversized, crowded look on the 320x170 panel.
  const bool showBandRange = page == 8 && selection > 0;
  const lgfx::IFont* menuFont = showBandRange
    ? &lgfx::fonts::Orbitron_Light_24
    : &lgfx::fonts::FreeSansBold9pt7b;
  int labelWidth=canvas.textWidth(displayLabel,menuFont);
  if(labelWidth>w-28) {
    menuFont=&lgfx::fonts::Font0;
    labelWidth=canvas.textWidth(displayLabel,menuFont);
  }
  const bool showLevel = (page == 1 && selection == 1) || (page == 2 && selection == 1);
  const bool showWifiInfo = page == 4;
  const int labelY = showWifiInfo ? 58 : (showLevel ? 101 : (showBandRange ? 53 : (h/2)-12));
  const int labelX=(w-labelWidth)/2;
  drawMenuDigitalText(canvas,displayLabel,labelX,labelY,menuCyan,menuFont);

  // Show the selected band's exact configured limits below its name.
  // BandManager stores every limit in kHz; display MHz for ranges >= 1 MHz.
  if (showBandRange) {
    const RadioBandDefinition& band = BandManager::at(static_cast<uint8_t>(selection-1));
    char rangeText[40];
    if (band.maximumKHz >= 1000) {
      snprintf(rangeText, sizeof(rangeText), "%.3f - %.3f MHz",
        band.minimumKHz / 1000.0f, band.maximumKHz / 1000.0f);
    } else {
      snprintf(rangeText, sizeof(rangeText), "%lu - %lu kHz",
        static_cast<unsigned long>(band.minimumKHz),
        static_cast<unsigned long>(band.maximumKHz));
    }
    canvas.setFont(&lgfx::fonts::FreeSans9pt7b);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(menuCyan, BLACK);
    canvas.drawCenterString(rangeText, w/2, 101);
  }

  if (showWifiInfo) {
    char statusText[48];
    const bool wifiOn = wifiMode != 0;
    snprintf(statusText, sizeof(statusText), "WLAN STATUS: %s",
      !wifiOn ? "AUS" : (wifiConnected ? "VERBUNDEN" : "AN"));
    canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(wifiOn ? menuCyan : MUTED, BLACK);
    canvas.drawCenterString(statusText, w/2, 91);
    canvas.setFont(&lgfx::fonts::Font0);
    canvas.setTextColor(WHITE, BLACK);
    char detail[64];
    snprintf(detail, sizeof(detail), "NETZ: %.28s", (wifiSsid && wifiSsid[0]) ? wifiSsid : "--");
    canvas.drawCenterString(detail, w/2, 113);
    snprintf(detail, sizeof(detail), "IP: %.36s", (wifiIp && wifiIp[0]) ? wifiIp : "--");
    canvas.drawCenterString(detail, w/2, 131);
  }

  // Show the numeric level above the selected menu label.
  if (showLevel) {
    const bool isVolume = page == 1;
    const int maximum = isVolume ? 63 : 255;
    const int value = isVolume ? volume : brightness;
    const int percent = (value * 100 + maximum / 2) / maximum;
    char valueText[32];
    snprintf(valueText, sizeof(valueText), "%d / %d  (%d%%)", value, maximum, percent);

    canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(menuCyan, BLACK);
    canvas.drawCenterString(valueText, w/2, 69);

    const int barX=42, barY=128, barW=w-84, barH=12;
    canvas.drawRoundRect(barX,barY,barW,barH,3,menuBlue);
    canvas.fillRect(barX+2,barY+2,(barW-4)*value/maximum,barH-4,menuCyan);
  }

  canvas.setTextDatum(TL_DATUM);
  canvas.setFont(&lgfx::fonts::Font0);
  canvas.setTextColor(menuCyan, BLACK);
  drawMenuDigitalText(canvas,"DREHEN: AUSWÄHLEN",12,h-9,menuCyan,&lgfx::fonts::Font0);
  canvas.setTextDatum(TR_DATUM);
  canvas.drawString("KLICK: OK", w-12, h-9);

  // Do not leak menu text alignment/scale into the next radio frame.
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextSize(1.0f);
  canvas.setFont(&lgfx::fonts::Font0);
}

}

template <typename Canvas>
void drawRadioUtilityPage(Canvas& c,uint8_t page,uint8_t selection,const RadioSnapshot& s,
                          uint8_t memorySlot,uint8_t memoryCount,bool memoryEditActive,const char* memoryEditName,uint8_t memoryEditCursor,uint16_t scanCount,
                          uint16_t scanCapacity,uint8_t scanState,uint8_t seekState,const ScanService::Point* scanPoints,bool scanBackSelected,const MemoryService::Entry* memoryEntry) {
  constexpr uint16_t navy=0x0000, blue=0x001F, cyan=0x07FF, green=0x07E0, yellow=0xFFE0, red=0xF800;
  c.fillScreen(navy); c.drawRect(8,6,304,143,cyan); c.drawRect(9,7,302,141,blue);
  c.setTextDatum(MC_DATUM); c.setFont(&lgfx::fonts::Font2);
  c.setTextColor(cyan,navy);
  const char* title=page==22?"SENDERSPEICHER":(page==23?"SPECTRUM SCAN":(page==29?"FM PANORAMA":"SEEK / SENDERSUCHE"));
  c.drawString(title,160,18);
  c.drawFastHLine(10,34,300,blue);
  c.setFont(&lgfx::fonts::Font2); c.setTextColor(0xFFFF,navy);
  char line[64];
  if (page == 22 && memorySlot == MemoryService::kSlotCount) {
    drawFittedMenuText(c, "BACK", 28, 292, 78, cyan, &lgfx::fonts::Font4, MenuTextAlign::Center);
    drawFittedMenuText(c, "DREHEN: WÄHLEN", 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(c, "KLICK: BACK", 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }
  if(page==22) {
    snprintf(line,sizeof(line),"SLOT %02u / %02u",static_cast<unsigned>(memorySlot+1),static_cast<unsigned>(MemoryService::kSlotCount)); c.drawString(line,160,43);
    snprintf(line,sizeof(line),"BELEGT: %u",static_cast<unsigned>(memoryCount)); c.drawString(line,160,65);
    if(memoryEditActive && memoryEditCursor == sizeof(MemoryService::Entry::name)-1) {
      drawFittedMenuText(c, "BACK / ABBRUCH", 28, 292, 88, cyan, &lgfx::fonts::Font2, MenuTextAlign::Center);
      drawFittedMenuText(c, "KLICK: BACK OHNE SPEICHERN", 12, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
    } else if(memoryEditActive) {
      c.setTextColor(yellow,navy); c.drawString("NAME BEARBEITEN",160,88);
      c.setTextColor(0xFFFF,navy); c.drawString(memoryEditName,160,112);
      const int nameWidth=c.textWidth(memoryEditName);
      char cursorPrefix[16] = {};
      const size_t prefixLength=min(static_cast<size_t>(memoryEditCursor),sizeof(cursorPrefix)-1);
      memcpy(cursorPrefix,memoryEditName,prefixLength);
      const int cursorWidth=c.textWidth(cursorPrefix);
      c.drawFastHLine(160-nameWidth/2+cursorWidth,124,8,yellow);
      drawFittedMenuText(c, "GEDRÜCKT DREHEN: BACK", 12, 308, 134, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
      drawFittedMenuText(c, "DREHEN: ZEICHEN / KLICK: WEITER", 12, 188, 151, cyan, &lgfx::fonts::Font0);
      drawFittedMenuText(c, "LANG: SPEICHERN", 190, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    } else {
      if (memoryEntry && memoryEntry->frequencyKHz) {
        drawFittedMenuText(c, memoryEntry->name[0] ? memoryEntry->name : "GESPEICHERT", 20, 300, 81, 0xFFFF, &lgfx::fonts::Font2, MenuTextAlign::Center);
        if (static_cast<RadioModulation>(memoryEntry->modulation) == RadioModulation::FM)
          snprintf(line,sizeof(line),"%.2f MHz",memoryEntry->frequencyKHz/1000.0f);
        else snprintf(line,sizeof(line),"%lu kHz",static_cast<unsigned long>(memoryEntry->frequencyKHz));
        drawFittedMenuText(c, line, 20, 300, 106, 0xFFFF, &lgfx::fonts::Font2, MenuTextAlign::Center);
      } else {
        drawFittedMenuText(c, "LEER", 20, 300, 81, 0xFFFF, &lgfx::fonts::Font2, MenuTextAlign::Center);
        drawFittedMenuText(c, "KLICK: AKTUELLEN SENDER SPEICHERN", 20, 300, 107, 0xFFFF, &lgfx::fonts::Font0, MenuTextAlign::Center);
      }
      drawFittedMenuText(c, "DREHEN: SLOT/BACK", 12, 308, 133, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
      drawFittedMenuText(c, "KLICK: ABRUF/SPEICHERN", 12, 160, 151, cyan, &lgfx::fonts::Font0);
      drawFittedMenuText(c, "LANG: NAME/SPEICHERN", 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    }
  } else if(page==23) {
    snprintf(line,sizeof(line),"MESSPUNKTE: %u / %u",scanCount,scanCapacity); c.drawString(line,160,43);
    const int gx=20, gy=57, gw=280, gh=67;
    c.drawRect(gx,gy,gw,gh,blue);
    c.drawFastHLine(gx+1,gy+gh-2,gw-2,0x4208);
    c.drawFastHLine(gx+1,gy+gh/2,gw-2,0x2104);
    if(scanPoints && scanCount>0) {
      const uint16_t visible=scanCount>ScanService::kMaxPoints?ScanService::kMaxPoints:scanCount;
      int peakIndex=0; uint8_t peakRssi=0;
      for(uint16_t i=0;i<visible;++i) {
        const uint8_t level=scanPoints[i].rssi;
        if(level>peakRssi){peakRssi=level;peakIndex=i;}
        if(i>0) {
          const int x1=gx+2+static_cast<int>((static_cast<uint32_t>(i-1)*(gw-4))/(visible>1?visible-1:1));
          const int x2=gx+2+static_cast<int>((static_cast<uint32_t>(i)*(gw-4))/(visible>1?visible-1:1));
          const int y1=gy+gh-3-static_cast<int>((static_cast<uint16_t>(scanPoints[i-1].rssi)*(gh-7))/100);
          const int y2=gy+gh-3-static_cast<int>((static_cast<uint16_t>(level)*(gh-7))/100);
          c.drawLine(x1,y1,x2,y2,green);
        }
      }
      const uint16_t selected=selection<visible?selection:static_cast<uint16_t>(peakIndex);
      const int px=gx+2+static_cast<int>((static_cast<uint32_t>(selected)*(gw-4))/(visible>1?visible-1:1));
      const int py=gy+gh-3-static_cast<int>((static_cast<uint16_t>(scanPoints[selected].rssi)*(gh-7))/100);
      const int peakX=gx+2+static_cast<int>((static_cast<uint32_t>(peakIndex)*(gw-4))/(visible>1?visible-1:1));
      const int peakY=gy+gh-3-static_cast<int>((static_cast<uint16_t>(peakRssi)*(gh-7))/100);
      c.fillCircle(peakX,peakY,2,green);
      c.drawCircle(px,py,4,yellow);
      snprintf(line,sizeof(line),"SEL %lu kHz  RSSI %u",static_cast<unsigned long>(scanPoints[selected].frequencyKHz),static_cast<unsigned>(scanPoints[selected].rssi));
      c.setTextColor(yellow,navy); c.drawString(line,160,135);
    } else {
      c.setTextColor(0x7BEF,navy); c.drawString("NO SCAN DATA",160,88);
    }
    const char* status=scanState==1?"SCAN LAEUFT":scanState==2?"SCAN FERTIG":scanState==3?"ABGEBROCHEN":scanState==4?"FEHLER":"BEREIT";
    c.setTextColor(scanState==4?red:(scanState==1?green:yellow),navy); c.drawString(status,160,150);
    drawFittedMenuText(c, scanBackSelected ? "BACK" : "DREHEN: WÄHLEN/BACK", 12, 160, 160, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(c, scanBackSelected ? "KLICK: BACK" : (scanCount>0 && scanState!=1 ? "KLICK: ÜBERNEHMEN" : "KLICK: START/STOPP"), 164, 308, 160, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
  } else if(page==29) {
    const int gx=20,gy=54,gw=280,gh=72;
    c.drawRect(gx,gy,gw,gh,blue); c.drawFastHLine(gx+1,gy+gh-2,gw-2,0x4208); c.drawFastHLine(gx+1,gy+gh/2,gw-2,0x2104);
    if(scanPoints && scanCount>0) for(uint16_t i=0;i<scanCount && i<21;++i) {
      const int x=gx+2+(int)((uint32_t)i*(gw-4)/(21-1));
      const int y=gy+gh-3-(int)((uint16_t)scanPoints[i].rssi*(gh-9)/100);
      c.drawFastVLine(x,y,gy+gh-3-y,scanPoints[i].rssi>=55?yellow:green);
      if(i>0){const int px=gx+2+(int)((uint32_t)(i-1)*(gw-4)/(21-1));const int py=gy+gh-3-(int)((uint16_t)scanPoints[i-1].rssi*(gh-9)/100);c.drawLine(px,py,x,y,green);}
    } else {c.setTextColor(0x7BEF,navy);c.drawString("NO PANORAMA DATA",160,88);}
    c.fillTriangle(155,gy+1,165,gy+1,160,gy+10,red);
    snprintf(line,sizeof(line),"MITTE %.2f MHz",s.frequencyKHz/1000.0f); c.setTextColor(yellow,navy);c.drawString(line,160,137);
    const char* status=scanState==1?"SCAN LAEUFT":scanState==2?"SCAN FERTIG":scanState==3?"ABGEBROCHEN":scanState==4?"FEHLER":"BEREIT";
    c.setTextColor(scanState==4?red:(scanState==1?green:yellow),navy);c.drawString(status,160,151);
    c.setTextColor(cyan,navy);c.drawString(scanState==1?"KLICK: STOPP   LANG: ZURUECK":(scanCount?"DREHEN: FENSTER  KLICK: MITTE":"KLICK: SCAN STARTEN"),160,163);
  } else {
    const char* status=seekState==1?"SUCHE LAEUFT":seekState==2?"SENDER GEFUNDEN":seekState==3?"KEIN SENDER GEFUNDEN":seekState==4?"ABGEBROCHEN":seekState==5?"FEHLER":"BEREIT";
    c.setTextColor(seekState==1?green:(seekState==5?red:yellow),navy); c.drawString(status,160,68);
    if(s.modulation==RadioModulation::FM) snprintf(line,sizeof(line),"%.2f MHz",s.frequencyKHz/1000.0f);
    else snprintf(line,sizeof(line),"%lu kHz",static_cast<unsigned long>(s.frequencyKHz));
    c.setTextColor(0xFFFF,navy); c.drawString(line,160,96);
    drawFittedMenuText(c, selection == 1 ? "BACK" : (seekState == 1 ? "STOPP" : "SUCHE STARTEN"), 28, 292, 114, cyan, &lgfx::fonts::Font2, MenuTextAlign::Center);
    drawFittedMenuText(c, "DREHEN: WÄHLEN/BACK", 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(c, selection == 1 ? "KLICK: BACK" : "KLICK: OK", 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
  }
  c.setTextDatum(TL_DATUM); c.setFont(&lgfx::fonts::Font0);
}

template <typename Canvas>
void drawDecoderFrequencyPage(Canvas& c,uint8_t category,uint8_t selection) {
  constexpr uint16_t navy=0x0000, blue=0x001F, cyan=0x07FF, green=0x07E0, white=0xFFFF, yellow=0xFFE0;
  const DecoderFrequencyCategory& group=kDecoderFrequencyCategories[category];
  c.fillScreen(navy); c.drawRect(8,6,304,143,cyan); c.drawRect(9,7,302,141,blue);
  c.setTextDatum(MC_DATUM); c.setFont(&lgfx::fonts::Font2);
  c.setTextColor(cyan,navy); drawFittedMenuText(c,group.nameDe,18,302,10,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center); c.drawFastHLine(10,34,300,blue);
  char line[64];
  if(selection==0) {
    c.setTextColor(yellow,navy); c.drawString("BACK",160,72);
    c.setTextColor(white,navy); c.setFont(&lgfx::fonts::Font2);
    c.drawString("Zur Kategorieauswahl",160,101);
  } else {
    const DecoderFrequencyPreset& preset=kDecoderFrequencyPresets[group.firstPreset+selection-1];
    c.setTextColor(green,navy); drawFittedMenuText(c,preset.label,18,302,43,green,&lgfx::fonts::Font2,MenuTextAlign::Center);
    c.setTextColor(white,navy); c.setFont(&lgfx::fonts::Font2);
    snprintf(line,sizeof(line),"%lu kHz  |  %s",static_cast<unsigned long>(preset.frequencyKHz),
      preset.modulation==RadioModulation::USB?"USB":preset.modulation==RadioModulation::LSB?"LSB":"AM");
    c.drawString(line,160,88);
    const char* decoder=preset.decoder==DecoderKind::CW?"CW DECODER":
      preset.decoder==DecoderKind::FT8?"FT8 DECODER":
      preset.decoder==DecoderKind::FT4?"FT4 DECODER":"NUR EMPFANG / KEIN SPEZIALDECODER";
    c.setTextColor(yellow,navy); c.setFont(&lgfx::fonts::Font0); c.drawString(decoder,160,113);
    if(preset.bfoOffsetHz!=0){snprintf(line,sizeof(line),"BFO %+d Hz",static_cast<int>(preset.bfoOffsetHz));c.drawString(line,160,126);}
  }
  snprintf(line,sizeof(line),"%02u / %02u",static_cast<unsigned>(selection+1),static_cast<unsigned>(group.presetCount+1));
  c.setTextColor(cyan,navy); c.setFont(&lgfx::fonts::Font0); c.drawString(line,160,137);
  drawFittedMenuText(c,"DREHEN: WÄHLEN/BACK",12,160,151,cyan,&lgfx::fonts::Font0);
  drawFittedMenuText(c,selection==0?"KLICK: BACK":"KLICK: START/TUNEN",164,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  c.setTextDatum(TL_DATUM); c.setFont(&lgfx::fonts::Font0);
}

template <typename Canvas>
void drawLegacyCWPage(Canvas& c,const RadioSnapshot& state,bool blocked,const char* decoded,bool signal) {
  constexpr uint16_t navy=0x0008,blueA=0x0359,blueB=0x047D,frame=0xF800,green=0x07E0,red=0xF800;
  c.fillScreen(navy);
  if(blocked){c.drawRect(8,8,304,154,red);c.setTextDatum(MC_DATUM);c.setTextColor(red,navy);c.setFont(&lgfx::fonts::FreeSansBold9pt7b);c.drawString("PLEASE TURN WIFI/AP OFF",160,62);c.setTextColor(0xFFFF,navy);c.setFont(&lgfx::fonts::Font0);c.drawString("CW decoder needs Wi-Fi disabled",160,91);c.setTextColor(green,navy);c.drawString("CLICK ENCODER TO RETURN",160,125);return;}
  c.fillRect(8,5,304,31,blueA);c.drawRect(8,5,304,31,frame);c.setTextDatum(ML_DATUM);c.setTextColor(0xFFFF,blueA);c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  char freq[40];if(state.modulation==RadioModulation::FM)snprintf(freq,sizeof(freq),"%.2f MHz  FM",state.frequencyKHz/1000.0f);else snprintf(freq,sizeof(freq),"%lu kHz  %s",static_cast<unsigned long>(state.frequencyKHz),state.modulation==RadioModulation::USB?"USB":state.modulation==RadioModulation::LSB?"LSB":"AM");c.drawString(freq,16,13);
  const int panelY[4]={40,69,98,127};const size_t len=decoded?strlen(decoded):0;constexpr size_t charsPerLine=34;
  for(int row=0;row<4;row++){const uint16_t panel=(row&1)?blueB:blueA;c.fillRect(8,panelY[row],304,25,panel);c.drawRect(8,panelY[row],304,25,0x04BF);size_t start=0,visibleLen=0;if(len>static_cast<size_t>(row*charsPerLine)){visibleLen=len-static_cast<size_t>(row*charsPerLine);if(visibleLen>charsPerLine)visibleLen=charsPerLine;if(len>=static_cast<size_t>((row+1)*charsPerLine))start=len-static_cast<size_t>((row+1)*charsPerLine);}if(visibleLen){char line[charsPerLine+1];memcpy(line,decoded+start,visibleLen);line[visibleLen]=0;c.setTextDatum(ML_DATUM);c.setTextColor(0xFFFF,panel);c.setFont(&lgfx::fonts::FreeSansBold9pt7b);c.drawString(line,14,panelY[row]+5);}}
  const uint16_t led=signal?green:red;if((millis()/350)&1)c.fillCircle(296,20,5,led);else c.drawCircle(296,20,5,led);c.setTextDatum(MR_DATUM);c.setTextColor(signal?green:red,blueA);c.setFont(&lgfx::fonts::Font0);c.drawString(signal?"SIGNAL OK":"NO SIGNAL",284,20);c.setTextDatum(MC_DATUM);c.setTextColor(0xBDF7,navy);c.drawString("CLICK: EXIT  |  ROTATE: TUNE/BFO",160,163);
}


// ATS-compatible locator/country metadata for the ORIGINAL FT8 rows.
bool ftxIsLocator(const char* token) {
  const size_t len=strlen(token);
  if(len!=4 && len!=6) return false;
  if(token[0]<'A'||token[0]>'R'||token[1]<'A'||token[1]>'R'||
     !isdigit(static_cast<unsigned char>(token[2]))||!isdigit(static_cast<unsigned char>(token[3]))) return false;
  return len!=6 || (token[4]>='A'&&token[4]<='X'&&token[5]>='A'&&token[5]<='X');
}
bool ftxLocatorCenter(const char* locator,double& lat,double& lon) {
  if(!ftxIsLocator(locator)) return false;
  lon=-180.0+(toupper(static_cast<unsigned char>(locator[0]))-'A')*20.0+(locator[2]-'0')*2.0+1.0;
  lat=-90.0+(toupper(static_cast<unsigned char>(locator[1]))-'A')*10.0+(locator[3]-'0')*1.0+0.5;
  if(strlen(locator)==6){lon+=(toupper(static_cast<unsigned char>(locator[4]))-'A')*(2.0/24.0)+(1.0/24.0);lat+=(toupper(static_cast<unsigned char>(locator[5]))-'A')*(1.0/24.0)+(1.0/48.0);}
  return true;
}
bool ftxDistanceBetweenKm(double lat1,double lon1,double lat2,double lon2,int& km) {
  constexpr double rad=0.017453292519943295;
  const double dLat=(lat1-lat2)*rad,dLon=(lon1-lon2)*rad;
  const double a=sin(dLat/2)*sin(dLat/2)+cos(lat2*rad)*cos(lat1*rad)*sin(dLon/2)*sin(dLon/2);
  const double bounded=a<0.0?0.0:(a>1.0?1.0:a);
  km=static_cast<int>(6371.0*2.0*atan2(sqrt(bounded),sqrt(1.0-bounded))+0.5);
  return true;
}
bool ftxDistanceFromLocator(const char* locator,int& km) {
  double qLat,qLon,sLat,sLon;
  return ftxLocatorCenter("JO31TV",qLat,qLon)&&ftxLocatorCenter(locator,sLat,sLon)&&ftxDistanceBetweenKm(sLat,sLon,qLat,qLon,km);
}
bool countryCenter(const char* country, double& lat, double& lon)
{
  struct CountryCenter { const char* code; double lat; double lon; };
  static const CountryCenter centers[] = {
    {"DE",51.2,10.4},{"PL",52.0,19.0},{"RU",55.75,37.6},{"UA",49.0,32.0},
    {"BG",42.7,25.5},{"FR",46.2,2.2},{"GB",54.0,-2.0},{"IT",42.8,12.8},
    {"ES",40.2,-3.7},{"PT",39.5,-8.0},{"NL",52.2,5.3},{"BE",50.8,4.5},
    {"CH",46.8,8.2},{"AT",47.6,14.1},{"CZ",49.8,15.5},{"SK",48.7,19.5},
    {"SE",62.0,15.0},{"NO",62.0,10.0},{"DK",56.0,10.0},{"FI",64.0,26.0},
    {"IE",53.2,-8.0},{"IS",65.0,-18.0},{"GR",39.0,22.0},{"RO",45.8,24.9},
    {"HU",47.2,19.5},{"RS",44.0,21.0},{"HR",45.2,15.5},{"SI",46.1,14.9},
    {"ME",42.7,19.3},{"MD",47.0,28.5},{"EE",58.7,25.5},{"LV",56.9,24.6},
    {"LT",55.2,23.9},{"BY",53.7,27.9},{"IL",31.5,34.8},{"TR",39.0,35.0},
    {"CY",35.1,33.4},{"MT",35.9,14.4},{"US",39.8,-98.6},{"CA",56.0,-106.0},
    {"MX",23.6,-102.5},{"BR",-10.0,-55.0},{"AR",-38.4,-63.6},{"CL",-30.0,-71.0},
    {"CO",4.5,-74.0},{"VE",8.0,-66.0},{"PE",-9.2,-75.0},{"AU",-25.0,134.0},
    {"NZ",-41.0,174.0},{"JP",36.2,138.3},{"CN",35.0,103.0},{"KR",36.5,127.8},
    {"IN",22.0,79.0},{"ID",-2.0,118.0},{"TH",15.0,101.0},{"MY",4.2,102.0},
    {"PH",12.9,122.0},{"TW",23.7,121.0},{"SG",1.35,103.8},{"LK",7.9,80.7},
    {"PK",30.4,69.3},{"IR",32.0,53.0},{"IL",31.5,34.8},{"SA",24.0,45.0},
    {"AE",24.0,54.0},{"OM",21.0,57.0},{"QA",25.3,51.2},{"BH",26.0,50.5},
    {"JO",31.2,36.0},{"EG",26.8,30.8},{"ZA",-29.0,24.0},{"MA",31.8,-7.1},
    {"KE",0.2,37.9},{"GH",7.9,-1.0},{"NG",9.1,8.7},{"TN",34.0,9.0},
    {"DZ",28.0,1.7},{"LY",26.3,17.2},{"ET",9.1,40.5},{"TZ",-6.3,35.0},
    {"UG",1.4,32.3},{"ZM",-13.1,27.8},{"NA",-22.0,17.0},{"BW",-22.0,24.0},
    {"MG",-19.0,46.7},{"NZ",-41.0,174.0},{"EC",-1.5,-78.4},{"UY",-32.8,-56.0},
    {"BO",-17.0,-65.0},{"CR",10.0,-84.0},{"PA",8.5,-80.0},{"GT",15.5,-90.2},
    {"SV",13.8,-88.9},{"HN",15.0,-86.5},{"NI",13.0,-85.0},{"PY",-23.4,-58.4},
    {"CU",21.5,-78.0},{"DO",19.0,-70.7},{"JM",18.1,-77.3},{"TT",10.7,-61.2},
    {"IS",65.0,-18.0},{"NZ",-41.0,174.0},{"FJ",-17.8,178.1},{"PG",-6.3,145.0},
    {"VU",-16.0,167.0},{"WS",-13.8,-172.0},{"TO",-21.2,-175.1},{"CV",15.1,-23.6},
    {"MW",-13.3,34.3},{"RW",-1.9,29.9},{"BI",-3.4,29.9},{"SL",8.5,-11.8},
    {"LR",6.4,-9.4},{"GA",-0.6,11.6},{"CI",7.5,-5.5},{"BJ",9.5,2.3},
    {"ML",17.0,-4.0},{"BF",12.3,-1.5},{"GN",10.4,-10.8},{"NE",17.6,8.1},
    {"TG",8.6,0.8},{"TD",15.0,19.0},{"SD",15.0,30.0},{"AO",-12.5,18.5},
    {"MZ",-18.7,35.5},{"KM",-11.7,43.3},{"CD",-3.0,23.0},{"CG",-1.0,15.0},
    {"CF",6.6,20.9},{"ST",0.2,6.6},{"GW",12.0,-15.0},{"DJ",11.8,42.6},
    {"AG",17.1,-61.8},{"BB",13.2,-59.5},{"BS",24.3,-76.0},{"BZ",17.2,-88.7},
    {"BM",32.3,-64.7},{"KY",19.3,-81.2},{"AW",12.5,-69.9},{"CW",12.2,-69.0},
    {"BQ",12.2,-68.3},{"SX",18.0,-63.0},{"TC",21.8,-71.8},{"GP",16.2,-61.6},
    {"MQ",14.6,-61.0},{"GF",4.0,-53.0},{"GI",36.1,-5.4},{"SH",-15.9,-5.7},
    {"NC",-21.3,165.5},{"PF",-17.7,-149.4},{"FM",7.4,151.8},{"PW",7.5,134.5},
    {"CK",-21.2,-159.8},{"BN",4.5,114.7},{"BT",27.5,90.4},{"BD",24.0,90.0},
    {"NP",28.3,84.0},{"KH",12.6,105.0},{"LA",19.0,103.0},{"IQ",33.0,44.0},
    {"KH",12.6,105.0},{"LS",-29.6,28.2},{"PY",-23.4,-58.4},{"SR",4.0,-56.0},
    {"EC",-1.5,-78.4},{"PE",-9.2,-75.0},{"JO",31.2,36.0},{"SY",35.0,38.0},
    {"KW",29.3,47.5},{"MR",20.3,-10.5},{"NE",17.6,8.1},{"BF",12.3,-1.5},
    {"GN",10.4,-10.8},{"BI",-3.4,29.9},{"RW",-1.9,29.9},{"UG",1.4,32.3},
    {"TT",10.7,-61.2},{"AG",17.1,-61.8},{"GD",12.1,-61.7},{"LC",13.9,-60.9},
    {"DM",15.4,-61.4},{"VC",13.3,-61.2},{"MU",-20.2,57.5},{"GI",36.1,-5.4}
  };
  for(const CountryCenter& center : centers) {
    if(!strcmp(country, center.code)) {
      lat = center.lat;
      lon = center.lon;
      return true;
    }
  }
  return false;
}
bool ftxDistanceFromCountry(const char* country,int& km) {
  double qLat,qLon,sLat,sLon;
  return ftxLocatorCenter("JO31TV",qLat,qLon)&&countryCenter(country,sLat,sLon)&&ftxDistanceBetweenKm(sLat,sLon,qLat,qLon,km);
}
void ftxExtractMetadata(const char* message,char* country,size_t countrySize,int& distanceKm,bool& estimated) {
  country[0]='\0'; distanceKm=-1; estimated=false;
  char copy[FTX_MAX_MESSAGE_LENGTH+1]={};
  strncpy(copy,message,sizeof(copy)-1);
  char* save=nullptr;
  for(char* token=strtok_r(copy," ",&save);token;token=strtok_r(nullptr," ",&save)) {
    if(distanceKm<0 && ftxIsLocator(token)) ftxDistanceFromLocator(token,distanceKm);
    if(!country[0]) {
      bool hasDigit=false;
      for(const char* p=token;*p;++p) if(isdigit(static_cast<unsigned char>(*p))) {hasDigit=true;break;}
      if(hasDigit) { const char* found=amberwaveCountryForCall(token); if(found&&*found) strncpy(country,found,countrySize-1); }
    }
  }
  if(distanceKm<0&&country[0]) estimated=ftxDistanceFromCountry(country,distanceKm);
}

template <typename Canvas>
void drawFtxDecoderPage(Canvas& c, const RadioSnapshot& state, uint8_t selection,
                        FtxDecoderService* service, bool wifiOff, bool utcSynced,
                        const FtxUiState* uiState) {
  (void)selection; (void)wifiOff; (void)utcSynced;
  constexpr uint16_t bg=0x0000, blue=0x001F, cyan=0x07FF, white=0xFFFF, muted=0x7BEF;
  c.fillScreen(bg);
  char frequencyText[24];
  snprintf(frequencyText,sizeof(frequencyText),"%u.%03u",static_cast<unsigned>(state.frequencyKHz/1000),static_cast<unsigned>(state.frequencyKHz%1000));
  c.setFont(&lgfx::fonts::Orbitron_Light_24); c.setTextColor(white,bg); c.setTextDatum(TL_DATUM);
  const int frequencyWidth=c.textWidth(frequencyText); c.drawString(frequencyText,8,5);
  c.setFont(&lgfx::fonts::Font2); c.setTextColor(cyan,bg); c.setTextDatum(ML_DATUM); c.drawString("kHz",8+frequencyWidth+7,19);
  c.setTextDatum(MC_DATUM); c.drawString("SPK ON",205,19);
  char counters[16];
  const uint32_t decodedCount=uiState?uiState->decodedMessageCount:(service?service->decodedSlots():0);
  snprintf(counters,sizeof(counters),"OK %03lu",static_cast<unsigned long>(decodedCount));
  c.setTextDatum(TR_DATUM); c.drawString(counters,311,10);
  const uint32_t maxBlocks=service?service->decoderMaxBlocks():0,blocks=service?service->decoderBlocks():0;
  constexpr int meterSegments=37,yellowStart=25,redStart=32;
  const int activeSegments=maxBlocks?static_cast<int>((blocks>maxBlocks?maxBlocks:blocks)*meterSegments/maxBlocks):0;
  c.drawRect(8,34,304,12,blue); c.fillRect(10,36,300,8,bg);
  for(int segment=0;segment<meterSegments;++segment){const int x=10+segment*8;const uint16_t zone=segment<yellowStart?0x07E0:(segment<redStart?0xFFE0:0xF800);c.fillRect(x,36,6,8,segment<activeSegments?zone:0x2104);}
  static FtxDecodedMessage fallbackMessages[FtxDecoderService::kResultCapacity]={};
  const size_t fallbackCount=(!uiState&&service)?service->copyResults(fallbackMessages,FtxDecoderService::kResultCapacity):0;
  const size_t count=uiState?uiState->recentCount:fallbackCount;
  for(size_t row=0;row<4;++row){
    const int y=51+static_cast<int>(row)*28;
    const FtxDecodedMessage* message=nullptr;
    if(uiState&&row<count){
      const size_t age=row;
      if(age<count){
        const size_t index=(uiState->recentWrite+FtxUiState::kRecentCapacity-1-age)%FtxUiState::kRecentCapacity;
        message=&uiState->recentMessages[index];
      }
    } else if(!uiState&&row<fallbackCount) message=&fallbackMessages[row];
    if(!message||!message->text[0]){if(row==0&&count==0){c.setFont(&lgfx::fonts::FreeSansBold9pt7b);c.setTextDatum(ML_DATUM);c.setTextColor(cyan,bg);c.drawString("Waiting for FT8/FT4 decodes...",14,y+8);}continue;}

    char country[4]={}; int distanceKm=-1; bool distanceEstimated=false;
    ftxExtractMetadata(message->text,country,sizeof(country),distanceKm,distanceEstimated);
    // Same flag renderer/fallback as the proven AmberWave implementation:
    // unresolved callsigns deliberately receive the Jolly Roger.
    amberwaveDrawFlag(c,country,12,y+5);

    char rowText[FTX_MAX_MESSAGE_LENGTH+12]={};
    snprintf(rowText,sizeof(rowText),"%s %+.1f",message->text,static_cast<double>(message->snrDb));
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    while(rowText[0]&&c.textWidth(rowText)>194) rowText[strlen(rowText)-1]='\0';
    c.setTextDatum(ML_DATUM); c.setTextColor(white,bg); c.drawString(rowText,40,y+7);

    char distanceText[16];
    if(distanceKm>=0){if(distanceKm>=10000)snprintf(distanceText,sizeof(distanceText),">9999 km");else snprintf(distanceText,sizeof(distanceText),"%s%d km",distanceEstimated?"~":"",distanceKm);}
    else snprintf(distanceText,sizeof(distanceText),"---");
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b); c.setTextDatum(TR_DATUM);
    c.setTextColor(distanceKm>=0?cyan:muted,bg); c.drawString(distanceText,306,y+7);
  }
  c.setTextDatum(TL_DATUM);
}

// FTX menu-only views use the same compact typography and safe width bounds
// as the rest of the ATS-style UI. Active decoder drawing remains untouched.
template <typename Canvas>
void drawAtsDecoderMenu(Canvas& c,const char* title,const char* const* labels,const char* const* values,
    uint8_t count,uint8_t selected,const char* left,const char* right,const char* status,bool outline=false) {
  constexpr uint16_t bg=0x0000, blue=0x001F, cyan=0x07FF, white=0xFFFF, muted=0x7BEF;
  constexpr int x=20,y=8,w=280,h=154;
  if(count && selected>=count)selected=count-1;
  c.fillScreen(bg); c.drawRect(x,y,w,h,blue); c.fillRect(x,y,3,h,cyan);
  drawFittedMenuText(c,title,x+12,216,y+5,cyan,&lgfx::fonts::Font2);
  char counter[16]; snprintf(counter,sizeof(counter),"%02u / %02u",count?selected+1:0,count);
  drawFittedMenuText(c,counter,219,x+w-12,y+5,cyan,&lgfx::fonts::Font2,MenuTextAlign::Right);
  const int first=max(0,min(static_cast<int>(count)-3,static_cast<int>(selected)-1));
  for(int row=0;row<3 && first+row<count;++row){
    const int ix=first+row,rowY=y+29+row*27; const bool active=ix==selected;
    if(active) {
      if(outline) c.drawRoundRect(x+7,rowY-3,w-22,23,3,cyan);
      else { c.fillRoundRect(x+7,rowY-3,w-22,23,3,blue); c.fillRect(x+7,rowY-3,3,23,cyan); }
    }
    char n[5]; snprintf(n,sizeof(n),"%02u",static_cast<unsigned>(ix+1));
    drawFittedMenuText(c,n,x+14,x+34,rowY,active?cyan:muted,&lgfx::fonts::Font2);
    const char* val=values?values[ix]:nullptr;
    const int valWidth=val&&val[0]?menuTextWidth(c,val,&lgfx::fonts::Font2):0;
    const int labelRight=valWidth?max(90,x+w-25-valWidth-5):x+w-18;
    drawFittedMenuText(c,labels[ix],x+36,labelRight,rowY,active?white:muted,&lgfx::fonts::Font2);
    if(valWidth)drawFittedMenuText(c,val,labelRight+3,x+w-25,rowY,active?cyan:muted,&lgfx::fonts::Font2,MenuTextAlign::Right);
  }
  if(count>3){
    constexpr int tx=x+w-10,ty=y+29,th=78;
    const int thumbH=th*3/count, thumbY=ty+(th-thumbH)*first/(count-3);
    c.drawFastVLine(tx,ty,th,blue); c.fillRoundRect(tx-2,thumbY,5,thumbH,2,cyan);
  }
  if(status&&status[0])drawFittedMenuText(c,status,x+9,x+w-9,y+113,muted,&lgfx::fonts::Font0,MenuTextAlign::Center);
  c.drawFastHLine(x+10,y+125,w-20,blue);
  drawFittedMenuText(c,left,x+12,159,y+141,muted,&lgfx::fonts::Font0);
  drawFittedMenuText(c,right,161,x+w-12,y+141,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
}

template <typename Canvas>
void drawFtxSelectionPage(Canvas& c, uint8_t selection, FtxDecoderService* service,
                          bool wifiOff, bool utcSynced, const FtxUiState* uiState) {
  static const char* const labels[] = {
    "FT8 ORIGINAL",
    "FT8 FFT",
    "FT4 - ORIGINAL ENGINE", "BACK"
  };
  static const char* const values[] = {"FT8", "FT8", "FT4", nullptr};
  char status[56] = {};
  if (service && service->active()) {
    snprintf(status, sizeof(status), "RUNNING: %s / %s",
      service->mode() == FtxMode::FT4 ? "FT4" : "FT8",
      service->engine() == FtxEngine::Experimental ? "EXPERIMENTAL" : "ORIGINAL");
  } else if (!wifiOff) {
    strncpy(status, "WIFI PAUSES AUTOMATICALLY ON START", sizeof(status)-1);
  } else if (selection == 0 && uiState && uiState->offlineSync) {
    strncpy(status, "OFFLINE SIGNAL SYNC ENABLED", sizeof(status)-1);
  } else if (!utcSynced) {
    strncpy(status, "UTC NOT SYNCED - ENABLE OFFLINE SYNC", sizeof(status)-1);
  } else {
    strncpy(status, "READY - SELECT DECODER", sizeof(status)-1);
  }
  drawAtsDecoderMenu(c, "FTX DECODER", labels, values, 4,
    static_cast<uint8_t>(selection % 4), "ROTATE: SELECT", selection == 3 ? "CLICK: BACK" : "CLICK: START", status);
}
template <typename Canvas>
void drawFtxActivePage(Canvas& c, const RadioSnapshot& state, FtxDecoderService* service,
                       bool wifiOff, bool utcSynced, uint8_t viewSelection,
                       const FtxUiState* uiState) {
  if (!service || !service->active() || service->engine() == FtxEngine::Original) {
    drawFtxDecoderPage(c,state,0,service,wifiOff,utcSynced,uiState);
    return;
  }

  // FT8-FFT uses the dedicated ATS Mini Dev AmberWave presentation from the
  // first frame. View 0 is SPLIT, followed by WATERFALL, LOG and MAP.
  static AmberwaveFtxPresentation presentation;
  if (!presentation.capture(*service,gAmberwaveFtxSnapshot,
                            uiState ? uiState->qthLocator : nullptr)) {
    // Keep the AmberWave layout even while its first snapshot is empty.
    memset(&gAmberwaveFtxSnapshot,0,sizeof(gAmberwaveFtxSnapshot));
    if (uiState && uiState->qthLocator[0])
      strncpy(gAmberwaveFtxSnapshot.qthLocator,uiState->qthLocator,
              sizeof(gAmberwaveFtxSnapshot.qthLocator)-1);
  }
  amberwaveFtxLayoutSetView(static_cast<AmberwaveFtxView>(viewSelection % 4));
  drawAmberwaveFtxLayout(c,gAmberwaveFtxSnapshot,state.frequencyKHz);
}


template <typename Canvas>
void drawFtxActionsPage(Canvas& c, const FtxUiState* uiState) {
  static const char* const labels[] = {
    "ENGINE / MODE", "FT8 FREQUENCIES", "FT4 FREQUENCIES",
    "OFFLINE SIGNAL SYNC", "VOLUME", "MY QTH LOCATOR",
    "CLEAR STATIONS", "LOGGING", "NEXT VIEW", "BACK", "EXIT FT8"
  };
  char volume[8];
  snprintf(volume, sizeof(volume), "%u", static_cast<unsigned>(uiState ? uiState->volume : 32));
  static const char* const viewNames[] = {"SPLIT", "WATERFALL", "LOG", "MAP"};
  const char* values[] = {
    nullptr, nullptr, nullptr,
    uiState && uiState->offlineSync ? "ON" : "OFF",
    volume,
    uiState ? uiState->qthLocator : "JO31TV",
    nullptr,
    uiState && uiState->logging ? "ON" : "OFF",
    viewNames[uiState ? uiState->viewSelection % 4 : 0], nullptr, nullptr
  };
  drawAtsDecoderMenu(c, "FTX ACTIONS", labels, values, 11,
    uiState ? uiState->actionSelection : 0,
    "ROTATE: SELECT", "CLICK: OPEN", "FT8 / FT4 DECODER CONTROL", true);
}

template <typename Canvas>
void drawFtxPresetsPage(Canvas& c, const FtxUiState* uiState) {
  const DecoderKind wanted = uiState && uiState->presetDecoder ? DecoderKind::FT4 : DecoderKind::FT8;
  char storage[12][44] = {};
  const char* labels[13] = {};
  uint8_t count = 0;
  for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i) {
    const DecoderFrequencyPreset& preset = kDecoderFrequencyPresets[i];
    if (preset.decoder != wanted) continue;
    if (count >= 12) break;
    const char* name = preset.label;
    if (!strncmp(name, "FT8 ", 4) || !strncmp(name, "FT4 ", 4)) name += 4;
    snprintf(storage[count], sizeof(storage[count]), "%s  %u.%03u %s",
      name, static_cast<unsigned>(preset.frequencyKHz / 1000),
      static_cast<unsigned>(preset.frequencyKHz % 1000),
      preset.modulation == RadioModulation::USB ? "USB" :
      preset.modulation == RadioModulation::LSB ? "LSB" :
      preset.modulation == RadioModulation::FM ? "FM" : "AM");
    labels[count] = storage[count];
    ++count;
  }
  const char* state = uiState && uiState->presetPreviewPending ? "TUNING..." :
    uiState && uiState->presetPreviewActive ? "PROBE HEARING" : "READY";
  labels[count] = "BACK";
  const uint8_t selected = uiState ? uiState->presetSelection : 0;
  drawAtsDecoderMenu(c, wanted == DecoderKind::FT4 ? "FT4 FREQUENCIES" : "FT8 FREQUENCIES",
    labels, nullptr, count+1, selected,
    "ROTATE: SELECT / PREVIEW", selected == count ? "CLICK: BACK" : "CLICK: TUNE / START", state, true);
}

template <typename Canvas>
void drawFtxVolumePage(Canvas& c, const FtxUiState* uiState) {
  const uint8_t volume = uiState ? uiState->volume : 32;
  c.fillScreen(0x0000);
  c.setTextDatum(MC_DATUM);
  c.setTextColor(0xFFFF,0x0000);
  c.setFont(&lgfx::fonts::Font2);
  c.drawString("FTX RECEIVER VOLUME",160,26);
  c.drawRoundRect(30,66,260,22,4,0x07FF);
  c.fillRoundRect(32,68,static_cast<int>(256U*volume/63U),18,3,0x07FF);
  c.setFont(&lgfx::fonts::Font4);
  char value[8]; snprintf(value,sizeof(value),"%u",static_cast<unsigned>(volume));
  c.drawString(value,160,112);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(0xBDF7,0x0000);
  c.drawString("ROTATE: ADJUST   CLICK: BACK",160,154);
  c.setTextDatum(TL_DATUM);
}

template <typename Canvas>
void drawFtxQthPage(Canvas& c, const FtxUiState* uiState) {
  c.fillScreen(0x0000);
  c.setTextDatum(MC_DATUM);
  c.setTextColor(0xFFFF,0x0000);
  c.setFont(&lgfx::fonts::Font2);
  c.drawString("MY QTH LOCATOR",160,34);
  const char* locator = uiState ? uiState->qthLocator : "JO31TV";
  const uint8_t cursor = uiState ? uiState->qthCursor : 0;
  if (cursor == 6) {
    drawFittedMenuText(c,"BACK / CANCEL",20,300,65,0x07FF,&lgfx::fonts::Font4,MenuTextAlign::Center);
    drawFittedMenuText(c,"CLICK: BACK",164,308,151,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
    return;
  }
  c.setFont(&lgfx::fonts::Font4);
  for(uint8_t i=0;i<6;++i) {
    const int x=105+static_cast<int>(i)*19;
    if(i==cursor) c.drawRoundRect(x-8,62,18,34,3,0xFFE0);
    c.setTextColor(i==cursor?0xFFE0:0xFFFF,0x0000);
    char ch[2]={locator[i],0};
    c.drawString(ch,x,79);
  }
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(0xBDF7,0x0000);
  c.drawString("ROTATE: CHANGE   CLICK: NEXT / SAVE",160,130);
  c.drawString("HOLD+ROTATE: BACK / LONG: CANCEL",160,149);
  c.setTextDatum(TL_DATUM);
}

bool DisplayDriver::begin(uint8_t initialBrightness) {
#if !defined(LILYGO_SI473X)
  // ATS Mini V4 has a separate backlight MOSFET on GPIO38; panel brightness
  // alone does not drive this external backlight pin.
  ledcAttach(38, 16000, 8);
  ledcWrite(38, 0);
#endif
  ready_=device_.init();
  if(!ready_){
    Serial.println("[DISPLAY] init failed; continuing with serial diagnostics.");
    return false;
  }
  // Match ATS Mini Dev: the ATS Mini V4 panel is correctly oriented at rotation 3.
  device_.setRotation(3);
  brightness_ = initialBrightness < 10 ? 180 : initialBrightness;
  applyThemePalette(themeIndex_);
  device_.setBrightness(brightness_);
#if !defined(LILYGO_SI473X)
  ledcWrite(38, brightness_);
#endif
  sprite_.setPsram(true);
  sprite_.setColorDepth(16);
  useSprite_ = sprite_.createSprite(device_.width(), device_.height());
  if (useSprite_) {
    sprite_.fillSprite(BLACK);
    sprite_.pushSprite(0, 0);
  } else {
    Serial.println("[DISPLAY] PSRAM sprite allocation failed; using direct rendering.");
  }
  device_.fillScreen(BLACK);
  Serial.printf("[DISPLAY] ready, panel ID=0x%06lX, size=%ldx%ld\n",
    static_cast<unsigned long>(device_.getDisplayId()),
    static_cast<long>(device_.width()),static_cast<long>(device_.height()));
  Serial.println("[DISPLAY] active layouts: FM DAB/TEF/Audio-Waterfall/RF-Panorama; LW/MW/KW HJB/Waterfall/TinyRadio");
  return true;
}

void DisplayDriver::showBootSplash(const uint8_t* pngData, size_t pngLength) {
  if (!ready_ || !pngData || pngLength == 0) return;

  // The PNG bytes are compiled into Galaxy OS firmware flash. This path
  // deliberately does not mount or read LittleFS.
  device_.fillScreen(BLACK);
  if (!device_.drawPng(pngData, pngLength, 0, 0)) {
    Serial.println("[DISPLAY] embedded Galaxy OS boot PNG could not be decoded");
    device_.fillScreen(BLACK);
    device_.setTextDatum(MC_DATUM);
    device_.setFont(&lgfx::fonts::Font2);
    device_.setTextColor(0xFFFF, BLACK);
    device_.drawCenterString("GALAXY OS", device_.width() / 2, device_.height() / 2 - 8);
    device_.setTextDatum(TL_DATUM);
    return;
  }
}

void DisplayDriver::setBrightness(uint8_t value) {
  if (value < 10) value = 10;
  brightness_ = value;
  device_.setBrightness(brightness_);
#if !defined(LILYGO_SI473X)
  ledcWrite(38, brightness_);
#endif
}

void DisplayDriver::setTheme(uint8_t index) {
  themeIndex_ = ThemeManager::normalize(index);
  applyThemePalette(themeIndex_);
  lastGeneration_ = UINT32_MAX;
  Serial.printf("[DISPLAY] theme=%s\n", ThemeManager::at(themeIndex_).name);
}

void DisplayDriver::setFmLayout(uint8_t mode) {
  // Retired layout value 3 falls back to DAB for existing settings.
  fmLayout_ = mode == 3 || mode > 5 ? 0 : mode;
  lastGeneration_ = UINT32_MAX;
  Serial.printf("[DISPLAY] FM layout: %s\\n", fmLayout_ == 5 ? "Live FFT Waterfall" : (fmLayout_ == 4 ? "Decoder" : (fmLayout_ == 1 ? "HJB" : (fmLayout_ == 2 ? "TEF6686 -FM Version" : "DAB Style"))));
}

void DisplayDriver::setAmLayout(uint8_t mode) {
  amLayout_ = (mode == 4 || mode == 9) ? 4 : ((mode == 1 || mode == 7 || mode == 8) ? mode : 1);
  lastGeneration_ = UINT32_MAX;
  Serial.printf("[DISPLAY] LW/MW/KW layout index: %u\\n", static_cast<unsigned>(amLayout_));
}

void DisplayDriver::render(const RadioSnapshot& s,bool radioReady,bool wifiConnected,
                           const char* lastInputEvent,uint32_t inputEventCount,
                           StationLogoClient* logoClient, bool menuOpen,
                           uint8_t menuPage, uint8_t menuSelection, uint8_t volume, const char* filePath, FileManager::Entry* fileEntries, uint8_t fileCount, uint8_t fileSelection, uint8_t fileMode, uint8_t fileActionSelection, const char* fileSelectedName, const char* fileMessage, bool sliderAdjustmentActive, const char* eibiStation, const char* eibiStatus, bool eibiAvailable, bool eibiDownloading, uint8_t wifiMode, const char* wifiSsid, const char* wifiIp, bool usbLoggingEnabled, const WeatherService::Snapshot* weatherSnapshot, const FrequencyKeypad::View* keypadView, const MoonCalendar::Snapshot* moonSnapshot, bool cwWifiBlocked, const char* cwText, bool cwSignal, uint8_t memorySlot, uint8_t memoryCount, uint16_t scanCount, uint16_t scanCapacity, uint8_t scanState, uint8_t seekState, const ScanService::Point* scanPoints, bool memoryEditActive, const char* memoryEditName, uint8_t memoryEditCursor, FtxDecoderService* ftxService, bool ftxWifiOff, bool ftxUtcSynchronized, const FtxUiState* ftxUiState, bool quickMenuActive, uint8_t quickMenuSelection, bool scanBackSelected, const MemoryService::Entry* memoryEntry, const WifiNoticeView* wifiNotice, const UtcDateTimeEditor::State* dateTimeView) {
  if(!ready_)return;
  const uint32_t now=millis();
  uint8_t overlayPage=MiniOsMenu::radioOverlayPage(menuOpen,menuPage,menuSelection,sliderAdjustmentActive,quickMenuActive);
  constexpr uint8_t wifiOverlayPage=254;
  if (!menuOpen && !overlayPage && wifiNotice && wifiNotice->kind) overlayPage=wifiOverlayPage;
  const bool wifiNoticeChanged=overlayPage==wifiOverlayPage &&
    (lastWifiNoticeKind_!=wifiNotice->kind || lastWifiNoticeMdns_!=wifiNotice->mdns);
  lastWifiNoticeKind_=wifiNotice?wifiNotice->kind:0;
  lastWifiNoticeMdns_=wifiNotice && wifiNotice->mdns;
  const uint8_t overlaySelection=overlayPage==MiniOsMenu::kQuickOverlayPage?quickMenuSelection:menuSelection;
  const bool overlayChanged=overlayPage!=lastOverlayPage_;
  const bool overlayValueChanged=overlayPage && (s.frequencyKHz!=lastOverlayFrequency_ || s.bfoOffsetHz!=lastOverlayBfo_);
  const bool returningToRadio = (!menuOpen && lastMenuOpen_) || (!overlayPage && lastOverlayPage_);
  const bool menuStateChanged = menuOpen != lastMenuOpen_ || menuPage != lastMenuPage_ ||
      menuSelection != lastMenuSelection_ || quickMenuActive != lastQuickMenuActive_ || quickMenuSelection != lastQuickMenuSelection_ || volume != lastMenuVolume_ || sliderAdjustmentActive != lastMenuSliderAdjustmentActive_ || usbLoggingEnabled != lastMenuUsbLoggingEnabled_ || (fmLayout_ + (amLayout_ << 1)) != lastMenuLayout_ || brightness_ != lastMenuBrightness_ || themeIndex_ != lastMenuTheme_;
  // Always force a complete redraw when leaving any menu. This is important
  // for the TEF and HJB renderers too, which use separate drawing paths.
  if (returningToRadio) lastGeneration_ = UINT32_MAX;
  // Redraw the file manager promptly while the encoder is moving; this also
  // keeps the selection frame visually attached to the active row.
  const bool liveWaterfallLayout = (s.modulation == RadioModulation::FM && fmLayout_ == 5) ||
    (s.modulation != RadioModulation::FM && amLayout_ == 4);
  const uint32_t redrawInterval = menuOpen ? ((menuPage==21 || menuPage==23 || menuPage==24 || menuPage==28 || menuPage==29 || menuPage==41 || menuPage==42) ? 100 : ((menuPage==6 || menuPage==19 || menuPage==22 || menuPage==26 || menuPage==43 || menuPage==44 || menuPage==45 || (menuPage==30||menuPage==31||menuPage==32||menuPage==33||menuPage==34||menuPage==35||menuPage==36||menuPage==37||menuPage==38||menuPage==39||menuPage==40||menuPage==55||menuPage==56)) ? 20 : 500)) : (liveWaterfallLayout ? 120 : 40);
  // A static overlay does not need the underlying layout drawn every 40 ms.
  // Changes are composed as one frame; direct-render fallback only updates the
  // panel if it is already visible, then redraws the radio once on closing.
  if(overlayPage && !overlayChanged && !menuStateChanged && !overlayValueChanged && !wifiNoticeChanged)return;
  if(!returningToRadio && !overlayChanged && !overlayValueChanged && !wifiNoticeChanged && s.generation==lastGeneration_ && now-lastDrawMs_<redrawInterval && !menuStateChanged)return;
  const bool overlayOnly=overlayPage && !overlayChanged && !useSprite_;
  lastOverlayPage_=overlayPage;
  lastOverlayFrequency_=s.frequencyKHz;
  lastOverlayBfo_=s.bfoOffsetHz;
  lastGeneration_=s.generation;
  lastDrawMs_=now;
  lastMenuOpen_=menuOpen;
  lastMenuSliderAdjustmentActive_=sliderAdjustmentActive;
  lastMenuPage_=menuPage;
  lastMenuSelection_=menuSelection;
  lastMenuVolume_=volume;
  lastMenuLayout_=static_cast<uint8_t>(fmLayout_ + (amLayout_ << 1));
  lastMenuBrightness_=brightness_;
  lastMenuTheme_=themeIndex_;
  lastMenuUsbLoggingEnabled_=usbLoggingEnabled;
  lastQuickMenuActive_=quickMenuActive;
  lastQuickMenuSelection_=quickMenuSelection;
  if (menuOpen && !overlayPage) {
    if(menuPage==MiniOsMenu::kDateTimePage && dateTimeView) {
      if(useSprite_){sprite_.fillSprite(BLACK);drawUtcDateTime(sprite_,*dateTimeView);sprite_.pushSprite(0,0);}
      else drawUtcDateTime(device_,*dateTimeView);
      return;
    }
    if(menuPage==30||menuPage==31||menuPage==32||menuPage==33||menuPage==34||menuPage==35||menuPage==36||menuPage==37||menuPage==38||menuPage==39||menuPage==40||menuPage==55||menuPage==56){int8_t category=-1;for(uint8_t i=0;i<kDecoderFrequencyCategoryCount;++i)if(kDecoderFrequencyCategoryPages[i]==menuPage){category=static_cast<int8_t>(i);break;}if(category>=0){if(useSprite_){sprite_.fillSprite(BLACK);drawDecoderFrequencyPage(sprite_,static_cast<uint8_t>(category),menuSelection);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawDecoderFrequencyPage(device_,static_cast<uint8_t>(category),menuSelection);}return;}}
    if(menuPage==22 || menuPage==23 || menuPage==24 || menuPage==29){if(useSprite_){sprite_.fillSprite(BLACK);drawRadioUtilityPage(sprite_,menuPage,menuSelection,s,memorySlot,memoryCount,memoryEditActive,memoryEditName,memoryEditCursor,scanCount,scanCapacity,scanState,seekState,scanPoints,scanBackSelected,memoryEntry);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawRadioUtilityPage(device_,menuPage,menuSelection,s,memorySlot,memoryCount,memoryEditActive,memoryEditName,memoryEditCursor,scanCount,scanCapacity,scanState,seekState,scanPoints,scanBackSelected,memoryEntry);}return;}
    if(menuPage==21){if(useSprite_){sprite_.fillSprite(BLACK);drawLegacyCWPage(sprite_,s,cwWifiBlocked,cwText,cwSignal);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawLegacyCWPage(device_,s,cwWifiBlocked,cwText,cwSignal);}return;}
    if(menuPage==28){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxSelectionPage(sprite_,menuSelection,ftxService,ftxWifiOff,ftxUtcSynchronized,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxSelectionPage(device_,menuSelection,ftxService,ftxWifiOff,ftxUtcSynchronized,ftxUiState);}return;}
    if(menuPage==42){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxActionsPage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxActionsPage(device_,ftxUiState);}return;}
    if(menuPage==43){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxPresetsPage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxPresetsPage(device_,ftxUiState);}return;}
    if(menuPage==44){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxVolumePage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxVolumePage(device_,ftxUiState);}return;}
    if(menuPage==45){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxQthPage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxQthPage(device_,ftxUiState);}return;}
    if(menuPage==41){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxActivePage(sprite_,s,ftxService,ftxWifiOff,ftxUtcSynchronized,menuSelection,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxActivePage(device_,s,ftxService,ftxWifiOff,ftxUtcSynchronized,menuSelection,ftxUiState);}return;}
    if(menuPage==19 && keypadView){if(useSprite_){sprite_.fillSprite(BLACK);drawFrequencyKeypad(sprite_,*keypadView);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFrequencyKeypad(device_,*keypadView);}return;}
    if(menuPage==6){if(useSprite_){sprite_.fillSprite(BLACK);drawFileMenu(sprite_,filePath,fileEntries,fileCount,fileSelection,fileMode,fileActionSelection,fileSelectedName,fileMessage);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFileMenu(device_,filePath,fileEntries,fileCount,fileSelection,fileMode,fileActionSelection,fileSelectedName,fileMessage);}return;}
    const bool liveSliderOverlay = sliderAdjustmentActive &&
      ((menuPage == 1 && menuSelection == 1) || (menuPage == 2 && menuSelection == 1));
    if (useSprite_) {
      if (!liveSliderOverlay) sprite_.fillSprite(BLACK);
      drawMenu(sprite_, menuPage, menuSelection, volume, brightness_, s.modulation == RadioModulation::FM ? fmLayout_ : amLayout_, s.modulation, s.frequencyKHz, s.bfoOffsetHz, themeIndex_, sliderAdjustmentActive, wifiMode, wifiConnected, wifiSsid, wifiIp, usbLoggingEnabled, weatherSnapshot, moonSnapshot);
      sprite_.pushSprite(0,0);
    } else {
      if (!liveSliderOverlay) device_.fillScreen(BLACK);
      drawMenu(device_, menuPage, menuSelection, volume, brightness_, s.modulation == RadioModulation::FM ? fmLayout_ : amLayout_, s.modulation, s.frequencyKHz, s.bfoOffsetHz, themeIndex_, sliderAdjustmentActive, wifiMode, wifiConnected, wifiSsid, wifiIp, usbLoggingEnabled, weatherSnapshot, moonSnapshot);
    }
    return;
  }

  // Keep the RDS ticker independent from radio-state polling. The SI4735
  // delivers text in bursts; the display animation must advance between them.
  char tickerText[72];
  snprintf(tickerText, sizeof(tickerText), "%s    ", s.radioText);
  const char* measuredText = tickerText;
  int textWidth = 0;
  if (useSprite_) {
    sprite_.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    textWidth = sprite_.textWidth(measuredText);
  } else {
    device_.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    textWidth = device_.textWidth(measuredText);
  }
  const int textViewportWidth = device_.width() - 126;
  if (strcmp(lastRadioTextRow_, s.radioText) != 0) {
    strncpy(lastRadioTextRow_, s.radioText, sizeof(lastRadioTextRow_) - 1);
    lastRadioTextRow_[sizeof(lastRadioTextRow_) - 1] = '\0';
    radioTextOffset_ = 0;
    radioTextHoldStartMs_ = now;
    radioTextLastStepMs_ = now;
  }
  const bool scrollRadioText = s.radioText[0] && textWidth > textViewportWidth;
  if (!scrollRadioText) {
    radioTextOffset_ = 0;
  } else if (now - radioTextHoldStartMs_ >= 1000 && now - radioTextLastStepMs_ >= 25) {
    --radioTextOffset_;
    if (radioTextOffset_ <= -textWidth) radioTextOffset_ = 0;
    radioTextLastStepMs_ = now;
  }

  const uint8_t* logoData = nullptr;
  size_t logoLength = 0;
  bool logoIsJpg = false;
  char logoKey[40] = {};
  if (s.piCode != 0 && s.frequencyKHz != 0) {
    snprintf(logoKey, sizeof(logoKey), "%04X_%lu",
      static_cast<unsigned>(s.piCode), static_cast<unsigned long>(s.frequencyKHz));
  }
  // HJB intentionally has no sender-logo area and must not trigger logo lookups.
  const bool useFmStandard = fmLayout_ == 0 && s.modulation == RadioModulation::FM;
  const bool logoLocked = useFmStandard && logoClient && logoKey[0] &&
    logoClient->lockLogo(logoKey, logoData, logoLength, logoIsJpg);
  const bool logoSearching = useFmStandard && !logoLocked && logoClient && logoClient->isLookupPending(logoKey);
  draw(s,radioReady,wifiConnected,lastInputEvent,inputEventCount,
       logoLocked ? logoData : nullptr,logoLocked ? logoLength : 0,logoIsJpg,logoSearching,
       radioTextOffset_, scrollRadioText, millis() < tuningUntilMs_, eibiStation, eibiStatus, eibiAvailable, eibiDownloading,
       overlayPage, overlaySelection, volume, overlayOnly, wifiNotice);
  if (logoLocked) logoClient->unlockLogo();
}



template <typename Canvas>
void drawLayout(Canvas& canvas,const RadioSnapshot& s,bool radioReady,bool wifiConnected,
                const char* lastInputEvent,uint32_t inputEventCount,
                const uint8_t* logoData,size_t logoLength,bool logoIsJpg,bool logoSearching,
                int16_t radioTextOffset,bool scrollRadioText,bool frequencyBlue,const char* eibiStation,const char* eibiStatus,bool eibiAvailable,bool eibiDownloading) {
  const int w=canvas.width();
  const int h=canvas.height();
  (void)lastInputEvent; (void)inputEventCount;

  // A menu may leave the shared LovyanGFX canvas right-aligned or scaled.
  // Restore the radio layout's drawing defaults before placing any content.
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextSize(1.0f);
  canvas.setFont(&lgfx::fonts::Font0);

  canvas.fillScreen(BLACK);

  // Header: band, future RDS clock position, WLAN and estimated battery.
  drawNetworkBatteryStatus(canvas,wifiConnected);
  centered(canvas,s.bandName,w/2,5,GREEN,&lgfx::fonts::Font2);
  // Show only a valid RDS CT clock; otherwise keep the center completely blank.
  if (s.rdsClockValid) {
    char clockText[6];
    snprintf(clockText,sizeof(clockText),"%02u:%02u",
      static_cast<unsigned>(s.rdsClockHour),
      static_cast<unsigned>(s.rdsClockMinute));
    centered(canvas,clockText,w/2,5,WHITE,&lgfx::fonts::Font2);
  }

  canvas.drawFastHLine(8,25,w-16,DARK_GREEN);

  // Keep the station-name row inside the right-hand content area so it
  // never paints over the station-logo frame.
  constexpr int stationX = 124;
  // Font7 has a little leading side-bearing on a three-digit MHz value.
  // Move only the frequency slightly left; keep clear of the logo border.
  const int frequencyX = (s.frequencyKHz / 1000UL) >= 100UL ? 116 : 124;
  const char* station=s.stationName[0]?s.stationName:(radioReady?"--":"RADIO OFFLINE");
  canvas.fillRect(stationX,29,w-stationX-8,22,BLACK);
  text(canvas,station,stationX,30,WHITE,&lgfx::fonts::FreeSansBold9pt7b);

  // Left-hand station logo. Source files remain at their original resolution;
  // the renderer scales them proportionally into this display viewport.
  constexpr int logoX=8, logoY=27, logoW=108, logoH=108;
  canvas.fillRoundRect(logoX,logoY,logoW,logoH,6,WHITE);
  bool logoDrawn=false;
  if(logoData&&logoLength){
    uint16_t sourceW=0,sourceH=0;
    if(getLogoDimensions(logoData,logoLength,sourceW,sourceH)){
      const float sx=static_cast<float>(logoW-8)/sourceW;
      const float sy=static_cast<float>(logoH-8)/sourceH;
      const float scale=sx<sy?sx:sy;
      const int drawW=static_cast<int>(sourceW*scale+0.5f);
      const int drawH=static_cast<int>(sourceH*scale+0.5f);
      const int drawX=logoX+(logoW-drawW)/2;
      const int drawY=logoY+(logoH-drawH)/2;
      if(logoIsJpg)
        logoDrawn=canvas.drawJpg(logoData,logoLength,drawX,drawY,0,0,0,0,scale,scale);
      else
        logoDrawn=canvas.drawPng(logoData,logoLength,drawX,drawY,0,0,0,0,scale,scale);
    }
  }
  if(!logoDrawn){
    canvas.fillRoundRect(logoX,logoY,logoW,logoH,6,BLACK);
    canvas.drawRoundRect(logoX,logoY,logoW,logoH,6,0x7BEF);
    if (logoSearching) {
      centered(canvas,"SEARCHING",logoX+logoW/2,logoY+39,WHITE,&lgfx::fonts::FreeSansBold9pt7b);
      centered(canvas,"LOGO...",logoX+logoW/2,logoY+59,WHITE,&lgfx::fonts::FreeSansBold9pt7b);
    } else {
      centered(canvas,logoData?"LOGO ERROR":"NO LOGO",logoX+logoW/2,logoY+47,WHITE,&lgfx::fonts::FreeSansBold9pt7b);
    }
  }

  // ATS Mini DEV TEF layout 7-segment Font7, scaled to fit the FM panel.
  char frequency[24];
  const bool isFm = s.modulation == RadioModulation::FM;
  const bool isSsb = s.modulation == RadioModulation::LSB ||
                     s.modulation == RadioModulation::USB;
  if (isFm) {
    snprintf(frequency,sizeof(frequency),"%lu.%02lu",
      static_cast<unsigned long>(s.frequencyKHz/1000),
      static_cast<unsigned long>((s.frequencyKHz%1000)/10));
  } else if (isSsb) {
    // Show the SSB carrier frequency in kHz with three decimal places.
    // The BFO remains a separate audio offset; this is display formatting,
    // not a claim of 1 Hz RF synthesizer resolution.
    snprintf(frequency,sizeof(frequency),"%lu.000",
      static_cast<unsigned long>(s.frequencyKHz));
  } else {
    snprintf(frequency,sizeof(frequency),"%lu",static_cast<unsigned long>(s.frequencyKHz));
  }
  canvas.setTextColor(frequencyBlue?0x249F:FREQ_COLOR,BLACK);
  canvas.setFont(&lgfx::fonts::Font7);
  canvas.setTextSize(isFm ? 0.78f : (isSsb ? 0.56f : 0.68f));
  canvas.drawString(frequency,frequencyX,55);
  canvas.setTextSize(1.0f);

  // FM uses MHz; LW/MW/SW/ALL use kHz like the ATS Mini DEV receiver.
  canvas.setTextColor(UNIT_COLOR,BLACK);
  canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  canvas.drawRightString(isFm ? "MHz" : "kHz",w-8,84);

  // Stereo and PTY share the full row; the redundant RDS badge is removed.
  const int badgeY=103;
  canvas.drawRoundRect(124,badgeY,78,20,5,GREEN);
  centered(canvas,isFm?(s.stereo?"STEREO":"MONO"):(s.modulation==RadioModulation::AM?"AM":(s.modulation==RadioModulation::USB?"USB":"LSB")),163,badgeY+6,GREEN,&lgfx::fonts::Font0);

  static const char* const ptyNames[32]={
    "NONE","NEWS","CURRENT AFFAIRS","INFO","SPORT","EDUCATION","DRAMA","CULTURE",
    "SCIENCE","VARIED","POP MUSIC","ROCK MUSIC","EASY LISTENING","LIGHT CLASSICS",
    "SERIOUS CLASSICS","OTHER MUSIC","WEATHER","FINANCE","CHILDREN","SOCIAL",
    "RELIGION","PHONE IN","TRAVEL","LEISURE","JAZZ","COUNTRY","NATIONAL MUSIC",
    "OLDIES","FOLK MUSIC","DOCUMENTARY","ALARM TEST","ALARM"
  };
  const char* pty=ptyNames[s.pty<32?s.pty:0];
  canvas.drawRoundRect(210,badgeY,w-218,20,5,WHITE);
  canvas.setFont(&lgfx::fonts::Font0);
  canvas.setTextColor(WHITE,BLACK);
  canvas.drawCenterString(pty,210+(w-218)/2,badgeY+6);

  // Bottom RT ticker in its own neon-green rounded frame.
  constexpr int rtX=8,rtY=138,rtW=304,rtH=26;
  canvas.drawRoundRect(rtX,rtY,rtW,rtH,7,GREEN);
  const char* rt=s.radioText;
  // Slightly larger bold lettering makes the RT line easier to read while
  // keeping enough vertical room inside the 26 px ticker frame.
  canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  canvas.setTextColor(RDS_COLOR,BLACK);
  canvas.setClipRect(rtX+10,rtY+2,rtW-20,rtH-4);
  if(scrollRadioText){
    char ticker[72];
    snprintf(ticker,sizeof(ticker),"%s    ",s.radioText);
    const int tickerWidth=canvas.textWidth(ticker);
    canvas.drawString(ticker,rtX+14+radioTextOffset,rtY+4);
    canvas.drawString(ticker,rtX+14+radioTextOffset+tickerWidth,rtY+4);
  } else {
    canvas.drawString(rt,rtX+14,rtY+4);
  }
  canvas.clearClipRect();
}
template <typename Canvas>
void drawTef6686FmVersion(Canvas& c, const RadioSnapshot& s, bool wifiConnected) {
  constexpr uint16_t BG=0x0000, BLUE=0x001F, CYAN=0x07FF;
  constexpr uint16_t GREEN_TEF=0xBFE0, GREY=0x4208, YELLOW_TEF=0xFFE0, RED_TEF=0xF800;
  const int w=c.width();
  c.fillScreen(BG);

  // Header and radio status, matching the original ATS Mini Dev TEF6686 layout.
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.setTextDatum(TL_DATUM);
  c.setTextColor(GREEN_TEF,BG);
  c.drawString(s.bandName,16,3);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(wifiConnected?CYAN:GREY,BG);
  c.drawRightString(wifiConnected?"WLAN+":"WLAN-",w-10,5);

  // Reception mode, stereo/mono and frequency unit.
  c.drawRoundRect(10,24,48,20,3,BLUE);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.setTextDatum(MC_DATUM);
  c.setTextColor(GREEN_TEF,BG);
  c.drawString("FM",34,34);

  c.drawRoundRect(10,48,48,20,3,BLUE);
  c.setTextColor(s.stereo?RED_TEF:0xFFFF,BG);
  c.drawString(s.stereo?"ST":"MO",34,58);

  c.drawRect(242,24,68,20,BLUE);
  c.setTextColor(GREEN_TEF,BG);
  c.drawString("MHz",276,34);

  // Large frequency digits use the ATS Mini's seven-segment Font7.
  char frequency[20];
  snprintf(frequency,sizeof(frequency),"%lu.%02lu",
    static_cast<unsigned long>(s.frequencyKHz/1000UL),
    static_cast<unsigned long>((s.frequencyKHz%1000UL)/10UL));
  c.setFont(&lgfx::fonts::Font7);
  c.setTextDatum(MR_DATUM);
  c.setTextColor(GREEN_TEF,BG);
  c.setTextSize(0.78f);
  c.drawString(frequency,238,43);
  c.setTextSize(1.0f);

  // Signal meter follows the Dev's 150 ms falling decay and green/yellow/red scale.
  constexpr int meterX=10,meterY=76,meterW=300,meterH=32;
  constexpr int barX=43,barY=87,barW=250,barH=7;
  const int signal=constrain(static_cast<int>(s.rssi),0,60);
  const int targetW=map(signal,0,60,0,barW);
  static int displayedW=0;
  static uint32_t lastMeterUpdate=0;
  const uint32_t now=millis();
  if(!lastMeterUpdate)lastMeterUpdate=now;
  const uint32_t elapsed=now-lastMeterUpdate;
  if(targetW>=displayedW){displayedW=targetW;lastMeterUpdate=now;}
  else if(elapsed>=150){displayedW-=static_cast<int>(elapsed/150)*5;if(displayedW<targetW)displayedW=targetW;lastMeterUpdate=now;}
  displayedW=constrain(displayedW,0,barW);
  c.drawRect(meterX,meterY,meterW,meterH,BLUE);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  c.setTextDatum(TL_DATUM);
  c.setTextColor(GREEN_TEF,BG);
  c.drawString("S",18,meterY+5);
  c.fillRect(barX,barY,barW,barH,GREY);
  const int greenEnd=barW*65/100,yellowEnd=barW*82/100;
  if(displayedW>0){
    c.fillRect(barX,barY,min(displayedW,greenEnd),barH,GREEN_TEF);
    if(displayedW>greenEnd)c.fillRect(barX+greenEnd,barY,min(displayedW,yellowEnd)-greenEnd,barH,YELLOW_TEF);
    if(displayedW>yellowEnd)c.fillRect(barX+yellowEnd,barY,displayedW-yellowEnd,barH,RED_TEF);
  }
  const int scaleValues[]={0,10,20,30,40,50,60};
  for(int i=0;i<7;++i){int x=barX+map(scaleValues[i],0,60,0,barW);c.drawLine(x,barY-2,x,barY+barH+2,CYAN);}

  // PS field: live RDS station name.
  constexpr int psX=10,psY=116,psW=300,psH=21;
  c.drawRect(psX,psY,psW,psH,BLUE);
  c.setFont(&lgfx::fonts::FreeSans9pt7b);
  c.setTextDatum(TL_DATUM);
  c.setTextColor(CYAN,BG);
  c.drawString("PS:",psX+5,psY+2);
  if(s.stationName[0]){
    c.setTextColor(GREEN_TEF,BG);
    c.setClipRect(psX+38,psY+1,psW-43,psH-2);
    c.drawString(s.stationName,psX+40,psY+2);
    c.clearClipRect();
  }

  // RT field: Dev-compatible prepared RadioText, clipped to the original field.
  constexpr int rtX=10,rtY=141,rtW=300,rtH=22;
  c.drawRect(rtX,rtY,rtW,rtH,BLUE);
  c.setFont(&lgfx::fonts::FreeSans9pt7b);
  c.setTextDatum(TL_DATUM);
  c.setTextColor(CYAN,BG);
  c.drawString("RT:",rtX+5,rtY+2);
  if(s.radioText[0]){
    c.setTextColor(GREEN_TEF,BG);
    c.setClipRect(rtX+38,rtY+1,rtW-43,rtH-2);
    c.drawString(s.radioText,rtX+40,rtY+2);
    c.clearClipRect();
  }
}

void DisplayDriver::draw(const RadioSnapshot& s,bool radioReady,bool wifiConnected,const char* lastInputEvent,uint32_t inputEventCount,const uint8_t* logoData,size_t logoLength,bool logoIsJpg,bool logoSearching,int16_t radioTextOffset,bool scrollRadioText,bool frequencyBlue,const char* eibiStation,const char* eibiStatus,bool eibiAvailable,bool eibiDownloading,uint8_t overlayPage,uint8_t overlaySelection,uint8_t volume,bool overlayOnly,const WifiNoticeView* wifiNotice) {
  auto paintOverlay=[&](auto& canvas) {
    if (overlayPage==254 && wifiNotice) drawWifiNoticeOverlay(canvas,*wifiNotice);
    else if (overlayPage) drawRadioValueOverlay(canvas,overlayPage,overlaySelection,volume,brightness_,s,themeIndex_);
  };
  if (overlayOnly) { paintOverlay(device_); return; }
  // All existing radio layout renderers draw to one canvas. Before transferring
  // the sprite, composite the opaque overlay onto it exactly once.
  auto paintRadio=[&](auto& canvas) {
    if (s.modulation==RadioModulation::FM) {
      if (fmLayout_==4) SWLayouts::drawDecoder(canvas,s,radioReady,wifiConnected);
      else if(fmLayout_==5) {
        if(fmAudioFft_) fmAudioFft_->copyWaterfall(fmFftBuffer_);
        const bool available=fmAudioFft_ && fmAudioFft_->available();
        FmAudioFftLayout::draw(canvas,s,fmFftBuffer_,available);
      } else if(fmLayout_==2) drawTef6686FmVersion(canvas,s,wifiConnected);
      else if(fmLayout_==1) drawHJBLayout(canvas,s,radioReady,wifiConnected,frequencyCursor_);
      else drawLayout(canvas,s,radioReady,wifiConnected,lastInputEvent,inputEventCount,logoData,logoLength,logoIsJpg,logoSearching,radioTextOffset,scrollRadioText,frequencyBlue,eibiStation,eibiStatus,eibiAvailable,eibiDownloading);
    } else {
      switch(amLayout_) {
        case 1: drawHJBLayout(canvas,s,radioReady,wifiConnected,frequencyCursor_); break;
        case 4: SWLayouts::drawDecoder(canvas,s,radioReady,wifiConnected); break;
        case 7: SWLayouts::drawTiny(canvas,s,radioReady,wifiConnected); break;
        case 8: SWLayouts::drawTef6686SW(canvas,s,radioReady,wifiConnected,eibiStation,eibiStatus,eibiAvailable,eibiDownloading); break;
        default: drawHJBLayout(canvas,s,radioReady,wifiConnected,frequencyCursor_); break;
      }
    }
    paintOverlay(canvas);
  };
  if(useSprite_) { sprite_.fillSprite(BLACK); paintRadio(sprite_); sprite_.pushSprite(0,0); }
  else { device_.fillScreen(BLACK); paintRadio(device_); }
}
