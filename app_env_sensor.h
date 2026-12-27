#ifndef APP_ENV_SENSOR_H
#define APP_ENV_SENSOR_H

// ============================================================================
// ENV SENSOR MODULE (SCREEN_ENV_SENSOR)
// M5Stack ENV III Unit (SHT30 + QMP6988) on Grove HY2.0-4P Port.A (G1=SCL, G2=SDA)
//   - SHT30   (Temp & Humidity): I2C 7-bit address 0x44, CRC-8 (0x31 / 0xFF)
//   - QMP6988 (Barometric Pres): I2C 7-bit address 0x70 (fallback 0x56), Chip ID 0x5C
//   - Zero external library dependencies (bare-metal Wire I2C @ 100 kHz)
//   - 60-sample 1 Hz auto-scaled chart + 3 interactive cards (TEMP / HUM / PRES)
// ============================================================================

#define ENV_SHT30_ADDR            0x44
#define ENV_QMP6988_ADDR_PRIMARY  0x70
#define ENV_QMP6988_ADDR_ALT      0x56
#define ENV_QMP6988_CHIP_ID       0x5C
#define ENV_HISTORY_MAX           60

enum EnvMetricView : uint8_t {
  ENV_METRIC_TEMP = 0,
  ENV_METRIC_HUM  = 1,
  ENV_METRIC_PRES = 2
};

enum EnvUnitMode : uint8_t {
  ENV_UNIT_METRIC = 0,   // deg C, %RH, hPa
  ENV_UNIT_MMHG   = 1,   // deg C, %RH, mmHg
  ENV_UNIT_IMP    = 2    // deg F, %RH, hPa
};

struct Qmp6988Calib {
  bool   valid;
  uint8_t addr;
  double a0;
  double a1;
  double a2;
  double b00;
  double bt1;
  double bt2;
  double bp1;
  double b11;
  double bp2;
  double b12;
  double b21;
  double bp3;
};

// Shared ENV III telemetry state (also read by app_temp_sensor.h & app_system_info.h)
static bool          envSht30Present    = false;
static bool          envQmp6988Present  = false;
static bool          envSensorPresent   = false;
static bool          envTempValid       = false;
static bool          envHumValid        = false;
static bool          envPresValid       = false;

static float         envTempC           = 25.0f;
static float         envHumidityPct     = 50.0f;
static float         envPressureHpa     = 1013.25f;

static float         envTempHistoryC[ENV_HISTORY_MAX];
static float         envHumHistory[ENV_HISTORY_MAX];
static float         envPresHistoryHpa[ENV_HISTORY_MAX];
static uint8_t       envHistoryCount    = 0;

static EnvMetricView envActiveMetric    = ENV_METRIC_TEMP;
static EnvUnitMode   envUnitMode        = ENV_UNIT_METRIC;
static Qmp6988Calib  envQmpCal          = { false, ENV_QMP6988_ADDR_PRIMARY,
                                            0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                                            0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
static bool          envGroveOwnedByApp = false;

// ============================================================================
// 1. SHT30 BARE-METAL I2C DRIVER (0x44, CRC-8 POLY 0x31 INIT 0xFF)
// ============================================================================

static uint8_t envSht30Crc8(const uint8_t* data, uint8_t len) {
  uint8_t crc = 0xFF;
  for (uint8_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x80U) {
        crc = (uint8_t)((crc << 1) ^ 0x31U);
      } else {
        crc <<= 1;
      }
    }
  }
  return crc;
}

static bool envI2cPing(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission(true) == 0);
}

static bool envI2cReadRegs(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t len) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission(true) != 0) return false;
  }
  uint8_t got = (uint8_t)Wire.requestFrom((int)addr, (int)len, (int)true);
  if (got < len) {
    while (Wire.available()) (void)Wire.read();
    return false;
  }
  for (uint8_t i = 0; i < len; i++) {
    buf[i] = (uint8_t)Wire.read();
  }
  return true;
}

static bool envI2cWriteReg(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission(true) == 0);
}

