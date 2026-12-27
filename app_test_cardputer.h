#ifndef APP_TEST_CARDPUTER_H
#define APP_TEST_CARDPUTER_H

// ============================================================================
// TEST CARDPUTER MODULE (8 HARDWARE DIAGNOSTICS FOR M5STACK CARDPUTER)
//   1. Display ST7789V2 (240x135 color bars, grid, alignment border)
//   2. 56-Key Keyboard Matrix (74HC138 live switch visualizer S1..S56)
//   3. Speaker NS4168 (I2S G41/G42/G43 multi-tone sweep)
//   4. Microphone SPM1423 PDM (G43/G46 16 kHz VU meter + 32-pt waveform)
//   5. IR Emitter (GPIO44 38 kHz LEDC 5x150 ms bursts)
//   6. WS2812 RGB LED (GPIO21 R/G/B/W/Rainbow test)
//   7. MicroSD Slot (TF-015 SPI G12/14/40/39 capacity & read probe)
//   8. Battery ADC (GPIO10 100K/100K divider) & Grove I2C (G1/G2 scan)
// ============================================================================

enum TestCardputerMode : uint8_t {
  TCP_MODE_MENU     = 0,
  TCP_MODE_DISPLAY  = 1,
  TCP_MODE_KEYBOARD = 2,
  TCP_MODE_SPEAKER  = 3,
  TCP_MODE_MIC      = 4,
  TCP_MODE_IR       = 5,
  TCP_MODE_RGB      = 6,
  TCP_MODE_SD       = 7,
  TCP_MODE_BAT_I2C  = 8
};

#define TCP_MENU_ITEM_COUNT   8
#define TCP_MENU_VISIBLE_ROWS 4

static const char* const TCP_MENU_LABELS[TCP_MENU_ITEM_COUNT] = {
  "1. Display ST7789V2",
  "2. 56-Key Matrix 74HC138",
  "3. Speaker NS4168 I2S",
  "4. Mic SPM1423 PDM",
  "5. IR Emitter GPIO44",
  "6. WS2812 RGB GPIO21",
  "7. MicroSD TF-015 SPI",
  "8. Battery ADC & Grove"
};

static TestCardputerMode tcpMode         = TCP_MODE_MENU;
static uint8_t           tcpMenuScroll   = 0;
static uint8_t           tcpMenuSelected = 0;
static uint8_t           tcpDispPattern  = 0;
static uint8_t           tcpRgbStep      = 0;
static uint32_t          tcpLastStepMs   = 0;
static bool              tcpSpkRunning   = false;
static uint8_t           tcpSpkNoteIdx   = 0;
static bool              tcpMicActive    = false;
static uint8_t           tcpMicLevelPct  = 0;
static uint8_t           tcpMicPeakPct   = 0;
static int16_t           tcpMicWave[32];
static uint8_t           tcpIrBurstCount = 0;
static uint8_t           tcpI2cFoundAddrs[16];
static uint8_t           tcpI2cFoundCount = 0;
bool                     testWatchVibActive = false;

void stopTestCardputerHardware() {
  if (tcpSpkRunning) {
    tcpSpkRunning = false;
    stopCwToneAudio();
  }
  if (tcpMicActive) {
    tcpMicActive = false;
    stopSoundSpectrometer();
  }
  testWatchVibActive = false;
  setCardputerRgbLed(0, 0, 0);
}

static void tcpScanGroveI2c() {
  cardputerAcquireGroveForI2C();
  tcpI2cFoundCount = 0;
  for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0 && tcpI2cFoundCount < 16) {
      tcpI2cFoundAddrs[tcpI2cFoundCount++] = addr;
    }
  }
}

void testWatchEnter() {
  stopTestCardputerHardware();
  tcpMode = TCP_MODE_MENU;
  tcpMenuScroll = 0;
  tcpMenuSelected = 0;
  tcpDispPattern = 0;
  tcpRgbStep = 0;
  tcpLastStepMs = millis();
  memset(tcpMicWave, 0, sizeof(tcpMicWave));
}

void testWatchStopAll() {
  stopTestCardputerHardware();
  tcpMode = TCP_MODE_MENU;
}

