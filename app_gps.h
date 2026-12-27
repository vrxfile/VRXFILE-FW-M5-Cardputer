#ifndef APP_GPS_H
#define APP_GPS_H

// ============================================================================
// GPS / BDS MODULE (SCREEN_GPS) - M5Stack GPS/BDS Unit v1.1 (AT6668)
// Connected to M5Stack Cardputer side Grove HY2.0-4P port (G1 / G2):
//   - Fixed UART settings: G1 = RXD (GPIO1), G2 = TXD (GPIO2), 115200 bps, 8N1
//   - Zero external library dependencies (self-contained NMEA-0183 parser)
//   - Arbitrates shared Grove G1/G2 pins with I2C (WS1850S RFID 2 Unit)
// ============================================================================

// Fixed Grove UART pin & baud configuration for AT6668 GPS/BDS Unit
#define GPS_FIXED_BAUD          115200UL
#define GPS_FIXED_RX_PIN        1         // G1 - RXD
#define GPS_FIXED_TX_PIN        2         // G2 - TXD
#define GPS_DEFAULT_BAUD        GPS_FIXED_BAUD
#define GPS_DEFAULT_RX_PIN      GPS_FIXED_RX_PIN
#define GPS_DEFAULT_TX_PIN      GPS_FIXED_TX_PIN

// Reset cached GNSS satellite and NMEA diagnostic state
void resetGpsDiagnosticState() {
  gpsSatCount       = 0;
  gpsFixPrnCount    = 0;
  gpsNmeaPos        = 0;
  gpsNmeaLine[0]    = '\0';
  gps.reset();
}

// Configure Grove G1/G2 UART for AT6668 GPS/BDS Unit with bus arbitration
void applyGpsUartState() {
  currentGpsBaud = GPS_FIXED_BAUD;
  gpsRxPin       = GPS_FIXED_RX_PIN;
  gpsTxPin       = GPS_FIXED_TX_PIN;
  if (settingPowerGps) {
    // Never steal Grove G1/G2 while WS1850S RFID or Grove I2C diagnostics owns the bus
    if (groveBusOwner == GROVE_BUS_I2C) {
      return;
    }
    cardputerAcquireGroveForGpsUart();
  } else {
    if (groveBusOwner == GROVE_BUS_GPS_UART || gpsUartActive) {
      cardputerReleaseGroveBus();
    }
    resetGpsDiagnosticState();
  }
}