static bool envSht30Read(float &outTempC, float &outHumPct) {
  if (groveBusOwner != GROVE_BUS_I2C) return false;

  // Single-shot measurement, high repeatability, clock stretching disabled (0x24 0x00)
  Wire.beginTransmission(ENV_SHT30_ADDR);
  Wire.write(0x24);
  Wire.write(0x00);
  if (Wire.endTransmission(true) != 0) {
    return false;
  }

  delay(16); // SHT30 max high-repeatability conversion time is 15.5 ms

  uint8_t raw[6];
  uint8_t got = (uint8_t)Wire.requestFrom((int)ENV_SHT30_ADDR, 6, (int)true);
  if (got < 6) {
    while (Wire.available()) (void)Wire.read();
    return false;
  }
  for (uint8_t i = 0; i < 6; i++) {
    raw[i] = (uint8_t)Wire.read();
  }

  if (envSht30Crc8(&raw[0], 2) != raw[2]) return false;
  if (envSht30Crc8(&raw[3], 2) != raw[5]) return false;

  uint16_t rawT  = (uint16_t)(((uint16_t)raw[0] << 8) | raw[1]);
  uint16_t rawRh = (uint16_t)(((uint16_t)raw[3] << 8) | raw[4]);

  float tC = -45.0f + 175.0f * ((float)rawT / 65535.0f);
  float rh = 100.0f * ((float)rawRh / 65535.0f);
  if (rh < 0.0f) rh = 0.0f;
  if (rh > 100.0f) rh = 100.0f;

  outTempC  = tC;
  outHumPct = rh;
  return true;
}

// ============================================================================
// 2. QMP6988 BARE-METAL I2C DRIVER (0x70 / 0x56, CHIP ID 0x5C, 25-BYTE OTP)
// ============================================================================

static bool envQmp6988Init() {
  if (groveBusOwner != GROVE_BUS_I2C) return false;

  uint8_t addrs[2] = { ENV_QMP6988_ADDR_PRIMARY, ENV_QMP6988_ADDR_ALT };
  uint8_t foundAddr = 0;
  for (uint8_t i = 0; i < 2; i++) {
    uint8_t chipId = 0;
    if (envI2cReadRegs(addrs[i], 0xD1, &chipId, 1) && chipId == ENV_QMP6988_CHIP_ID) {
      foundAddr = addrs[i];
      break;
    }
  }
  if (foundAddr == 0) {
    envQmpCal.valid = false;
    return false;
  }

  // Soft reset (0xE0 = 0xE6) and wait for OTP reload
  envI2cWriteReg(foundAddr, 0xE0, 0xE6);
  delay(10);

  // Read 25 OTP calibration bytes starting at 0xA0
  uint8_t d[25];
  if (!envI2cReadRegs(foundAddr, 0xA0, d, 25)) {
    envQmpCal.valid = false;
    return false;
  }

  // Unpack signed 20-bit (a0, b00) and signed 16-bit coefficients per QMP6988 datasheet
  int32_t rawB00 = (int32_t)(((uint32_t)d[0] << 12) | ((uint32_t)d[1] << 4) | (((uint32_t)d[24] & 0xF0UL) >> 4));
  if (rawB00 & 0x80000L) rawB00 -= 0x100000L;

  int32_t rawA0  = (int32_t)(((uint32_t)d[18] << 12) | ((uint32_t)d[19] << 4) | ((uint32_t)d[24] & 0x0FUL));
  if (rawA0 & 0x80000L) rawA0 -= 0x100000L;

  int16_t rawBt1 = (int16_t)(((uint16_t)d[2]  << 8) | d[3]);
  int16_t rawBt2 = (int16_t)(((uint16_t)d[4]  << 8) | d[5]);
  int16_t rawBp1 = (int16_t)(((uint16_t)d[6]  << 8) | d[7]);
  int16_t rawB11 = (int16_t)(((uint16_t)d[8]  << 8) | d[9]);
  int16_t rawBp2 = (int16_t)(((uint16_t)d[10] << 8) | d[11]);
  int16_t rawB12 = (int16_t)(((uint16_t)d[12] << 8) | d[13]);
  int16_t rawB21 = (int16_t)(((uint16_t)d[14] << 8) | d[15]);
  int16_t rawBp3 = (int16_t)(((uint16_t)d[16] << 8) | d[17]);
  int16_t rawA1  = (int16_t)(((uint16_t)d[20] << 8) | d[21]);
  int16_t rawA2  = (int16_t)(((uint16_t)d[22] << 8) | d[23]);

  const double kScale = 32767.0;
  envQmpCal.addr = foundAddr;
  envQmpCal.a0   = (double)rawA0  / 16.0;
  envQmpCal.a1   = -6.30e-3  + (4.30e-4  * (double)rawA1)  / kScale;
  envQmpCal.a2   = -1.90e-11 + (1.20e-10 * (double)rawA2)  / kScale;
  envQmpCal.b00  = (double)rawB00 / 16.0;
  envQmpCal.bt1  =  1.00e-1  + (9.10e-2  * (double)rawBt1) / kScale;
  envQmpCal.bt2  =  1.20e-8  + (1.20e-6  * (double)rawBt2) / kScale;
  envQmpCal.bp1  =  3.30e-2  + (1.90e-2  * (double)rawBp1) / kScale;
  envQmpCal.b11  =  2.10e-7  + (1.40e-7  * (double)rawB11) / kScale;
  envQmpCal.bp2  = -6.30e-10 + (3.50e-10 * (double)rawBp2) / kScale;
  envQmpCal.b12  =  2.90e-13 + (7.60e-13 * (double)rawB12) / kScale;
  envQmpCal.b21  =  2.10e-15 + (1.20e-14 * (double)rawB21) / kScale;
  envQmpCal.bp3  =  1.30e-16 + (7.90e-17 * (double)rawBp3) / kScale;

  // Configure IIR filter = x4 (0xF1=0x02), standby = 1 ms (0xF5=0x00),
  // CTRL_MEAS (0xF4): temp OSR x2 (010), pres OSR x8 (100), normal mode (11) -> 0x53
  envI2cWriteReg(foundAddr, 0xF1, 0x02);
  envI2cWriteReg(foundAddr, 0xF5, 0x00);
  envI2cWriteReg(foundAddr, 0xF4, 0x53);
  delay(20);

  envQmpCal.valid = true;
  return true;
}

