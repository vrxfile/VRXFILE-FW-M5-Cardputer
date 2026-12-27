#ifndef APP_TEMP_SENSOR_H
#define APP_TEMP_SENSOR_H

// ============================================================================
// TEMP. SENSOR MODULE (M5STACK CARDPUTER ESP32-S3FN8 DIE TEMP + ENV III TEMP)
// Displays ESP32-S3FN8 internal die temperature (red) and, when M5Stack ENV III
// Unit is attached to Grove G1/G2, overlays ENV III ambient temperature (green).
// ============================================================================

static bool tempGroveBorrowed = false;

// Read ESP32-S3 internal die temperature (in deg C) and append to history (1 Hz)
void recordEsp32TempSample() {
  float tC = temperatureRead();
  if (isnan(tC) || tC < -60.0f || tC > 150.0f) {
    tC = currentTempC;
  }
  currentTempC = tC;

  if (tempHistoryCount < TEMP_HISTORY_MAX) {
    tempHistoryC[tempHistoryCount] = tC;
    tempHistoryCount++;
  } else {
    for (uint8_t i = 0; i + 1 < TEMP_HISTORY_MAX; i++) {
      tempHistoryC[i] = tempHistoryC[i + 1];
    }
    tempHistoryC[TEMP_HISTORY_MAX - 1] = tC;
  }
}

// Convert temperature from deg C to selected display unit (C, K, F)
float convertTempFromC(float tempC, TempDisplayUnit unit) {
  if (unit == TEMP_UNIT_K) return tempC + 273.15f;
  if (unit == TEMP_UNIT_F) return tempC * 1.8f + 32.0f;
  return tempC;
}

// Enter Temp. sensor screen: sample ESP32-S3 die temp & probe optional ENV III on G1/G2
void enterTempSensorScreen() {
  currentScreen = SCREEN_TEMP;
  if (tempHistoryCount == 0) {
    recordEsp32TempSample();
  }
  if (!tvOutEnabled) {
    bool wasNotI2C = (groveBusOwner != GROVE_BUS_I2C);
    if (wasNotI2C) {
      tempGroveBorrowed = true;
      cardputerAcquireGroveForI2C();
    }
    if (probeEnvIIISensor()) {
      recordEnvSensorSample();
    } else if (wasNotI2C && !extRtcPresent && !is9DofImuPresent()) {
      if (settingPowerGps) {
        cardputerAcquireGroveForGpsUart();
      } else {
        cardputerReleaseGroveBus();
      }
      tempGroveBorrowed = false;
    }
  }
}

void exitTempSensorScreen() {
  if (tempGroveBorrowed && !extRtcPresent && !envSensorPresent && !is9DofImuPresent() && !tvOutEnabled) {
    if (settingPowerGps) {
      cardputerAcquireGroveForGpsUart();
    } else {
      cardputerReleaseGroveBus();
    }
  }
  tempGroveBorrowed = false;
}