void testWatchExit() {
  testWatchStopAll();
  if (settingPowerGps && groveBusOwner == GROVE_BUS_I2C) {
    cardputerAcquireGroveForGpsUart();
  }
}

static void tcpEnterMode(TestCardputerMode m) {
  stopTestCardputerHardware();
  tcpMode = m;
  tcpLastStepMs = millis();
  if (m == TCP_MODE_SPEAKER) {
    tcpSpkRunning = true;
    tcpSpkNoteIdx = 0;
    startCwToneAudio(440.0f, 0.85f);
    cwToneGateOn = true;
  } else if (m == TCP_MODE_MIC) {
    tcpMicLevelPct = 0;
    tcpMicPeakPct  = 0;
    startSoundSpectrometer();
    tcpMicActive = true;
  } else if (m == TCP_MODE_IR) {
    tcpIrBurstCount++;
    testIrLedBlink();
  } else if (m == TCP_MODE_RGB) {
    tcpRgbStep = 0;
    testWatchVibActive = true;
    setCardputerRgbLed(64, 0, 0);
  } else if (m == TCP_MODE_SD) {
    initCardputerSdCard();
  } else if (m == TCP_MODE_BAT_I2C) {
    tcpScanGroveI2c();
  }
}

void updateTestWatch() {
  uint32_t now = millis();
  if (tcpMode == TCP_MODE_SPEAKER && tcpSpkRunning) {
    static const uint16_t SPK_NOTES[4] = { 440, 880, 1320, 1760 };
    if (now - tcpLastStepMs >= 450UL) {
      tcpLastStepMs = now;
      tcpSpkNoteIdx = (uint8_t)((tcpSpkNoteIdx + 1U) % 4U);
      cwToneFreqHz = SPK_NOTES[tcpSpkNoteIdx];
      renderCurrentScreen();
    }
  } else if (tcpMode == TCP_MODE_MIC && tcpMicActive) {
    if (now - tcpLastStepMs >= 70UL) {
      tcpLastStepMs = now;
      updateSoundSpectrometer();
      uint32_t peak = 0;
      for (uint8_t i = 0; i < 32; i++) {
        int16_t s = sndSpecRawSamples[(uint16_t)i * 4U];
        tcpMicWave[i] = s;
        uint32_t a = (uint32_t)abs((int)s);
        if (a > peak) peak = a;
      }
      uint8_t pct = (uint8_t)min((uint32_t)100U, (peak * 100U) / 18000U);
      tcpMicLevelPct = pct;
      if (pct > tcpMicPeakPct) tcpMicPeakPct = pct;
      else if (tcpMicPeakPct > 1) tcpMicPeakPct--;
      renderCurrentScreen();
    }
  } else if (tcpMode == TCP_MODE_RGB) {
    if (now - tcpLastStepMs >= 650UL) {
      tcpLastStepMs = now;
      tcpRgbStep = (uint8_t)((tcpRgbStep + 1U) % 5U);
      static const uint8_t RGB_SEQ[5][3] = {
        { 64, 0, 0 }, { 0, 64, 0 }, { 0, 0, 64 }, { 56, 40, 0 }, { 48, 48, 48 }
      };
      setCardputerRgbLed(RGB_SEQ[tcpRgbStep][0], RGB_SEQ[tcpRgbStep][1], RGB_SEQ[tcpRgbStep][2]);
      renderCurrentScreen();
    }
  } else if (tcpMode == TCP_MODE_KEYBOARD) {
    if (now - tcpLastStepMs >= 60UL) {
      tcpLastStepMs = now;
      renderCurrentScreen();
    }
  }
}