static bool envQmp6988Read(float &outPresHpa, float &outTempC) {
  if (groveBusOwner != GROVE_BUS_I2C) return false;
  if (!envQmpCal.valid && !envQmp6988Init()) return false;

  uint8_t raw[6];
  if (!envI2cReadRegs(envQmpCal.addr, 0xF7, raw, 6)) {
    envQmpCal.valid = false;
    return false;
  }

  uint32_t uP = ((uint32_t)raw[0] << 16) | ((uint32_t)raw[1] << 8) | (uint32_t)raw[2];
  uint32_t uT = ((uint32_t)raw[3] << 16) | ((uint32_t)raw[4] << 8) | (uint32_t)raw[5];
  if (uP == 0UL && uT == 0UL) return false;

  double dp = (double)((int32_t)uP - 8388608L);
  double dt = (double)((int32_t)uT - 8388608L);

  double tr = envQmpCal.a0 + envQmpCal.a1 * dt + envQmpCal.a2 * dt * dt;
  double pr = envQmpCal.b00
            + envQmpCal.bt1 * tr
            + envQmpCal.bp1 * dp
            + envQmpCal.b11 * tr * dp
            + envQmpCal.bt2 * tr * tr
            + envQmpCal.bp2 * dp * dp
            + envQmpCal.b12 * dp * tr * tr
            + envQmpCal.b21 * dp * dp * tr
            + envQmpCal.bp3 * dp * dp * dp;

  double hpa = pr / 100.0;
  double tC  = tr / 256.0;
  if (hpa < 250.0 || hpa > 1250.0 || isnan(hpa) || isnan(tC)) {
    return false;
  }

  outPresHpa = (float)hpa;
  outTempC   = (float)tC;
  return true;
}

// ============================================================================
// 3. ENV III PROBING, 1 HZ SAMPLING & HISTORY MANAGEMENT
// ============================================================================

