#ifndef APP_SYSTEM_INFO_H
#define APP_SYSTEM_INFO_H

// ============================================================================
// SYSTEM INFO MODULE (M5STACK CARDPUTER: ESP32-S3FN8, GPIO10 ADC, SD, BUSES)
// ============================================================================

// Populate a single System info list row
static void setSysInfoRow(uint8_t idx, const char* label, const char* value, uint16_t color) {
  if (idx >= SYS_INFO_ROW_COUNT) return;
  strncpy(sysInfoRows[idx].label, label, sizeof(sysInfoRows[idx].label) - 1);
  sysInfoRows[idx].label[sizeof(sysInfoRows[idx].label) - 1] = '\0';
  strncpy(sysInfoRows[idx].value, value, sizeof(sysInfoRows[idx].value) - 1);
  sysInfoRows[idx].value[sizeof(sysInfoRows[idx].value) - 1] = '\0';
  sysInfoRows[idx].color = color;
}

// Gather live system telemetry for M5Stack Cardputer System info screen
void updateSystemInfoRows() {
  static const char* const DOW_NAMES[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  char buf[36];

  // 0..2: Device, firmware name, and version (3 dot-separated numbers)
  setSysInfoRow(0, "Device", DEVICE_NAME, COLOR_ACCENT);
  setSysInfoRow(1, "Firmware", FW_NAME, COLOR_TEXT);
  snprintf(buf, sizeof(buf), "%d.%d.%d", FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH);
  setSysInfoRow(2, "Version", buf, COLOR_GREEN);

  // 3..5: Time, date, and time zone (M5Stack HYM8563 external RTC or ESP32-S3 internal RTC)
  snprintf(buf, sizeof(buf), "%02u:%02u:%02u", rtcTime.hour, rtcTime.minute, rtcTime.second);
  setSysInfoRow(3, extRtcPresent ? "Time (HYM8563)" : "Time (ESP32 RTC)", buf, extRtcPresent ? COLOR_GREEN : COLOR_TEXT);

  const char* dow = (rtcTime.dayOfWeek < 7) ? DOW_NAMES[rtcTime.dayOfWeek] : "---";
  snprintf(buf, sizeof(buf), "%02u.%02u.%04u (%s)", rtcTime.day, rtcTime.month, rtcTime.year, dow);
  setSysInfoRow(4, "Date", buf, COLOR_TEXT);

  snprintf(buf, sizeof(buf), "UTC%+d", (int)utcOffset);
  setSysInfoRow(5, "Time zone", buf, COLOR_ACCENT);

  // 6..7: Wi-Fi status
  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  if (wifiOk) {
    String ssid = WiFi.SSID();
    snprintf(buf, sizeof(buf), "ON: %.24s", ssid.c_str());
    setSysInfoRow(6, "Wi-Fi status", buf, COLOR_GREEN);

    IPAddress ip = WiFi.localIP();
    snprintf(buf, sizeof(buf), "%u.%u.%u.%u (%lddBm)",
             ip[0], ip[1], ip[2], ip[3], (long)WiFi.RSSI());
    setSysInfoRow(7, "Wi-Fi IP / RSSI", buf, COLOR_ACCENT);
  } else {
    wifi_mode_t wMode = WiFi.getMode();
    setSysInfoRow(6, "Wi-Fi status", (wMode == WIFI_MODE_NULL) ? "OFF" : "Disconnected", COLOR_WARN);
    setSysInfoRow(7, "Wi-Fi IP / RSSI", "No connection", COLOR_SUBTEXT);
  }

  // 8: ESP32-S3FN8 serial number (from eFuse MAC / Chip ID)
  uint64_t efuseMac = ESP.getEfuseMac();
  snprintf(buf, sizeof(buf), "%04" PRIX32 "%08" PRIX32,
           (uint32_t)((efuseMac >> 32) & 0xFFFFUL),
           (uint32_t)(efuseMac & 0xFFFFFFFFUL));
  setSysInfoRow(8, "ESP32 Serial", buf, COLOR_ACCENT);

  // 9..12: ESP32-S3FN8 CPU frequency and memory (Heap, PSRAM, Flash)
  snprintf(buf, sizeof(buf), "%s %uC @ %luMHz",
           ESP.getChipModel(), (unsigned)ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
  setSysInfoRow(9, "CPU & Freq", buf, COLOR_TEXT);

  snprintf(buf, sizeof(buf), "%lu / %lu KB free",
           (unsigned long)(ESP.getFreeHeap() / 1024UL),
           (unsigned long)(ESP.getHeapSize() / 1024UL));
  setSysInfoRow(10, "Heap RAM", buf, COLOR_GREEN);

  uint32_t psramTotalKb = (uint32_t)(ESP.getPsramSize() / 1024UL);
  if (psramTotalKb > 0) {
    snprintf(buf, sizeof(buf), "%lu / %lu KB free",
             (unsigned long)(ESP.getFreePsram() / 1024UL),
             (unsigned long)psramTotalKb);
  } else {
    snprintf(buf, sizeof(buf), "0 MB (ESP32-S3FN8)");
  }
  setSysInfoRow(11, "PSRAM", buf, (psramTotalKb > 0) ? COLOR_GREEN : COLOR_SUBTEXT);

  snprintf(buf, sizeof(buf), "%lu MB @ %lu MHz",
           (unsigned long)(ESP.getFlashChipSize() / (1024UL * 1024UL)),
           (unsigned long)(ESP.getFlashChipSpeed() / 1000000UL));
  setSysInfoRow(12, "Flash memory", buf, COLOR_TEXT);

  // 13: ESP32-S3 internal die temperature + optional ENV III ambient reading
  if (envSensorPresent && envTempValid) {
    snprintf(buf, sizeof(buf), "S3 %.1fC | ENV %.1fC", currentTempC, envTempC);
    setSysInfoRow(13, "Temp (S3 / ENV3)", buf, COLOR_GREEN);
  } else {
    snprintf(buf, sizeof(buf), "%.1f C", currentTempC);
    setSysInfoRow(13, "ESP32 Temp", buf, COLOR_RED);
  }

  // 14..16: Battery ADC (GPIO10 100K/100K divider) & TP4057 dual-pack (120+1400mAh)
  uint16_t batMv = readBatteryVoltageMv();
  uint8_t batPct = readBatteryPercent();
  bool batChg    = readBatteryCharging();
  batteryPercent = batPct;

  snprintf(buf, sizeof(buf), "%u%% %s", (unsigned)batPct, batChg ? "Charging (USB)" : "Battery");
  setSysInfoRow(14, "Battery (1520mAh)", buf, batChg ? COLOR_ACCENT : ((batPct > 20) ? COLOR_GREEN : COLOR_RED));

  snprintf(buf, sizeof(buf), "%.2f V (%u mV)", (float)batMv / 1000.0f, (unsigned)batMv);
  setSysInfoRow(15, "VBAT ADC (G10)", buf, (batMv >= 3500) ? COLOR_GREEN : COLOR_WARN);

  setSysInfoRow(16, "Charger IC", "TP4057 + SY7088/SY8089", COLOR_TEXT);

  // 17..22: M5Stack Cardputer onboard peripheral bus summary
  setSysInfoRow(17, "Display ST7789V2", "240x135 (G33..G38)", COLOR_ACCENT);
  setSysInfoRow(18, "Keyboard 56-Key", "74HC138 (G8/9/11 + 7C)", COLOR_GREEN);
  setSysInfoRow(19, "Audio (Shared G43)", "NS4168+SPM1423 G41..46", COLOR_WARN);
  setSysInfoRow(20, "IR TX / RGB LED", "IR:G44 | WS2812:G21", COLOR_ACCENT);

  if (sdCardMounted) {
    uint64_t sdMb = SD.cardSize() / (1024ULL * 1024ULL);
    snprintf(buf, sizeof(buf), "Mounted (%llu MB)", (unsigned long long)sdMb);
    setSysInfoRow(21, "MicroSD (TF-015)", buf, COLOR_GREEN);
  } else {
    setSysInfoRow(21, "MicroSD (TF-015)", "No card (CS12/14/40/39)", COLOR_SUBTEXT);
  }

  if (groveBusOwner == GROVE_BUS_GPS_UART) {
    snprintf(buf, sizeof(buf), "GPS UART %luK (G1/G2)", (unsigned long)(currentGpsBaud / 1000UL));
    setSysInfoRow(22, "Grove HY2.0-4P", buf, COLOR_GREEN);
  } else if (groveBusOwner == GROVE_BUS_I2C) {
    if (imu9dofPresent && extRtcPresent && envSensorPresent) {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C: RTC+ENV3+9-DoF", COLOR_GREEN);
    } else if (imu9dofPresent && extRtcPresent) {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C: HYM8563 + 9-DoF", COLOR_GREEN);
    } else if (imu9dofPresent && envSensorPresent) {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C: ENV III + 9-DoF", COLOR_GREEN);
    } else if (imu9dofPresent) {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C: 9-DoF (BMI270/BMM)", COLOR_GREEN);
    } else if (extRtcPresent && envSensorPresent) {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C: HYM8563 + ENV III", COLOR_GREEN);
    } else if (extRtcPresent) {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C: RTC HYM8563 (0x51)", COLOR_GREEN);
    } else if (envSensorPresent) {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C: ENV III (0x44/70)", COLOR_GREEN);
    } else {
      setSysInfoRow(22, "Grove HY2.0-4P", "I2C 100K (G1/G2)", COLOR_ACCENT);
    }
  } else if (groveBusOwner == GROVE_BUS_TV_OUT) {
    setSysInfoRow(22, "Grove HY2.0-4P", "TV Out CVBS (G1/G2)", COLOR_WARN);
  } else {
    setSysInfoRow(22, "Grove HY2.0-4P", "G1/G2 Idle", COLOR_TEXT);
  }

  sysInfoActiveRows = SYS_INFO_BASE_ROWS;
}

// Draw System info screen
void drawSystemInfoScreen() {
  updateSystemInfoRows();

  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();

  uint8_t maxOffset = (sysInfoActiveRows > SYS_INFO_VISIBLE_ROWS)
                        ? (uint8_t)(sysInfoActiveRows - SYS_INFO_VISIBLE_ROWS)
                        : 0;
  if (sysInfoScrollOffset > maxOffset) sysInfoScrollOffset = maxOffset;

  bool canUp   = (sysInfoScrollOffset > 0);
  bool canDown = (sysInfoScrollOffset < maxOffset);

  // Scroll triangle buttons on top-right and bottom-right
  canvas.fillRoundRect(199, 34, 36, 56, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(199, 34, 36, 56, 6, canUp ? COLOR_ACCENT : COLOR_HEX_BORDER);
  canvas.fillTriangle(217, 52, 208, 70, 226, 70, canUp ? COLOR_ACCENT : COLOR_SUBTEXT);

  canvas.fillRoundRect(199, 182, 36, 56, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(199, 182, 36, 56, 6, canDown ? COLOR_ACCENT : COLOR_HEX_BORDER);
  canvas.fillTriangle(217, 220, 208, 202, 226, 202, canDown ? COLOR_ACCENT : COLOR_SUBTEXT);

  char posBuf[12];
  snprintf(posBuf, sizeof(posBuf), "%u/%u", (unsigned)(sysInfoScrollOffset + 1), (unsigned)sysInfoActiveRows);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString(posBuf, 217, 136);

  for (uint8_t r = 0; r < SYS_INFO_VISIBLE_ROWS; r++) {
    uint8_t idx = (uint8_t)(sysInfoScrollOffset + r);
    if (idx >= sysInfoActiveRows) break;

    int16_t ry = (int16_t)(34 + r * 41);
    canvas.fillRoundRect(6, ry, 188, 37, 6, COLOR_TOPBAR);
    canvas.drawRoundRect(6, ry, 188, 37, 6, COLOR_HEX_BORDER);

    canvas.setTextDatum(top_left);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    canvas.drawString(sysInfoRows[idx].label, 12, ry + 4);

    char shortVal[30];
    size_t vlen = strlen(sysInfoRows[idx].value);
    if (vlen <= 20) {
      strncpy(shortVal, sysInfoRows[idx].value, 20);
      shortVal[20] = '\0';
      canvas.setFont(&fonts::Font2);
      canvas.setTextColor(sysInfoRows[idx].color, COLOR_TOPBAR);
      canvas.drawString(shortVal, 12, ry + 16);
    } else {
      strncpy(shortVal, sysInfoRows[idx].value, 29);
      shortVal[29] = '\0';
      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(sysInfoRows[idx].color, COLOR_TOPBAR);
      canvas.drawString(shortVal, 12, ry + 20);
    }
  }
}

void handleSystemInfoScreenTap(int16_t x, int16_t y) {
  // Top-left X -> return to main menu
  if (x <= 44 && y <= 34) {
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }

  uint8_t maxOffset = (sysInfoActiveRows > SYS_INFO_VISIBLE_ROWS)
                        ? (uint8_t)(sysInfoActiveRows - SYS_INFO_VISIBLE_ROWS)
                        : 0;
  // Scroll UP button on top-right
  if (x >= 196 && x <= 239 && y >= 32 && y <= 100) {
    if (sysInfoScrollOffset > 0) {
      sysInfoScrollOffset--;
      renderCurrentScreen();
    }
    return;
  }
  // Scroll DOWN button on bottom-right
  if (x >= 196 && x <= 239 && y >= 174 && y <= 239) {
    if (sysInfoScrollOffset < maxOffset) {
      sysInfoScrollOffset++;
      renderCurrentScreen();
    }
    return;
  }
}

#endif // APP_SYSTEM_INFO_H