void drawTestWatchScreen() {
  canvas.fillScreen(COLOR_BG);
  if (tcpMode == TCP_MODE_DISPLAY) {
    if (tcpDispPattern == 0) {
      static const uint16_t BARS[8] = {
        TFT_WHITE, TFT_YELLOW, TFT_CYAN, TFT_GREEN, TFT_MAGENTA, TFT_RED, TFT_BLUE, TFT_BLACK
      };
      for (int i = 0; i < 8; i++) canvas.fillRect(i * 30, 0, 30, 240, BARS[i]);
    } else if (tcpDispPattern == 1) {
      for (int y = 0; y < 240; y += 20)
        for (int x = 0; x < 240; x += 20)
          canvas.fillRect(x, y, 20, 20, (((x + y) / 20) & 1) ? TFT_WHITE : TFT_BLACK);
    } else {
      canvas.fillScreen(TFT_BLACK);
      canvas.drawRect(0, 0, 240, 240, TFT_GREEN);
      canvas.drawRect(4, 4, 232, 232, TFT_CYAN);
      canvas.drawLine(0, 0, 239, 239, TFT_RED);
      canvas.drawLine(239, 0, 0, 239, TFT_RED);
    }
    canvas.fillRoundRect(46, 206, 148, 26, 5, 0x0841);
    canvas.drawRoundRect(46, 206, 148, 26, 5, COLOR_ACCENT);
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(TFT_WHITE, 0x0841);
    canvas.drawString("ST7789V2 | ENT:NEXT ESC:BACK", 120, 219);
    return;
  }

  drawTopStatusBar();
  drawTopLeftCloseIcon();

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(top_center);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);

  if (tcpMode == TCP_MODE_MENU) {
    canvas.drawString("TEST CARDPUTER (8 TESTS)", 120, 32);
    for (uint8_t row = 0; row < TCP_MENU_VISIBLE_ROWS; row++) {
      uint8_t idx = (uint8_t)(tcpMenuScroll + row);
      if (idx >= TCP_MENU_ITEM_COUNT) break;
      int16_t y = (int16_t)(48 + row * 44);
      bool sel = (idx == tcpMenuSelected);
      canvas.fillRoundRect(8, y, 194, 38, 6, sel ? COLOR_HEX_ACTIVE : COLOR_HEX_FILL);
      canvas.drawRoundRect(8, y, 194, 38, 6, sel ? COLOR_ACCENT : COLOR_HEX_BORDER);
      canvas.setTextDatum(middle_left);
      canvas.setFont(&fonts::Font2);
      canvas.setTextColor(sel ? COLOR_ACCENT : COLOR_TEXT, sel ? COLOR_HEX_ACTIVE : COLOR_HEX_FILL);
      canvas.drawString(TCP_MENU_LABELS[idx], 16, y + 19);
    }
    // Right-side scroll buttons
    canvas.fillRoundRect(208, 48, 26, 80, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(208, 48, 26, 80, 6, COLOR_HEX_BORDER);
    canvas.fillTriangle(221, 78, 214, 96, 228, 96, COLOR_ACCENT);
    canvas.fillRoundRect(208, 136, 26, 80, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(208, 136, 26, 80, 6, COLOR_HEX_BORDER);
    canvas.fillTriangle(221, 186, 214, 168, 228, 168, COLOR_ACCENT);
    return;
  }

  if (tcpMode == TCP_MODE_KEYBOARD) {
    canvas.drawString("56-KEY MATRIX (74HC138)", 120, 32);
    // Draw live 4x14 keyboard matrix grid
    for (uint8_t r = 0; r < CARDPUTER_KB_ROWS; r++) {
      for (uint8_t c = 0; c < CARDPUTER_KB_COLS; c++) {
        int16_t kx = (int16_t)(4 + c * 16);
        int16_t ky = (int16_t)(52 + r * 30);
        bool down = cardputerKeyMatrix[r][c];
        uint16_t fill = down ? COLOR_GREEN : COLOR_HEX_FILL;
        uint16_t brd  = down ? TFT_WHITE : COLOR_HEX_BORDER;
        canvas.fillRoundRect(kx, ky, 15, 25, 3, fill);
        canvas.drawRoundRect(kx, ky, 15, 25, 3, brd);
        canvas.setTextDatum(middle_center);
        canvas.setFont(&fonts::Font0);
        canvas.setTextColor(down ? TFT_BLACK : COLOR_TEXT, fill);
        char shortLbl[3] = { CARDPUTER_KEYMAP[r][c].label[0], '\0', '\0' };
        canvas.drawString(shortLbl, kx + 7, ky + 12);
      }
    }
    char info[48];
    snprintf(info, sizeof(info), "KEY:%s  Y%u  COL:G%u",
             cardputerLastKeyLabel, (unsigned)cardputerLastYCode, (unsigned)cardputerLastColPin);
    canvas.setTextDatum(top_center);
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    canvas.drawString(info, 120, 184);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    canvas.drawString("A0=G8 A1=G9 A2=G11 | G0:BACK", 120, 206);
    return;
  }

  if (tcpMode == TCP_MODE_SPEAKER) {
    canvas.drawString("SPEAKER NS4168 (I2S)", 120, 32);
    canvas.fillRoundRect(12, 54, 216, 120, 8, COLOR_TOPBAR);
    canvas.drawRoundRect(12, 54, 216, 120, 8, COLOR_ACCENT);
    char fbuf[32];
    snprintf(fbuf, sizeof(fbuf), "%u Hz", (unsigned)cwToneFreqHz);
    canvas.setFont(&fonts::Font4);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(COLOR_GREEN, COLOR_TOPBAR);
    canvas.drawString(fbuf, 120, 96);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    canvas.drawString("BCLK=G41 LRCLK=G43 SDATA=G42", 120, 146);
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    canvas.drawString("ESC / G0 TO STOP", 120, 202);
    return;
  }

  if (tcpMode == TCP_MODE_MIC) {
    canvas.drawString("MIC SPM1423 PDM (G43/G46)", 120, 32);
    canvas.fillRoundRect(12, 48, 216, 26, 4, COLOR_TOPBAR);
    canvas.drawRoundRect(12, 48, 216, 26, 4, COLOR_HEX_BORDER);
    int16_t barW = (int16_t)((tcpMicLevelPct * 208U) / 100U);
    if (barW > 0) canvas.fillRect(16, 52, barW, 18, (tcpMicLevelPct > 75) ? COLOR_RED : COLOR_GREEN);
    int16_t peakX = (int16_t)(16 + (tcpMicPeakPct * 208U) / 100U);
    canvas.drawFastVLine(peakX, 50, 22, COLOR_WARN);
    // 32-point oscilloscope
    canvas.fillRoundRect(12, 84, 216, 112, 6, COLOR_TOPBAR);
    canvas.drawRoundRect(12, 84, 216, 112, 6, COLOR_ACCENT);
    for (uint8_t i = 1; i < 32; i++) {
      int16_t x0 = (int16_t)(18 + (i - 1) * 6);
      int16_t x1 = (int16_t)(18 + i * 6);
      int16_t y0 = (int16_t)(140 - constrain(tcpMicWave[i - 1] / 360, -48, 48));
      int16_t y1 = (int16_t)(140 - constrain(tcpMicWave[i] / 360, -48, 48));
      canvas.drawLine(x0, y0, x1, y1, COLOR_ACCENT);
    }
    char mBuf[32];
    snprintf(mBuf, sizeof(mBuf), "LVL:%u%%  PEAK:%u%%", (unsigned)tcpMicLevelPct, (unsigned)tcpMicPeakPct);
    canvas.setTextColor(COLOR_TEXT, COLOR_BG);
    canvas.drawString(mBuf, 120, 210);
    return;
  }

  if (tcpMode == TCP_MODE_IR) {
    canvas.drawString("IR EMITTER (GPIO44)", 120, 32);
    canvas.fillRoundRect(12, 54, 216, 126, 8, COLOR_TOPBAR);
    canvas.drawRoundRect(12, 54, 216, 126, 8, COLOR_ACCENT);
    canvas.setFont(&fonts::Font2);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(COLOR_WARN, COLOR_TOPBAR);
    canvas.drawString("38 kHz LEDC BURST", 120, 88);
    char ibuf[32];
    snprintf(ibuf, sizeof(ibuf), "Bursts sent: %u", (unsigned)tcpIrBurstCount);
    canvas.setTextColor(COLOR_GREEN, COLOR_TOPBAR);
    canvas.drawString(ibuf, 120, 122);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    canvas.drawString("View IR1 via phone camera", 120, 154);
    canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
    canvas.drawString("ENTER: PULSE AGAIN | ESC: BACK", 120, 204);
    return;
  }

  if (tcpMode == TCP_MODE_RGB) {
    static const char* const RGB_NAMES[5] = { "RED", "GREEN", "BLUE", "AMBER", "WHITE" };
    static const uint16_t RGB_COLS[5] = { TFT_RED, TFT_GREEN, TFT_BLUE, COLOR_WARN, TFT_WHITE };
    canvas.drawString("WS2812 RGB LED (GPIO21)", 120, 32);
    canvas.fillCircle(120, 118, 44, RGB_COLS[tcpRgbStep]);
    canvas.drawCircle(120, 118, 46, TFT_WHITE);
    canvas.setFont(&fonts::Font2);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(RGB_COLS[tcpRgbStep], COLOR_BG);
    canvas.drawString(RGB_NAMES[tcpRgbStep], 120, 186);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    canvas.drawString("M5Stamp-S3 U3 SK_DIN=G21", 120, 214);
    return;
  }

  if (tcpMode == TCP_MODE_SD) {
    canvas.drawString("MICROSD TF-015 (SPI)", 120, 32);
    canvas.fillRoundRect(12, 54, 216, 136, 8, COLOR_TOPBAR);
    canvas.drawRoundRect(12, 54, 216, 136, 8, sdCardMounted ? COLOR_GREEN : COLOR_RED);
    canvas.setFont(&fonts::Font2);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(sdCardMounted ? COLOR_GREEN : COLOR_RED, COLOR_TOPBAR);
    canvas.drawString(sdCardMounted ? "SD CARD: MOUNTED" : "SD CARD: NOT FOUND", 120, 86);
    uint64_t sdSizeMb = sdCardMounted ? (SD.cardSize() / (1024ULL * 1024ULL)) : 0ULL;
    char sbuf[40];
    snprintf(sbuf, sizeof(sbuf), "Size: %lu MB", (unsigned long)sdSizeMb);
    canvas.setTextColor(COLOR_TEXT, COLOR_TOPBAR);
    canvas.drawString(sbuf, 120, 122);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    canvas.drawString("CS=12 MOSI=14 CLK=40 MISO=39", 120, 160);
    canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
    canvas.drawString("ENTER: RE-MOUNT | ESC: BACK", 120, 210);
    return;
  }

  // TCP_MODE_BAT_I2C
  canvas.drawString("BATTERY ADC & GROVE I2C", 120, 32);
  canvas.fillRoundRect(10, 48, 220, 74, 6, COLOR_TOPBAR);
  canvas.drawRoundRect(10, 48, 220, 74, 6, COLOR_ACCENT);
  uint16_t mv = readBatteryVoltageMv();
  uint8_t pct = readBatteryPercent();
  char bbuf[40];
  snprintf(bbuf, sizeof(bbuf), "VBAT (G10): %.2fV (%u%%)", (float)mv / 1000.0f, (unsigned)pct);
  canvas.setFont(&fonts::Font2);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_GREEN, COLOR_TOPBAR);
  canvas.drawString(bbuf, 120, 72);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
  canvas.drawString("100K/100K divider -> 2x Vadc | 1520mAh", 120, 102);

  canvas.fillRoundRect(10, 130, 220, 96, 6, COLOR_TOPBAR);
  canvas.drawRoundRect(10, 130, 220, 96, 6, COLOR_HEX_BORDER);
  canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
  canvas.drawString("GROVE HY2.0-4P (SDA=G2 SCL=G1)", 120, 146);
  if (tcpI2cFoundCount == 0) {
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    canvas.drawString("No external I2C devices", 120, 182);
  } else {
    char ib[64];
    ib[0] = '\0';
    for (uint8_t i = 0; i < tcpI2cFoundCount && i < 8; i++) {
      char t[8];
      snprintf(t, sizeof(t), "0x%02X ", (unsigned)tcpI2cFoundAddrs[i]);
      strncat(ib, t, sizeof(ib) - strlen(ib) - 1);
    }
    canvas.setTextColor(COLOR_GREEN, COLOR_TOPBAR);
    canvas.drawString(ib, 120, 182);
  }
}

