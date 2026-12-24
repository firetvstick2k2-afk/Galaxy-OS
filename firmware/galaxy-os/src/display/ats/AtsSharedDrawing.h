void drawSaveIndicator(int x, int y)
{
  if(prefsAreWritten() || switchThemeEditor())
  {
    spr.fillRect(x+3, y+2, 3, 5, TH.save_icon);
    spr.fillTriangle(x+1, y+7, x+7, y+7, x+4, y+10, TH.save_icon);
    spr.drawLine(x, y+12, x, y+13, TH.save_icon);
    spr.drawLine(x, y+13, x+8, y+13, TH.save_icon);
    spr.drawLine(x+8, y+13, x+8, y+12, TH.save_icon);
  }
}

void drawWiFiIndicator(int x, int y)
{
  int8_t status = getWiFiStatus();

  if(status || switchThemeEditor())
  {
    uint16_t color = (status>0) ? TH.rf_icon_conn : TH.rf_icon;

    if(switchThemeEditor())
      color = millis()&0x2000? TH.rf_icon_conn : TH.rf_icon;

    spr.fillArc(x, 15+y, 14, 13, 240, 300, color);
    spr.fillArc(x, 15+y, 9, 8, 240, 300, color);
    spr.fillArc(x, 15+y, 4, 3, 240, 300, color);
  }
}

void drawBandAndMode(const char *band, const char *mode, int x, int y)
{
  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(0xFFFF);
  uint16_t band_width = spr.drawString(band, x, y);

  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(0xFFFF);
  spr.drawString(mode, x + band_width / 2 + 10, y);
}

void drawRadioText(int y, int ymax)
{
  const char *rt = getRadioText();

  spr.setTextColor(0x07E0);
  spr.setTextSize(1.0);

  if (rt && *rt)
  {
    spr.setTextDatum(TC_DATUM);
    spr.drawString(rt, 160, y, FONT_LARGE);
  }
  else if (const char* pty = getProgramInfo(); pty && *pty)
  {
    spr.setTextDatum(TC_DATUM);
    GalaxyLocale::Font::drawFit(spr,pty,160,y,304,FONT_LARGE);
  }
  else
  {
    spr.setTextDatum(TL_DATUM);

    char sigBuf[32];
    snprintf(sigBuf, sizeof(sigBuf), "S:%d | SNR:%d dB", rx.getCurrentRSSI(), rx.getCurrentSNR());
    spr.drawString(sigBuf, 90, y - 6, FONT_LARGE);
  }
}

