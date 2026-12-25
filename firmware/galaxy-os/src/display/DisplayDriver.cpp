#include "DisplayDriver.h"
#include "../eibi/EiBiStatusPresentation.h"
#include "QthPresentation.h"
#include "../network/BleAdhocUi.h"
#include "../programmes/ManualTuningUi.h"
#include "../programmes/NativeSpectrumUi.h"
#include "ats/AtsLayoutRenderer.h"
#include "../programmes/ProgrammeMonitorUi.h"
#include "../programmes/CwTrainerUi.h"
#include "../eibi/EiBiOnAirUi.h"
#include "../radio/BandOpeningUi.h"
#include "../programmes/RfSweepUi.h"
#include "GermanMenuGlyph.h"
#include "../locale/LocaleFont.h"
#include "../locale/MenuText.h"
#include "../locale/ProgramText.h"
#include "../locale/DecoderText.h"
#include "../digital/ftx/AmberwaveFtxLayout.h"
#include "../digital/ftx/AmberwaveFtxFlags.h"
#include "../digital/ftx/DecoderMenuUi.h"
#include <esp_attr.h>
#include "ThemeManager.h"

#include "DisplayStatusBar.h"
#include "../radio/BandManager.h"
#include "../radio/MemoryService.h"
#include "../radio/DecoderFrequencyList.h"
#include "../radio/DecoderFrequencyPresentation.h"
#include "../menus/MenuSSB.h"
#include "../menus/MenuModelCatalog.h"
#include <WiFi.h>
#include "../network/WifiClient.h"
#include "../weather/WeatherService.h"
#include "../system/MoonCalendar.h"
#include "../cw/CwUi.h"
#include "../digital/rtty/RttyUi.h"
#include "../digital/navtex/NavtexUi.h"
#include "../digital/wefax/WefaxUi.h"
#include "../digital/psk/Psk31Ui.h"
#include "../digital/aprs/HfAprsUi.h"
#include "../digital/sstv/SstvUi.h"
#include "../digital/olivia/OliviaUi.h"
#include "../digital/wspr/WsprUi.h"
#include "../digital/hell/FeldHellUi.h"
#include "../digital/js8/Js8Ui.h"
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
void applyThemePalette(uint8_t index) {
  (void)index; // unchanged Galaxy menu/decoder palette; ATS layout owns its theme.
  BLACK=0x0000; WHITE=0xFFFF; GREEN=0x07E0; CYAN=0x07FF;
  DARK_GREEN=0x0320; YELLOW=0xFFE0; MUTED=0x7BEF;
  FREQ_COLOR=0x07E0; UNIT_COLOR=0x07E0; RDS_COLOR=0xFFFF;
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
  const auto* native=GalaxyLocale::Font::forMenu(font,value);
  if(native!=font){d.setFont(native);d.setTextColor(color);d.setTextDatum(TL_DATUM);return d.drawString(value,x,y);}
  d.setFont(font);
  d.setTextColor(color);
  d.setTextDatum(TL_DATUM);
  int cursor=x;
  while(value && *value) {
    const auto decoded=GermanMenuGlyph::next(value);
    char glyph[2]={decoded.base,0};
    const int width=d.textWidth(glyph);
    for(uint8_t n=0;n<decoded.repeat;++n) {
      d.drawString(glyph,cursor,y);
      d.drawString(glyph,cursor+1,y);
      if(decoded.umlaut) {
        const int center=cursor+width/2;
        // Real two-dot umlauts also at Font0 size; do not spill into neighbours.
        if(width>=9) {
          d.fillCircle(center-3,y-2,1,color);
          d.fillCircle(center+3,y-2,1,color);
        } else {
          d.drawPixel(center-1,y-2,color);
          d.drawPixel(center+1,y-2,color);
        }
      }
      cursor+=width;
    }
    value+=decoded.bytes;
  }
  return cursor-x;
}