void handleTestWatchScreenTap(int16_t x, int16_t y) {
  if (tcpMode == TCP_MODE_DISPLAY) {
    if (x <= 44 && y <= 34) {
      tcpMode = TCP_MODE_MENU;
      renderCurrentScreen();
      return;
    }
    tcpDispPattern = (uint8_t)((tcpDispPattern + 1U) % 3U);
    renderCurrentScreen();
    return;
  }
  if (x <= 44 && y <= 34) {
    if (tcpMode == TCP_MODE_MENU) {
      testWatchExit();
      currentScreen = SCREEN_MAIN_MENU;
    } else {
      stopTestCardputerHardware();
      tcpMode = TCP_MODE_MENU;
    }
    renderCurrentScreen();
    return;
  }
  if (tcpMode == TCP_MODE_MENU) {
    if (x >= 204 && y >= 46 && y <= 130) {
      if (tcpMenuScroll > 0) tcpMenuScroll--;
      if (tcpMenuSelected > tcpMenuScroll + TCP_MENU_VISIBLE_ROWS - 1) tcpMenuSelected = tcpMenuScroll;
      renderCurrentScreen();
      return;
    }
    if (x >= 204 && y >= 134 && y <= 220) {
      if (tcpMenuScroll + TCP_MENU_VISIBLE_ROWS < TCP_MENU_ITEM_COUNT) tcpMenuScroll++;
      if (tcpMenuSelected < tcpMenuScroll) tcpMenuSelected = tcpMenuScroll;
      renderCurrentScreen();
      return;
    }
    for (uint8_t row = 0; row < TCP_MENU_VISIBLE_ROWS; row++) {
      int16_t ry = (int16_t)(48 + row * 44);
      if (x >= 8 && x <= 202 && y >= ry && y <= ry + 38) {
        uint8_t idx = (uint8_t)(tcpMenuScroll + row);
        if (idx < TCP_MENU_ITEM_COUNT) {
          tcpMenuSelected = idx;
          tcpEnterMode((TestCardputerMode)(idx + 1U));
          renderCurrentScreen();
        }
        return;
      }
    }
  } else if (tcpMode == TCP_MODE_IR) {
    tcpIrBurstCount++;
    testIrLedBlink();
    renderCurrentScreen();
  } else if (tcpMode == TCP_MODE_SD) {
    initCardputerSdCard();
    renderCurrentScreen();
  } else if (tcpMode == TCP_MODE_BAT_I2C) {
    tcpScanGroveI2c();
    renderCurrentScreen();
  }
}