// 4-page toggle button in top-right corner of GPS screen (1/4 .. 4/4)
void drawTopRightGpsPageIcon() {
  uint16_t col = COLOR_ACCENT;
  const char* lbl = "1/4";
  if (gpsPage == 1) {
    col = COLOR_GREEN;
    lbl = "2/4";
  } else if (gpsPage == 2) {
    col = COLOR_WARN;
    lbl = "3/4";
  } else if (gpsPage == 3) {
    col = 0x07FF; // Cyan for AT6668 Info & Grove Port Config
    lbl = "4/4";
  }

  canvas.fillRoundRect(204, 2, 32, 24, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(204, 2, 32, 24, 6, col);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(col, COLOR_HEX_FILL);
  canvas.drawString(lbl, 220, 14);
}

// Satellite color by GNSS constellation (GPS, GLONASS, Galileo, BeiDou)
static uint16_t getGpsSystemColor(char sys) {
  if (sys == 'G') return COLOR_GREEN;
  if (sys == 'R') return COLOR_ACCENT;
  if (sys == 'E') return COLOR_WARN;
  return 0xF81F; // BeiDou (BDS) / QZSS
}

// Signal quality bar color by SNR value (dB-Hz)
static uint16_t getGpsSnrColor(uint8_t snr) {
  if (snr >= 35) return COLOR_GREEN;
  if (snr >= 25) return COLOR_ACCENT;
  if (snr >= 15) return COLOR_WARN;
  if (snr > 0)   return COLOR_RED;
  return COLOR_HEX_BORDER;
}

// Prune stale satellites (not received in NMEA GSV for over GPS_SAT_STALE_MS)
static void pruneStaleGpsSats() {
  uint32_t now = millis();
  uint8_t dst = 0;
  for (uint8_t i = 0; i < gpsSatCount; i++) {
    if ((uint32_t)(now - gpsSats[i].lastSeenMs) <= GPS_SAT_STALE_MS) {
      if (dst != i) gpsSats[dst] = gpsSats[i];
      dst++;
    }
  }
  gpsSatCount = dst;
}

// GPS page 2: polar satellite skyplot (N/E/S/W, elevation 0/30/60/90 deg)
void drawGpsSkyplotScreen() {
  pruneStaleGpsSats();

  const int16_t cx = 120;
  const int16_t cy = 128;
  const int16_t rOuter = 78;
  const int16_t r60    = 52; // 30 deg elevation
  const int16_t r30    = 26; // 60 deg elevation

  canvas.fillCircle(cx, cy, rOuter, COLOR_TOPBAR);
  canvas.drawCircle(cx, cy, rOuter, COLOR_ACCENT);
  canvas.drawCircle(cx, cy, r60, COLOR_HEX_BORDER);
  canvas.drawCircle(cx, cy, r30, COLOR_HEX_BORDER);

  canvas.drawFastVLine(cx, cy - rOuter, rOuter * 2 + 1, COLOR_HEX_BORDER);
  canvas.drawFastHLine(cx - rOuter, cy, rOuter * 2 + 1, COLOR_HEX_BORDER);

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_WARN, COLOR_BG);
  canvas.drawString("N", cx, 39);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("S", cx, 215);
  canvas.drawString("W", 30, cy);
  canvas.drawString("E", 210, cy);

  uint8_t fixCount = 0;
  for (uint8_t i = 0; i < gpsSatCount; i++) {
    const GpsSatelliteInfo &s = gpsSats[i];
    if (s.usedInFix) fixCount++;
    int8_t elev = s.elevation;
    if (elev < 0) elev = 0;
    if (elev > 90) elev = 90;
    float radius = ((90.0f - (float)elev) / 90.0f) * (float)(rOuter - 6);
    float rad = (float)s.azimuth * DEG_TO_RAD;
    int16_t sx = cx + (int16_t)lroundf(radius * sinf(rad));
    int16_t sy = cy - (int16_t)lroundf(radius * cosf(rad));

    uint16_t col = getGpsSystemColor(s.system);
    char prnBuf[6];
    snprintf(prnBuf, sizeof(prnBuf), "%u", (unsigned)s.prn);
    if (s.snr > 0) {
      canvas.fillCircle(sx, sy, 8, col);
      if (s.usedInFix) {
        canvas.drawCircle(sx, sy, 9, COLOR_TEXT);
      }
      canvas.setTextDatum(middle_center);
      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(COLOR_BG, col);
      canvas.drawString(prnBuf, sx, sy);
    } else {
      canvas.fillCircle(sx, sy, 7, COLOR_BG);
      canvas.drawCircle(sx, sy, 7, col);
      canvas.setTextDatum(middle_center);
      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(col, COLOR_BG);
      canvas.drawString(prnBuf, sx, sy);
    }
  }

  if (gpsSatCount == 0) {
    canvas.setTextDatum(middle_center);
    canvas.setFont(&fonts::Font0);
    bool noUart = (gps.charsProcessed() == 0) || (millis() - lastGpsByteMs > 5000UL);
    canvas.setTextColor(noUart ? COLOR_RED : COLOR_WARN, COLOR_TOPBAR);
    canvas.drawString(noUart ? "No AT6668 UART" : "Searching sats...", cx, cy);
  }

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  char statBuf[28];
  snprintf(statBuf, sizeof(statBuf), "View:%u Fix:%u", (unsigned)gpsSatCount, (unsigned)fixCount);
  canvas.drawString(statBuf, 8, 231);

  canvas.setTextDatum(middle_right);
  canvas.setTextColor(COLOR_GREEN, COLOR_BG);
  canvas.drawString("G", 174, 231);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  canvas.drawString("R", 192, 231);
  canvas.setTextColor(COLOR_WARN, COLOR_BG);
  canvas.drawString("E", 210, 231);
  canvas.setTextColor(0xF81F, COLOR_BG);
  canvas.drawString("B", 228, 231);
}