void drawFrequency(uint32_t freq, int x, int y, int ux, int uy, uint8_t hl)
{
  static uint32_t lastFreq = 0;

  if (freq != lastFreq) {
    lastFreq = freq;
    lastTuneTime = millis();
  }

  uint16_t unitColor = ((millis() - lastTuneTime) < 800) ? 0xFFE0 : 0x07E0;

  struct Line { int x, y, w; };

  const Line hlDigitsFM[] =
  {
    { x - 30 - 32 * 0 -  0, y + 28, 27 },
    { x - 30 - 32 * 0 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 1 -  0, y + 28, 27 },
    { x - 30 - 32 * 1 - 22, y + 28, 27 + 22 },
    { x - 30 - 32 * 2 - 12, y + 28, 27 },
    { x - 30 - 32 * 2 - 28, y + 28, 27 + 16 },
    { x - 30 - 32 * 3 - 12, y + 28, 27 },
    { x - 30 - 32 * 3 - 28, y + 28, 27 + 16 },
    { x - 30 - 32 * 4 +  4, y + 28, 11 },
  };

  const Line hlDigitsAMSSB[] =
  {
    { x + 12 + 14 * 2 -  0, y + 28, 12 },
    { x + 12 + 14 * 2 -  7, y + 28, 12 + 7 },
    { x + 12 + 14 * 1 -  0, y + 28, 12 },
    { x + 12 + 14 * 1 -  7, y + 28, 12 + 7 },
    { x + 12 + 14 * 0 -  0, y + 28, 12 },
    { x + 12 + 14 * 0 - 11, y + 28, 12 + 11 },
    { x - 30 - 32 * 0 -  0, y + 28, 27 },
    { x - 30 - 32 * 0 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 1 -  0, y + 28, 27 },
    { x - 30 - 32 * 1 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 2 -  0, y + 28, 27 },
    { x - 30 - 32 * 2 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 3 -  0, y + 28, 27 },
    { x - 30 - 32 * 3 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 4 -  0, y + 28, 27 },
  };

  bool selectOn = hl & 0x80;
  const struct Line *li;
  hl &= 0x7F;

  spr.setTextDatum(MR_DATUM);
  spr.setTextColor(TH.freq_text);

  if(currentMode==FM)
  {
    li = hl<countOf(hlDigitsFM)? &hlDigitsFM[hl] : 0;
    spr.drawFloat(freq/100.00, 2, x, y, FONT_DIGITS);
    spr.setTextDatum(ML_DATUM);
    spr.setTextColor(unitColor);
    spr.drawString("MHz", ux, uy + 10, &lgfx::fonts::FreeSansBold9pt7b);
  }
  else
  {
    li = hl<countOf(hlDigitsAMSSB)? &hlDigitsAMSSB[hl] : 0;

    if(isSSB())
    {
      char text[32];
      freq = freq * 1000 + currentBFO;
      sprintf(text, "%3.3lu", freq / 1000);
      spr.drawString(text, x, y, FONT_DIGITS);
      spr.setTextDatum(ML_DATUM);
      sprintf(text, ".%3.3lu", freq % 1000);
      spr.drawString(text, 4+x, 17+y, FONT_LARGE);
    }

else
{
  // AM: Ganzzahl ohne künstliche Nachkommastellen
  spr.drawNumber(freq, x, y, FONT_DIGITS);
}

    spr.setTextColor(unitColor);
    spr.setTextDatum(ML_DATUM);
    spr.drawString("kHz", ux, uy + 10, &lgfx::fonts::FreeSansBold9pt7b);
  }

  if(li)
  {
    if(selectOn)
    {
      spr.fillRoundRect(li->x + 1, li->y - 1, li->w - 2, 3, 1, TH.freq_hl_sel);
      spr.fillTriangle(li->x, li->y, li->x + 2, li->y - 2, li->x + 2, li->y - 2, TH.freq_hl_sel);
      spr.fillTriangle(li->x + li->w - 1, li->y, li->x + li->w - 3, li->y - 2, li->x + li->w - 3, li->y + 2, TH.freq_hl_sel);
    }
    else
    {
      spr.fillRoundRect(li->x, li->y - 1, li->w, 3, 1, TH.freq_hl);
    }
  }
}

void drawScale(uint32_t freq)
{
  spr.fillCircle(160, 140, 5, 0xF800);
  spr.drawFastVLine(160, 145, 24, 0xF800);
  spr.drawFastVLine(161, 145, 24, 0xF800);
  spr.drawFastHLine(0, 148, 320, TH.scale_line);
  spr.drawFastHLine(0, 169, 320, TH.scale_line);

  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TH.scale_text);

  int16_t slack = 3;
  int16_t offset = ((freq % 10) / 10.0 + slack) * 8;
  freq = freq / 10 - 20 - slack;

  const Band *band = getCurrentBand();
  uint32_t minFreq = band->minimumFreq / 10;
  uint32_t maxFreq = band->maximumFreq / 10;

  for(int i=0 ; i<(slack + 41 + slack) ; i++, freq++)
  {
    int16_t x = i * 8 - offset;
    if(freq >= minFreq && freq <= maxFreq)
    {
      uint16_t lineColor = (i==20) && (!offset || (!(freq%5) && offset==1))?
        0xF800 : TH.scale_line;

      if((freq % 10) == 0)
      {
        spr.drawFastVLine(x, 149, 20, lineColor);
        spr.drawFastVLine(x + 1, 149, 20, lineColor);

        if(currentMode == FM)
          spr.drawFloat(freq / 10.0, 1, x, 140, FONT_SMALL);
        else if(freq >= 100)
          spr.drawFloat(freq / 100.0, 3, x, 140, FONT_SMALL);
        else
          spr.drawNumber(freq * 10, x, 140, FONT_SMALL);
      }
      else if((freq % 5) == 0 && (freq % 10) != 0)
      {
        spr.drawFastVLine(x, 157, 12, lineColor);
      }
      else
      {
        spr.drawFastVLine(x, 162, 7, lineColor);
      }
    }
  }
}