// Draw Temp. sensor screen (ESP32-S3FN8 die temp + optional ENV III ambient temp)
void drawTempSensorScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();

  bool showEnv = (envSensorPresent && envTempValid);
  const char* unitTag = (tempGraphUnit == TEMP_UNIT_C) ? "C" : ((tempGraphUnit == TEMP_UNIT_K) ? "K" : "F");

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);

  if (showEnv) {
    canvas.fillRect(42, 33, 6, 6, COLOR_RED);
    canvas.setTextColor(COLOR_TEXT, COLOR_BG);
    canvas.drawString("ESP32", 52, 36);

    canvas.fillRect(96, 33, 6, 6, COLOR_GREEN);
    canvas.setTextColor(COLOR_GREEN, COLOR_BG);
    canvas.drawString("ENV III", 106, 36);
  } else {
    canvas.fillRect(42, 33, 6, 6, COLOR_RED);
    canvas.setTextColor(COLOR_TEXT, COLOR_BG);
    canvas.drawString("ESP32-S3FN8 Die Temp", 52, 36);
  }

  char unitBuf[8];
  snprintf(unitBuf, sizeof(unitBuf), "(%s)", unitTag);
  canvas.setTextDatum(middle_right);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  canvas.drawString(unitBuf, 234, 36);

  // Plot area in center of screen
  const int16_t gx = 42, gy = 45, gw = 192, gh = 115;
  canvas.fillRoundRect(gx, gy, gw, gh, 4, COLOR_TOPBAR);
  canvas.drawRoundRect(gx, gy, gw, gh, 4, COLOR_HEX_BORDER);

  // Auto-scale Y axis across ESP32-S3 history and (if attached) ENV III history
  float minVal = convertTempFromC(currentTempC, tempGraphUnit);
  float maxVal = minVal;
  for (uint8_t i = 0; i < tempHistoryCount; i++) {
    float v = convertTempFromC(tempHistoryC[i], tempGraphUnit);
    if (v < minVal) minVal = v;
    if (v > maxVal) maxVal = v;
  }
  if (showEnv) {
    float evCur = convertTempFromC(envTempC, tempGraphUnit);
    if (evCur < minVal) minVal = evCur;
    if (evCur > maxVal) maxVal = evCur;
    for (uint8_t i = 0; i < envHistoryCount; i++) {
      float v = convertTempFromC(envTempHistoryC[i], tempGraphUnit);
      if (v < minVal) minVal = v;
      if (v > maxVal) maxVal = v;
    }
  }

  float minSpan = (tempGraphUnit == TEMP_UNIT_F) ? 1.8f : 1.0f;
  float span = maxVal - minVal;
  if (span < minSpan) {
    float mid = (maxVal + minVal) * 0.5f;
    minVal = mid - minSpan * 0.5f;
    maxVal = mid + minSpan * 0.5f;
  } else {
    float pad = span * 0.15f;
    minVal -= pad;
    maxVal += pad;
  }
  float midVal = (minVal + maxVal) * 0.5f;

  // Horizontal grid and Y-axis labels on left
  const int16_t plotTop = gy + 8;
  const int16_t plotBot = gy + gh - 8;
  const int16_t plotMid = (plotTop + plotBot) / 2;

  for (int16_t x = gx + 4; x < gx + gw - 4; x += 6) {
    canvas.drawPixel(x, plotTop, COLOR_HEX_BORDER);
    canvas.drawPixel(x, plotMid, COLOR_HEX_BORDER);
    canvas.drawPixel(x, plotBot, COLOR_HEX_BORDER);
  }

  char scaleBuf[12];
  canvas.setTextDatum(middle_right);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  snprintf(scaleBuf, sizeof(scaleBuf), "%.1f", maxVal);
  canvas.drawString(scaleBuf, gx - 4, plotTop);
  snprintf(scaleBuf, sizeof(scaleBuf), "%.1f", midVal);
  canvas.drawString(scaleBuf, gx - 4, plotMid);
  snprintf(scaleBuf, sizeof(scaleBuf), "%.1f", minVal);
  canvas.drawString(scaleBuf, gx - 4, plotBot);

  const int16_t plotLeft  = gx + 5;
  const int16_t plotRight = gx + gw - 5;
  const float denom = (maxVal - minVal);

  // Secondary trace: M5Stack ENV III external temperature (green) when connected
  if (showEnv && envHistoryCount > 0) {
    uint8_t denomIdx = (envHistoryCount > 1) ? (uint8_t)(envHistoryCount - 1) : 1;
    int16_t prevPx = plotLeft;
    int16_t prevPy = plotMid;
    for (uint8_t i = 0; i < envHistoryCount; i++) {
      float v = convertTempFromC(envTempHistoryC[i], tempGraphUnit);
      float norm = (denom > 1e-4f) ? ((v - minVal) / denom) : 0.5f;
      if (norm < 0.0f) norm = 0.0f;
      if (norm > 1.0f) norm = 1.0f;

      int16_t px = (envHistoryCount == 1)
                     ? (int16_t)((plotLeft + plotRight) / 2)
                     : (int16_t)(plotLeft + ((int32_t)i * (plotRight - plotLeft)) / denomIdx);
      int16_t py = (int16_t)(plotBot - (int16_t)(norm * (float)(plotBot - plotTop) + 0.5f));

      if (i > 0) {
        canvas.drawLine(prevPx, prevPy, px, py, COLOR_GREEN);
        canvas.drawLine(prevPx, prevPy - 1, px, py - 1, COLOR_GREEN);
      }
      prevPx = px;
      prevPy = py;
    }
    canvas.fillCircle(prevPx, prevPy, 3, COLOR_GREEN);
  }

  // Primary trace: ESP32-S3FN8 internal die temperature (red)
  if (tempHistoryCount > 0) {
    uint8_t denomIdx = (tempHistoryCount > 1) ? (uint8_t)(tempHistoryCount - 1) : 1;
    int16_t prevPx = plotLeft;
    int16_t prevPy = plotMid;
    for (uint8_t i = 0; i < tempHistoryCount; i++) {
      float v = convertTempFromC(tempHistoryC[i], tempGraphUnit);
      float norm = (denom > 1e-4f) ? ((v - minVal) / denom) : 0.5f;
      if (norm < 0.0f) norm = 0.0f;
      if (norm > 1.0f) norm = 1.0f;

      int16_t px = (tempHistoryCount == 1)
                     ? (int16_t)((plotLeft + plotRight) / 2)
                     : (int16_t)(plotLeft + ((int32_t)i * (plotRight - plotLeft)) / denomIdx);
      int16_t py = (int16_t)(plotBot - (int16_t)(norm * (float)(plotBot - plotTop) + 0.5f));

      if (i > 0) {
        canvas.drawLine(prevPx, prevPy, px, py, COLOR_RED);
        canvas.drawLine(prevPx, prevPy - 1, px, py - 1, COLOR_RED);
      }
      prevPx = px;
      prevPy = py;
    }
    canvas.fillCircle(prevPx, prevPy, 3, COLOR_RED);
  }

  // Bottom 3 numeric boxes (C, K, F) for ESP32-S3 + optional ENV III
  float espVals[3] = {
    currentTempC,
    convertTempFromC(currentTempC, TEMP_UNIT_K),
    convertTempFromC(currentTempC, TEMP_UNIT_F)
  };
  float envVals[3] = {
    envTempC,
    convertTempFromC(envTempC, TEMP_UNIT_K),
    convertTempFromC(envTempC, TEMP_UNIT_F)
  };
  const char* labels[3] = {"C", "K", "F"};

  for (uint8_t u = 0; u < 3; u++) {
    int16_t bx = (int16_t)(6 + u * 77);
    int16_t by = 166;
    int16_t bw = 74;
    int16_t bh = 68;
    bool active = ((uint8_t)tempGraphUnit == u);
    uint16_t fillCol = active ? COLOR_HEX_ACTIVE : COLOR_HEX_FILL;
    uint16_t bordCol = active ? COLOR_ACCENT : COLOR_HEX_BORDER;

    canvas.fillRoundRect(bx, by, bw, bh, 6, fillCol);
    canvas.drawRoundRect(bx, by, bw, bh, 6, bordCol);

    canvas.setTextDatum(top_center);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(active ? COLOR_ACCENT : COLOR_SUBTEXT, fillCol);
    canvas.drawString(labels[u], bx + bw / 2, by + 5);
    if (u != 1) {
      canvas.drawCircle(bx + bw / 2 - 7, by + 7, 1, active ? COLOR_ACCENT : COLOR_SUBTEXT);
    }

    char espBuf[12];
    snprintf(espBuf, sizeof(espBuf), "%.1f", espVals[u]);

    if (showEnv) {
      char envBuf[12];
      snprintf(envBuf, sizeof(envBuf), "%.1f", envVals[u]);

      canvas.fillRect(bx + 6, by + 22, 6, 6, COLOR_RED);
      canvas.setTextDatum(middle_center);
      canvas.setFont(&fonts::Font2);
      canvas.setTextColor(active ? COLOR_TEXT : COLOR_SUBTEXT, fillCol);
      canvas.drawString(espBuf, bx + 43, by + 25);

      canvas.fillRect(bx + 6, by + 41, 6, 6, COLOR_GREEN);
      canvas.setTextColor(COLOR_GREEN, fillCol);
      canvas.drawString(envBuf, bx + 43, by + 44);

      canvas.setTextDatum(top_center);
      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(COLOR_SUBTEXT, fillCol);
      canvas.drawString("S3 / ENV", bx + bw / 2, by + 56);
    } else {
      canvas.setTextDatum(middle_center);
      canvas.setFont(&fonts::Font4);
      canvas.setTextColor(active ? COLOR_TEXT : COLOR_SUBTEXT, fillCol);
      canvas.drawString(espBuf, bx + bw / 2, by + 36);

      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(COLOR_RED, fillCol);
      canvas.drawString("ESP32-S3", bx + bw / 2, by + 56);
    }
  }
}