// GPS page 3: satellite signal quality bar chart (SNR in dB-Hz)
void drawGpsSnrChartScreen() {
  pruneStaleGpsSats();

  uint8_t order[GPS_MAX_SATS];
  for (uint8_t i = 0; i < gpsSatCount; i++) order[i] = i;
  for (uint8_t i = 0; i < gpsSatCount; i++) {
    for (uint8_t j = (uint8_t)(i + 1); j < gpsSatCount; j++) {
      if (gpsSats[order[j]].snr > gpsSats[order[i]].snr) {
        uint8_t tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
      }
    }
  }

  uint8_t trackedCount = 0;
  uint16_t snrSum = 0;
  for (uint8_t i = 0; i < gpsSatCount; i++) {
    if (gpsSats[i].snr > 0) {
      snrSum += gpsSats[i].snr;
      trackedCount++;
    }
  }
  uint8_t avgSnr = (trackedCount > 0) ? (uint8_t)(snrSum / trackedCount) : 0;

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  canvas.drawString("GNSS SNR (dB-Hz)", 8, 36);

  char avgBuf[24];
  snprintf(avgBuf, sizeof(avgBuf), "Avg:%u Trk:%u/%u",
           (unsigned)avgSnr, (unsigned)trackedCount, (unsigned)gpsSatCount);
  canvas.setTextDatum(middle_right);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString(avgBuf, 234, 36);

  const int16_t gx = 24;
  const int16_t gy = 46;
  const int16_t gw = 210;
  const int16_t gh = 148;
  canvas.fillRoundRect(gx, gy, gw, gh, 5, COLOR_TOPBAR);
  canvas.drawRoundRect(gx, gy, gw, gh, 5, COLOR_HEX_BORDER);

  const int16_t plotTop = gy + 12;
  const int16_t plotBot = gy + gh - 6;
  const int16_t plotH   = plotBot - plotTop;

  const uint8_t ticks[4] = {0, 20, 40, 60};
  canvas.setTextDatum(middle_right);
  for (uint8_t t = 0; t < 4; t++) {
    int16_t ty = plotBot - (int16_t)(((int32_t)ticks[t] * plotH) / 60);
    if (t > 0) {
      for (int16_t dx = gx + 3; dx < gx + gw - 3; dx += 4) {
        canvas.drawPixel(dx, ty, COLOR_HEX_BORDER);
      }
    }
    char tb[6];
    snprintf(tb, sizeof(tb), "%u", (unsigned)ticks[t]);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    canvas.drawString(tb, gx - 3, ty);
  }

  uint8_t showCount = (gpsSatCount < 12) ? gpsSatCount : 12;
  if (showCount == 0) {
    canvas.setTextDatum(middle_center);
    bool noUart = (gps.charsProcessed() == 0) || (millis() - lastGpsByteMs > 5000UL);
    canvas.setTextColor(noUart ? COLOR_RED : COLOR_WARN, COLOR_TOPBAR);
    canvas.drawString(noUart ? "No AT6668 UART" : "Waiting GSV data...", gx + gw / 2, gy + gh / 2);
  } else {
    const int16_t slotW = (gw - 8) / 12;
    const int16_t barW  = 11;
    for (uint8_t i = 0; i < showCount; i++) {
      const GpsSatelliteInfo &s = gpsSats[order[i]];
      uint8_t snrClamped = (s.snr > 60) ? 60 : s.snr;
      int16_t bh = (int16_t)(((int32_t)snrClamped * plotH) / 60);
      int16_t bx = gx + 5 + i * slotW + 2;
      int16_t by = plotBot - bh;
      uint16_t col = getGpsSnrColor(s.snr);

      if (bh > 0) {
        canvas.fillRect(bx, by, barW, bh, col);
        if (s.usedInFix) {
          canvas.drawFastHLine(bx, by, barW, COLOR_TEXT);
        }
      } else {
        canvas.drawRect(bx, plotBot - 3, barW, 3, COLOR_HEX_BORDER);
      }

      if (s.snr > 0) {
        char sv[6];
        snprintf(sv, sizeof(sv), "%u", (unsigned)s.snr);
        canvas.setTextDatum(bottom_center);
        canvas.setTextColor(COLOR_TEXT, COLOR_TOPBAR);
        canvas.drawString(sv, bx + barW / 2, (by > gy + 11) ? (by - 1) : (gy + 11));
      }

      char sysBuf[2] = {s.system, '\0'};
      char prnBuf[5];
      snprintf(prnBuf, sizeof(prnBuf), "%02u", (unsigned)(s.prn % 100));
      canvas.setTextDatum(top_center);
      canvas.setTextColor(getGpsSystemColor(s.system), COLOR_BG);
      canvas.drawString(sysBuf, bx + barW / 2, gy + gh + 3);
      canvas.setTextColor(s.usedInFix ? COLOR_TEXT : COLOR_SUBTEXT, COLOR_BG);
      canvas.drawString(prnBuf, bx + barW / 2, gy + gh + 12);
    }
  }

  canvas.setTextDatum(middle_left);
  canvas.fillRect(10, 227, 6, 6, COLOR_RED);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("<15", 19, 230);

  canvas.fillRect(54, 227, 6, 6, COLOR_WARN);
  canvas.drawString("15-24", 63, 230);

  canvas.fillRect(112, 227, 6, 6, COLOR_ACCENT);
  canvas.drawString("25-34", 121, 230);

  canvas.fillRect(170, 227, 6, 6, COLOR_GREEN);
  canvas.drawString("35+ dB", 179, 230);
}