// Probe M5Stack ENV III Unit (SHT30 @0x44 + QMP6988 @0x70) on active Grove I2C bus
bool probeEnvIIISensor() {
  if (groveBusOwner != GROVE_BUS_I2C) {
    envSht30Present   = false;
    envQmp6988Present = false;
    envSensorPresent  = false;
    return false;
  }

  envSht30Present = envI2cPing(ENV_SHT30_ADDR);
  if (envQmpCal.valid) {
    uint8_t cid = 0;
    if (!envI2cReadRegs(envQmpCal.addr, 0xD1, &cid, 1) || cid != ENV_QMP6988_CHIP_ID) {
      envQmpCal.valid = false;
    }
  }
  envQmp6988Present = envQmpCal.valid ? true : envQmp6988Init();
  envSensorPresent  = (envSht30Present || envQmp6988Present);
  return envSensorPresent;
}

// Read live sample from ENV III and append to 60-sample 1 Hz history buffers
bool recordEnvSensorSample() {
  if (groveBusOwner != GROVE_BUS_I2C) {
    envSensorPresent  = false;
    envSht30Present   = false;
    envQmp6988Present = false;
    return false;
  }

  bool gotSht = false;
  bool gotQmp = false;
  float shtT = envTempC, shtRh = envHumidityPct;
  float qmpP = envPressureHpa, qmpT = envTempC;

  if (envSht30Present || envI2cPing(ENV_SHT30_ADDR)) {
    gotSht = envSht30Read(shtT, shtRh);
    envSht30Present = gotSht;
  }

  if (envQmp6988Present || envQmp6988Init()) {
    gotQmp = envQmp6988Read(qmpP, qmpT);
    envQmp6988Present = gotQmp;
  }

  envSensorPresent = (gotSht || gotQmp);
  if (!envSensorPresent) {
    return false;
  }

  if (gotSht) {
    envTempC       = shtT;
    envHumidityPct = shtRh;
    envTempValid   = true;
    envHumValid    = true;
  } else if (gotQmp) {
    envTempC       = qmpT;
    envTempValid   = true;
  }

  if (gotQmp) {
    envPressureHpa = qmpP;
    envPresValid   = true;
  }

  if (envHistoryCount < ENV_HISTORY_MAX) {
    envTempHistoryC[envHistoryCount]   = envTempC;
    envHumHistory[envHistoryCount]     = envHumidityPct;
    envPresHistoryHpa[envHistoryCount] = envPressureHpa;
    envHistoryCount++;
  } else {
    for (uint8_t i = 0; i + 1 < ENV_HISTORY_MAX; i++) {
      envTempHistoryC[i]   = envTempHistoryC[i + 1];
      envHumHistory[i]     = envHumHistory[i + 1];
      envPresHistoryHpa[i] = envPresHistoryHpa[i + 1];
    }
    envTempHistoryC[ENV_HISTORY_MAX - 1]   = envTempC;
    envHumHistory[ENV_HISTORY_MAX - 1]     = envHumidityPct;
    envPresHistoryHpa[ENV_HISTORY_MAX - 1] = envPressureHpa;
  }

  return true;
}

static float envConvertTempDisplay(float tC) {
  if (envUnitMode == ENV_UNIT_IMP) return tC * 1.8f + 32.0f;
  return tC;
}

static float envConvertPresDisplay(float hPa) {
  if (envUnitMode == ENV_UNIT_MMHG) return hPa * 0.75006156f;
  return hPa;
}

static const char* envGetUnitModeBadge() {
  if (envUnitMode == ENV_UNIT_MMHG) return "mmHg";
  if (envUnitMode == ENV_UNIT_IMP)  return "F/hP";
  return "C/hP";
}

// Acquire Grove I2C when opening ENV sensor screen and run initial probe/sample
void enterEnvSensorScreen() {
  currentScreen = SCREEN_ENV_SENSOR;
  envGroveOwnedByApp = (groveBusOwner != GROVE_BUS_I2C);
  if (!tvOutEnabled) {
    cardputerAcquireGroveForI2C();
    if (probeEnvIIISensor()) {
      recordEnvSensorSample();
    }
  }
}

void exitEnvSensorScreen() {
  if (envGroveOwnedByApp && !extRtcPresent && !envSensorPresent && !is9DofImuPresent() && !tvOutEnabled) {
    if (settingPowerGps) {
      cardputerAcquireGroveForGpsUart();
    } else {
      cardputerReleaseGroveBus();
    }
  }
  envGroveOwnedByApp = false;
}

