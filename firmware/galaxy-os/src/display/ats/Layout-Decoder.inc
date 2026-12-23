// Presentation adapted from ATS MiniDev f018c518; see included MIT license.
void drawLayoutDecoder()
{
  // Icons oben rechts (Akku, WiFi, BLE, Save)
  drawSaveIndicator(SAVE_OFFSET_X, SAVE_OFFSET_Y);
  drawBleIndicator(BLE_OFFSET_X, BLE_OFFSET_Y);
  bool has_voltage = drawBattery(BATT_OFFSET_X, BATT_OFFSET_Y);
  drawWiFiIndicator(
    has_voltage ? WIFI_OFFSET_X : BATT_OFFSET_X - 13,
    WIFI_OFFSET_Y
  );

  // 1. Band und Modus (mittig oben)
  spr.setFont(&lgfx::fonts::Orbitron_Light_24);
  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(0xFFFF);

  char bandModeBuf[32];
  snprintf(
    bandModeBuf,
    sizeof(bandModeBuf),
    "%s %s",
    getCurrentBand()->bandName,
    bandModeDesc[currentMode]
  );

  spr.drawString(bandModeBuf, 145, 8);

  if(switchThemeEditor())
  {
    spr.setTextDatum(TR_DATUM);
    spr.setTextColor(TH.text_warn);
    spr.setFont(&lgfx::fonts::FreeSans9pt7b);
    spr.drawString(TH.name, 319, BATT_OFFSET_Y + 17);
  }

  // 2. Frequenz & Einheit
  drawFrequency(
    currentFrequency,
    FREQ_OFFSET_X - 15, FREQ_OFFSET_Y,
    FUNIT_OFFSET_X - 15, FUNIT_OFFSET_Y,
    currentCmd == CMD_FREQ
      ? getFreqInputPos() + (pushAndRotate ? 0x80 : 0)
      : 100
  );

  // 3. Stereo / Mono ohne Kasten
  if(currentMode == FM)
  {
    bool isStereo =
      (fmStereoIdx != FM_STEREO_MONO) && rx.getCurrentPilot();

    spr.setTextDatum(TL_DATUM);
    spr.setTextColor(isStereo ? 0x07E0 : 0xF800);
    spr.setFont(&lgfx::fonts::FreeSans9pt7b);

    spr.drawString(
      isStereo ? "STEREO" : "MONO",
      240,
      62
    );
  }

  // 4. Sendername (Position unverändert bei Y = 90)
  const char *stationName = getStationName();

  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(0x07E0);

  if(*stationName == 0xFF)
  {
    drawLongStationName(stationName + 1, 145, 90);
  }
  else if(*stationName)
  {
    drawStationName(stationName, 145, 90);
  }
  else if(getCurrentBand()->bandType != FM_BAND_TYPE)
  {
    const char *bandLabel = getBandLabelForFrequency(isSSB() ? currentFrequency + currentBFO / 1000 : currentFrequency);
    if(bandLabel)
    {
      spr.setTextDatum(TC_DATUM);
      spr.setTextColor(0x07E0);
      spr.drawString(bandLabel, 145, 90, FONT_SMALL);
    }
  }

  // Menü / Sidebar bei Tastendruck
  if(currentCmd != CMD_NONE &&
     currentCmd != CMD_SCAN &&
     currentCmd != CMD_FREQ)
  {
    drawSideBar(currentCmd, MENU_OFFSET_X, MENU_OFFSET_Y, MENU_DELTA_X);
  }

  // 5. Unten: Der Wasserfall
  int wfX = 20;
  int wfY = 132;
  int wfW = 280;
  int wfH = 26;

  spr.drawRect(wfX, wfY, wfW, wfH, 0xFFFF);

  // Weiße Trennlinie am inneren oberen Rand
  spr.drawFastHLine(
    wfX + 1,
    wfY + 1,
    wfW - 2,
    0xFFFF
  );

  int wfInnerW = wfW - 2;
  int wfInnerH = wfH - 3;

  // Same rolling RSSI visual as the reference; a tiny row-width history
  // avoids a second framebuffer allocation and works for both canvases.
  static uint8_t widths[23]={};
  for(int row=22;row>0;--row) widths[row]=widths[row-1];
  widths[0]=static_cast<uint8_t>(constrain(map(constrain(rx.getCurrentRSSI(),0,currentMode==FM?35:45),0,currentMode==FM?35:45,4,55)+static_cast<int>(millis()%5)-2,4L,55L));
  const int center=wfX+1+wfInnerW/2;
  for(int row=0; row<wfInnerH && row<23; ++row) {
    const int yy=wfY+2+row;
    spr.drawFastHLine(wfX+1,yy,wfInnerW,0x001F);
    if(!widths[row]) continue;
    const int core=widths[row],yellow=max(2,core/3);
    spr.drawFastHLine(center-core/2,yy,core,0x07E0);
    spr.drawFastHLine(center-core/2-yellow,yy,yellow,0xFFE0);
    spr.drawFastHLine(center+core/2,yy,yellow,0xFFE0);
    spr.drawFastHLine(center-core/2-yellow-3,yy,3,0xF800);
    spr.drawFastHLine(center+core/2+yellow,yy,3,0xF800);
  }

  // 6. Statusanzeige
  // Kein zusätzlicher RDS-Text unter dem Wasserfall
  if(currentCmd == CMD_SCAN)
  {
    drawScanGraphs(
      isSSB()
        ? (currentFrequency + currentBFO / 1000)
        : currentFrequency
    );
  }
  else
  {
    drawStatus(STATUS_OFFSET_X, STATUS_OFFSET_Y);
  }
}