// GPS page 4: M5Stack GPS/BDS Unit v1.1 (AT6668) diagnostics & Grove G1/G2 port setup
void drawGpsUnitDiagScreen() {
  pruneStaleGpsSats();

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);
  canvas.setTextColor(0x07FF, COLOR_BG);
  canvas.drawString("AT6668 GPS/BDS UNIT", 8, 36);

  bool uartLive = (gps.charsProcessed() > 0) && (millis() - lastGpsByteMs <= 5000UL);
  canvas.setTextDatum(middle_right);
  canvas.setTextColor(!settingPowerGps ? COLOR_RED : (uartLive ? COLOR_GREEN : COLOR_WARN), COLOR_BG);
  canvas.drawString(!settingPowerGps ? "OFF" : (uartLive ? "UART LIVE" : "WAITING"), 234, 36);

  // Card 1: Fixed Grove HY2.0-4P Port & NMEA Stream stats
  canvas.fillRoundRect(6, 46, 228, 72, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(6, 46, 228, 72, 6, uartLive ? COLOR_GREEN : COLOR_ACCENT);

  char buf[48];
  canvas.setTextDatum(top_left);
  canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
  canvas.drawString("Grove Port.A: G1=RXD  G2=TXD", 12, 52);

  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
  canvas.drawString("UART: 115200 bps  8N1 (FIXED)", 12, 67);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
  snprintf(buf, sizeof(buf), "NMEA OK: %lu   Bytes: %lu",
           (unsigned long)gps.passedChecksum(), (unsigned long)gps.charsProcessed());
  canvas.drawString(buf, 12, 82);

  canvas.setTextColor(gps.txtInfo[0] ? COLOR_GREEN : COLOR_SUBTEXT, COLOR_HEX_FILL);
  snprintf(buf, sizeof(buf), "TXT: %.30s", gps.txtInfo[0] ? gps.txtInfo : "M5Stack GPS/BDS v1.1");
  canvas.drawString(buf, 12, 98);

  // Card 2: Fix Quality, DOP & Constellation counts (GPS/GLONASS/Galileo/BeiDou)
  uint8_t cntG = 0, cntR = 0, cntE = 0, cntB = 0;
  for (uint8_t i = 0; i < gpsSatCount; i++) {
    if (gpsSats[i].system == 'G') cntG++;
    else if (gpsSats[i].system == 'R') cntR++;
    else if (gpsSats[i].system == 'E') cntE++;
    else cntB++;
  }

  canvas.fillRoundRect(6, 124, 228, 62, 6, COLOR_HEX_FILL);
  uint16_t fixCol = (gps.fixMode >= 3) ? COLOR_GREEN : (gps.fixMode == 2 ? COLOR_WARN : COLOR_HEX_BORDER);
  canvas.drawRoundRect(6, 124, 228, 62, 6, fixCol);

  const char* fixStr = (gps.fixMode == 3) ? "3D FIX" : (gps.fixMode == 2 ? "2D FIX" : "NO FIX");
  canvas.setTextColor(fixCol == COLOR_HEX_BORDER ? COLOR_WARN : fixCol, COLOR_HEX_FILL);
  snprintf(buf, sizeof(buf), "Fix: %s (Q=%u)  Course: %.0f deg",
           fixStr, (unsigned)gps.fixQuality, gps.courseValid ? gps.courseDeg : 0.0);
  canvas.drawString(buf, 12, 130);

  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
  snprintf(buf, sizeof(buf), "PDOP:%.1f  HDOP:%.1f  VDOP:%.1f",
           gps.pdopVal, gps.hdopVal, gps.vdopVal);
  canvas.drawString(buf, 12, 146);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
  snprintf(buf, sizeof(buf), "Sats G:%u  R:%u  E:%u  BDS:%u",
           (unsigned)cntG, (unsigned)cntR, (unsigned)cntE, (unsigned)cntB);
  canvas.drawString(buf, 12, 163);

  // Bottom fixed-UART info bar
  canvas.fillRoundRect(6, 194, 228, 38, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(6, 194, 228, 38, 6, COLOR_ACCENT);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
  canvas.drawString("FIXED: G1=RXD G2=TXD 115200 8N1", 120, 207);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
  canvas.drawString("Tab / Arrows: Page 1-4  |  ESC: Exit", 120, 221);
}

// Draw GPS screen (4 pages: telemetry, skyplot, SNR chart, AT6668 diagnostics)
void drawGpsScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightGpsPageIcon();

  if (gpsPage == 1) {
    drawGpsSkyplotScreen();
    return;
  }
  if (gpsPage == 2) {
    drawGpsSnrChartScreen();
    return;
  }
  if (gpsPage == 3) {
    drawGpsUnitDiagScreen();
    return;
  }

  canvas.setTextDatum(top_center);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  canvas.drawString("GPS/BDS AT6668 (G1/G2)", 120, 32);

  canvas.setTextDatum(top_left);
  int16_t startY = 56;
  int16_t stepY  = 25;
  char lineBuf[44];

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("Lat:", 12, startY);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  if (gps.location.isValid()) {
    snprintf(lineBuf, sizeof(lineBuf), "%.6f", gps.location.lat());
  } else {
    snprintf(lineBuf, sizeof(lineBuf), "---.------");
  }
  canvas.drawString(lineBuf, 88, startY);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("Lon:", 12, startY + stepY);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  if (gps.location.isValid()) {
    snprintf(lineBuf, sizeof(lineBuf), "%.6f", gps.location.lng());
  } else {
    snprintf(lineBuf, sizeof(lineBuf), "---.------");
  }
  canvas.drawString(lineBuf, 88, startY + stepY);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("Alt:", 12, startY + stepY * 2);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  if (gps.altitude.isValid()) {
    snprintf(lineBuf, sizeof(lineBuf), "%.1f m", gps.altitude.meters());
  } else {
    snprintf(lineBuf, sizeof(lineBuf), "--- m");
  }
  canvas.drawString(lineBuf, 88, startY + stepY * 2);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("Speed:", 12, startY + stepY * 3);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  if (gps.speed.isValid()) {
    snprintf(lineBuf, sizeof(lineBuf), "%.1f km/h", gps.speed.kmph());
  } else {
    snprintf(lineBuf, sizeof(lineBuf), "0.0 km/h");
  }
  canvas.drawString(lineBuf, 88, startY + stepY * 3);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("Sat Time:", 12, startY + stepY * 4);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  if (gps.time.isValid()) {
    snprintf(lineBuf, sizeof(lineBuf), "%02u:%02u:%02u UTC",
             gps.time.hour(), gps.time.minute(), gps.time.second());
  } else {
    snprintf(lineBuf, sizeof(lineBuf), "--:--:-- UTC");
  }
  canvas.drawString(lineBuf, 88, startY + stepY * 4);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("Sats:", 12, startY + stepY * 5);
  uint32_t sats = gps.satellites.isValid() ? (uint32_t)gps.satellites.value() : 0UL;
  const char* fixTag = (gps.fixMode == 3) ? "3D" : (gps.fixMode == 2 ? "2D" : "--");
  canvas.setTextColor((sats > 0) ? COLOR_GREEN : COLOR_WARN, COLOR_BG);
  snprintf(lineBuf, sizeof(lineBuf), "%" PRIu32 " (%s)", sats, fixTag);
  canvas.drawString(lineBuf, 88, startY + stepY * 5);

  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString("Status:", 12, startY + stepY * 6);
  bool noUartData = (gps.charsProcessed() == 0) || (millis() - lastGpsByteMs > 5000UL);

  if (!settingPowerGps) {
    canvas.setTextColor(COLOR_RED, COLOR_BG);
    snprintf(lineBuf, sizeof(lineBuf), "GPS OFF");
  } else if (noUartData) {
    canvas.setTextColor(COLOR_RED, COLOR_BG);
    snprintf(lineBuf, sizeof(lineBuf), "No G%u/G%u UART", (unsigned)gpsRxPin, (unsigned)gpsTxPin);
  } else if (gps.hdop.isValid()) {
    canvas.setTextColor(COLOR_GREEN, COLOR_BG);
    snprintf(lineBuf, sizeof(lineBuf), "HDOP: %.2f", gps.hdop.hdop());
  } else {
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    snprintf(lineBuf, sizeof(lineBuf), "Searching...");
  }
  canvas.drawString(lineBuf, 88, startY + stepY * 6);
}