// ============================================================================
// 4. ENV SENSOR SCREEN RENDERER (ANALOGOUS TO TEMP. SENSOR)
// ============================================================================

void drawEnvSensorScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightModeBadge(envGetUnitModeBadge(), COLOR_ACCENT);

  // Legend row (y = 36)
  const char* metricTitle = "ENV III Temp";
  const char* metricUnit  = (envUnitMode == ENV_UNIT_IMP) ? "F" : "C";
  uint16_t    traceCol    = COLOR_GREEN;
  if (envActiveMetric == ENV_METRIC_HUM) {
    metricTitle = "ENV III Humidity";
    metricUnit  = "%RH";
    traceCol    = COLOR_ACCENT;
  } else if (envActiveMetric == ENV_METRIC_PRES) {
    metricTitle = "ENV III Pressure";
    metricUnit  = (envUnitMode == ENV_UNIT_MMHG) ? "mmHg" : "hPa";
    traceCol    = COLOR_WARN;
  }

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);
  canvas.fillRect(42, 33, 6, 6, envSensorPresent ? traceCol : COLOR_SUBTEXT);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.drawString(metricTitle, 52, 36);

  char unitBuf[12];
  snprintf(unitBuf, sizeof(unitBuf), "(%s)", metricUnit);
  canvas.setTextDatum(middle_right);
  canvas.setTextColor(traceCol, COLOR_BG);
  canvas.drawString(unitBuf, 234, 36);

  // Central plot box (same geometry as Temp. sensor)
  const int16_t gx = 42, gy = 45, gw = 192, gh = 115;
  canvas.fillRoundRect(gx, gy, gw, gh, 4, COLOR_TOPBAR);
  canvas.drawRoundRect(gx, gy, gw, gh, 4, COLOR_HEX_BORDER);

  const int16_t plotTop = gy + 8;
  const int16_t plotBot = gy + gh - 8;
  const int16_t plotMid = (plotTop + plotBot) / 2;

  if (!envSensorPresent || envHistoryCount == 0) {
    canvas.setTextDatum(middle_center);
    canvas.setFont(&fonts::Font2);
    canvas.setTextColor(COLOR_WARN, COLOR_TOPBAR);
    canvas.drawString(tvOutEnabled ? "TV OUT ON G1/G2" : "ENV III NOT FOUND", gx + gw / 2, gy + 36);

    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    canvas.drawString("Connect M5 ENV III Unit", gx + gw / 2, gy + 62);
    canvas.drawString("Grove G1=SCL / G2=SDA", gx + gw / 2, gy + 78);
    canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
    canvas.drawString("SHT30 0x44 | QMP6988 0x70", gx + gw / 2, gy + 96);
  } else {
    // Extract active series and auto-scale Y axis
    float curVal = 0.0f;
    float minSpan = 1.0f;
    if (envActiveMetric == ENV_METRIC_TEMP) {
      curVal  = envConvertTempDisplay(envTempC);
      minSpan = (envUnitMode == ENV_UNIT_IMP) ? 1.8f : 1.0f;
    } else if (envActiveMetric == ENV_METRIC_HUM) {
      curVal  = envHumidityPct;
      minSpan = 4.0f;
    } else {
      curVal  = envConvertPresDisplay(envPressureHpa);
      minSpan = (envUnitMode == ENV_UNIT_MMHG) ? 1.5f : 2.0f;
    }

    float minVal = curVal;
    float maxVal = curVal;
    for (uint8_t i = 0; i < envHistoryCount; i++) {
      float v = (envActiveMetric == ENV_METRIC_TEMP)
                  ? envConvertTempDisplay(envTempHistoryC[i])
                  : ((envActiveMetric == ENV_METRIC_HUM)
                       ? envHumHistory[i]
                       : envConvertPresDisplay(envPresHistoryHpa[i]));
      if (v < minVal) minVal = v;
      if (v > maxVal) maxVal = v;
    }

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
    if (envActiveMetric == ENV_METRIC_HUM) {
      if (minVal < 0.0f) minVal = 0.0f;
      if (maxVal > 100.0f) maxVal = 100.0f;
    }
    float midVal = (minVal + maxVal) * 0.5f;

    // Dotted horizontal grid
    for (int16_t x = gx + 4; x < gx + gw - 4; x += 6) {
      canvas.drawPixel(x, plotTop, COLOR_HEX_BORDER);
      canvas.drawPixel(x, plotMid, COLOR_HEX_BORDER);
      canvas.drawPixel(x, plotBot, COLOR_HEX_BORDER);
    }

    // Left Y-axis numeric labels
    char scaleBuf[12];
    const char* fmt = (envActiveMetric == ENV_METRIC_PRES && envUnitMode != ENV_UNIT_MMHG) ? "%.0f" : "%.1f";
    canvas.setTextDatum(middle_right);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    snprintf(scaleBuf, sizeof(scaleBuf), fmt, maxVal);
    canvas.drawString(scaleBuf, gx - 4, plotTop);
    snprintf(scaleBuf, sizeof(scaleBuf), fmt, midVal);
    canvas.drawString(scaleBuf, gx - 4, plotMid);
    snprintf(scaleBuf, sizeof(scaleBuf), fmt, minVal);
    canvas.drawString(scaleBuf, gx - 4, plotBot);

    // Plot curve
    const int16_t plotLeft  = gx + 5;
    const int16_t plotRight = gx + gw - 5;
    const float denom = maxVal - minVal;
    uint8_t denomIdx = (envHistoryCount > 1) ? (uint8_t)(envHistoryCount - 1) : 1;

    int16_t prevPx = plotLeft;
    int16_t prevPy = plotMid;
    for (uint8_t i = 0; i < envHistoryCount; i++) {
      float v = (envActiveMetric == ENV_METRIC_TEMP)
                  ? envConvertTempDisplay(envTempHistoryC[i])
                  : ((envActiveMetric == ENV_METRIC_HUM)
                       ? envHumHistory[i]
                       : envConvertPresDisplay(envPresHistoryHpa[i]));
      float norm = (denom > 1e-4f) ? ((v - minVal) / denom) : 0.5f;
      if (norm < 0.0f) norm = 0.0f;
      if (norm > 1.0f) norm = 1.0f;

      int16_t px = (envHistoryCount == 1)
                     ? (int16_t)((plotLeft + plotRight) / 2)
                     : (int16_t)(plotLeft + ((int32_t)i * (plotRight - plotLeft)) / denomIdx);
      int16_t py = (int16_t)(plotBot - (int16_t)(norm * (float)(plotBot - plotTop) + 0.5f));

      if (i > 0) {
        canvas.drawLine(prevPx, prevPy, px, py, traceCol);
        canvas.drawLine(prevPx, prevPy - 1, px, py - 1, traceCol);
      }
      prevPx = px;
      prevPy = py;
    }
    canvas.fillCircle(prevPx, prevPy, 3, traceCol);
  }

  // Bottom 3 interactive metric cards: TEMP, HUM, PRES (matching Temp. sensor layout)
  const char* cardTitles[3] = {
    (envUnitMode == ENV_UNIT_IMP) ? "TEMP F" : "TEMP C",
    "HUM %",
    (envUnitMode == ENV_UNIT_MMHG) ? "mmHg" : "hPa"
  };
  const char* cardFooters[3] = {
    envSht30Present ? "SHT30" : (envQmp6988Present ? "QMP6988" : "OFF"),
    envSht30Present ? "SHT30" : "OFF",
    envQmp6988Present ? "QMP6988" : "OFF"
  };
  const uint16_t cardAccents[3] = { COLOR_GREEN, COLOR_ACCENT, COLOR_WARN };

  char valBufs[3][12];
  if (envSensorPresent && envTempValid) {
    snprintf(valBufs[0], sizeof(valBufs[0]), "%.1f", envConvertTempDisplay(envTempC));
  } else {
    snprintf(valBufs[0], sizeof(valBufs[0]), "--.-");
  }
  if (envSht30Present && envHumValid) {
    snprintf(valBufs[1], sizeof(valBufs[1]), "%.1f", envHumidityPct);
  } else {
    snprintf(valBufs[1], sizeof(valBufs[1]), "--.-");
  }
  if (envQmp6988Present && envPresValid) {
    float pDisp = envConvertPresDisplay(envPressureHpa);
    snprintf(valBufs[2], sizeof(valBufs[2]), (envUnitMode == ENV_UNIT_MMHG) ? "%.1f" : "%.0f", pDisp);
  } else {
    snprintf(valBufs[2], sizeof(valBufs[2]), "----");
  }

  for (uint8_t m = 0; m < 3; m++) {
    int16_t bx = (int16_t)(6 + m * 77);
    int16_t by = 166;
    int16_t bw = 74;
    int16_t bh = 68;
    bool active = ((uint8_t)envActiveMetric == m);
    uint16_t fillCol = active ? COLOR_HEX_ACTIVE : COLOR_HEX_FILL;
    uint16_t bordCol = active ? cardAccents[m] : COLOR_HEX_BORDER;

    canvas.fillRoundRect(bx, by, bw, bh, 6, fillCol);
    canvas.drawRoundRect(bx, by, bw, bh, 6, bordCol);

    canvas.setTextDatum(top_center);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(active ? cardAccents[m] : COLOR_SUBTEXT, fillCol);
    canvas.drawString(cardTitles[m], bx + bw / 2, by + 6);

    canvas.setTextDatum(middle_center);
    canvas.setFont(&fonts::Font4);
    canvas.setTextColor(active ? COLOR_TEXT : COLOR_SUBTEXT, fillCol);
    canvas.drawString(valBufs[m], bx + bw / 2, by + 35);

    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(envSensorPresent ? cardAccents[m] : COLOR_SUBTEXT, fillCol);
    canvas.drawString(cardFooters[m], bx + bw / 2, by + 56);
  }
}