void drawSMeter(int strength, int x, int y)
{
  static int peakBar = 0;
  static uint32_t lastPeakTime = 0;
  static uint32_t lastDecayTime = 0;

  uint32_t now = millis();

  if (strength >= peakBar) {
    peakBar = strength;
    lastPeakTime = now;
    lastDecayTime = now;
  }
  else if (now - lastPeakTime > 1200) {
    if (now - lastDecayTime > 150) {
      if (peakBar > 0) peakBar--;
      lastDecayTime = now;
    }
  }

  spr.drawTriangle(x + 1, y + 1, x + 11, y + 1, x + 6, y + 6, 0xFCA0);
  spr.drawLine(x + 6, y + 1, x + 6, y + 14, 0xFCA0);

  for(int i = 0; i < 17; i++)
  {
    int barX = 15 + x + (i * 4);

    if (i == peakBar && peakBar > 0)
    {
      spr.fillRect(barX, 2 + y, 2, 12, 0xF800);
    }
    else if (i < 10 && i < strength)
    {
      spr.fillRect(barX, 2 + y, 2, 12, 0xFCA0);
    }
    else if (i < strength)
    {
      spr.fillRect(barX, 2 + y, 2, 12, TH.smeter_bar_plus);
    }
    else
    {
      spr.fillRect(barX, 2 + y, 2, 12, TH.smeter_bar_empty);
    }
  }
}

void drawCompactSMeter(int strength, int x, int y)
{
  int smeterX = x;
  int smeterY = y;

  spr.drawRoundRect(smeterX, smeterY, 96, 22, 2, 0xFFFF);

  spr.fillTriangle(smeterX + 6, smeterY + 11, smeterX + 12, smeterY + 6, smeterX + 12, smeterY + 16, 0xFFFF);
  spr.fillTriangle(smeterX + 90, smeterY + 11, smeterX + 84, smeterY + 6, smeterX + 84, smeterY + 16, 0xFFFF);

  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(0xFFFF);
  char sigText[16];
  sprintf(sigText, "SIG %02d/%02d", rx.getCurrentRSSI(), rx.getCurrentSNR());
  spr.drawString(sigText, smeterX + 48, smeterY + 3, FONT_SMALL);

  int bars = map(strength, 0, 60, 0, 10);
  bars = constrain(bars, 0, 10);
  for (int i = 0; i < 10; i++) {
    uint16_t color = (i < bars) ? 0x07E0 : TH.smeter_bar_empty;
    spr.fillRect(smeterX + 16 + (i * 6), smeterY + 14, 4, 6, color);
  }
}

void drawStereoIndicator(int x, int y, bool stereo)
{
  if(stereo)
  {
    spr.fillRect(15 + x, 7 + y, 4 * 17 - 2, 2, TH.bg);
  }
}

void drawStationName(const char *name, int x, int y)
{
  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(TH.rds_text);
  spr.drawString(name, x, y, FONT_LARGE);
}

void drawLongStationName(const char *name, int x, int y)
{
  int width = spr.textWidth(name, FONT_SMALL);
  spr.setTextColor(TH.rds_text);

  if((x + width) >= 320)
  {
    spr.setTextDatum(TL_DATUM);
    spr.drawString(name, x, y, FONT_SMALL);
  }
  else if(width <= 60)
  {
    spr.setTextDatum(TC_DATUM);
    spr.drawString(name, x + (320 - x) / 3, y, FONT_SMALL);
  }
  else
  {
    spr.setTextDatum(TC_DATUM);
    spr.drawString(name, x + (320 - x + width) / 4, y, FONT_SMALL);
  }
}