// Update or add satellite entry in gpsSats[] from NMEA $xxGSV
static void upsertGpsSatellite(char sys, uint8_t prn, int8_t elev, int16_t azim, uint8_t snr) {
  if (prn == 0) return;
  uint32_t now = millis();
  bool inFix = false;
  for (uint8_t k = 0; k < gpsFixPrnCount; k++) {
    if (gpsFixPrns[k] == prn) {
      inFix = true;
      break;
    }
  }

  for (uint8_t i = 0; i < gpsSatCount; i++) {
    if (gpsSats[i].prn == prn && gpsSats[i].system == sys) {
      gpsSats[i].elevation  = elev;
      gpsSats[i].azimuth    = azim;
      gpsSats[i].snr        = snr;
      gpsSats[i].usedInFix  = inFix;
      gpsSats[i].lastSeenMs = now;
      return;
    }
  }

  if (gpsSatCount < GPS_MAX_SATS) {
    gpsSats[gpsSatCount].prn        = prn;
    gpsSats[gpsSatCount].system     = sys;
    gpsSats[gpsSatCount].elevation  = elev;
    gpsSats[gpsSatCount].azimuth    = azim;
    gpsSats[gpsSatCount].snr        = snr;
    gpsSats[gpsSatCount].usedInFix  = inFix;
    gpsSats[gpsSatCount].lastSeenMs = now;
    gpsSatCount++;
  }
}

