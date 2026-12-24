// Original Galaxy OS visualization experiment. All pixels represent
// actual audio FFT bins; this layout never sends commands to the receiver.
void drawLiveWaterfallTest(){
  constexpr uint16_t bg=0x0000,cyan=0x07FF,white=0xFFFF,blue=0x001F;
  spr.fillScreen(bg);
  spr.setFont(&lgfx::fonts::Font2);spr.setTextDatum(TL_DATUM);spr.setTextColor(cyan,bg);
  char header[48];snprintf(header,sizeof(header),"%s  %s  BW %s",band.bandName,bandModeDesc[currentMode],bandwidth.desc);
  spr.setClipRect(5,1,242,19);spr.drawString(header,5,2);spr.clearClipRect();
  drawWiFiIndicator(252,1);
  static uint32_t lastBatteryRead=0;
  const uint32_t now=millis();const bool refreshBattery=!lastBatteryRead||now-lastBatteryRead>=1000;
  if(refreshBattery)lastBatteryRead=now;
  drawBattery(288,1,false,refreshBattery);
  // Keep the existing digit rendering and cursor math; calculate its right
  // anchor from the actual formatted readout to put the left edge at x=7.
  char freqLabel[20];
  if(currentMode==FM)snprintf(freqLabel,sizeof(freqLabel),"%.2f",currentFrequency/100.0);
  else if(isSSB())snprintf(freqLabel,sizeof(freqLabel),"%3.3lu",static_cast<unsigned long>((currentFrequency*1000+currentBFO)/1000));
  else snprintf(freqLabel,sizeof(freqLabel),"%lu",static_cast<unsigned long>(currentFrequency));
  constexpr int freqY=44;
  const int freqRight=7+spr.textWidth(freqLabel,FONT_DIGITS);
  spr.setFont(FONT_DIGITS);
  const int freqTop=freqY-spr.fontHeight()/2;
  // Unit sits below the RDS name, never on top of it.
  drawFrequency(currentFrequency,freqRight,freqY,274,50,currentCmd==CMD_FREQ?(getFreqInputPos()+(pushAndRotate?0x80:0)):100);
  if(currentMode==FM&&snapshot.rdsAvailable){
    const char* station=getStationName();
    if(station&&static_cast<uint8_t>(*station)==0xFF)++station;
    const int stationLeft=freqRight+8,stationWidth=314-stationLeft;
    if(station&&*station&&stationWidth>16){
      const auto* font=spr.textWidth(station,FONT_LARGE)<=stationWidth?FONT_LARGE:FONT_SMALL;
      spr.setFont(font);spr.setTextDatum(TC_DATUM);spr.setTextColor(white,bg);
      spr.setClipRect(stationLeft,freqTop,stationWidth,29);
      spr.drawString(station,stationLeft+stationWidth/2,freqTop);
      spr.clearClipRect();
    }
  }
  spr.setFont(&lgfx::fonts::Font0);spr.setTextColor(cyan,bg);spr.setTextDatum(TL_DATUM);
  char info[80];snprintf(info,sizeof(info),GalaxyLocale::ProgramText::LayoutLiveInfo,ui.stepLabel,volume,rssi,snr);
  GalaxyLocale::Font::draw(spr,info,5,76,&lgfx::fonts::Font0);
  // Real RSSI mapped to colored segments, not a synthetic waterfall.
  constexpr int meterX=5,meterY=87,segments=40;
  const int count=constrain(rssi*segments/75,0,segments);
  for(int n=0;n<segments;++n){const uint16_t c=n<26?0x07E0:n<34?0xFFE0:0xF800;
    spr.fillRect(meterX+n*5,meterY,4,5,n<count?c:0x2104);}
  char rate[48];
  if(liveWaterfall&&liveWaterfall->measuredRowsPerSec)snprintf(rate,sizeof(rate),GalaxyLocale::ProgramText::LayoutLiveRate,static_cast<unsigned>(liveWaterfall->measuredRowsPerSec));
  else snprintf(rate,sizeof(rate),"%s",GalaxyLocale::ProgramText::LayoutLiveAudio);
  spr.setTextDatum(TR_DATUM);spr.setTextColor(cyan,bg);GalaxyLocale::Font::draw(spr,rate,314,85,&lgfx::fonts::Font0);
  constexpr int x0=7,y0=104,width=306,height=64;
  spr.setFont(&lgfx::fonts::Font0);spr.setTextColor(white,bg);
  static const char* const marks[]={"0","500","1k","1.5k","2k Hz"};
  for(int i=0;i<5;++i){
    const int x=x0+(width-1)*i/4;
    spr.setTextDatum(i==0?TL_DATUM:i==4?TR_DATUM:TC_DATUM);
    spr.drawString(marks[i],x,95);spr.drawFastVLine(x,102,2,white);
  }
  spr.drawRect(x0-1,y0-1,width+2,height+2,blue);
  static uint16_t palette[256]{};static bool paletteReady=false;
  if(!paletteReady){for(unsigned i=0;i<256;++i)palette[i]=LiveWaterfall::color(static_cast<uint8_t>(i));paletteReady=true;}
  if(liveWaterfall&&liveWaterfall->count){
    // One bounded RGB565 row, one bulk image write per actual history row.
    // No per-pixel SPI transactions, extra framebuffer or fake signal data.
    // Native RGB565 typed pixels explicitly bypass the uint16_t overload's
    // default byte-swapping ambiguity (blue 0x001F otherwise becomes green).
    lgfx::rgb565_t pixels[width];
    for(int y=0;y<height;++y){
      const size_t age=static_cast<size_t>(y)*LiveWaterfall::kRows/height;
      const uint8_t* measured=liveWaterfall->newest(age);
      if(!measured){spr.drawFastHLine(x0,y0+y,width,palette[0]);continue;}
      for(int x=0;x<width;++x)pixels[x]=palette[measured[static_cast<size_t>(x)*LiveWaterfall::kBins/width]];
      spr.pushImage(x0,y0+y,width,1,pixels);
    }
  }else{
    spr.fillRect(x0,y0,width,height,LiveWaterfall::color(0));
    spr.setFont(&lgfx::fonts::Font2);spr.setTextDatum(MC_DATUM);spr.setTextColor(cyan,LiveWaterfall::color(0));
    GalaxyLocale::Font::drawFit(spr,GalaxyLocale::ProgramText::LayoutAudioWaiting,160,136,290,&lgfx::fonts::Font2);
  }
  spr.setTextDatum(TL_DATUM);
}