float batteryMonitor()
{
  int i, j;

  // Read ADC multiple times
  for(i=j=0 ; i<BATT_ADC_READS ; i++) j += analogRead(VBAT_MON);

  // Calculate average voltage with correction factor
  batteryVolts = ((float)j / BATT_ADC_READS) * BATT_ADC_FACTOR / 1000;

  // State machine
  // SOC (%)      batteryState
  //  0 to 25           0
  // 25 to 50           1
  // 50 to 75           2
  // 75 to 100          3
  switch(batteryState)
  {
    case 0:
      if      (batteryVolts > (BATT_SOC_LEVEL1 + BATT_SOC_HYST_2)) batteryState = 1;   // State 0 > 1
      break;
    case 1:
      if      (batteryVolts > (BATT_SOC_LEVEL2 + BATT_SOC_HYST_2)) batteryState = 2;   // State 1 > 2
      else if (batteryVolts < (BATT_SOC_LEVEL1 - BATT_SOC_HYST_2)) batteryState = 0;   // State 1 > 0
      break;
    case 2:
      if      (batteryVolts > (BATT_SOC_LEVEL3 + BATT_SOC_HYST_2)) batteryState = 3;   // State 2 > 3
      else if (batteryVolts < (BATT_SOC_LEVEL2 - BATT_SOC_HYST_2)) batteryState = 1;   // State 2 > 1
      break;
    case 3:
      if      (batteryVolts < (BATT_SOC_LEVEL3 - BATT_SOC_HYST_2)) batteryState = 2;   // State 3 > 2
      break;
    default:
      if      (batteryState > 3) batteryState = 0;                                // State (Illegal) > 0
      break;
  }

  // Return current voltage
  return(batteryVolts);
}
bool drawBattery(int x, int y, bool showVoltage=true, bool refresh=true)
{
  if(sleepOn()) return false;

  // Measure battery voltage and status unless a high-rate visualization
  // explicitly reuses the most recent measurement.
  if(refresh||batteryState==255)batteryMonitor();

  // Set display information
  spr.drawRoundRect(x, y + 1, 28, 14, 3, TH.batt_border);
  spr.drawLine(x + 29, y + 5, x + 29, y + 10, TH.batt_border);
  spr.drawLine(x + 30, y + 6, x + 30, y + 9, TH.batt_border);

  spr.setTextDatum(TR_DATUM);
  spr.setTextColor(TH.batt_voltage);

  if(switchThemeEditor())
  {
    // Alternate between five battery states every 10 seconds
    batteryState = (millis() % 50000u) / 10000u;
    batteryVolts = batteryState >= 4 ? 4.5 : 4.0;
  }

  // The hardware has a load sharing circuit to allow simultaneous charge and power
  // With USB(5V) connected the voltage reading will be approx. VBUS - Diode Drop = 4.65V
  // If the average voltage is greater than 4.3V, show ligtning on the display
  if(batteryVolts > 4.3)
  {
    spr.fillRoundRect(x + 2, y + 3, 24, 10, 2, TH.batt_charge);
    spr.drawLine(x + 9 + 8, y + 1, x + 9 + 6, y + 1 + 5, TH.bg);
    spr.drawLine(x + 9 + 6, y + 1 + 5, x + 9 + 10, y + 1 + 5, TH.bg);
    spr.drawLine(x + 9 + 11, y + 1 + 6, x + 9 + 4, y + 1 + 13, TH.bg);
    spr.drawLine(x + 9 + 2, y + 1 + 13, x + 9 + 4, y + 1 + 8, TH.bg);
    spr.drawLine(x + 9 + 4, y + 1 + 8, x + 9 + 0, y + 1 + 8, TH.bg);
    spr.drawLine(x + 9 - 1, y + 1 + 7, x + 9 + 6, y + 1 + 0, TH.bg);
    spr.fillTriangle(x + 9 + 7, y + 1, x + 9 + 4, y + 1 + 6, x + 9, y + 1 + 7, TH.batt_icon);
    spr.fillTriangle(x + 9 + 5, y + 1 + 6, x + 9 + 10, y + 1 + 6, x + 9 + 3, y + 1 + 13, TH.batt_icon);
    spr.fillRect(x + 9 + 1, y + 1 + 6, 9, 2, TH.batt_icon);
    spr.drawPixel(x + 9 + 3, y + 1 + 12, TH.batt_icon);
    return false;
  }
  else
  {
    char voltage[8];
    uint16_t color;
    int level;

    // Text representation of the voltage
    sprintf(voltage, "%.02fV", batteryVolts);

    // Battery bar color and width
    switch(batteryState)
    {
      case 0:
        color = TH.batt_low;
        level = 6;
        break;
      case 1:
        color = TH.batt_full;
        level = 12;
        break;
      case 2:
        color = TH.batt_full;
        level = 18;
        break;
      case 3:
      default:
        color = TH.batt_full;
        level = 24;
        break;
    }

    spr.fillRoundRect(x + 2, y + 3, level, 10, 2, color);
    if(showVoltage) spr.drawString(voltage, x - 3, y, FONT_SMALL);
    return showVoltage;
  }
}