// Convert NMEA ddmm.mmmm / dddmm.mmmm coordinate to signed decimal degrees
static bool parseNmeaCoordDeg(const char* raw, const char* hemi, double &outDeg) {
  if (!raw || !raw[0] || !hemi || !hemi[0]) return false;
  double val = atof(raw);
  int degInt = (int)(val / 100.0);
  double mins = val - (double)degInt * 100.0;
  double res = (double)degInt + (mins / 60.0);
  if (hemi[0] == 'S' || hemi[0] == 'W') res = -res;
  outDeg = res;
  return true;
}

// Parse complete NMEA-0183 sentence ($xxGGA, $xxRMC, $xxGSA, $xxGSV, $xxTXT) with XOR checksum
static void parseGpsNmeaSentence(const char* line) {
  if (!line || line[0] != '$') return;
  const char* star = strchr(line, '*');
  if (!star || star[1] == '\0' || star[2] == '\0') return;

  uint8_t calcCs = 0;
  for (const char* p = line + 1; p < star; p++) {
    calcCs ^= (uint8_t)(*p);
  }
  char csStr[3] = {star[1], star[2], '\0'};
  uint8_t givenCs = (uint8_t)strtoul(csStr, NULL, 16);
  if (calcCs != givenCs) return;

  gps.passedCsCount++;

  char body[104];
  size_t bodyLen = (size_t)(star - (line + 1));
  if (bodyLen < 6 || bodyLen >= sizeof(body)) return;
  memcpy(body, line + 1, bodyLen);
  body[bodyLen] = '\0';

  char* fields[24];
  uint8_t fCount = 0;
  char* cur = body;
  while (fCount < 24) {
    fields[fCount++] = cur;
    char* comma = strchr(cur, ',');
    if (!comma) break;
    *comma = '\0';
    cur = comma + 1;
  }
  if (fCount < 4) return;

  const char* talker = fields[0];
  size_t tLen = strlen(talker);
  if (tLen < 5) return;
  const char* msg = talker + 2;

  // Determine GNSS constellation from talker ID (GP, GL, GA, GB/BD)
  char sys = 'G';
  if (talker[0] == 'G' && talker[1] == 'L') sys = 'R';
  else if (talker[0] == 'G' && talker[1] == 'A') sys = 'E';
  else if ((talker[0] == 'G' && talker[1] == 'B') || (talker[0] == 'B' && talker[1] == 'D')) sys = 'B';

  // $xxGGA: Time, Lat, N/S, Lon, E/W, FixQual, NumSats, HDOP, Alt
  if (strcmp(msg, "GGA") == 0 && fCount >= 10) {
    if (strlen(fields[1]) >= 6) {
      gps.utcHour    = (uint8_t)((fields[1][0] - '0') * 10 + (fields[1][1] - '0'));
      gps.utcMinute  = (uint8_t)((fields[1][2] - '0') * 10 + (fields[1][3] - '0'));
      gps.utcSecond  = (uint8_t)((fields[1][4] - '0') * 10 + (fields[1][5] - '0'));
      gps.timeValid  = (gps.utcHour < 24 && gps.utcMinute < 60 && gps.utcSecond < 60);
    }
    uint8_t qual = (uint8_t)atoi(fields[6]);
    gps.fixQuality = qual;
    if (fields[7][0] != '\0') {
      gps.satsUsed  = (uint32_t)atoi(fields[7]);
      gps.satsValid = true;
    }
    if (fields[8][0] != '\0') {
      gps.hdopVal   = atof(fields[8]);
      gps.hdopValid = true;
    }
    if (qual > 0) {
      double latD = 0.0, lonD = 0.0;
      if (parseNmeaCoordDeg(fields[2], fields[3], latD) &&
          parseNmeaCoordDeg(fields[4], fields[5], lonD)) {
        gps.latDeg   = latD;
        gps.lonDeg   = lonD;
        gps.locValid = true;
      }
      if (fields[9][0] != '\0') {
        gps.altMeters = atof(fields[9]);
        gps.altValid  = true;
      }
    }
    return;
  }

  // $xxRMC: Time, Status(A/V), Lat, N/S, Lon, E/W, Speed(kt), Course(deg), Date(DDMMYY)
  if (strcmp(msg, "RMC") == 0 && fCount >= 10) {
    if (strlen(fields[1]) >= 6) {
      gps.utcHour    = (uint8_t)((fields[1][0] - '0') * 10 + (fields[1][1] - '0'));
      gps.utcMinute  = (uint8_t)((fields[1][2] - '0') * 10 + (fields[1][3] - '0'));
      gps.utcSecond  = (uint8_t)((fields[1][4] - '0') * 10 + (fields[1][5] - '0'));
      gps.timeValid  = (gps.utcHour < 24 && gps.utcMinute < 60 && gps.utcSecond < 60);
    }
    if (strlen(fields[9]) >= 6) {
      uint8_t dd = (uint8_t)((fields[9][0] - '0') * 10 + (fields[9][1] - '0'));
      uint8_t mm = (uint8_t)((fields[9][2] - '0') * 10 + (fields[9][3] - '0'));
      uint8_t yy = (uint8_t)((fields[9][4] - '0') * 10 + (fields[9][5] - '0'));
      if (dd >= 1 && dd <= 31 && mm >= 1 && mm <= 12) {
        gps.utcDay    = dd;
        gps.utcMonth  = mm;
        gps.utcYear   = (uint16_t)(2000U + yy);
        gps.dateValid = true;
      }
    }
    if (fields[2][0] == 'A') {
      double latD = 0.0, lonD = 0.0;
      if (parseNmeaCoordDeg(fields[3], fields[4], latD) &&
          parseNmeaCoordDeg(fields[5], fields[6], lonD)) {
        gps.latDeg   = latD;
        gps.lonDeg   = lonD;
        gps.locValid = true;
      }
      if (fields[7][0] != '\0') {
        gps.speedKmph  = atof(fields[7]) * 1.852;
        gps.speedValid = true;
      }
      if (fields[8][0] != '\0') {
        gps.courseDeg   = atof(fields[8]);
        gps.courseValid = true;
      }
    }
    return;
  }

  // $xxGSA: Fix mode (1=No, 2=2D, 3=3D), active PRNs (fields 3..14), PDOP, HDOP, VDOP
  if (strcmp(msg, "GSA") == 0) {
    if (fCount > 2 && fields[2][0] != '\0') {
      gps.fixMode = (uint8_t)atoi(fields[2]);
    }
    if (fCount > 15 && fields[15][0] != '\0') gps.pdopVal = atof(fields[15]);
    if (fCount > 16 && fields[16][0] != '\0') {
      gps.hdopVal   = atof(fields[16]);
      gps.hdopValid = true;
    }
    if (fCount > 17 && fields[17][0] != '\0') gps.vdopVal = atof(fields[17]);

    uint8_t nFix = 0;
    for (uint8_t i = 3; i <= 14 && i < fCount && nFix < 12; i++) {
      if (fields[i][0] != '\0') {
        uint8_t prn = (uint8_t)atoi(fields[i]);
        if (prn > 0) gpsFixPrns[nFix++] = prn;
      }
    }
    gpsFixPrnCount = nFix;
    for (uint8_t s = 0; s < gpsSatCount; s++) {
      bool found = false;
      for (uint8_t k = 0; k < gpsFixPrnCount; k++) {
        if (gpsSats[s].prn == gpsFixPrns[k]) {
          found = true;
          break;
        }
      }
      gpsSats[s].usedInFix = found;
    }
    return;
  }

  // $xxGSV: satellites in view (groups of 4 fields: PRN, Elev, Azim, SNR)
  if (strcmp(msg, "GSV") == 0) {
    for (uint8_t i = 4; (uint8_t)(i + 3) < fCount; i += 4) {
      if (fields[i][0] == '\0') continue;
      uint8_t prn  = (uint8_t)atoi(fields[i]);
      int8_t elev  = (int8_t)atoi(fields[i + 1]);
      int16_t azim = (int16_t)atoi(fields[i + 2]);
      uint8_t snr  = (fields[i + 3][0] != '\0') ? (uint8_t)atoi(fields[i + 3]) : 0;
      if (elev < 0) elev = 0;
      if (elev > 90) elev = 90;
      if (azim < 0) azim = 0;
      if (azim >= 360) azim = (int16_t)(azim % 360);
      if (snr > 99) snr = 99;
      upsertGpsSatellite(sys, prn, elev, azim, snr);
    }
    return;
  }

  // $xxTXT: AT6668 firmware/hardware status banner
  if (strcmp(msg, "TXT") == 0 && fCount >= 5 && fields[4][0] != '\0') {
    strncpy(gps.txtInfo, fields[4], sizeof(gps.txtInfo) - 1);
    gps.txtInfo[sizeof(gps.txtInfo) - 1] = '\0';
  }
}