void handleTestCardputerKey(const CardputerKeyEvent &ev) {
  if (ev.code == CP_KEY_ESC) {
    testWatchExit();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_BACKSPACE && tcpMode != TCP_MODE_MENU) {
    stopTestCardputerHardware();
    tcpMode = TCP_MODE_MENU;
    renderCurrentScreen();
    return;
  }
  if (tcpMode == TCP_MODE_MENU) {
    if (ev.code == CP_KEY_UP && tcpMenuSelected > 0) {
      tcpMenuSelected--;
      if (tcpMenuSelected < tcpMenuScroll) tcpMenuScroll = tcpMenuSelected;
      renderCurrentScreen();
    } else if (ev.code == CP_KEY_DOWN && tcpMenuSelected + 1 < TCP_MENU_ITEM_COUNT) {
      tcpMenuSelected++;
      if (tcpMenuSelected >= tcpMenuScroll + TCP_MENU_VISIBLE_ROWS) {
        tcpMenuScroll = (uint8_t)(tcpMenuSelected - TCP_MENU_VISIBLE_ROWS + 1);
      }
      renderCurrentScreen();
    } else if (ev.code == CP_KEY_ENTER || ev.code == ' ') {
      tcpEnterMode((TestCardputerMode)(tcpMenuSelected + 1U));
      renderCurrentScreen();
    }
  } else if (tcpMode == TCP_MODE_DISPLAY && (ev.code == CP_KEY_ENTER || ev.code == ' ')) {
    tcpDispPattern = (uint8_t)((tcpDispPattern + 1U) % 3U);
    renderCurrentScreen();
  } else if (tcpMode == TCP_MODE_IR && (ev.code == CP_KEY_ENTER || ev.code == ' ')) {
    tcpIrBurstCount++;
    testIrLedBlink();
    renderCurrentScreen();
  } else if (tcpMode == TCP_MODE_SD && (ev.code == CP_KEY_ENTER || ev.code == ' ')) {
    initCardputerSdCard();
    renderCurrentScreen();
  } else if (tcpMode == TCP_MODE_BAT_I2C && (ev.code == CP_KEY_ENTER || ev.code == ' ')) {
    tcpScanGroveI2c();
    renderCurrentScreen();
  }
}

#endif // APP_TEST_CARDPUTER_H