int getStrength(int rssi)
{
  // Preview normal, strong-signal and empty bar colors together.
  if(switchThemeEditor()) return(13);

  if(currentMode!=FM)
  {
    // dBuV to S point conversion HF
    if (rssi <=  1) return  1; // S0
    if (rssi <=  2) return  2; // S1
    if (rssi <=  3) return  3; // S2
    if (rssi <=  4) return  4; // S3
    if (rssi <= 10) return  5; // S4
    if (rssi <= 16) return  6; // S5
    if (rssi <= 22) return  7; // S6
    if (rssi <= 28) return  8; // S7
    if (rssi <= 34) return  9; // S8
    if (rssi <= 44) return 10; // S9
    if (rssi <= 54) return 11; // S9 +10
    if (rssi <= 64) return 12; // S9 +20
    if (rssi <= 74) return 13; // S9 +30
    if (rssi <= 84) return 14; // S9 +40
    if (rssi <= 94) return 15; // S9 +50
    if (rssi <= 95) return 16; // S9 +60
    return                 17; //>S9 +60
  }
  else
  {
    // dBuV to S point conversion FM
    if (rssi <=  1) return  1; // S0
    if (rssi <=  2) return  7; // S6
    if (rssi <=  8) return  8; // S7
    if (rssi <= 14) return  9; // S8
    if (rssi <= 24) return 10; // S9
    if (rssi <= 34) return 11; // S9 +10
    if (rssi <= 44) return 12; // S9 +20
    if (rssi <= 54) return 13; // S9 +30
    if (rssi <= 64) return 14; // S9 +40
    if (rssi <= 74) return 15; // S9 +50
    if (rssi <= 76) return 16; // S9 +60
    return                 17; //>S9 +60
  }
}

static constexpr BandLabel bandLabels[] =
{
  {  472,   479,  "630m (CW)"     },
  {  500,   518,  "NAVTEX"        },
  {  525,  1705,  "MW Broadcast"  },
  { 1600,  1800,  "Top Band"      },
  { 2300,  2495,  "120m BC"       },
  { 3200,  3400,  "90m BC"        },
  { 3500,  3800,  "80m (Amateur)" },
  { 3700,  3800,  "80m (SSB)"     },
  { 3900,  4000,  "75m BC"        },
  { 4720,  4750,  "60m (Amateur)" },
  { 4750,  4995,  "60m BC"        },
  { 5900,  6200,  "49m BC"        },
  { 7000,  7040,  "40m (CW)"      },
  { 7040,  7100,  "40m (DIGI)"    },
  { 7100,  7200,  "40m (SSB)"     },
  { 7200,  7600,  "41m BC"        },
  { 9400,  9900,  "31m BC"        },
  {10100, 10140,  "30m (CW)"      },
  {10136, 10140,  "30m (FT8)"     },
  {10140, 10150,  "30m (DIGI)"    },
  {11600, 12100,  "25m BC"        },
  {14000, 14070,  "20m (CW)"      },
  {14070, 14100,  "20m (DIGI/FT8)"},
  {14100, 14350,  "20m (SSB)"     },
  {15100, 15800,  "19m BC"        },
  {18068, 18110,  "17m (CW)"      },
  {18100, 18110,  "17m (FT8)"     },
  {18110, 18168,  "17m (SSB)"     },
  {17480, 17900,  "16m BC"        },
  {21000, 21070,  "15m (CW)"      },
  {21070, 21100,  "15m (DIGI/FT8)"},
  {21100, 21450,  "15m (SSB)"     },
  {21450, 21850,  "13m BC"        },
  {24890, 24915,  "12m (CW)"      },
  {24915, 24925,  "12m (FT8)"     },
  {24925, 24990,  "12m (SSB)"     },
  {26960, 27410,  "11m (CB)"      },
  {25670, 26100,  "11m BC"        },
  {28000, 28120,  "10m (CW)"      },
  {28120, 28190,  "10m (DIGI/FT8)"},
  {28200, 29700,  "10m (SSB/FM)"  },
  {26100, 26500,  "11m BC"        },
  {29600, 30000,  "9m BC"         }
};