// Character-by-character NMEA sentence assembly
static void feedGpsNmeaChar(char ch) {
  gps.charsCount++;
  if (ch == '$') {
    gpsNmeaPos = 0;
    gpsNmeaLine[gpsNmeaPos++] = ch;
    return;
  }
  if (gpsNmeaPos == 0) return;
  if (ch == '\r' || ch == '\n') {
    gpsNmeaLine[gpsNmeaPos] = '\0';
    parseGpsNmeaSentence(gpsNmeaLine);
    gpsNmeaPos = 0;
    return;
  }
  if (gpsNmeaPos < sizeof(gpsNmeaLine) - 1) {
    gpsNmeaLine[gpsNmeaPos++] = ch;
  } else {
    gpsNmeaPos = 0;
  }
}

// Read incoming AT6668 UART stream (fixed G1=RXD, G2=TXD, 115200 8N1)
void updateGPS() {
  if (!settingPowerGps || groveBusOwner != GROVE_BUS_GPS_UART || !gpsUartActive) return;

  while (GPSSerial.available() > 0) {
    char ch = (char)GPSSerial.read();
    lastGpsByteMs = millis();
    feedGpsNmeaChar(ch);
  }
}

// Enter GPS screen: acquire Grove G1/G2 pins for fixed AT6668 UART (G1=RXD, G2=TXD, 115200 8N1)
void enterGpsScreen() {
  gpsPage = 0;
  currentScreen = SCREEN_GPS;
  currentGpsBaud = GPS_FIXED_BAUD;
  gpsRxPin       = GPS_FIXED_RX_PIN;
  gpsTxPin       = GPS_FIXED_TX_PIN;
  if (settingPowerGps) {
    cardputerAcquireGroveForGpsUart();
  }
}

// Handle touch / synthetic tap on GPS screen (SCREEN_GPS)
void handleGpsScreenTap(int16_t x, int16_t y) {
  if (x <= 44 && y <= 34) {
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  // Top-right button cycles GPS pages (1/4 -> 2/4 -> 3/4 -> 4/4 -> 1/4)
  if (x >= 196 && y <= 34) {
    gpsPage = (uint8_t)((gpsPage + 1U) % GPS_PAGE_COUNT);
    renderCurrentScreen();
    return;
  }
}

// Direct keyboard controls inside GPS screen
void handleGpsKey(const CardputerKeyEvent &ev) {
  if (ev.code == CP_KEY_LEFT) {
    gpsPage = (uint8_t)((gpsPage + GPS_PAGE_COUNT - 1U) % GPS_PAGE_COUNT);
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_RIGHT) {
    gpsPage = (uint8_t)((gpsPage + 1U) % GPS_PAGE_COUNT);
    renderCurrentScreen();
    return;
  }
}

#endif // APP_GPS_H