void handleEnvSensorScreenTap(int16_t x, int16_t y) {
  // Top-left X -> return to main menu
  if (x <= 44 && y <= 34) {
    exitEnvSensorScreen();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  // Top-right badge -> cycle unit mode (C/hPa -> C/mmHg -> F/hPa)
  if (x >= 184 && y <= 34) {
    envUnitMode = (EnvUnitMode)(((uint8_t)envUnitMode + 1U) % 3U);
    renderCurrentScreen();
    return;
  }
  // Tap center plot when disconnected -> force re-probe Grove I2C
  if (!envSensorPresent && y >= 45 && y <= 160) {
    if (!tvOutEnabled) {
      cardputerAcquireGroveForI2C();
      if (probeEnvIIISensor()) {
        recordEnvSensorSample();
      }
    }
    renderCurrentScreen();
    return;
  }
  // Bottom 3 cards -> select Temperature, Humidity, or Pressure graph
  if (y >= 164) {
    if (x < 82) {
      envActiveMetric = ENV_METRIC_TEMP;
    } else if (x < 158) {
      envActiveMetric = ENV_METRIC_HUM;
    } else {
      envActiveMetric = ENV_METRIC_PRES;
    }
    renderCurrentScreen();
    return;
  }
}

void handleEnvSensorKey(const CardputerKeyEvent &ev) {
  char ch = (ev.code >= 32 && ev.code <= 126) ? (char)ev.code : '\0';
  if (ev.code == CP_KEY_LEFT) {
    envActiveMetric = (EnvMetricView)(((uint8_t)envActiveMetric + 2U) % 3U);
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_RIGHT) {
    envActiveMetric = (EnvMetricView)(((uint8_t)envActiveMetric + 1U) % 3U);
    renderCurrentScreen();
    return;
  }
  if (ch == '1') {
    envActiveMetric = ENV_METRIC_TEMP;
    renderCurrentScreen();
    return;
  }
  if (ch == '2') {
    envActiveMetric = ENV_METRIC_HUM;
    renderCurrentScreen();
    return;
  }
  if (ch == '3') {
    envActiveMetric = ENV_METRIC_PRES;
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_ENTER || ch == 'u' || ch == 'U' || ch == ' ') {
    envUnitMode = (EnvUnitMode)(((uint8_t)envUnitMode + 1U) % 3U);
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

#endif // APP_ENV_SENSOR_H