void handleTempSensorScreenTap(int16_t x, int16_t y) {
  // Top-left X -> return to main menu
  if (x <= 44 && y <= 34) {
    exitTempSensorScreen();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  // Tap C, K, or F at bottom to switch chart temperature units
  if (y >= 164) {
    if (x < 82) {
      tempGraphUnit = TEMP_UNIT_C;
    } else if (x < 158) {
      tempGraphUnit = TEMP_UNIT_K;
    } else {
      tempGraphUnit = TEMP_UNIT_F;
    }
    renderCurrentScreen();
    return;
  }
}

void handleTempSensorKey(const CardputerKeyEvent &ev) {
  char ch = (ev.code >= 32 && ev.code <= 126) ? (char)ev.code : '\0';
  if (ev.code == CP_KEY_LEFT) {
    tempGraphUnit = (TempDisplayUnit)(((uint8_t)tempGraphUnit + 2U) % 3U);
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_RIGHT || ev.code == CP_KEY_ENTER || ch == ' ') {
    tempGraphUnit = (TempDisplayUnit)(((uint8_t)tempGraphUnit + 1U) % 3U);
    renderCurrentScreen();
    return;
  }
  if (ch == '1' || ch == 'c' || ch == 'C') {
    tempGraphUnit = TEMP_UNIT_C;
    renderCurrentScreen();
    return;
  }
  if (ch == '2' || ch == 'k' || ch == 'K') {
    tempGraphUnit = TEMP_UNIT_K;
    renderCurrentScreen();
    return;
  }
  if (ch == '3' || ch == 'f' || ch == 'F') {
    tempGraphUnit = TEMP_UNIT_F;
    renderCurrentScreen();
    return;
  }
  if (ch == 'r' || ch == 'R') {
    if (!tvOutEnabled) {
      cardputerAcquireGroveForI2C();
      if (probeEnvIIISensor()) {
        recordEnvSensorSample();
      }
    }
    renderCurrentScreen();
    return;
  }
}

#endif // APP_TEMP_SENSOR_H
