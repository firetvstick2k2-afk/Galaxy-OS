#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <time.h>
#include <math.h>
#include <string.h>
#include "../RdsViewOptions.h"
#include "../../radio/RadioSnapshot.h"
#include "AtsLayoutCatalog.h"
#include "AtsLayoutState.h"
#include "AtsThemes.h"
#include "Phys1csFontData.h"

namespace AtsLayouts {
enum Phys1csTypeface { PHYS_SMALL, PHYS_BODY, PHYS_LARGE, PHYS_DIGITS, PHYS_COMPACT, PHYS_VOLUME };
template<class Canvas>
class Renderer {
  Canvas& spr;
  const RadioSnapshot& snapshot;
  const State& ui;
  const ColorTheme& TH;
  bool radioReady,wifiConnected;
  const uint8_t* logoData;
  size_t logoLength;
  bool logoIsJpg,logoSearching;
  const uint8_t* audioBins;
  bool audioBinsAvailable;
  enum { FM=0,LSB=1,USB=2,AM=3 };
  enum { CMD_NONE=0,CMD_BAND=1,CMD_FREQ=2,CMD_SCAN=3,CMD_SEEK=4,CMD_VOLUME=5,CMD_SQUELCH=6,CMD_BFO=7,CMD_FREQ_KEYPAD=8 };
  enum { FM_BAND_TYPE=0,OTHER_BAND_TYPE=1,NET_AP_ONLY=1,NET_AP_CONNECT=2,FM_STEREO_MONO=2,MUTE_MAIN=0,MUTE_SQUELCH=1,SEEK_SCHEDULE=1 };
  inline static const char* const bandModeDesc[]={"FM","LSB","USB","AM"};
  static constexpr int DISPLAY_WIDTH=320;
  static constexpr const lgfx::IFont* FONT_DEFAULT=&lgfx::fonts::Font0;
  static constexpr const lgfx::IFont* FONT_SMALL=&lgfx::fonts::Font2;
  static constexpr const lgfx::IFont* FONT_LARGE=&lgfx::fonts::Font4;
  static constexpr const lgfx::IFont* FONT_DIGITS=&lgfx::fonts::Font7;
  static constexpr int MENU_OFFSET_X = 0;
  static constexpr int MENU_OFFSET_Y = 18;
  static constexpr int ALT_MENU_OFFSET_X = 0;
  static constexpr int ALT_MENU_OFFSET_Y = 0;
  static constexpr int MENU_DELTA_X = 10;
  static constexpr int METER_OFFSET_X = 0;
  static constexpr int METER_OFFSET_Y = 0;
  static constexpr int ALT_METER_OFFSET_X = 75;
  static constexpr int ALT_METER_OFFSET_Y = 136;
  static constexpr int SAVE_OFFSET_X = 90;
  static constexpr int SAVE_OFFSET_Y = 0;
  static constexpr int FREQ_OFFSET_X = 250;
  static constexpr int FREQ_OFFSET_Y = 62;
  static constexpr int FUNIT_OFFSET_X = 255;
  static constexpr int FUNIT_OFFSET_Y = 45;
  static constexpr int BAND_OFFSET_X = 150;
  static constexpr int BAND_OFFSET_Y = 9;
  static constexpr int ALT_STEREO_OFFSET_X = 258;
  static constexpr int ALT_STEREO_OFFSET_Y = 24;
  static constexpr int RDS_OFFSET_X = 165;
  static constexpr int RDS_OFFSET_Y = 94;
  static constexpr int STATUS_OFFSET_X = 160;
  static constexpr int STATUS_OFFSET_Y = 135;
  static constexpr int BATT_OFFSET_X = 288;
  static constexpr int BATT_OFFSET_Y = 0;
  static constexpr int WIFI_OFFSET_X = 237;
  static constexpr int WIFI_OFFSET_Y = 0;
  static constexpr int BLE_OFFSET_X = 104;
  static constexpr int BLE_OFFSET_Y = 0;
  struct Band {const char* bandName; uint32_t minimumFreq,maximumFreq; int bandType; RadioBandType kind;};
  Band band;
  struct BandLabel {uint16_t freq_start,freq_end;const char* name;};
  struct Bandwidth {const char* desc;};
  Bandwidth bandwidth;
  struct ReceiverView {
    const RadioSnapshot& s;
    int getCurrentRSSI()const{return s.rssi<0?0:s.rssi;}
    int getCurrentSNR()const{return s.snr<0?0:s.snr;}
    bool getCurrentPilot()const{return s.stereo;}
  } rx;
  uint8_t currentMode,currentCmd,frequencyCursor,volume,fmStereoIdx,wifiModeIdx;
  uint32_t currentFrequency;
  int16_t currentBFO;
  int rssi,snr;
  bool pushAndRotate;
  inline static uint32_t lastTuneTime=0;
  char longStation[96]={},clockBuffer[12]={},rdsClockBuffer[12]={};
  inline static uint8_t batteryState=255;
  inline static float batteryVolts=4.0f;
  static constexpr int VBAT_MON=4,BATT_ADC_READS=10;
  static constexpr float BATT_ADC_FACTOR=1.702f,BATT_SOC_LEVEL1=3.680f,BATT_SOC_LEVEL2=3.780f,BATT_SOC_LEVEL3=3.880f,BATT_SOC_HYST_2=0.020f;
  template<class T,size_t N>static constexpr size_t countOf(const T(&)[N]){return N;}
  static uint8_t refMode(RadioModulation m){return m==RadioModulation::FM?FM:m==RadioModulation::LSB?LSB:m==RadioModulation::USB?USB:AM;}
  bool switchThemeEditor()const{return ui.themePreview;}
  bool sleepOn()const{return false;} // display power is owned by Galaxy
  bool prefsAreWritten()const{return ui.savePending;}
  int8_t getBleStatus()const{return 0;} // no BLE service in Galaxy
  int8_t getWiFiStatus()const{return wifiConnected?2:ui.wifiApActive?1:ui.wifiActive?-1:0;}
  void drawBleIndicator(int,int){} // inactive, as in ATS when BLE is off
  bool isSSB()const{return currentMode==LSB||currentMode==USB;}
  const Band* getCurrentBand()const{return &band;}
  const Bandwidth* getCurrentBandwidth()const{return &bandwidth;}
  uint8_t getFreqInputPos()const{return frequencyCursor&0x7F;}
  int seekMode()const{return ui.seekSchedule?SEEK_SCHEDULE:0;}
  bool muteOn(int which)const{return which==MUTE_MAIN&&ui.muted;}
  int phys1csSelection()const{return ui.physArea;}
  bool phys1csEditing()const{return ui.physEditing;}
  bool rdsTimeAvailable()const{return snapshot.rdsClockValid;}
  const char* getRdsTime(){
    if(!rdsTimeAvailable())return nullptr;
    snprintf(rdsClockBuffer,sizeof(rdsClockBuffer),"%02u:%02u",snapshot.rdsClockHour,snapshot.rdsClockMinute);
    return rdsClockBuffer;
  }
  const char* clockGet(){
    const time_t now=time(nullptr);struct tm t{};
    if(now<1700000000||!localtime_r(&now,&t))return nullptr;
    strftime(clockBuffer,sizeof(clockBuffer),"%H:%M",&t);return clockBuffer;
  }
  bool clockGetHM(uint8_t* h,uint8_t* m){
    const time_t now=time(nullptr);struct tm t{};
    if(now<1700000000||!gmtime_r(&now,&t))return false;
    *h=t.tm_hour;*m=t.tm_min;return true;
  }
  const char* getStationName()const{return longStation[0]?longStation:snapshot.stationName;}
  const char* getRadioText()const{return (RdsViewOptions::flags(ui.rdsMode)&RdsViewOptions::kRt)?snapshot.radioText:"";}
  const char* getProgramInfo()const{
    const auto flags=RdsViewOptions::flags(ui.rdsMode);
    return currentMode==FM&&snapshot.rdsAvailable&&(flags&RdsViewOptions::kPt)?
      RdsViewOptions::programType(snapshot.pty,(flags&RdsViewOptions::kRbds)!=0):"";
  }
  uint16_t getRdsPiCode()const{return RdsViewOptions::flags(ui.rdsMode)&RdsViewOptions::kPi?snapshot.piCode:0;}
  bool drawStatus(int,int){return false;} // Galaxy composes the real WLAN notice above the radio frame
  void drawScanGraphs(uint32_t){} // existing Galaxy scan screen owns scan rendering
  void drawSideBar(uint16_t cmd,int x,int y,int sx){
    // Reference information sidebar. Actual menus/parameter overlays are
    // composed by DisplayDriver, not drawn a second time on the TFT.
    if(cmd!=CMD_NONE&&cmd!=CMD_FREQ)return;
    spr.setTextDatum(ML_DATUM);spr.setTextColor(0x07E0);
    spr.fillRoundRect(1+x,1+y,76+sx,110,4,TH.box_bg);
    spr.drawRoundRect(1+x,1+y,76+sx,110,4,0xFCA0);
    char text[16];
    spr.drawString("Step:",6+x,16+y,FONT_SMALL);spr.drawString(ui.stepLabel,48+x,16+y,spr.textWidth(ui.stepLabel,FONT_SMALL)>30+sx?FONT_DEFAULT:FONT_SMALL);
    spr.drawString("BW:",6+x,32+y,FONT_SMALL);spr.drawString(ui.bandwidthLabel,48+x,32+y,spr.textWidth(ui.bandwidthLabel,FONT_SMALL)>30+sx?FONT_DEFAULT:FONT_SMALL);
    if(ui.agcAuto&&!ui.attenuation){spr.drawString("AGC:",6+x,48+y,FONT_SMALL);spr.drawString("On",48+x,48+y,FONT_SMALL);}
    else{snprintf(text,sizeof(text),"%02u",static_cast<unsigned>(ui.attenuation?ui.attenuation:ui.agcGain));spr.drawString("Att:",6+x,48+y,FONT_SMALL);spr.drawString(text,48+x,48+y,FONT_SMALL);}
    spr.drawString("Vol:",6+x,64+y,FONT_SMALL);
    if(ui.muted){spr.setTextColor(0xF800);spr.drawString("Muted",48+x,64+y,FONT_SMALL);spr.setTextColor(0x07E0);}
    else spr.drawNumber(volume,48+x,64+y,FONT_SMALL);
    if(currentMode==FM&&getRdsPiCode()){snprintf(text,sizeof(text),"%04X",static_cast<unsigned>(getRdsPiCode()));spr.drawString("PI:",6+x,80+y,FONT_SMALL);spr.drawString(text,48+x,80+y,FONT_SMALL);}
    else{if(currentMode==FM)snprintf(text,sizeof(text),"n/a");else snprintf(text,sizeof(text),"%02udB",static_cast<unsigned>(ui.avc));spr.drawString("AVC:",6+x,80+y,FONT_SMALL);spr.drawString(text,48+x,80+y,FONT_SMALL);}
    if(const char* clock=clockGet()){spr.drawString("Time:",6+x,96+y,FONT_SMALL);spr.drawString(clock,48+x,96+y,FONT_SMALL);}
  }
#include "AtsSharedDrawing.inc"
#include "Layout-Default.inc"
#include "Layout-SMeter.inc"
#include "Layout-NewUI.inc"
#include "Layout-Decoder.inc"
#include "Layout-Clean.inc"
#include "Layout-TEF6686.inc"
#include "Layout-TinyRadio.inc"
#include "Layout-HJB.inc"
#include "Layout-DABStyle.inc"
#include "Layout-MultiSpectrum.inc"
#include "Layout-Phys1cs.inc"
public:
  Renderer(Canvas& canvas,const RadioSnapshot& state,const State& extra,uint8_t layout,uint8_t themeIndex,uint8_t cursor,
           bool ready,bool connected,const uint8_t* logo,size_t bytes,bool jpg,bool searching,
           const uint8_t* bins,bool binsAvailable,const char* eibi)
    :spr(canvas),snapshot(state),ui(extra),TH(effective(layout,state.modulation==RadioModulation::FM)==Phys1cs?PHYS1CS_LAYOUT_THEME:themeAt(themeIndex)),
    radioReady(ready),wifiConnected(connected),logoData(logo),logoLength(bytes),logoIsJpg(jpg),logoSearching(searching),
    audioBins(bins),audioBinsAvailable(binsAvailable),
    band{state.bandName,state.modulation==RadioModulation::FM?state.bandMinimumKHz/10:state.bandMinimumKHz,
      state.modulation==RadioModulation::FM?state.bandMaximumKHz/10:state.bandMaximumKHz,
      state.modulation==RadioModulation::FM?FM_BAND_TYPE:OTHER_BAND_TYPE,BandManager::current().type},
    bandwidth{extra.bandwidthLabel},rx{state},currentMode(refMode(state.modulation)),
    currentCmd((cursor&0x7F)!=100||extra.physEditing?CMD_FREQ:CMD_NONE),frequencyCursor(cursor),
    volume(extra.volume),fmStereoIdx(extra.fmStereoMode),wifiModeIdx(extra.wifiMode),
    currentFrequency(state.modulation==RadioModulation::FM?state.frequencyKHz/10:state.frequencyKHz),
    currentBFO(state.bfoOffsetHz),rssi(rx.getCurrentRSSI()),snr(rx.getCurrentSNR()),pushAndRotate((cursor&0x80)!=0) {
      if(currentMode!=FM&&eibi&&*eibi){longStation[0]=static_cast<char>(0xFF);snprintf(longStation+1,sizeof(longStation)-1,"%s",eibi);}
  }
  void render(uint8_t layout) {
    spr.fillScreen(TH.bg);
    switch(effective(layout,currentMode==FM)){
      case SMeter:drawLayoutSmeter();break;
      case NewUI:drawLayoutNewUI();break;
      case Waterfall:drawLayoutDecoder();break;
      case Clean:drawLayoutClean();break;
      case TEF6686:drawLayoutTEF6686();break;
      case TinyRadio:drawLayoutTinyRadio();break;
      case HJB:drawLayoutHJB();break;
      case DAB:drawLayoutDABStyle();break;
      case NeonBars:drawLayoutMultiSpectrum();break;
      case Phys1cs:drawLayoutPhys1cs();break;
      default:drawLayoutDefault();break;
    }
    spr.setTextSize(1.0f);spr.setTextDatum(TL_DATUM);spr.clearClipRect();
  }
};
}