// Use the same LovyanGFX font family as the ATS reference: Font0 6x8,
// Font2 16px and Font4 26px. Measure explicit umlauts/expanded sharp-s.
template <typename Canvas>
int menuTextWidth(Canvas& d,const char* text,const lgfx::IFont* font) {
  const auto* native=GalaxyLocale::Font::forMenu(font,text);
  if(native!=font){d.setFont(native);return d.textWidth(text);}
  d.setFont(font);
  int width=0;
  while(text && *text) {
    const auto decoded=GermanMenuGlyph::next(text);
    char glyph[2]={decoded.base,0};
    width+=d.textWidth(glyph)*decoded.repeat;
    text+=decoded.bytes;
  }
  return width+(width?1:0);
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
      const size_t glyphBytes = GermanMenuGlyph::next(q).bytes;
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
void drawQuickMenuOverlay(Canvas& canvas, uint8_t themeIndex, uint8_t selection, bool live, bool speed) {
  const int count=speed?MiniOsMenu::kLiveWaterfallClockCount+1:MiniOsMenu::quickMenuItemCount(live);
  if(selection>=count)selection=count-1;
  (void)themeIndex;
  constexpr uint16_t panelBg=0x0000, accent=0x07FF, line=0x001F, fg=0xFFFF;
  constexpr int panelW=224,panelH=162;
  const int x=(canvas.width()-panelW)/2, y=(canvas.height()-panelH)/2;
  canvas.fillRect(x,y,panelW,panelH,panelBg);
  canvas.drawRoundRect(x,y,panelW,panelH,6,accent);
  drawFittedMenuText(canvas,speed?GalaxyLocale::MenuText::WaterfallClock:GalaxyLocale::MenuText::QuickMenu,x+10,x+panelW-10,y+8,accent,&lgfx::fonts::Font2);
  canvas.drawFastHLine(x+9,y+29,panelW-18,line);
  const int first=max(0,min(count-3,static_cast<int>(selection)-1));
  for (int row=0;row<3;++row) {
    const int i=first+row,rowY=y+35+row*32;
    if(i==selection) canvas.drawRoundRect(x+6,rowY,panelW-12,29,3,accent);
    char number[5]; snprintf(number,sizeof(number),"%02u",static_cast<unsigned>(i+1));
    drawFittedMenuText(canvas,number,x+13,x+41,rowY+7,accent,&lgfx::fonts::Font2);
    drawFittedMenuText(canvas,speed?MiniOsMenu::liveWaterfallClockLabel(i):MiniOsMenu::quickMenuLabel(live,i),x+45,x+panelW-12,rowY+7,fg,&lgfx::fonts::Font2);
  }
  drawFittedMenuText(canvas,GalaxyLocale::MenuText::TurnSelect,x+10,x+panelW/2,y+146,accent,&lgfx::fonts::Font0);
  drawFittedMenuText(canvas,selection==count-1?GalaxyLocale::MenuText::ClickBack:GalaxyLocale::MenuText::ClickOk,x+panelW/2+2,x+panelW-10,y+146,accent,&lgfx::fonts::Font0,MenuTextAlign::Right);
  canvas.setTextDatum(TL_DATUM);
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
  drawFittedMenuText(d, GalaxyLocale::MenuText::AboutReceiver, 12, 308, 8, white, &lgfx::fonts::Font2);
  drawFittedMenuText(d, page == 0 ? GalaxyLocale::MenuText::AllBandReceiver : GalaxyLocale::MenuText::OpenSourceProject,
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
    drawFittedMenuText(d, GalaxyLocale::ProgramText::FirmwareLabel, 13, 84, 56, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, GalaxyLocale::MenuText::Development, 87, 247, 56, cyan, &lgfx::fonts::Font2);
    drawFittedMenuText(d, GalaxyLocale::ProgramText::BuildLabel, 13, 84, 76, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, __DATE__, 87, 247, 76, cyan, &lgfx::fonts::Font2);
    drawFittedMenuText(d, GalaxyLocale::MenuText::DeviceLabel, 13, 84, 96, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, GalaxyLocale::MenuText::DeviceReceiver, 87, 247, 96, cyan, &lgfx::fonts::Font2);
    d.drawRoundRect(12, 121, 235, 28, 4, blue);
    drawFittedMenuText(d, "github.com/firetvstick2k2-afk", 20, 244, 129, cyan, &lgfx::fonts::Font2);
  } else {
    drawFittedMenuText(d, GalaxyLocale::ProgramText::OriginalCredit, 13, 247, 55, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, GalaxyLocale::ProgramText::TeamCredit, 13, 247, 75, muted, &lgfx::fonts::Font2);
    drawFittedMenuText(d, GalaxyLocale::MenuText::LibraryLabel, 13, 247, 95, muted, &lgfx::fonts::Font2);
    d.drawFastHLine(12, 119, 235, blue);
    drawFittedMenuText(d, "Galaxy OS: Firetvstick2k2-afk", 13, 247, 128, cyan, &lgfx::fonts::Font2);
  }
  drawFittedMenuText(d, page == 0 ? GalaxyLocale::MenuText::TurnNextPage : GalaxyLocale::MenuText::TurnPrevPage,
    12, 220, 151, muted, &lgfx::fonts::Font0);
  drawFittedMenuText(d, GalaxyLocale::MenuText::ClickReturn, 220, 307, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
  drawFittedMenuText(d, page == 0 ? "1/2" : "2/2", 272, 307, 29, cyan, &lgfx::fonts::Font2, MenuTextAlign::Right);
}
template <typename Canvas>
void drawAtsWifiInfo(Canvas& d, uint8_t wifiMode, bool connected, const char* ssid, const char* ip) {
  const uint16_t blue = 0x001F, cyan = 0x07FF;
  // Read only: displaying information cannot activate or change Wi-Fi.
  const wifi_mode_t mode = WiFi.getMode();
  const bool ap = mode == WIFI_AP || mode == WIFI_AP_STA;
  const bool sta = mode == WIFI_STA || mode == WIFI_AP_STA;
  const char* modeText = ap ? (sta ? GalaxyLocale::ProgramText::ApClient : GalaxyLocale::ProgramText::AccessPoint) : (sta ? GalaxyLocale::ProgramText::Client : GalaxyLocale::ProgramText::Aus);
  const char* status = connected ? (ap ? GalaxyLocale::ProgramText::ConnectedAp : GalaxyLocale::ProgramText::Connected) :
    (ap ? GalaxyLocale::ProgramText::ApReady : (sta ? GalaxyLocale::ProgramText::NotConnected : GalaxyLocale::ProgramText::Disabled));
  char lines[6][96];
  snprintf(lines[0], sizeof(lines[0]), GalaxyLocale::ProgramText::ModeFormat, modeText);
  snprintf(lines[1], sizeof(lines[1]), GalaxyLocale::ProgramText::StatusFormat, status);
  snprintf(lines[2], sizeof(lines[2]), "SSID: %s", ssid && *ssid ? ssid : "-");
  snprintf(lines[3], sizeof(lines[3]), "IP: %s", ip && *ip ? ip : "-");
  if (ap) {
    const String apIp = WiFi.softAPIP().toString();
    snprintf(lines[4], sizeof(lines[4]), GalaxyLocale::ProgramText::ApClientsFormat,
      apIp.c_str(), static_cast<unsigned>(WiFi.softAPgetStationNum()));
  } else if (connected) {
    snprintf(lines[4], sizeof(lines[4]), GalaxyLocale::ProgramText::SignalFormat, static_cast<int>(WiFi.RSSI()));
  } else {
    snprintf(lines[4], sizeof(lines[4]), "%s", GalaxyLocale::ProgramText::LinkEmpty);
  }
  snprintf(lines[5], sizeof(lines[5]), GalaxyLocale::ProgramText::HostFormat, ((ap || connected) && wifiMode != 4) ? WifiClient::localHostName() : "-");
  d.fillScreen(0x0000);
  d.fillRoundRect(18, 15, 284, 136, 7, 0x0841);
  d.drawRoundRect(18, 15, 284, 136, 7, cyan);
  d.drawRoundRect(19, 16, 282, 134, 6, blue);
  drawFittedMenuText(d, GalaxyLocale::MenuText::WifiInformation, 30, 290, 22, cyan, &lgfx::fonts::Font2);
  d.drawFastHLine(28, 42, 264, blue);
  for (uint8_t i = 0; i < 6; ++i)
    drawFittedMenuText(d, lines[i], 31, 289, 47 + i * 16, 0xFFFF, &lgfx::fonts::Font2);
  drawFittedMenuText(d, GalaxyLocale::MenuText::ClickBackEn, 12, 308, 155, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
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
  const char* heading=mode==3?GalaxyLocale::MenuText::Destination:mode==1?GalaxyLocale::MenuText::FileAction:mode==2?GalaxyLocale::MenuText::Delete:mode==4?GalaxyLocale::MenuText::NameFolder:GalaxyLocale::MenuText::FileManager;
  drawFittedMenuText(c,heading,18,308,8,white,&lgfx::fonts::Font2);
  char usage[32]; snprintf(usage,sizeof(usage),"%lu/%lu KB",(unsigned long)(LittleFS.usedBytes()/1024),(unsigned long)(LittleFS.totalBytes()/1024));
  drawFittedMenuText(c,(mode==1||mode==2)?selected:(path?path:"/"),12,215,27,muted,&lgfx::fonts::Font0);
  drawFittedMenuText(c,usage,218,308,27,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  c.drawFastHLine(10,38,300,blue);
  const char* left=GalaxyLocale::MenuText::TurnSelect, *right=GalaxyLocale::MenuText::ClickOk;
  if(mode==2){
    drawFittedMenuText(c,GalaxyLocale::MenuText::DeleteQuestion,20,300,48,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,selected,20,300,72,muted,&lgfx::fonts::Font2,MenuTextAlign::Center);
    c.drawRoundRect(20,94,280,39,5,cyan);
    drawFittedMenuText(c,action?GalaxyLocale::MenuText::Yes:GalaxyLocale::MenuText::NoBack,28,292,99,action?yellow:white,&lgfx::fonts::Font4,MenuTextAlign::Center);
    right=action?GalaxyLocale::ProgramText::DeleteClick:GalaxyLocale::MenuText::ClickBack;
  } else if(mode==4){
    const bool back=action==sizeof(FileManager::Entry::name)-1;
    if(back){
      drawFittedMenuText(c,GalaxyLocale::MenuText::BackCancel,20,300,78,cyan,&lgfx::fonts::Font4,MenuTextAlign::Center);
      right=GalaxyLocale::MenuText::ClickBack; left=GalaxyLocale::ProgramText::EditContinue;
    } else {
      const size_t len=selected?strlen(selected):0;
      const uint8_t start=action>15?action-15:0;
      char window[24]={};
      if(start<len) snprintf(window,sizeof(window),"%.22s",selected+start);
      drawFittedMenuText(c,window[0]?window:"_",18,302,58,white,&lgfx::fonts::Font2);
      char position[72]; snprintf(position,sizeof(position),GalaxyLocale::ProgramText::CharacterFormat,static_cast<unsigned>(action+1),action<len?selected[action]:'_');
      drawFittedMenuText(c,position,18,302,86,cyan,&lgfx::fonts::Font2);
      drawFittedMenuText(c,GalaxyLocale::MenuText::HoldTurnBack,18,302,116,muted,&lgfx::fonts::Font0);
      left=GalaxyLocale::MenuText::ClickNext; right=GalaxyLocale::ProgramText::HoldSave;
    }
  } else {
    static const char* const actions[]={GalaxyLocale::MenuText::Back,GalaxyLocale::MenuText::Copy,GalaxyLocale::MenuText::Move,GalaxyLocale::MenuText::Rename,GalaxyLocale::MenuText::Delete,GalaxyLocale::MenuText::NewFolder};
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
      else if(i==0) label=mode==3?GalaxyLocale::ProgramText::ChooseFolder:GalaxyLocale::ProgramText::FolderUp;
      else if(i==count+1) label=mode==3?GalaxyLocale::ProgramText::FolderUp:GalaxyLocale::MenuText::NewFolder;
      else if(i==count+2) label=GalaxyLocale::MenuText::Back;
      else if(entries && i-1<count) {
        const auto& e=entries[i-1];
        snprintf(line,sizeof(line),"%s%.47s",e.directory?"[DIR] ":"",e.name); label=line;
      }
      drawFittedMenuText(c,label?label:"",50,302,y+7,white,&lgfx::fonts::Font2);
      c.drawFastHLine(50,y+29,254,blue);
    }
    const bool back=mode==1?active==0:active==count+2;
    right=back?GalaxyLocale::MenuText::ClickBack:GalaxyLocale::MenuText::ClickOk;
  }
  if(message&&message[0]&&mode==0) drawFittedMenuText(c,message,12,308,136,yellow,&lgfx::fonts::Font0);
  drawFittedMenuText(c,left,12,160,151,cyan,&lgfx::fonts::Font0);
  drawFittedMenuText(c,right,164,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
}

template <typename Canvas>
void drawWeatherIcon(Canvas& c, int cx, int cy, uint8_t code, int scale) {
  const uint16_t cloud = 0xBDF7;
  if(code==255)return;
  const bool storm = code == 95 || code == 96 || code == 99;
  const bool rain = (code >= 51 && code <= 67) || (code >= 80 && code <= 82);
  const bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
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
    c.fillTriangle(cx+1*scale,cy+10*scale,cx-7*scale,cy+18*scale,cx+1*scale,cy+18*scale,0xFFE0);
    c.fillTriangle(cx+1*scale,cy+16*scale,cx+10*scale,cy+16*scale,cx-1*scale,cy+23*scale,0xFFE0);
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
    GalaxyLocale::Font::drawFit(c,GalaxyLocale::MenuText::Weather,12,12,w-24,&lgfx::fonts::FreeSansBold9pt7b);
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    c.setTextColor(MUTED_TEXT,PANEL);
    drawFittedMenuText(c,weather && weather->fetching ? GalaxyLocale::ProgramText::WeatherLoading : GalaxyLocale::ProgramText::WeatherUnavailable,12,w-12,66,MUTED_TEXT,&lgfx::fonts::Font2);
    drawFittedMenuText(c,GalaxyLocale::ProgramText::WeatherLocationHint,12,w-12,91,MUTED_TEXT,&lgfx::fonts::Font2);
    drawFittedMenuText(c,GalaxyLocale::MenuText::ClickBack,164,w-12,h-12,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
    return;
  }
  char location[86];
  if(weather->country[0])snprintf(location,sizeof(location),"%s [%s]",weather->location,weather->country);
  else snprintf(location,sizeof(location),"%s",weather->location);
  c.setTextColor(WHITE_TEXT,PANEL);c.setTextDatum(TL_DATUM);
  GalaxyLocale::Font::drawFit(c,location,12,8,w-124,&lgfx::fonts::Font2);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(MUTED_TEXT,PANEL);
  c.setTextDatum(TR_DATUM);
  GalaxyLocale::Font::drawFit(c,weather->stale ? GalaxyLocale::ProgramText::WeatherOld : (page == 0 ? GalaxyLocale::ProgramText::WeatherNow : "2/2"),w-12,12,100,&lgfx::fonts::Font0);
  c.setTextDatum(TL_DATUM);
  c.drawFastHLine(10,27,w-20,FRAME);

  if (page == 0) {
    // Fit the full icon between header and the metric cards (y=119).
    const uint8_t code=weather->weatherCode;
    drawWeatherIcon(c,58,code<=2?83:68,code,2);
    char temperature[16];
    snprintf(temperature,sizeof(temperature),"%d",weather->temperatureC);
    c.setTextColor(WHITE_TEXT,PANEL);
    c.setFont(&lgfx::fonts::Font7);
    c.drawString(temperature,126,34);
    c.setFont(&lgfx::fonts::FreeSansBold18pt7b);
    c.drawString("C",235,48);
    c.drawCircle(229,48,3,WHITE_TEXT);
    drawFittedMenuText(c,weather->description,126,w-10,83,WHITE_TEXT,&lgfx::fonts::Font2);
    char feels[64];
    if(weather->feelsLikeC==INT16_MIN)snprintf(feels,sizeof(feels),"%s","--");
    else snprintf(feels,sizeof(feels),GalaxyLocale::ProgramText::WeatherFeels,weather->feelsLikeC);
    drawFittedMenuText(c,feels,126,w-10,105,MUTED_TEXT,&lgfx::fonts::Font2);

    const int x0=9, y=119, gap=4, boxW=(w-18-3*gap)/4, boxH=30;
    const char* labels[]={GalaxyLocale::ProgramText::WeatherHumidity,GalaxyLocale::ProgramText::WeatherWind,GalaxyLocale::ProgramText::WeatherChance,GalaxyLocale::ProgramText::WeatherPressure};
    char values[4][20];
    if(weather->humidity==255)snprintf(values[0],sizeof(values[0]),"%s","--");else snprintf(values[0],sizeof(values[0]),"%u%%",weather->humidity);
    if(weather->windKmh==UINT16_MAX)snprintf(values[1],sizeof(values[1]),"%s","--");else snprintf(values[1],sizeof(values[1]),"%u km/h",weather->windKmh);
    if(weather->precipitation==255)snprintf(values[2],sizeof(values[2]),"%s","--");else snprintf(values[2],sizeof(values[2]),"%u%%",weather->precipitation);
    if(weather->pressureHpa==UINT16_MAX)snprintf(values[3],sizeof(values[3]),"%s","--");else snprintf(values[3],sizeof(values[3]),"%u hPa",weather->pressureHpa);
    for(int i=0;i<4;++i) {
      const int x=x0+i*(boxW+gap);
      c.drawRoundRect(x,y,boxW,boxH,2,FRAME);
      c.setFont(&lgfx::fonts::Font0); c.setTextColor(MUTED_TEXT,PANEL);
      GalaxyLocale::Font::drawFit(c,labels[i],x+4,y+3,boxW-8,&lgfx::fonts::Font0);
      c.setFont(&lgfx::fonts::Font2); c.setTextColor(WHITE_TEXT,PANEL);
      c.drawString(values[i],x+4,y+15);
    }
  } else {
    const int left=7, gap=3, cardW=(w-14-4*gap)/5, top=34, cardH=115;
    for(uint8_t i=0;i<WeatherService::FORECAST_DAYS;++i) {
      const int x=left+i*(cardW+gap);
      c.drawRoundRect(x,top,cardW,cardH,3,FRAME);
      c.setFont(&lgfx::fonts::Font2); c.setTextDatum(MC_DATUM);
      drawFittedMenuText(c,weather->weekdays[i],x+2,x+cardW-2,top+3,WHITE_TEXT,&lgfx::fonts::Font2,MenuTextAlign::Center);
      const uint8_t code=weather->days[i].weatherCode;
      drawWeatherIcon(c,x+cardW/2,top+(code<=2?45:31),code,1);
      char value[12];
      if(weather->days[i].maximumC==INT16_MIN)snprintf(value,sizeof(value),"%s","--");else snprintf(value,sizeof(value),"%d",weather->days[i].maximumC);
      c.setFont(&lgfx::fonts::Font4); c.drawCenterString(value,x+cardW/2,top+72);
      if(weather->days[i].minimumC==INT16_MIN)snprintf(value,sizeof(value),"%s","--");else snprintf(value,sizeof(value),"%d",weather->days[i].minimumC);
      c.setFont(&lgfx::fonts::Font2); c.setTextColor(MUTED_TEXT,PANEL);
      c.drawCenterString(value,x+cardW/2,top+95);
      if(weather->days[i].precipitationChance==255)snprintf(value,sizeof(value),"%s","--");else snprintf(value,sizeof(value),"%u%%",weather->days[i].precipitationChance);
      c.setFont(&lgfx::fonts::Font0); c.drawCenterString(value,x+cardW/2,top+108);
      c.drawFastHLine(x+5,top+113,cardW-10,0x5DDF);
    }
  }
  drawFittedMenuText(c,GalaxyLocale::MenuText::TurnPage,12,118,h-12,0x07FF,&lgfx::fonts::Font0);
  drawFittedMenuText(c,"Open-Meteo",120,198,h-12,MUTED_TEXT,&lgfx::fonts::Font0,MenuTextAlign::Center);
  drawFittedMenuText(c,GalaxyLocale::MenuText::ClickBack,200,w-12,h-12,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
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
  drawFittedMenuText(c,GalaxyLocale::MenuText::Moon,12,w-12,8,CYAN,&lgfx::fonts::FreeSansBold9pt7b);
  c.drawFastHLine(10,28,w-20,BLUE);
  if (!moon || !moon->valid) {
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    c.setTextColor(MUTED_TEXT,BLACK);
    drawFittedMenuText(c,GalaxyLocale::ProgramText::MoonWaitTime,18,w-12,65,MUTED_TEXT,&lgfx::fonts::Font2);
    c.setFont(&lgfx::fonts::Font2);
    drawFittedMenuText(c,GalaxyLocale::ProgramText::MoonSyncNeeded,18,w-12,91,MUTED_TEXT,&lgfx::fonts::Font2);
    drawFittedMenuText(c,GalaxyLocale::MenuText::ClickBack,164,w-12,151,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
    return;
  }

  const int cx=63, cy=73, radius=34;
  c.fillCircle(cx,cy,radius,MOON_GOLD);
  const float phase=moon->phase;
  if (phase < 0.03f || phase > 0.97f) {
    c.fillCircle(cx,cy,radius,0x2104);
  } else if (!(phase > 0.47f && phase < 0.53f)) {
    const int offset=static_cast<int>(4.0f*radius*
      (phase < 0.5f ? -phase : (1.0f-phase)));
    // Paint the shadow only inside the moon disc; never obscure adjacent text.
    for(int dy=-radius;dy<=radius;++dy){
      const int half=static_cast<int>(sqrtf(radius*radius-dy*dy));
      const int l=max(cx-half,cx+offset-half), r=min(cx+half,cx+offset+half);
      if(r>=l)c.drawFastHLine(l,cy+dy,r-l+1,0x2104);
    }
  }
  c.drawCircle(cx,cy,radius,MOON_GOLD);

  c.setTextColor(GREEN,BLACK);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  drawFittedMenuText(c,moon->phaseName,119,w-12,42,GREEN,&lgfx::fonts::FreeSansBold9pt7b);
  char value[80];
  snprintf(value,sizeof(value),GalaxyLocale::ProgramText::MoonIllumination,moon->illuminationPercent);
  c.setTextColor(WHITE_TEXT,BLACK);
  c.setFont(&lgfx::fonts::FreeSans9pt7b);
  drawFittedMenuText(c,value,119,w-12,66,WHITE_TEXT,&lgfx::fonts::FreeSans9pt7b);
  snprintf(value,sizeof(value),GalaxyLocale::ProgramText::MoonAge,moon->ageDays);
  c.setFont(&lgfx::fonts::Font2);
  c.setTextColor(MUTED_TEXT,BLACK);
  drawFittedMenuText(c,value,119,w-12,88,MUTED_TEXT,&lgfx::fonts::Font2);

  auto drawEvent = [&](const char* label, time_t epoch, int y) {
    struct tm local{};
    char dateText[28]="--";
    if (epoch > 0 && localtime_r(&epoch,&local)) {
      strftime(dateText,sizeof(dateText),"%d.%m. %H:%M", &local);
    }
    c.setFont(&lgfx::fonts::Font0);
    drawFittedMenuText(c,label,12,w-114,y,CYAN,&lgfx::fonts::Font0);
    c.setFont(&lgfx::fonts::Font0);
    c.setTextColor(WHITE_TEXT,BLACK);
    c.drawRightString(dateText,w-12,y);
  };
  drawEvent(GalaxyLocale::ProgramText::MoonNextFull,moon->nextFullMoon,119);
  drawEvent(GalaxyLocale::ProgramText::MoonNextNew,moon->nextNewMoon,139);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(MUTED_TEXT,BLACK);
  drawFittedMenuText(c,GalaxyLocale::ProgramText::MoonLocalTimes,12,158,153,MUTED_TEXT,&lgfx::fonts::Font0);
  drawFittedMenuText(c,GalaxyLocale::MenuText::ClickBack,164,w-12,153,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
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
    "7","8","9",".","OK","UNIT","",GalaxyLocale::MenuText::Back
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
  if(n.kind>=WifiNoticeView::kEibiWaiting&&n.kind<=WifiNoticeView::kEibiFailure){
    c.fillRect(x,y,w,h,bg); c.drawRoundRect(x,y,w,h,7,cyan);
    const char* title=n.kind==WifiNoticeView::kEibiSuccess?GalaxyLocale::ProgramText::EiBiUpdated:n.kind==WifiNoticeView::kEibiFailure?GalaxyLocale::ProgramText::EiBiError:GalaxyLocale::ProgramText::EiBiSchedule;
    drawFittedMenuText(c,title,x+8,x+w-8,y+10,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    const char* message=n.kind==WifiNoticeView::kEibiWaiting?GalaxyLocale::ProgramText::DownloadPrep:n.kind==WifiNoticeView::kEibiDownloading?GalaxyLocale::ProgramText::ScheduleLoading:n.kind==WifiNoticeView::kEibiSuccess?GalaxyLocale::ProgramText::DownloadDone:GalaxyLocale::ProgramText::DownloadFailed;
    drawFittedMenuText(c,message,x+8,x+w-8,y+35,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    if(n.kind==WifiNoticeView::kEibiDownloading){
      c.fillRoundRect(x+18,y+61,w-36,8,4,0x39E7);
      const int filled=(w-36)*constrain(static_cast<int>(n.progress),0,100)/100;
      if(filled>0)c.fillRoundRect(x+18,y+61,filled,8,4,white);
      char pct[12];snprintf(pct,sizeof(pct),"%u%%",static_cast<unsigned>(n.progress));
      if(n.progress)drawFittedMenuText(c,pct,x+8,x+w-8,y+78,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
      else drawFittedMenuText(c,GalaxyLocale::MenuText::PleaseWait,x+8,x+w-8,y+78,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    }else if(n.kind==WifiNoticeView::kEibiFailure){
      char localized[96];
      drawFittedMenuText(c,EiBiStatusPresentation::text(n.ip,localized,sizeof(localized)),x+8,x+w-8,y+67,white,&lgfx::fonts::Font0,MenuTextAlign::Center);
    }else drawFittedMenuText(c,n.kind==WifiNoticeView::kEibiWaiting?GalaxyLocale::MenuText::PleaseWait:GalaxyLocale::ProgramText::ScheduleReady,x+8,x+w-8,y+78,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    c.setTextDatum(TL_DATUM);return;
  }
  using State=WifiClient::UiConnection;
  const auto state=static_cast<State>(n.kind);
  const char* title=GalaxyLocale::ProgramText::WifiLabel;
  const char* message="";
  switch(state) {
    case State::Connecting: title=GalaxyLocale::MenuText::WifiConnecting; message=GalaxyLocale::MenuText::Connecting; break;
    case State::Connected: title=GalaxyLocale::MenuText::WifiConnected; message=n.ssid; break;
    case State::Setup: title=GalaxyLocale::MenuText::WifiSetup; message=n.ssid; break;
    case State::NoProfile: title=GalaxyLocale::MenuText::WifiDisconnected; message=GalaxyLocale::MenuText::NoNetwork; break;
    case State::Failed: title=GalaxyLocale::MenuText::WifiDisconnected; message=GalaxyLocale::MenuText::ConnectFailed; break;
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
    drawFittedMenuText(c,GalaxyLocale::MenuText::PleaseWait,x+8,x+w-8,y+80,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
  } else if(n.ip && n.ip[0]) {
    drawFittedMenuText(c,GalaxyLocale::MenuText::SetupWifiAvailable,x+8,x+w-8,y+64,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    drawFittedMenuText(c,n.ip,x+8,x+w-8,y+80,white,&lgfx::fonts::Font0,MenuTextAlign::Center);
  }
  c.setTextDatum(TL_DATUM);
}

// Compact, opaque value panel on the current radio frame. Drawing into the
// same canvas as the radio (before the transfer) avoids intermediate frames.
template <typename Canvas>
void drawRadioValueOverlay(Canvas& c, uint8_t page, uint8_t selection, uint8_t volume,
                           uint8_t brightness, const RadioSnapshot& r, uint8_t themeIndex, const AtsLayouts::State* layoutState) {
  if (page == MiniOsMenu::kQuickOverlayPage) {
    drawQuickMenuOverlay(c, themeIndex, selection, layoutState&&layoutState->quickWaterfallAvailable, layoutState&&layoutState->quickWaterfallSpeed);
    return;
  }
  constexpr uint16_t bg=0x0821, cyan=0x07FF, blue=0x001F, white=0xFFFF;
  constexpr int w=272,h=100;
  const int x=(c.width()-w)/2, y=(c.height()-h)/2;
  const char* title=GalaxyLocale::MenuText::RadioTitle;
  char value[64]={}, detail[112]={};
  const char* shown=value;
  int barMax=0,barValue=0;
  bool back=selection==0;
  bool freqLine=false, squelch=false;
  if (page==1 || page==2) {
    title=page==1?GalaxyLocale::MenuText::Volume:GalaxyLocale::MenuText::Brightness;
    snprintf(value,sizeof(value),"%u",static_cast<unsigned>(page==1?volume:brightness));
    barMax=page==1?63:245; barValue=page==1?volume:brightness-10;
    back=false;
  } else if (page==MiniOsMenu::kBfoPage) {
    title="BFO"; snprintf(value,sizeof(value),"%+d Hz",static_cast<int>(r.bfoOffsetHz));
    barMax=16000; barValue=abs(static_cast<int>(r.bfoOffsetHz)); back=false;
  } else if (page==MiniOsMenu::kFrequencyLinePage) {
    title=GalaxyLocale::MenuText::FrequencyLine; freqLine=true; back=false;
    const bool ssb=r.modulation==RadioModulation::USB || r.modulation==RadioModulation::LSB;
    if(r.modulation==RadioModulation::FM) snprintf(value,sizeof(value),"%.3f MHz",r.frequencyKHz/1000.0f);
    else if(ssb) snprintf(value,sizeof(value),"%.3f kHz",r.frequencyKHz+r.bfoOffsetHz/1000.0f);
    else snprintf(value,sizeof(value),"%lu kHz",static_cast<unsigned long>(r.frequencyKHz));
    snprintf(detail,sizeof(detail),GalaxyLocale::ProgramText::StepFormat,static_cast<unsigned long>(MiniOsMenu::frequencyLineStep(selection,r.modulation==RadioModulation::AM)),ssb?"Hz":"kHz");
  } else if (page==MiniOsMenu::kSquelchPage) {
    title=GalaxyLocale::MenuText::Squelch; squelch=true;
    if(back) shown=GalaxyLocale::MenuText::Back;
    else {
      barMax=MiniOsMenu::kSquelchLimit; barValue=MiniOsMenu::squelchSelectionValue(selection);
      const char* mode=MiniOsMenu::squelchSelectionSnr(selection)?"SNR":"RSSI";
      if(barValue) snprintf(value,sizeof(value),"%u dB %s",static_cast<unsigned>(barValue),mode);
      else snprintf(value,sizeof(value),GalaxyLocale::ProgramText::OffFormat,mode);
    }
  } else if (page==8) {
    title=GalaxyLocale::MenuText::Band;
    if(selection && selection<=BandManager::count()) {
      const auto& band=BandManager::at(selection-1);
      shown=band.name;
      if(band.type==RadioBandType::FM){
        const auto spec=FmRegionOptions::at(r.fmRegion);
        snprintf(detail,sizeof(detail),"%.1f - %.1f MHz",spec.lowKHz/1000.f,spec.highKHz/1000.f);
      }else snprintf(detail,sizeof(detail),"%lu - %lu kHz",static_cast<unsigned long>(band.minimumKHz),static_cast<unsigned long>(band.maximumKHz));
    } else shown=GalaxyLocale::MenuText::Back;
  } else if(page==MiniOsMenu::kFmRegionPage){
    title=GalaxyLocale::MenuText::FmRegion;
    static const char* const names[]={"EU/AU","USA",GalaxyLocale::ProgramText::RegionJapan,GalaxyLocale::ProgramText::RegionFullVhf};
    if(selection>0&&selection<=FmRegionOptions::kCount){
      shown=names[selection-1];const auto spec=FmRegionOptions::at(selection-1);
      snprintf(detail,sizeof(detail),"%.1f - %.1f MHz",spec.lowKHz/1000.f,spec.highKHz/1000.f);
    }else shown=GalaxyLocale::MenuText::Back;
  } else if (page==17 || page==27) {
    static const char* const cpu[]={GalaxyLocale::MenuText::Back,GalaxyLocale::MenuText::Auto,"80 MHz","160 MHz","240 MHz"};
    static const char* const patches[]={GalaxyLocale::MenuText::Back,GalaxyLocale::MenuText::Standard,GalaxyLocale::ProgramText::Experimental1,GalaxyLocale::ProgramText::Experimental2};
    if(page==17) { title=GalaxyLocale::MenuText::CpuProfile; shown=selection<5?cpu[selection]:GalaxyLocale::MenuText::Back; }
    else { title=GalaxyLocale::MenuText::DspPatches; shown=selection<4?patches[selection]:GalaxyLocale::MenuText::Back; }
  } else {
    auto list=MiniOsMenu::choiceList(page);
    if(!list.count) list=MiniOsMenu::radioChoiceList(page,BandManager::current().type==RadioBandType::FM,
      r.modulation==RadioModulation::USB || r.modulation==RadioModulation::LSB,
      r.frequencyKHz>=1800 && r.frequencyKHz<=30000);
    if(list.count) {
      title=list.title; shown=selection<list.count?list.choices[selection].label:GalaxyLocale::MenuText::Back;
      if(page==MiniOsMenu::kUtcOffsetPage && selection>0)
        snprintf(detail,sizeof(detail),"%s",GalaxyLocale::ProgramText::LocalOnly);
      else if(page==MiniOsMenu::kTcpPortPage && selection==2)
        snprintf(detail,sizeof(detail),"%s",GalaxyLocale::ProgramText::TrustedWifi);
      if(page==MiniOsMenu::kSoftMutePage && selection>0 && selection<list.count) {
        barMax=12; barValue=list.choices[selection].value;
      }
    }
  }
  // Fill the entire bounding rectangle: not even corner pixels leak the radio
  // through when the same panel is updated without a framebuffer.
  c.fillRect(x,y,w,h,bg);
  c.drawRoundRect(x,y,w,h,7,cyan);
  if(page==8||page==MiniOsMenu::kFmRegionPage){
    drawFittedMenuText(c,shown,x+8,x+w-8,y+12,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
    if(detail[0])drawFittedMenuText(c,detail,x+8,x+w-8,y+45,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
  }else{
    drawFittedMenuText(c,title,x+8,x+w-8,y+9,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,shown,x+8,x+w-8,y+31,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
  }
  if(page==8||page==MiniOsMenu::kFmRegionPage) {}
  else if(barMax>0) {
    c.fillRoundRect(x+18,y+66,w-36,8,4,0x39E7);
    const int width=constrain(barValue,0,barMax)*(w-36)/barMax;
    if(width>0) c.fillRoundRect(x+18,y+66,width,8,4,white);
  } else if(detail[0]) {
    drawFittedMenuText(c,detail,x+8,x+w-8,y+62,white,&lgfx::fonts::Font0,MenuTextAlign::Center);
  } else c.drawFastHLine(x+12,y+75,w-24,blue);
  drawFittedMenuText(c,freqLine?GalaxyLocale::MenuText::HoldTurnDigitShort:GalaxyLocale::MenuText::TurnChange,x+8,x+w/2+12,y+85,cyan,&lgfx::fonts::Font0);
  drawFittedMenuText(c,back?GalaxyLocale::MenuText::ClickBack:(squelch?GalaxyLocale::MenuText::ClickMode:GalaxyLocale::MenuText::ClickOk),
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
  drawFittedMenuText(c,GalaxyLocale::MenuText::DateTimeUtc,12,308,9,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
  c.drawFastHLine(10,34,300,blue);
  if(e.blocked) {
    drawFittedMenuText(c,GalaxyLocale::MenuText::WifiOff,18,302,55,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,GalaxyLocale::MenuText::NoActiveDecoder,18,302,80,white,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,GalaxyLocale::MenuText::Back,18,302,118,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,GalaxyLocale::MenuText::ClickBack,12,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    return;
  }
  char date[16],time[16];
  snprintf(date,sizeof(date),"%04u-%02u-%02u",static_cast<unsigned>(e.year),static_cast<unsigned>(e.month),static_cast<unsigned>(e.day));
  snprintf(time,sizeof(time),"%02u:%02u:%02u",static_cast<unsigned>(e.hour),static_cast<unsigned>(e.minute),static_cast<unsigned>(e.second));
  drawFittedMenuText(c,date,18,302,43,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
  drawFittedMenuText(c,time,18,302,75,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
  static const char* const fields[]={GalaxyLocale::MenuText::Year,GalaxyLocale::MenuText::Month,GalaxyLocale::MenuText::Day,GalaxyLocale::MenuText::Hour,GalaxyLocale::MenuText::Minute,GalaxyLocale::MenuText::Second,GalaxyLocale::MenuText::Save,GalaxyLocale::MenuText::Back};
  const uint8_t field=static_cast<uint8_t>(e.field);
  if(field<6) {
    drawFittedMenuText(c,fields[field],18,302,110,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,GalaxyLocale::MenuText::TurnChange,12,150,151,cyan,&lgfx::fonts::Font0);
    drawFittedMenuText(c,GalaxyLocale::MenuText::ClickNext,154,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  } else {
    drawFittedMenuText(c,e.field==Field::Save?GalaxyLocale::MenuText::Save:GalaxyLocale::MenuText::Back,18,302,110,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c,GalaxyLocale::MenuText::TurnSaveBack,12,180,151,cyan,&lgfx::fonts::Font0);
    drawFittedMenuText(c,GalaxyLocale::MenuText::ClickOk,184,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  }
  drawFittedMenuText(c,e.error?GalaxyLocale::MenuText::InvalidTime:GalaxyLocale::MenuText::VerifyUtc,12,308,135,e.error?yellow:cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
}

inline const char* localizedDecoderCategory(uint8_t category) {
  switch(category){
    case 5:return GalaxyLocale::ProgramText::Beacons;
    case 6:return GalaxyLocale::ProgramText::TimeSignals;
    case 7:return GalaxyLocale::ProgramText::ShortwaveBroadcast;
    case 9:return GalaxyLocale::ProgramText::SignalData;
    case 10:return GalaxyLocale::ProgramText::CbRadio;
    default:return category<kDecoderFrequencyCategoryCount?kDecoderFrequencyCategories[category].nameDe:"";
  }
}
template <typename Canvas>
void drawMenu(Canvas& canvas, uint8_t page, uint8_t selection, uint8_t volume, uint8_t brightness, RadioModulation modulation, uint32_t frequencyKHz, int16_t bfoOffsetHz, uint8_t themeIndex, bool sliderAdjustmentActive, uint8_t wifiMode, bool wifiConnected, const char* wifiSsid, const char* wifiIp, bool usbLoggingEnabled, const WeatherService::Snapshot* weatherSnapshot, const MoonCalendar::Snapshot* moonSnapshot, uint8_t activeVfo=255) {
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
    drawAtsPopupHeader(canvas,GalaxyLocale::MenuText::MenuTitle,GalaxyLocale::MenuText::FrequencyLine);
    canvas.drawFastHLine(10,34,300,blue);
    canvas.drawRoundRect(20,48,280,88,8,cyan);
    char value[48], step[72];
    if (modulation == RadioModulation::FM) snprintf(value,sizeof(value),"%.3f MHz",frequencyKHz/1000.0f);
    else if (ssb) snprintf(value,sizeof(value),"%.3f kHz",frequencyKHz+bfoOffsetHz/1000.0f);
    else snprintf(value,sizeof(value),"%lu kHz",static_cast<unsigned long>(frequencyKHz));
    snprintf(step,sizeof(step),GalaxyLocale::ProgramText::StepFormat,static_cast<unsigned long>(MiniOsMenu::frequencyLineStep(selection,modulation==RadioModulation::AM)),ssb?"Hz":"kHz");
    drawFittedMenuText(canvas,step,28,292,60,0xBDF7,&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(canvas,value,28,292,88,white,&lgfx::fonts::Font4,MenuTextAlign::Center);
    drawFittedMenuText(canvas,GalaxyLocale::MenuText::HoldTurnDigit,12,308,135,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
    drawFittedMenuText(canvas,GalaxyLocale::MenuText::TurnFreq,12,160,151,cyan,&lgfx::fonts::Font0);
    drawFittedMenuText(canvas,GalaxyLocale::MenuText::ClickExit,164,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
    return;
  }
  if (page == MiniOsMenu::kBfoPage || page == MiniOsMenu::kSquelchPage) {
    const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    const bool bfo = page == MiniOsMenu::kBfoPage;
    const char* title = bfo ? "BFO" : GalaxyLocale::MenuText::Squelch;
    canvas.fillScreen(0x0000);
    canvas.drawRect(8, 6, 304, 143, cyan);
    canvas.drawRect(9, 7, 302, 141, blue);
    canvas.fillRect(8, 7, 4, 22, cyan);
    drawAtsPopupHeader(canvas, GalaxyLocale::MenuText::MenuTitle, title);
    canvas.drawFastHLine(10, 34, 300, blue);
    canvas.drawRoundRect(20, 48, 280, 88, 8, cyan);
    drawFittedMenuText(canvas, title, 28, 292, 60, 0xBDF7, &lgfx::fonts::Font2, MenuTextAlign::Center);
    char value[40];
    int barValue = 0, barMax = bfo ? 16000 : MiniOsMenu::kSquelchLimit;
    if (bfo) {
      snprintf(value, sizeof(value), "%+d Hz", static_cast<int>(bfoOffsetHz));
      barValue = abs(static_cast<int>(bfoOffsetHz));
    } else if (selection == 0) snprintf(value, sizeof(value), GalaxyLocale::MenuText::Back);
    else {
      barValue = MiniOsMenu::squelchSelectionValue(selection);
      const char* mode = MiniOsMenu::squelchSelectionSnr(selection) ? "SNR" : "RSSI";
      if (barValue) snprintf(value, sizeof(value), "%u dB %s", static_cast<unsigned>(barValue), mode);
      else snprintf(value, sizeof(value), GalaxyLocale::ProgramText::OffFormat, mode);
    }
    drawFittedMenuText(canvas, value, 28, 292, 86, white, &lgfx::fonts::Font4, MenuTextAlign::Center);
    if (bfo || selection) {
      canvas.fillRoundRect(42, 116, 236, 8, 4, 0x39E7);
      const int barWidth = constrain(barValue, 0, barMax) * 236 / barMax;
      if (barWidth) canvas.fillRoundRect(42, 116, barWidth, 8, 4, white);
    }
    canvas.drawFastHLine(10, 143, 300, blue);
    drawFittedMenuText(canvas, bfo ? GalaxyLocale::MenuText::TurnChange : GalaxyLocale::MenuText::TurnValueBack, 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, bfo ? GalaxyLocale::MenuText::ClickExit : (selection ? GalaxyLocale::MenuText::ClickMode : GalaxyLocale::MenuText::ClickBack), 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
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
    drawAtsPopupHeader(canvas, choices.settings ? GalaxyLocale::MenuText::Settings : GalaxyLocale::MenuText::MenuTitle, choices.title);
    canvas.drawFastHLine(10, 34, 300, blue);
    if (choices.settings) canvas.fillRoundRect(20, 48, 280, 88, 8, 0x0821);
    canvas.drawRoundRect(20, 48, 280, 88, 8, cyan);
    drawFittedMenuText(canvas, choices.title, 28, 292, 60, 0xBDF7, &lgfx::fonts::Font2, MenuTextAlign::Center);
    drawFittedMenuText(canvas, selection < choices.count ? choices.choices[selection].label : GalaxyLocale::MenuText::Back,
      28, 292, 88, white, &lgfx::fonts::Font4, MenuTextAlign::Center);
    if (page == MiniOsMenu::kSoftMutePage && selection > 0 && selection < choices.count) {
      canvas.fillRoundRect(42, 116, 236, 8, 4, 0x39E7);
      const int width = choices.choices[selection].value * 236 / 12;
      if (width > 0) canvas.fillRoundRect(42, 116, width, 8, 4, white);
    }
    canvas.drawFastHLine(10, 143, 300, blue);
    drawFittedMenuText(canvas, GalaxyLocale::MenuText::TurnChangeBack, 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, selection == 0 ? GalaxyLocale::MenuText::ClickBack : GalaxyLocale::MenuText::ClickOk, 164, 308, 151, cyan,
      &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }
  // ATS Mini Dev main-menu order. Port-pending functions remain visible with a trailing '*'.
  static const char* const mainItems[] = {
    GalaxyLocale::MenuText::Volume, GalaxyLocale::MenuText::Keypad, GalaxyLocale::MenuText::Band, GalaxyLocale::MenuText::Modulation, "BFO", GalaxyLocale::MenuText::Steps, GalaxyLocale::MenuText::Seek,
    GalaxyLocale::MenuText::Scan, GalaxyLocale::MenuText::Memory, GalaxyLocale::MenuText::Squelch, GalaxyLocale::MenuText::Bandwidth, GalaxyLocale::MenuText::FrequencyLine,
    GalaxyLocale::MenuText::Agc, GalaxyLocale::MenuText::SoftMute, GalaxyLocale::MenuText::DualRx, "VFO A/B",
    GalaxyLocale::MenuText::VhfSpectrum, GalaxyLocale::MenuText::AllSpectrum, GalaxyLocale::MenuText::Layouts, GalaxyLocale::MenuText::Programmes,
    GalaxyLocale::MenuText::Settings, GalaxyLocale::MenuText::BackGerman
  };
  static const char* const programmesItems[] = {
    GalaxyLocale::MenuText::Decoder, GalaxyLocale::MenuText::RfMonitor, GalaxyLocale::MenuText::CwTrainer, GalaxyLocale::MenuText::HfMonitor, "FM-DX",
    "EiBi ON AIR", GalaxyLocale::MenuText::Weather, GalaxyLocale::MenuText::Moon, GalaxyLocale::MenuText::BackGerman
  };
  static const char* const decoderItems[] = {
    GalaxyLocale::MenuText::BackGerman, GalaxyLocale::MenuText::DecoderFreq, GalaxyLocale::MenuText::CwDecoder, GalaxyLocale::MenuText::RttyDecoder,
    "FT8 ORIGINAL", "FT8 FFT", "NAVTEX", "WEFAX", "JS8 NORMAL", "PSK31/63/125", "HF APRS / AX.25", "SSTV / M1 / ROBOT 36", "OLIVIA / CONTESTIA", "WSPR", "FELD-HELL"
  };
  static const char* const rfMonitorItems[] = {
    GalaxyLocale::MenuText::RfWaterfall, GalaxyLocale::MenuText::History, GalaxyLocale::MenuText::BandMonitor, GalaxyLocale::MenuText::BackGerman
  };
  static const char* const volumeItems[] = {
    GalaxyLocale::MenuText::BackTitle, GalaxyLocale::MenuText::VolumeTitle, GalaxyLocale::ProgramText::MutePending
  };
  static const char* const displayItems[] = {
    GalaxyLocale::MenuText::BackTitle, GalaxyLocale::MenuText::BrightnessTitle, GalaxyLocale::MenuText::Layouts, GalaxyLocale::ProgramText::ColorScheme
  };
  static const char* const decoderCategoryItems[] = {
    GalaxyLocale::MenuText::BackTitle, localizedDecoderCategory(0), localizedDecoderCategory(1),
    localizedDecoderCategory(2), localizedDecoderCategory(3),
    localizedDecoderCategory(4), localizedDecoderCategory(5),
    localizedDecoderCategory(6), localizedDecoderCategory(7),
    localizedDecoderCategory(8), localizedDecoderCategory(9),
    localizedDecoderCategory(10), localizedDecoderCategory(11),
    localizedDecoderCategory(12), localizedDecoderCategory(13),
    localizedDecoderCategory(14), localizedDecoderCategory(15), localizedDecoderCategory(16), localizedDecoderCategory(17), localizedDecoderCategory(18), localizedDecoderCategory(19), localizedDecoderCategory(20), localizedDecoderCategory(21), localizedDecoderCategory(22)
  };
  static const char* const bfoItems[] = { GalaxyLocale::MenuText::BackTitle, GalaxyLocale::MenuText::SetBfo };
  static const char* const patchProfileItems[] = { GalaxyLocale::MenuText::BackTitle, GalaxyLocale::MenuText::Standard, GalaxyLocale::ProgramText::Experimental1, GalaxyLocale::ProgramText::Experimental2 };
  static const char* const radioItems[] = {
    GalaxyLocale::MenuText::BackTitle, GalaxyLocale::MenuText::Modulation, GalaxyLocale::MenuText::SelectBand, GalaxyLocale::MenuText::Bandwidth, GalaxyLocale::MenuText::Steps,
    GalaxyLocale::ProgramText::RadioSettings, "SSB / BFO", GalaxyLocale::MenuText::DspPatches
  };
  static const char* const radioSettingsItems[] = { GalaxyLocale::MenuText::BackTitle, "AGC Auto", GalaxyLocale::MenuText::AgcManual0, GalaxyLocale::MenuText::AgcManual8, GalaxyLocale::MenuText::AgcManual16Title, GalaxyLocale::MenuText::AgcManual24Title, "Soft Mute 0 dB", "Soft Mute 4 dB", "Soft Mute 8 dB", "Soft Mute 12 dB" };
  // AVC menu options are intentionally disabled for now; retain the radio feature for possible later reactivation.
  static const char* const themeItems[] = { GalaxyLocale::MenuText::BackTitle, "Classic", "TEF Blue", "Amber" };
  static const char* const cpuProfileItems[] = { GalaxyLocale::MenuText::BackTitle, GalaxyLocale::MenuText::Auto, "80 MHz", "160 MHz", "240 MHz" };
  static const char* const systemItems[] = {
    GalaxyLocale::MenuText::BackTitle, GalaxyLocale::MenuText::DisplayTitle, GalaxyLocale::MenuText::CpuProfile, GalaxyLocale::ProgramText::SystemInfoPending, GalaxyLocale::MenuText::FileManager,
    GalaxyLocale::ProgramText::LegacyOffset, GalaxyLocale::MenuText::Layouts, GalaxyLocale::MenuText::Back,
    GalaxyLocale::ProgramText::LoadSchedule, GalaxyLocale::ProgramText::WifiLabel
  };
  const char* const* items = mainItems;
  uint8_t count = sizeof(mainItems) / sizeof(mainItems[0]);
  const char* title = GalaxyLocale::MenuText::MenuTitle;
  switch (page) {
    case 49: count=MiniOsMenu::menuEntryCount(MiniOsMenu::kSettingsMenuEntries); title=GalaxyLocale::MenuText::Settings; break;
    case 46: items=programmesItems; count=sizeof(programmesItems)/sizeof(programmesItems[0]); title=GalaxyLocale::MenuText::Programmes; break;
    case 47: items=decoderItems; count=sizeof(decoderItems)/sizeof(decoderItems[0]); title=GalaxyLocale::MenuText::Decoder; break;
    case 48: items=rfMonitorItems; count=sizeof(rfMonitorItems)/sizeof(rfMonitorItems[0]); title=GalaxyLocale::MenuText::RfMonitor; break;
    case 26: items=decoderCategoryItems; count=sizeof(decoderCategoryItems)/sizeof(decoderCategoryItems[0]); title=GalaxyLocale::MenuText::DecoderCategories; break;
    case 1: items=volumeItems; count=sizeof(volumeItems)/sizeof(volumeItems[0]); title=GalaxyLocale::MenuText::AudioTitle; break;
    case 2: items=displayItems; count=sizeof(displayItems)/sizeof(displayItems[0]); title=GalaxyLocale::MenuText::DisplayTitle; break;
    case 3: items=radioItems; count=sizeof(radioItems)/sizeof(radioItems[0]); title=GalaxyLocale::MenuText::RadioTitle; break;
    case 4: items=MiniOsMenu::kWifiMenuLabels; count=MiniOsMenu::menuEntryCount(MiniOsMenu::kWifiMenuLabels); title=GalaxyLocale::MenuText::Wifi; break;
    case 5: items=systemItems; count=sizeof(systemItems)/sizeof(systemItems[0]); title=GalaxyLocale::MenuText::Settings; break;
    case 17: items=cpuProfileItems; count=sizeof(cpuProfileItems)/sizeof(cpuProfileItems[0]); title=GalaxyLocale::MenuText::CpuProfile; break;
    case 8: count=static_cast<uint8_t>(BandManager::count()+1); title=GalaxyLocale::MenuText::SelectBand; break;
    case 11: items=radioSettingsItems; count=sizeof(radioSettingsItems)/sizeof(radioSettingsItems[0]); title="AGC / SOFT-MUTE"; break;
    case 12: items=bfoItems; count=sizeof(bfoItems)/sizeof(bfoItems[0]); title="SSB / BFO"; break;
    case 27: items=patchProfileItems; count=sizeof(patchProfileItems)/sizeof(patchProfileItems[0]); title=GalaxyLocale::MenuText::DspPatches; break;
    case 10: items=themeItems; count=sizeof(themeItems)/sizeof(themeItems[0]); title=GalaxyLocale::MenuText::Themes; break;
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
    drawFittedMenuText(canvas, volumePopup ? GalaxyLocale::MenuText::VolumePath : GalaxyLocale::MenuText::BrightnessPath,
      18, 306, 8, white, &lgfx::fonts::Font2);
    canvas.drawFastHLine(10, 34, 300, blue);
    canvas.fillRoundRect(24, 51, 272, 78, 8, 0x0821);
    canvas.drawRoundRect(24, 51, 272, 78, 8, cyan);
    drawMenuDigitalText(canvas, volumePopup ? GalaxyLocale::MenuText::VolumeTitle : GalaxyLocale::MenuText::BrightnessTitle,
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
    drawFittedMenuText(canvas, GalaxyLocale::MenuText::TurnSet, 12, 160, 151, cyan, &lgfx::fonts::Font2);
    drawFittedMenuText(canvas, volumePopup ? GalaxyLocale::MenuText::ClickConfirm : GalaxyLocale::MenuText::ClickReturn, 164, 308,
      151, cyan, &lgfx::fonts::Font2, MenuTextAlign::Right);
    return;
  }

  // ATS Mini Dev full-screen lists use three visible rows, numbered entries,
  // an outline-only selection, and a narrow right-side scroll indicator.
  const bool fullScreenList = page == 0 || page == 5 || page == 26 || (page >= 46 && page <= 49);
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
      char settingLabel[112];
      if (setting && setting->availability == MiniOsMenu::AvailabilityId::PortPending && !strchr(label, '*')) {
        snprintf(settingLabel, sizeof(settingLabel), "%s *", label);
        label = settingLabel;
      }
      if (setting && setting->id == MiniOsMenu::MenuEntryId::SettingsUsbLogging) {
        snprintf(settingLabel, sizeof(settingLabel), GalaxyLocale::ProgramText::UsbLogFormat, usbLoggingEnabled ? GalaxyLocale::ProgramText::Enabled : GalaxyLocale::ProgramText::Aus);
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
      if(setting&&setting->id==MiniOsMenu::MenuEntryId::MainVfoAB&&activeVfo<2)snprintf(value,sizeof(value),"%c",activeVfo?'B':'A');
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
    drawFittedMenuText(canvas, GalaxyLocale::MenuText::TurnSelect, 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, GalaxyLocale::MenuText::ClickOk, 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }

  // ATS-style RadioMenuPopup and SettingsPopup adapters. These remain full-screen
  // value dialogs; the compact in-radio RadioSidebar is a separate open task.
  const bool radioPopupPage = (page == 8 || page == 12);
  const bool settingsPopupPage = (page == 4 || page == 10 || page == 17 || page == 27);
  if ((radioPopupPage || settingsPopupPage) && selection < count) {
    const uint16_t blue = 0x001F, cyan = 0x07FF, white = 0xFFFF;
    const char* popupLabel = page == 8 ? GalaxyLocale::MenuText::Back : items[selection];
    if (page != 4 && selection == 0) popupLabel = GalaxyLocale::MenuText::Back;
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
    drawAtsPopupHeader(canvas, settingsPopupPage ? GalaxyLocale::MenuText::Settings : GalaxyLocale::MenuText::MenuTitle, title);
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
      char frequency[64];
      if (frequencyKHz >= 1000) snprintf(frequency, sizeof(frequency), GalaxyLocale::ProgramText::CurrentMhz, frequencyKHz / 1000.0f);
      else snprintf(frequency, sizeof(frequency), GalaxyLocale::ProgramText::CurrentKhz, static_cast<unsigned long>(frequencyKHz));
      canvas.setFont(&lgfx::fonts::Font0);
      GalaxyLocale::Font::drawFit(canvas,frequency,160,119,276,&lgfx::fonts::Font0);
    } else {
      drawFittedMenuText(canvas, popupLabel, 28, 292, settingsPopupPage ? 88 : 91, white,
        &lgfx::fonts::Font4, MenuTextAlign::Center);
    }
    canvas.drawFastHLine(10, 143, 300, blue);
    drawFittedMenuText(canvas, GalaxyLocale::MenuText::TurnChangeBack, 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(canvas, ((page == 4 && selection == MiniOsMenu::kWifiBackIndex) || (page != 4 && selection == 0)) ? GalaxyLocale::MenuText::ClickBack :
      (settingsPopupPage ? GalaxyLocale::MenuText::ClickChoose : GalaxyLocale::MenuText::ClickOk), 164, 308,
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
  canvas.drawString("GALAXY OS", 12, 8);
  const int titleWidth=menuTextWidth(canvas,title,&lgfx::fonts::FreeSansBold9pt7b);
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
  const char* selectedLabel = (page == 8) ? GalaxyLocale::MenuText::BackTitle :
    ((selection < count) ? items[selection] : "");
  char displayLabel[112];
  snprintf(displayLabel, sizeof(displayLabel), "%s", selectedLabel);
  for (size_t i=0; displayLabel[i]; ++i) {
    if (static_cast<uint8_t>(displayLabel[i])==0xC3 && displayLabel[i+1]) {
      const auto lower=static_cast<uint8_t>(displayLabel[i+1]);
      if(lower==0xA4 || lower==0xB6 || lower==0xBC) displayLabel[i+1]=static_cast<char>(lower-0x20);
      ++i;
    } else if (displayLabel[i] >= 'a' && displayLabel[i] <= 'z')
      displayLabel[i] = static_cast<char>(displayLabel[i] - ('a' - 'A'));
  }
  if (page == 8 && selection > 0) {
    const RadioBandDefinition& band = BandManager::at(static_cast<uint8_t>(selection-1));
    snprintf(displayLabel, sizeof(displayLabel), "%s", band.name);
  }

  // Match the ATS Mini DEV menu: Orbitron digital lettering plus
  // explicit UTF-8 handling for Ä/Ö/Ü/ä/ö/ü/ß.
  // Keep the band name visually prominent; all ordinary menu entries use
  // compact text to avoid the oversized, crowded look on the 320x170 panel.
  const bool showBandRange = page == 8 && selection > 0;
  const lgfx::IFont* menuFont = showBandRange
    ? &lgfx::fonts::Orbitron_Light_24
    : &lgfx::fonts::FreeSansBold9pt7b;
  int labelWidth=menuTextWidth(canvas,displayLabel,menuFont);
  if(labelWidth>w-28) {
    menuFont=&lgfx::fonts::Font0;
    labelWidth=menuTextWidth(canvas,displayLabel,menuFont);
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
    char statusText[80];
    const bool wifiOn = wifiMode != 0;
    snprintf(statusText, sizeof(statusText), GalaxyLocale::ProgramText::WifiStatusFormat,
      !wifiOn ? GalaxyLocale::ProgramText::Aus : (wifiConnected ? GalaxyLocale::ProgramText::WifiConnectedWord : GalaxyLocale::ProgramText::WifiOnWord));
    canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(wifiOn ? menuCyan : MUTED, BLACK);
    GalaxyLocale::Font::drawFit(canvas,statusText,w/2,91,w-24,&lgfx::fonts::FreeSansBold9pt7b);
    canvas.setFont(&lgfx::fonts::Font0);
    canvas.setTextColor(WHITE, BLACK);
    char detail[64];
    snprintf(detail, sizeof(detail), GalaxyLocale::ProgramText::NetworkFormat, (wifiSsid && wifiSsid[0]) ? wifiSsid : "--");
    GalaxyLocale::Font::drawFit(canvas,detail,w/2,113,w-24,&lgfx::fonts::Font0);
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
  drawMenuDigitalText(canvas,GalaxyLocale::ProgramText::TurnSelectAlt,12,h-9,menuCyan,&lgfx::fonts::Font0);
  canvas.setTextDatum(TR_DATUM);
  GalaxyLocale::Font::drawFit(canvas,GalaxyLocale::MenuText::ClickOk,w-12,h-9,140,&lgfx::fonts::Font0);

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
  const char* title=page==22?GalaxyLocale::ProgramText::MemoryTitle:(page==23?GalaxyLocale::ProgramText::SpectrumScan:(page==29?GalaxyLocale::ProgramText::FmPanorama:GalaxyLocale::ProgramText::SeekTitle));
  GalaxyLocale::Font::drawFit(c,title,160,18,290,&lgfx::fonts::Font2);
  c.drawFastHLine(10,34,300,blue);
  c.setFont(&lgfx::fonts::Font2); c.setTextColor(0xFFFF,navy);
  char line[64];
  if (page == 22 && memorySlot == MemoryService::kSlotCount) {
    drawFittedMenuText(c, GalaxyLocale::MenuText::Back, 28, 292, 78, cyan, &lgfx::fonts::Font4, MenuTextAlign::Center);
    drawFittedMenuText(c, GalaxyLocale::MenuText::TurnSelect, 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(c, GalaxyLocale::MenuText::ClickBack, 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    return;
  }
  if(page==22) {
    snprintf(line,sizeof(line),GalaxyLocale::ProgramText::MemorySlotFmt,static_cast<unsigned>(memorySlot+1),static_cast<unsigned>(MemoryService::kSlotCount)); GalaxyLocale::Font::drawFit(c,line,160,43,284,&lgfx::fonts::Font2);
    snprintf(line,sizeof(line),GalaxyLocale::ProgramText::OccupiedCount,static_cast<unsigned>(memoryCount)); GalaxyLocale::Font::drawFit(c,line,160,65,290,&lgfx::fonts::Font2);
    if(memoryEditActive && memoryEditCursor == sizeof(MemoryService::Entry::name)-1) {
      drawFittedMenuText(c, GalaxyLocale::MenuText::BackCancel, 28, 292, 88, cyan, &lgfx::fonts::Font2, MenuTextAlign::Center);
      drawFittedMenuText(c, GalaxyLocale::ProgramText::BackNoSave, 12, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
    } else if(memoryEditActive) {
      c.setTextColor(yellow,navy); GalaxyLocale::Font::drawFit(c,GalaxyLocale::ProgramText::EditName,160,88,280,&lgfx::fonts::Font2);
      drawFittedMenuText(c,memoryEditName,20,300,104,0xFFFF,&lgfx::fonts::Font2,MenuTextAlign::Center);
      const int nameWidth=menuTextWidth(c,memoryEditName,&lgfx::fonts::Font2);
      char cursorPrefix[16] = {};
      size_t prefixLength=min(static_cast<size_t>(memoryEditCursor),sizeof(cursorPrefix)-1);
      while(prefixLength>0 && (static_cast<uint8_t>(memoryEditName[prefixLength])&0xC0)==0x80) --prefixLength;
      memcpy(cursorPrefix,memoryEditName,prefixLength);
      const int cursorWidth=menuTextWidth(c,cursorPrefix,&lgfx::fonts::Font2);
      c.drawFastHLine(160-nameWidth/2+cursorWidth,124,8,yellow);
      drawFittedMenuText(c, GalaxyLocale::MenuText::HoldTurnBack, 12, 308, 134, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
      drawFittedMenuText(c, GalaxyLocale::ProgramText::TurnCharacter, 12, 188, 151, cyan, &lgfx::fonts::Font0);
      drawFittedMenuText(c, GalaxyLocale::ProgramText::HoldSave, 190, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    } else {
      if (memoryEntry && memoryEntry->frequencyKHz) {
        drawFittedMenuText(c, memoryEntry->name[0] ? memoryEntry->name : GalaxyLocale::ProgramText::Saved, 20, 300, 81, 0xFFFF, &lgfx::fonts::Font2, MenuTextAlign::Center);
        if (static_cast<RadioModulation>(memoryEntry->modulation) == RadioModulation::FM)
          snprintf(line,sizeof(line),"%.2f MHz",memoryEntry->frequencyKHz/1000.0f);
        else snprintf(line,sizeof(line),"%lu kHz",static_cast<unsigned long>(memoryEntry->frequencyKHz));
        drawFittedMenuText(c, line, 20, 300, 106, 0xFFFF, &lgfx::fonts::Font2, MenuTextAlign::Center);
      } else {
        drawFittedMenuText(c, GalaxyLocale::ProgramText::Empty, 20, 300, 81, 0xFFFF, &lgfx::fonts::Font2, MenuTextAlign::Center);
        drawFittedMenuText(c, GalaxyLocale::ProgramText::SaveStation, 20, 300, 107, 0xFFFF, &lgfx::fonts::Font0, MenuTextAlign::Center);
      }
      drawFittedMenuText(c, GalaxyLocale::ProgramText::TurnSlotBack, 12, 308, 133, cyan, &lgfx::fonts::Font0, MenuTextAlign::Center);
      drawFittedMenuText(c, GalaxyLocale::ProgramText::RecallSave, 12, 160, 151, cyan, &lgfx::fonts::Font0);
      drawFittedMenuText(c, GalaxyLocale::ProgramText::HoldNameSave, 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
    }
  } else if(page==23) {
    snprintf(line,sizeof(line),GalaxyLocale::ProgramText::ScanPoints,scanCount,scanCapacity); GalaxyLocale::Font::drawFit(c,line,160,43,288,&lgfx::fonts::Font2);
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
      c.setTextColor(0x7BEF,navy); GalaxyLocale::Font::drawFit(c,GalaxyLocale::ProgramText::NoScanData,160,88,270,&lgfx::fonts::Font2);
    }
    const char* status=scanState==1?GalaxyLocale::ProgramText::Scanning:scanState==2?GalaxyLocale::ProgramText::ScanDone:scanState==3?GalaxyLocale::ProgramText::Aborted:scanState==4?GalaxyLocale::ProgramText::Error:GalaxyLocale::ProgramText::Ready;
    drawFittedMenuText(c,status,12,308,142,scanState==4?red:(scanState==1?green:yellow),&lgfx::fonts::Font2,MenuTextAlign::Center);
    drawFittedMenuText(c, scanBackSelected ? GalaxyLocale::MenuText::Back : GalaxyLocale::ProgramText::TurnChooseBack, 12, 160, 160, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(c, scanBackSelected ? GalaxyLocale::MenuText::ClickBack : (scanCount>0 && scanState!=1 ? GalaxyLocale::ProgramText::ClickApply : GalaxyLocale::ProgramText::ClickStartStop), 164, 308, 160, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
  } else if(page==29) {
    const int gx=20,gy=54,gw=280,gh=72;
    c.drawRect(gx,gy,gw,gh,blue); c.drawFastHLine(gx+1,gy+gh-2,gw-2,0x4208); c.drawFastHLine(gx+1,gy+gh/2,gw-2,0x2104);
    if(scanPoints && scanCount>0) for(uint16_t i=0;i<scanCount && i<21;++i) {
      const int x=gx+2+(int)((uint32_t)i*(gw-4)/(21-1));
      const int y=gy+gh-3-(int)((uint16_t)scanPoints[i].rssi*(gh-9)/100);
      c.drawFastVLine(x,y,gy+gh-3-y,scanPoints[i].rssi>=55?yellow:green);
      if(i>0){const int px=gx+2+(int)((uint32_t)(i-1)*(gw-4)/(21-1));const int py=gy+gh-3-(int)((uint16_t)scanPoints[i-1].rssi*(gh-9)/100);c.drawLine(px,py,x,y,green);}
    } else {c.setTextColor(0x7BEF,navy);GalaxyLocale::Font::drawFit(c,GalaxyLocale::ProgramText::NoPanorama,160,88,270,&lgfx::fonts::Font2);}
    c.fillTriangle(155,gy+1,165,gy+1,160,gy+10,red);
    snprintf(line,sizeof(line),GalaxyLocale::ProgramText::CenterFreq,s.frequencyKHz/1000.0f); c.setTextColor(yellow,navy);GalaxyLocale::Font::drawFit(c,line,160,137,284,&lgfx::fonts::Font2);
    const char* status=scanState==1?GalaxyLocale::ProgramText::Scanning:scanState==2?GalaxyLocale::ProgramText::ScanDone:scanState==3?GalaxyLocale::ProgramText::Aborted:scanState==4?GalaxyLocale::ProgramText::Error:GalaxyLocale::ProgramText::Ready;
    drawFittedMenuText(c,status,12,308,145,scanState==4?red:(scanState==1?green:yellow),&lgfx::fonts::Font0,MenuTextAlign::Center);
    drawFittedMenuText(c,scanState==1?GalaxyLocale::ProgramText::ClickStopHoldBack:(scanCount?GalaxyLocale::ProgramText::TurnWindow:GalaxyLocale::ProgramText::ClickScanStart),12,308,158,cyan,&lgfx::fonts::Font0,MenuTextAlign::Center);
  } else {
    const char* status=seekState==1?GalaxyLocale::ProgramText::Seeking:seekState==2?GalaxyLocale::ProgramText::StationFound:seekState==3?GalaxyLocale::ProgramText::NoStationFound:seekState==4?GalaxyLocale::ProgramText::Aborted:seekState==5?GalaxyLocale::ProgramText::Error:GalaxyLocale::ProgramText::Ready;
    drawFittedMenuText(c,status,12,308,60,seekState==1?green:(seekState==5?red:yellow),&lgfx::fonts::Font2,MenuTextAlign::Center);
    if(s.modulation==RadioModulation::FM) snprintf(line,sizeof(line),"%.2f MHz",s.frequencyKHz/1000.0f);
    else snprintf(line,sizeof(line),"%lu kHz",static_cast<unsigned long>(s.frequencyKHz));
    c.setTextColor(0xFFFF,navy); c.drawString(line,160,96);
    drawFittedMenuText(c, selection == 1 ? GalaxyLocale::MenuText::Back : (seekState == 1 ? GalaxyLocale::ProgramText::StopAlt : GalaxyLocale::ProgramText::SeekStart), 28, 292, 114, cyan, &lgfx::fonts::Font2, MenuTextAlign::Center);
    drawFittedMenuText(c, GalaxyLocale::ProgramText::TurnChooseBack, 12, 160, 151, cyan, &lgfx::fonts::Font0);
    drawFittedMenuText(c, selection == 1 ? GalaxyLocale::MenuText::ClickBack : GalaxyLocale::MenuText::ClickOk, 164, 308, 151, cyan, &lgfx::fonts::Font0, MenuTextAlign::Right);
  }
  c.setTextDatum(TL_DATUM); c.setFont(&lgfx::fonts::Font0);
}

template <typename Canvas>
void drawDecoderFrequencyPage(Canvas& c,uint8_t category,uint8_t selection) {
  constexpr uint16_t navy=0x0000, blue=0x001F, cyan=0x07FF, green=0x07E0, white=0xFFFF, yellow=0xFFE0;
  const DecoderFrequencyCategory& group=kDecoderFrequencyCategories[category];
  c.fillScreen(navy); c.drawRect(8,6,304,143,cyan); c.drawRect(9,7,302,141,blue);
  c.setTextDatum(MC_DATUM); c.setFont(&lgfx::fonts::Font2);
  c.setTextColor(cyan,navy); drawFittedMenuText(c,localizedDecoderCategory(category),18,302,10,cyan,&lgfx::fonts::Font2,MenuTextAlign::Center); c.drawFastHLine(10,34,300,blue);
  char line[64];
  if(selection==0) {
    c.setTextColor(yellow,navy); GalaxyLocale::Font::drawFit(c,GalaxyLocale::MenuText::Back,160,72,280,&lgfx::fonts::Font2);
    c.setTextColor(white,navy); c.setFont(&lgfx::fonts::Font2);
    GalaxyLocale::Font::drawFit(c,GalaxyLocale::ProgramText::CategoryBack,160,101,280,&lgfx::fonts::Font2);
  } else {
    const DecoderFrequencyPreset& preset=kDecoderFrequencyPresets[group.firstPreset+selection-1];
    c.setTextColor(green,navy); drawFittedMenuText(c,DecoderFrequencyPresentation::label(preset),18,302,43,green,&lgfx::fonts::Font2,MenuTextAlign::Center);
    c.setTextColor(white,navy); c.setFont(&lgfx::fonts::Font2);
    if(isOliviaDecoderKind(preset.decoder)||preset.decoder==DecoderKind::WSPR||preset.decoder==DecoderKind::FELDHELL)snprintf(line,sizeof(line),"%.3f kHz  |  USB",preset.frequencyKHz+preset.bfoOffsetHz/1000.0);
    else snprintf(line,sizeof(line),"%lu kHz  |  %s",static_cast<unsigned long>(preset.frequencyKHz),
      preset.modulation==RadioModulation::USB?"USB":preset.modulation==RadioModulation::LSB?"LSB":"AM");
    c.drawString(line,160,88);
    const char* kind=preset.decoder==DecoderKind::CW?"CW":
      preset.decoder==DecoderKind::FT8?"FT8":
      preset.decoder==DecoderKind::FT4?"FT4":preset.decoder==DecoderKind::RTTY?"RTTY":preset.decoder==DecoderKind::NAVTEX?"NAVTEX":preset.decoder==DecoderKind::WEFAX?"WEFAX":preset.decoder==DecoderKind::PSK31?"PSK31":preset.decoder==DecoderKind::PSK63?"PSK63":preset.decoder==DecoderKind::PSK125?"PSK125":preset.decoder==DecoderKind::HFAPRS?"HF APRS":preset.decoder==DecoderKind::SSTV?"SSTV":preset.decoder==DecoderKind::OLIVIA?"OLIVIA 8/250":preset.decoder==DecoderKind::CONTESTIA?"CONTESTIA 8/250":preset.decoder==DecoderKind::WSPR?"WSPR":preset.decoder==DecoderKind::FELDHELL?"FELD-HELL":preset.decoder==DecoderKind::JS8?"JS8":nullptr;
    char decoderLabel[64];
    if(kind)snprintf(decoderLabel,sizeof(decoderLabel),GalaxyLocale::ProgramText::PresetDecoderKindFmt,kind);
    const char* decoder=(preset.decoder==DecoderKind::CONTESTIA||preset.decoder==DecoderKind::FELDHELL)?GalaxyLocale::DecoderText::OliviaShared:kind?decoderLabel:GalaxyLocale::ProgramText::RxOnly;
    c.setTextColor(yellow,navy); c.setFont(&lgfx::fonts::Font0); GalaxyLocale::Font::drawFit(c,decoder,160,113,284,&lgfx::fonts::Font0);
    if(preset.bfoOffsetHz!=0){snprintf(line,sizeof(line),"BFO %+d Hz",static_cast<int>(preset.bfoOffsetHz));c.drawString(line,160,126);}
  }
  snprintf(line,sizeof(line),"%02u / %02u",static_cast<unsigned>(selection+1),static_cast<unsigned>(group.presetCount+1));
  c.setTextColor(cyan,navy); c.setFont(&lgfx::fonts::Font0); c.drawString(line,160,137);
  drawFittedMenuText(c,GalaxyLocale::ProgramText::TurnChooseBack,12,160,151,cyan,&lgfx::fonts::Font0);
  drawFittedMenuText(c,selection==0?GalaxyLocale::MenuText::ClickBack:GalaxyLocale::ProgramText::ClickTuneStart,164,308,151,cyan,&lgfx::fonts::Font0,MenuTextAlign::Right);
  c.setTextDatum(TL_DATUM); c.setFont(&lgfx::fonts::Font0);
}

// ATS-compatible locator/country metadata for the ORIGINAL FT8 rows.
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
bool ftxDistanceFromCountry(const char* local,const char* country,int& km) {
  double sLat,sLon;
  return countryCenter(country,sLat,sLon)&&QthPresentation::distanceFromPoint(local,sLat,sLon,km);
}
void ftxExtractMetadata(const char* message,const char* local,char* country,size_t countrySize,int& distanceKm,bool& estimated) {
  country[0]='\0'; distanceKm=-1; estimated=false;
  char copy[FTX_MAX_MESSAGE_LENGTH+1]={};
  strncpy(copy,message,sizeof(copy)-1);
  char* save=nullptr;
  for(char* token=strtok_r(copy," ",&save);token;token=strtok_r(nullptr," ",&save)) {
    if(QthPresentation::receivedLocator(token)) {
      if(distanceKm<0) QthPresentation::distanceFromLocator(local,token,distanceKm);
      continue;
    }
    if(!country[0]) {
      bool hasDigit=false;
      for(const char* p=token;*p;++p) if(isdigit(static_cast<unsigned char>(*p))) {hasDigit=true;break;}
      if(hasDigit) { const char* found=amberwaveCountryForCall(token); if(found&&*found) strncpy(country,found,countrySize-1); }
    }
  }
  if(distanceKm<0&&country[0]) estimated=ftxDistanceFromCountry(local,country,distanceKm);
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
  c.setTextDatum(MC_DATUM); GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FtxSpkOn,205,19,90,&lgfx::fonts::Font2);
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
    if(!message||!message->text[0]){if(row==0&&count==0){c.setFont(&lgfx::fonts::FreeSansBold9pt7b);c.setTextDatum(ML_DATUM);c.setTextColor(cyan,bg);GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FtxWait,14,y+8,292,&lgfx::fonts::FreeSansBold9pt7b);}continue;}

    char country[4]={}; int distanceKm=-1; bool distanceEstimated=false;
    ftxExtractMetadata(message->text,uiState&&uiState->qthConfigured?uiState->qthLocator:nullptr,country,sizeof(country),distanceKm,distanceEstimated);
    // Same flag renderer/fallback as the proven AmberWave implementation:
    // unresolved callsigns deliberately receive the Jolly Roger.
    amberwaveDrawFlag(c,country,12,y+5);

    char rowText[FTX_MAX_MESSAGE_LENGTH+12]={};
    snprintf(rowText,sizeof(rowText),"%s %+.1f",message->text,static_cast<double>(message->snrDb));
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    while(rowText[0]&&c.textWidth(rowText)>194) rowText[strlen(rowText)-1]='\0';
    // Shared vertical center with the 14-pixel flag at y+5.
    c.setTextDatum(ML_DATUM); c.setTextColor(white,bg); c.drawString(rowText,40,y+12);

    char distanceText[16];
    if(distanceKm>=0){if(distanceKm>=10000)snprintf(distanceText,sizeof(distanceText),"%s>9999 km",distanceEstimated?"~":"");else snprintf(distanceText,sizeof(distanceText),"%s%d km",distanceEstimated?"~":"",distanceKm);}
    else snprintf(distanceText,sizeof(distanceText),"---");
    c.setFont(&lgfx::fonts::FreeSansBold9pt7b); c.setTextDatum(MR_DATUM);
    c.setTextColor(distanceKm>=0?cyan:muted,bg); GalaxyLocale::Font::drawFit(c,distanceText,306,y+12,70,&lgfx::fonts::FreeSansBold9pt7b);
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
    GalaxyLocale::DecoderText::FtxFt4Engine, GalaxyLocale::MenuText::Back
  };
  static const char* const values[] = {"FT8", "FT8", "FT4", nullptr};
  char status[128] = {};
  if (service && service->active()) {
    snprintf(status, sizeof(status), GalaxyLocale::DecoderText::FtxRunning,
      service->mode() == FtxMode::FT4 ? "FT4" : "FT8",
      service->engine() == FtxEngine::Experimental ? GalaxyLocale::DecoderText::FtxExperimental : "ORIGINAL");
  } else if (selection == 1 && uiState && uiState->fftOfflineSync) {
    strncpy(status, GalaxyLocale::DecoderText::FtxOfflineEnabled, sizeof(status)-1);
  } else if (selection == 1 && (wifiOff || !utcSynced)) {
    strncpy(status, GalaxyLocale::DecoderText::FtxOnlineRequired, sizeof(status)-1);
  } else if (!wifiOff) {
    strncpy(status, GalaxyLocale::DecoderText::FtxWifiPauses, sizeof(status)-1);
  } else if (selection == 0 && uiState && uiState->offlineSync) {
    strncpy(status, GalaxyLocale::DecoderText::FtxOfflineSyncEnabled, sizeof(status)-1);
  } else if (!utcSynced) {
    strncpy(status, GalaxyLocale::DecoderText::FtxUtcMissing, sizeof(status)-1);
  } else {
    strncpy(status, GalaxyLocale::DecoderText::FtxReadySelect, sizeof(status)-1);
  }
  drawAtsDecoderMenu(c, GalaxyLocale::DecoderText::FtxDecoder, labels, values, 4,
    static_cast<uint8_t>(selection % 4), GalaxyLocale::DecoderText::TurnSelect, selection == 3 ? GalaxyLocale::MenuText::ClickBackEn : GalaxyLocale::DecoderText::FtxClickStart, status);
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
                            uiState && uiState->qthConfigured ? uiState->qthLocator : nullptr)) {
    // Keep the AmberWave layout even while its first snapshot is empty.
    memset(&gAmberwaveFtxSnapshot,0,sizeof(gAmberwaveFtxSnapshot));
    if (uiState && uiState->qthConfigured && uiState->qthLocator[0])
      strncpy(gAmberwaveFtxSnapshot.qthLocator,uiState->qthLocator,
              sizeof(gAmberwaveFtxSnapshot.qthLocator)-1);
  }
  amberwaveFtxLayoutSetView(static_cast<AmberwaveFtxView>(viewSelection % 4));
  drawAmberwaveFtxLayout(c,gAmberwaveFtxSnapshot,state.frequencyKHz);
}


template <typename Canvas>
void drawFtxActionsPage(Canvas& c, const FtxUiState* uiState) {
  const char* const labels[] = {
    GalaxyLocale::DecoderText::FtxEngineMode, GalaxyLocale::DecoderText::FtxFt8Freq, GalaxyLocale::DecoderText::FtxFt4Freq,
    uiState && uiState->fftEngine ? GalaxyLocale::DecoderText::FtxOfflineTest : GalaxyLocale::DecoderText::FtxOfflineSignal, GalaxyLocale::DecoderText::Volume, GalaxyLocale::DecoderText::FtxQth,
    GalaxyLocale::DecoderText::FtxClearStations, GalaxyLocale::DecoderText::FtxLogging, GalaxyLocale::DecoderText::FtxNextView, GalaxyLocale::MenuText::Back, GalaxyLocale::DecoderText::FtxExit
  };
  char volume[8];
  snprintf(volume, sizeof(volume), "%u", static_cast<unsigned>(uiState ? uiState->volume : 32));
  static const char* const viewNames[] = {GalaxyLocale::DecoderText::FtxSplit, GalaxyLocale::DecoderText::FtxWaterfall, GalaxyLocale::DecoderText::FtxLog, GalaxyLocale::DecoderText::FtxMap};
  const char* values[] = {
    nullptr, nullptr, nullptr,
    uiState && (uiState->fftEngine ? uiState->fftOfflineSync : uiState->offlineSync) ? GalaxyLocale::DecoderText::On : GalaxyLocale::DecoderText::Off,
    volume,
    uiState && uiState->qthConfigured ? uiState->qthLocator : "---",
    nullptr,
    uiState && uiState->logging ? GalaxyLocale::DecoderText::On : GalaxyLocale::DecoderText::Off,
    viewNames[uiState ? uiState->viewSelection % 4 : 0], nullptr, nullptr
  };
  drawAtsDecoderMenu(c, GalaxyLocale::DecoderText::FtxActions, labels, values, 11,
    uiState ? uiState->actionSelection : 0,
    GalaxyLocale::DecoderText::TurnSelect, GalaxyLocale::MenuText::ClickOpenEn, GalaxyLocale::DecoderText::FtxControl, true);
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
  const char* state = uiState && uiState->presetPreviewPending ? GalaxyLocale::DecoderText::Tuning :
    uiState && uiState->presetPreviewActive ? GalaxyLocale::DecoderText::FtxProbe : GalaxyLocale::DecoderText::Ready;
  labels[count] = GalaxyLocale::MenuText::Back;
  const uint8_t selected = uiState ? uiState->presetSelection : 0;
  drawAtsDecoderMenu(c, wanted == DecoderKind::FT4 ? GalaxyLocale::DecoderText::FtxFt4Freq : GalaxyLocale::DecoderText::FtxFt8Freq,
    labels, nullptr, count+1, selected,
    GalaxyLocale::DecoderText::FtxSelectPreview, selected == count ? GalaxyLocale::MenuText::ClickBackEn : GalaxyLocale::DecoderText::FtxTuneStart, state, true);
}

template <typename Canvas>
void drawFtxVolumePage(Canvas& c, const FtxUiState* uiState) {
  const uint8_t volume = uiState ? uiState->volume : 32;
  c.fillScreen(0x0000);
  c.setTextDatum(MC_DATUM);
  c.setTextColor(0xFFFF,0x0000);
  c.setFont(&lgfx::fonts::Font2);
  GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FtxReceiverVolume,160,26,304,&lgfx::fonts::Font2);
  c.drawRoundRect(30,66,260,22,4,0x07FF);
  c.fillRoundRect(32,68,static_cast<int>(256U*volume/63U),18,3,0x07FF);
  c.setFont(&lgfx::fonts::Font4);
  char value[8]; snprintf(value,sizeof(value),"%u",static_cast<unsigned>(volume));
  c.drawString(value,160,112);
  c.setFont(&lgfx::fonts::Font0);
  c.setTextColor(0xBDF7,0x0000);
  GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FtxAdjustBack,160,154,304,&lgfx::fonts::Font0);
  c.setTextDatum(TL_DATUM);
}

template <typename Canvas>
void drawFtxQthPage(Canvas& c, const FtxUiState* uiState) {
  c.fillScreen(0x0000);
  c.setTextDatum(MC_DATUM);
  c.setTextColor(0xFFFF,0x0000);
  c.setFont(&lgfx::fonts::Font2);
  GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FtxQth,160,34,304,&lgfx::fonts::Font2);
  const char* locator = uiState ? uiState->qthLocator : "JO31TV";
  const uint8_t cursor = uiState ? uiState->qthCursor : 0;
  if (cursor == 6) {
    drawFittedMenuText(c,GalaxyLocale::DecoderText::FtxCancel,20,300,65,0x07FF,&lgfx::fonts::Font4,MenuTextAlign::Center);
    drawFittedMenuText(c,GalaxyLocale::MenuText::ClickBackEn,164,308,151,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Right);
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
  GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FtxQthEdit,160,130,304,&lgfx::fonts::Font0);
  GalaxyLocale::Font::drawFit(c,GalaxyLocale::DecoderText::FtxQthCancel,160,149,304,&lgfx::fonts::Font0);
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
  // The chosen ATS radio theme must not recolor the already tested Galaxy menu/decoder UI.
  applyThemePalette(0);
  lastGeneration_ = UINT32_MAX;
  Serial.printf("[DISPLAY] theme=%s\n", ThemeManager::at(themeIndex_).name);
}

void DisplayDriver::setLayout(uint8_t mode) {
  layout_=AtsLayouts::normalize(mode);
  lastGeneration_=UINT32_MAX;
  Serial.printf("[DISPLAY] common ATS layout index=%u\n",static_cast<unsigned>(layout_));
}

void DisplayDriver::render(const RadioSnapshot& s,bool radioReady,bool wifiConnected,
                           const char* lastInputEvent,uint32_t inputEventCount,
                           StationLogoClient* logoClient, bool menuOpen,
                           uint8_t menuPage, uint8_t menuSelection, uint8_t volume, const char* filePath, FileManager::Entry* fileEntries, uint8_t fileCount, uint8_t fileSelection, uint8_t fileMode, uint8_t fileActionSelection, const char* fileSelectedName, const char* fileMessage, bool sliderAdjustmentActive, const char* eibiStation, const char* eibiStatus, bool eibiAvailable, bool eibiDownloading, uint8_t wifiMode, const char* wifiSsid, const char* wifiIp, bool usbLoggingEnabled, const WeatherService::Snapshot* weatherSnapshot, const FrequencyKeypad::View* keypadView, const MoonCalendar::Snapshot* moonSnapshot, const CwSession::View* cwView, uint8_t memorySlot, uint8_t memoryCount, uint16_t scanCount, uint16_t scanCapacity, uint8_t scanState, uint8_t seekState, const ScanService::Point* scanPoints, bool memoryEditActive, const char* memoryEditName, uint8_t memoryEditCursor, FtxDecoderService* ftxService, bool ftxWifiOff, bool ftxUtcSynchronized, const FtxUiState* ftxUiState, bool quickMenuActive, uint8_t quickMenuSelection, bool scanBackSelected, const MemoryService::Entry* memoryEntry, const WifiNoticeView* wifiNotice, const UtcDateTimeEditor::State* dateTimeView, const AtsLayouts::State* layoutState, const ProgrammeMonitors::View* programmeMonitorView, const CwTrainer::View* cwTrainerView, const EiBiOnAir::View* eibiOnAirView, const BandOpeningService::Snapshot* bandMonitorView, uint8_t bandMonitorPage, const RfSweep::View* rfSweepView, const BleAdhocService::View* bleView, const VfoAB::View* vfoView, const DualRx::View* dualView, const NativeSpectrum::View* spectrumView, const RttySession::View* rttyView, const NavtexSession::View* navtexView, const WefaxSession::View* wefaxView, const Js8Session::View* js8View, const Psk31Session::View* pskView, const HfAprsSession::View* hfAprsView, const SstvSession::View* sstvView, const OliviaSession::View* oliviaView, const WsprSession::View* wsprView, const FeldHellSession::View* feldHellView) {
  if(!ready_)return;
  const uint32_t now=millis();
  uint8_t overlayPage=MiniOsMenu::radioOverlayPage(menuOpen,menuPage,menuSelection,sliderAdjustmentActive,quickMenuActive);
  constexpr uint8_t wifiOverlayPage=254;
  if (!menuOpen && !overlayPage && wifiNotice && wifiNotice->kind) overlayPage=wifiOverlayPage;
  const bool eibiNotice=wifiNotice&&wifiNotice->kind>=WifiNoticeView::kEibiWaiting&&wifiNotice->kind<=WifiNoticeView::kEibiFailure;
  const bool hadEibiNotice=lastWifiNoticeKind_>=WifiNoticeView::kEibiWaiting&&lastWifiNoticeKind_<=WifiNoticeView::kEibiFailure;
  const bool wifiNoticeChanged=(overlayPage==wifiOverlayPage || eibiNotice || hadEibiNotice) &&
    (lastWifiNoticeKind_!=(wifiNotice?wifiNotice->kind:0) || lastWifiNoticeMdns_!=(wifiNotice&&wifiNotice->mdns) ||
     lastWifiNoticeProgress_!=(wifiNotice?wifiNotice->progress:0));
  lastWifiNoticeKind_=wifiNotice?wifiNotice->kind:0;
  lastWifiNoticeMdns_=wifiNotice && wifiNotice->mdns;
  lastWifiNoticeProgress_=wifiNotice?wifiNotice->progress:0;
  const uint8_t overlaySelection=overlayPage==MiniOsMenu::kQuickOverlayPage?quickMenuSelection:menuSelection;
  const bool overlayChanged=overlayPage!=lastOverlayPage_;
  const bool overlayValueChanged=overlayPage && (s.frequencyKHz!=lastOverlayFrequency_ || s.bfoOffsetHz!=lastOverlayBfo_);
  const bool returningToRadio = (!menuOpen && lastMenuOpen_) || (!overlayPage && lastOverlayPage_);
  const bool menuStateChanged = menuOpen != lastMenuOpen_ || menuPage != lastMenuPage_ ||
      menuSelection != lastMenuSelection_ || quickMenuActive != lastQuickMenuActive_ || quickMenuSelection != lastQuickMenuSelection_ || volume != lastMenuVolume_ || sliderAdjustmentActive != lastMenuSliderAdjustmentActive_ || usbLoggingEnabled != lastMenuUsbLoggingEnabled_ || layout_ != lastMenuLayout_ || brightness_ != lastMenuBrightness_ || themeIndex_ != lastMenuTheme_;
  // Always force a complete redraw when leaving any menu. This is important
  // for the TEF and HJB renderers too, which use separate drawing paths.
  if (returningToRadio) lastGeneration_ = UINT32_MAX;
  // Redraw the file manager promptly while the encoder is moving; this also
  // keeps the selection frame visually attached to the active row.
  const bool liveWaterfallLayout=layout_==AtsLayouts::Waterfall||layout_==AtsLayouts::NeonBars;
  const bool fastLiveLayout=layout_==AtsLayouts::LiveWaterfallTest;
  const uint32_t redrawInterval = menuOpen && (menuPage==SstvSession::kPage||menuPage==WsprSession::kPage) ? 500 : menuOpen&&menuPage==FeldHellSession::kPage ? 300 : menuOpen && (menuPage==WefaxSession::kPage||menuPage==Js8Session::kPage||menuPage==Psk31Session::kPage||menuPage==HfAprsSession::kPage||menuPage==OliviaSession::kPage) ? 150 : menuOpen && menuPage==NavtexSession::kPage ? 100 : menuOpen && menuPage==RttySession::kPage && rttyView ? (rttyView->spectrum?33:100) : menuOpen && menuPage==CwSession::kPage && cwView ? (cwView->spectrum?33:100) : menuOpen ? ((menuPage==21 || menuPage==23 || menuPage==24 || menuPage==28 || menuPage==29 || menuPage==41 || menuPage==42) ? 100 : ((menuPage==6 || menuPage==19 || menuPage==22 || menuPage==26 || menuPage==43 || menuPage==44 || menuPage==45 || (decoderFrequencyCategoryForPage(menuPage)>=0)) ? 20 : 500)) : (fastLiveLayout ? 30 : liveWaterfallLayout ? 120 : 40);
  // A static overlay does not need the underlying layout drawn every 40 ms.
  // Changes are composed as one frame; direct-render fallback only updates the
  // panel if it is already visible, then redraws the radio once on closing.
  if(overlayPage && !overlayChanged && !menuStateChanged && !overlayValueChanged && !wifiNoticeChanged)return;
  if(!returningToRadio && !overlayChanged && !overlayValueChanged && !wifiNoticeChanged && s.generation==lastGeneration_ && now-lastDrawMs_<redrawInterval && !menuStateChanged)return;
  if(fastLiveLayout&&!menuOpen&&!overlayPage&&!menuStateChanged&&!returningToRadio&&now-lastDrawMs_<(useSprite_?(layoutState&&layoutState->fastTuneActive?60UL:40UL):80UL))return;
  if(menuOpen&&menuPage==WefaxSession::kPage&&wefaxView&&!menuStateChanged&&now-lastDrawMs_<150)return;
  if(menuOpen&&menuPage==Js8Session::kPage&&js8View&&!menuStateChanged&&now-lastDrawMs_<150)return;
  if(menuOpen&&menuPage==Psk31Session::kPage&&pskView&&!menuStateChanged&&now-lastDrawMs_<150)return;
  if(menuOpen&&menuPage==HfAprsSession::kPage&&hfAprsView&&!menuStateChanged&&now-lastDrawMs_<150)return;
  if(menuOpen&&menuPage==SstvSession::kPage&&sstvView&&!menuStateChanged&&now-lastDrawMs_<500)return;
  if(menuOpen&&menuPage==OliviaSession::kPage&&oliviaView&&!menuStateChanged&&now-lastDrawMs_<150)return;
  if(menuOpen&&menuPage==WsprSession::kPage&&wsprView&&!menuStateChanged&&now-lastDrawMs_<500)return;
  if(menuOpen&&menuPage==FeldHellSession::kPage&&feldHellView&&!menuStateChanged&&now-lastDrawMs_<300)return;
  if(menuOpen&&menuPage==NavtexSession::kPage&&navtexView&&!menuStateChanged&&now-lastDrawMs_<100)return;
  if(menuOpen&&menuPage==RttySession::kPage&&rttyView&&!menuStateChanged&&now-lastDrawMs_<(rttyView->spectrum?33UL:100UL))return;
  if(menuOpen&&menuPage==CwSession::kPage&&cwView&&!menuStateChanged&&now-lastDrawMs_<(cwView->spectrum?33UL:100UL))return;
  if(menuOpen&&menuPage==BleAdhocService::kStatusPage&&!menuStateChanged&&now-lastDrawMs_<250)return;
  if(menuOpen&&(menuPage==NativeSpectrum::kVhfPage||menuPage==NativeSpectrum::kAllPage)&&
    !menuStateChanged&&now-lastDrawMs_<250)return;
  // RF sweep tuning changes generation on every sample. Repaint the graph
  // at bounded cadence instead of triggering a full redraw on every tune.
  if(menuOpen&&(menuPage==RfSweep::kWaterfallPage||menuPage==RfSweep::kBandPage)&&
     !menuStateChanged&&now-lastDrawMs_<(useSprite_?500UL:1000UL))return;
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
  lastMenuLayout_=layout_;
  lastMenuBrightness_=brightness_;
  lastMenuTheme_=themeIndex_;
  lastMenuUsbLoggingEnabled_=usbLoggingEnabled;
  lastQuickMenuActive_=quickMenuActive;
  lastQuickMenuSelection_=quickMenuSelection;
  if (menuOpen && !overlayPage) {
    if((menuPage==NativeSpectrum::kVhfPage||menuPage==NativeSpectrum::kAllPage)&&spectrumView){
      if(useSprite_){NativeSpectrumUi::draw(sprite_,*spectrumView);sprite_.pushSprite(0,0);}
      else NativeSpectrumUi::draw(device_,*spectrumView);
      return;
    }
    if(menuPage==VfoAB::kPage&&vfoView){
      if(useSprite_){ManualTuningUi::drawVfo(sprite_,*vfoView);sprite_.pushSprite(0,0);}
      else ManualTuningUi::drawVfo(device_,*vfoView);
      return;
    }
    if(menuPage==DualRx::kPage&&dualView){
      if(useSprite_){ManualTuningUi::drawDual(sprite_,*dualView);sprite_.pushSprite(0,0);}
      else ManualTuningUi::drawDual(device_,*dualView);
      return;
    }
    if(menuPage==BleAdhocService::kStatusPage&&bleView){
      if(useSprite_){BleAdhocUi::draw(sprite_,*bleView);sprite_.pushSprite(0,0);}
      else BleAdhocUi::draw(device_,*bleView);
      return;
    }
    if((menuPage==RfSweep::kWaterfallPage||menuPage==RfSweep::kBandPage)&&rfSweepView){
      if(useSprite_){RfSweep::draw(sprite_,*rfSweepView);sprite_.pushSprite(0,0);}
      else RfSweep::draw(device_,*rfSweepView,true);
      return;
    }
    if(menuPage==BandOpeningService::kPage&&bandMonitorView) {
      if(useSprite_){BandOpeningUi::draw(sprite_,*bandMonitorView,bandMonitorPage);sprite_.pushSprite(0,0);}
      else BandOpeningUi::draw(device_,*bandMonitorView,bandMonitorPage);
      return;
    }
    if(menuPage==EiBiOnAir::kPage&&eibiOnAirView){
      if(useSprite_){EiBiOnAir::render(sprite_,*eibiOnAirView);if(eibiNotice)drawWifiNoticeOverlay(sprite_,*wifiNotice);sprite_.pushSprite(0,0);}
      else {EiBiOnAir::render(device_,*eibiOnAirView);if(eibiNotice)drawWifiNoticeOverlay(device_,*wifiNotice);}
      return;
    }
    if(menuPage==CwTrainer::kPage&&cwTrainerView){
      if(useSprite_){CwTrainer::draw(sprite_,*cwTrainerView,wifiIp);sprite_.pushSprite(0,0);}
      else CwTrainer::draw(device_,*cwTrainerView,wifiIp);
      return;
    }
    if((menuPage==ProgrammeMonitors::kFmDxPage||menuPage==ProgrammeMonitors::kHistoryPage)&&programmeMonitorView){
      if(useSprite_){ProgrammeMonitors::draw(sprite_,menuPage,s,*programmeMonitorView);sprite_.pushSprite(0,0);}
      else ProgrammeMonitors::draw(device_,menuPage,s,*programmeMonitorView);
      return;
    }
    if(menuPage==MiniOsMenu::kDateTimePage && dateTimeView) {
      if(useSprite_){sprite_.fillSprite(BLACK);drawUtcDateTime(sprite_,*dateTimeView);sprite_.pushSprite(0,0);}
      else drawUtcDateTime(device_,*dateTimeView);
      return;
    }
    if(decoderFrequencyCategoryForPage(menuPage)>=0){const int8_t category=decoderFrequencyCategoryForPage(menuPage);if(category>=0){if(useSprite_){sprite_.fillSprite(BLACK);drawDecoderFrequencyPage(sprite_,static_cast<uint8_t>(category),menuSelection);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawDecoderFrequencyPage(device_,static_cast<uint8_t>(category),menuSelection);}return;}}
    if(menuPage==22 || menuPage==23 || menuPage==24 || menuPage==29){if(useSprite_){sprite_.fillSprite(BLACK);drawRadioUtilityPage(sprite_,menuPage,menuSelection,s,memorySlot,memoryCount,memoryEditActive,memoryEditName,memoryEditCursor,scanCount,scanCapacity,scanState,seekState,scanPoints,scanBackSelected,memoryEntry);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawRadioUtilityPage(device_,menuPage,menuSelection,s,memorySlot,memoryCount,memoryEditActive,memoryEditName,memoryEditCursor,scanCount,scanCapacity,scanState,seekState,scanPoints,scanBackSelected,memoryEntry);}return;}
    if(menuPage==Js8Session::kPage&&js8View){if(useSprite_){Js8Ui::draw(sprite_,*js8View);sprite_.pushSprite(0,0);}else Js8Ui::draw(device_,*js8View);return;}
    if(menuPage==Psk31Session::kPage&&pskView){if(useSprite_){Psk31Ui::draw(sprite_,*pskView);sprite_.pushSprite(0,0);}else Psk31Ui::draw(device_,*pskView);return;}
    if(menuPage==HfAprsSession::kPage&&hfAprsView){if(useSprite_){HfAprsUi::draw(sprite_,*hfAprsView);sprite_.pushSprite(0,0);}else HfAprsUi::draw(device_,*hfAprsView);return;}
    if(menuPage==SstvSession::kPage&&sstvView){if(useSprite_){SstvUi::draw(sprite_,*sstvView);sprite_.pushSprite(0,0);}else SstvUi::draw(device_,*sstvView);return;}
    if(menuPage==FeldHellSession::kPage&&feldHellView){if(useSprite_){FeldHellUi::draw(sprite_,*feldHellView);sprite_.pushSprite(0,0);}else FeldHellUi::draw(device_,*feldHellView);return;}
    if(menuPage==WsprSession::kPage&&wsprView){if(useSprite_){WsprUi::draw(sprite_,*wsprView);sprite_.pushSprite(0,0);}else WsprUi::draw(device_,*wsprView);return;}
    if(menuPage==OliviaSession::kPage&&oliviaView){if(useSprite_){OliviaUi::draw(sprite_,*oliviaView);sprite_.pushSprite(0,0);}else OliviaUi::draw(device_,*oliviaView);return;}
    if(menuPage==WefaxSession::kPage&&wefaxView){if(useSprite_){WefaxUi::draw(sprite_,*wefaxView);sprite_.pushSprite(0,0);}else WefaxUi::draw(device_,*wefaxView);return;}
    if(menuPage==NavtexSession::kPage&&navtexView){if(useSprite_){NavtexUi::draw(sprite_,*navtexView);sprite_.pushSprite(0,0);}else NavtexUi::draw(device_,*navtexView);return;}
    if(menuPage==RttySession::kPage&&rttyView){if(useSprite_){RttyUi::draw(sprite_,*rttyView);sprite_.pushSprite(0,0);}else RttyUi::draw(device_,*rttyView);return;}
    if(menuPage==CwSession::kPage&&cwView){if(useSprite_){CwUi::draw(sprite_,*cwView);sprite_.pushSprite(0,0);}else CwUi::draw(device_,*cwView);return;}
    if(menuPage==28){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxSelectionPage(sprite_,menuSelection,ftxService,ftxWifiOff,ftxUtcSynchronized,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxSelectionPage(device_,menuSelection,ftxService,ftxWifiOff,ftxUtcSynchronized,ftxUiState);}return;}
    if(menuPage==42){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxActionsPage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxActionsPage(device_,ftxUiState);}return;}
    if(menuPage==43){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxPresetsPage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxPresetsPage(device_,ftxUiState);}return;}
    if(menuPage==44){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxVolumePage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxVolumePage(device_,ftxUiState);}return;}
    if(menuPage==45){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxQthPage(sprite_,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxQthPage(device_,ftxUiState);}return;}
    if(menuPage==41){if(useSprite_){sprite_.fillSprite(BLACK);drawFtxActivePage(sprite_,s,ftxService,ftxWifiOff,ftxUtcSynchronized,menuSelection,ftxUiState);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFtxActivePage(device_,s,ftxService,ftxWifiOff,ftxUtcSynchronized,menuSelection,ftxUiState);}return;}
    if(menuPage==19 && keypadView){if(useSprite_){sprite_.fillSprite(BLACK);drawFrequencyKeypad(sprite_,*keypadView);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFrequencyKeypad(device_,*keypadView);}return;}
    if(menuPage==6){if(useSprite_){sprite_.fillSprite(BLACK);drawFileMenu(sprite_,filePath,fileEntries,fileCount,fileSelection,fileMode,fileActionSelection,fileSelectedName,fileMessage);sprite_.pushSprite(0,0);}else{device_.fillScreen(BLACK);drawFileMenu(device_,filePath,fileEntries,fileCount,fileSelection,fileMode,fileActionSelection,fileSelectedName,fileMessage);}return;}
    const auto* decoderEntry = menuPage==47 ? MiniOsMenu::menuEntryAt(MiniOsMenu::MenuId::Decoder,menuSelection) : nullptr;
    const bool fftSelected = decoderEntry&&decoderEntry->id==MiniOsMenu::MenuEntryId::DecoderFt8Amberwave;
    const char* fftHint = !fftSelected ? nullptr : ftxUiState&&ftxUiState->fftOfflineSync ? GalaxyLocale::DecoderText::FtxHintOffline : !wifiConnected ? GalaxyLocale::DecoderText::FtxHintWifi : !ftxUtcSynchronized ? GalaxyLocale::DecoderText::FtxHintUtc : nullptr;
    const bool liveSliderOverlay = sliderAdjustmentActive &&
      ((menuPage == 1 && menuSelection == 1) || (menuPage == 2 && menuSelection == 1));
    if (useSprite_) {
      if (!liveSliderOverlay) sprite_.fillSprite(BLACK);
      drawMenu(sprite_, menuPage, menuSelection, volume, brightness_, s.modulation, s.frequencyKHz, s.bfoOffsetHz, themeIndex_, sliderAdjustmentActive, wifiMode, wifiConnected, wifiSsid, wifiIp, usbLoggingEnabled, weatherSnapshot, moonSnapshot, vfoView&&vfoView->enabled?vfoView->active:255);
      if(fftHint){sprite_.fillRect(8,150,304,20,BLACK);drawFittedMenuText(sprite_,fftHint,10,310,151,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Center);}
      sprite_.pushSprite(0,0);
    } else {
      if (!liveSliderOverlay) device_.fillScreen(BLACK);
      drawMenu(device_, menuPage, menuSelection, volume, brightness_, s.modulation, s.frequencyKHz, s.bfoOffsetHz, themeIndex_, sliderAdjustmentActive, wifiMode, wifiConnected, wifiSsid, wifiIp, usbLoggingEnabled, weatherSnapshot, moonSnapshot, vfoView&&vfoView->enabled?vfoView->active:255);
      if(fftHint){device_.fillRect(8,150,304,20,BLACK);drawFittedMenuText(device_,fftHint,10,310,151,0x07FF,&lgfx::fonts::Font0,MenuTextAlign::Center);}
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
  const bool useFmStandard=layout_==AtsLayouts::DAB&&s.modulation==RadioModulation::FM;
  const bool logoLocked = useFmStandard && logoClient && logoKey[0] &&
    logoClient->lockLogo(logoKey, logoData, logoLength, logoIsJpg);
  const bool logoSearching = useFmStandard && !logoLocked && logoClient && logoClient->isLookupPending(logoKey);
  draw(s,radioReady,wifiConnected,lastInputEvent,inputEventCount,
       logoLocked ? logoData : nullptr,logoLocked ? logoLength : 0,logoIsJpg,logoSearching,
       radioTextOffset_, scrollRadioText, millis() < tuningUntilMs_, eibiStation, eibiStatus, eibiAvailable, eibiDownloading,
       overlayPage, overlaySelection, volume, overlayOnly, wifiNotice, layoutState);
  if (logoLocked) logoClient->unlockLogo();
}



void DisplayDriver::draw(const RadioSnapshot& s,bool radioReady,bool wifiConnected,const char* lastInputEvent,uint32_t inputEventCount,const uint8_t* logoData,size_t logoLength,bool logoIsJpg,bool logoSearching,int16_t radioTextOffset,bool scrollRadioText,bool frequencyBlue,const char* eibiStation,const char* eibiStatus,bool eibiAvailable,bool eibiDownloading,uint8_t overlayPage,uint8_t overlaySelection,uint8_t volume,bool overlayOnly,const WifiNoticeView* wifiNotice,const AtsLayouts::State* layoutState) {
  auto paintOverlay=[&](auto& canvas) {
    if (overlayPage==254 && wifiNotice) drawWifiNoticeOverlay(canvas,*wifiNotice);
    else if (overlayPage) drawRadioValueOverlay(canvas,overlayPage,overlaySelection,volume,brightness_,s,themeIndex_,layoutState);
  };
  if (overlayOnly) { paintOverlay(device_); return; }
  AtsLayouts::State state=layoutState?*layoutState:AtsLayouts::State{};
  state.volume=volume;
  state.eibiDownloading=eibiDownloading;
  const bool binsReady=layout_==AtsLayouts::NeonBars&&fmAudioFft_&&fmAudioFft_->copyLatestBins(latestAudioBins_);
  // Theme selection is a reversible preview until the user confirms.
  uint8_t previewTheme=themeIndex_;
  if(overlayPage==10 && overlaySelection>0 && overlaySelection<=AtsLayouts::kThemeCount) {
    previewTheme=overlaySelection-1; state.themePreview=true;
  }
  uint8_t previewLayout=layout_;
  if(overlayPage==MiniOsMenu::kDirectLayoutPage&&overlaySelection>0&&overlaySelection<=AtsLayouts::kCount)
    previewLayout=overlaySelection-1;
  auto paintRadio=[&](auto& canvas) {
    // One instantiation for both sprite and TFT; avoid doubling the large layout/font code.
    AtsLayouts::Renderer<lgfx::LGFXBase> renderer(canvas,s,state,previewLayout,previewTheme,frequencyCursor_,radioReady,wifiConnected,
      logoData,logoLength,logoIsJpg,logoSearching,latestAudioBins_,binsReady&&previewLayout==layout_,eibiStation,
      previewLayout==AtsLayouts::LiveWaterfallTest&&previewLayout==layout_&&fmAudioFft_?fmAudioFft_->liveHistory():nullptr);
    renderer.render(previewLayout);
    paintOverlay(canvas);
  };
  if(useSprite_) { sprite_.fillSprite(BLACK); paintRadio(sprite_); sprite_.pushSprite(0,0); }
  else { device_.fillScreen(BLACK); paintRadio(device_); }
}