const char *getBandLabelForFrequency(uint16_t freq)
{
  const BandLabel *match = nullptr;
  uint16_t bestWidth = UINT16_MAX;
  for(size_t i = 0; i < countOf(bandLabels); ++i)
  {
    const BandLabel &candidate = bandLabels[i];
    if(freq < candidate.freq_start || freq > candidate.freq_end) continue;
    const uint16_t width = candidate.freq_end - candidate.freq_start;
    if(!match || width <= bestWidth)
    {
      match = &candidate;
      bestWidth = width;
    }
  }
  return match ? match->name : nullptr;
}


inline static const Phys1csFont *const faces[] = {&physSmall, &physBody, &physLarge, &physDigits, &physCompact, &physVolume};

int phys1csTextWidth(const char *text, Phys1csTypeface face)
{
  const lgfx::IFont* base=face==PHYS_SMALL
    ? static_cast<const lgfx::IFont*>(&lgfx::fonts::Font0)
    : static_cast<const lgfx::IFont*>(&lgfx::fonts::Font2);
  const auto* native=GalaxyLocale::Font::forText(base,text);
  if(native!=base)return spr.textWidth(text,native);
  const Phys1csFont &font = *faces[face];
  int width = 0;
  for(; *text; text++)
  {
    uint8_t code = (uint8_t)*text;
    if(code < font.first || code >= font.first + font.count) code = '?';
    if(code >= font.first && code < font.first + font.count)
      width += font.glyphs[code - font.first].advance;
  }
  return width;
}

void phys1csText(const char *text, int x, int y, Phys1csTypeface face,
                 uint16_t foreground, uint16_t background, int align=-1)
{
  // Only non-ASCII UI/metadata takes the compact locale glyph path.
  // Keep the original Phys1cs antialiased numeric glyphs and all digit geometry.
  const lgfx::IFont* base=face==PHYS_SMALL
    ? static_cast<const lgfx::IFont*>(&lgfx::fonts::Font0)
    : static_cast<const lgfx::IFont*>(&lgfx::fonts::Font2);
  const auto* native=GalaxyLocale::Font::forText(base,text);
  if(native!=base){
    const int width=spr.textWidth(text,native);
    x-=align==0?width/2:align>0?width:0;
    spr.setTextDatum(TL_DATUM);
    spr.setTextColor(foreground,background);
    spr.drawString(text,x,y,native);
    return;
  }
  const Phys1csFont &font = *faces[face];
  int width = phys1csTextWidth(text, face);
  x -= align == 0 ? width / 2 : align > 0 ? width : 0;

  // A 32-byte stack palette avoids per-pixel color conversion and heap use.
  uint16_t colors[16];
  for(int alpha = 0; alpha < 16; alpha++)
  {
    int red = (((foreground >> 11) * alpha) + ((background >> 11) * (15 - alpha)) + 7) / 15;
    int green = ((((foreground >> 5) & 63) * alpha) + (((background >> 5) & 63) * (15 - alpha)) + 7) / 15;
    int blue = (((foreground & 31) * alpha) + ((background & 31) * (15 - alpha)) + 7) / 15;
    colors[alpha] = (red << 11) | (green << 5) | blue;
  }

  for(; *text; text++)
  {
    uint8_t code = (uint8_t)*text;
    if(code < font.first || code >= font.first + font.count) code = '?';
    if(code < font.first || code >= font.first + font.count) continue;
    const Phys1csGlyph &glyph = font.glyphs[code - font.first];
    const uint8_t *data = font.data + glyph.offset;
    for(int row = 0; row < font.height; row++)
    {
      int run = 0;
      int previous = 0;
      for(int column = 0; column <= glyph.width; column++)
      {
        int alpha = 0;
        if(column < glyph.width)
        {
          int pixel = row * glyph.width + column;
          alpha = (data[pixel / 2] >> (pixel % 2 ? 0 : 4)) & 15;
        }
        if(alpha != previous)
        {
          if(previous) spr.drawFastHLine(x + run, y + row, column - run, colors[previous]);
          run = column;
          previous = alpha;
        }
      }
    }
    x += glyph.advance;
  }
}
