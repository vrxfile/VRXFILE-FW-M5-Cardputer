#ifndef APP_STEP_COUNTER_H
#define APP_STEP_COUNTER_H

// ============================================================================
// STEP COUNTER MODULE (SCREEN_STEPS)
// M5Stack Cardputer pedometer driven by M5Stack 9-DoF IMU Unit (BMI270) on
// Grove HY2.0-4P Port.A (G1=SCL, G2=SDA). Uses stationary-safe cadence-validated
// step detection and periodic Flash NVS persistence.
// ============================================================================

// Periodic save of step counter to Flash (every 10 minutes or on reset)
void saveStepCountToFlash(bool force) {
  lastStepSaveMs = millis();
  if (!force && stepCount == lastSavedStepCount) return;
  if (!settingsPrefs.begin("watch_cfg", false)) return;
  settingsPrefs.putULong("step_cnt", stepCount);
  settingsPrefs.end();
  lastSavedStepCount = stepCount;
}

// Stationary-safe step detector runtime state (prevents phantom steps on desk)
static bool     stepFilterSeeded      = false;
static float    stepValleyDynAcc      = 0.0f;
static uint8_t  stepPendingCount      = 0;
static bool     stepWalkingConfirmed  = false;
static uint32_t stepLastCandidateMs   = 0;
static bool     stepsGroveOwnedByApp  = false;

static const uint8_t  STEP_CONFIRM_MIN_STEPS   = 3;
static const uint32_t STEP_CADENCE_MIN_MS      = 280UL;
static const uint32_t STEP_CADENCE_MAX_MS      = 1600UL;
static const float    STEP_PEAK_THRESHOLD_G    = 0.20f;
static const float    STEP_VALLEY_THRESHOLD_G  = 0.05f;
static const float    STEP_SWING_MIN_G         = 0.24f;

static void resetStepDetectorRuntimeState() {
  stepFilterSeeded     = false;
  stepPeakActive       = false;
  stepValleyDynAcc     = 0.0f;
  stepPendingCount     = 0;
  stepWalkingConfirmed = false;
}

// Reset step counter and persist zero immediately
void resetStepCounter() {
  stepCount     = 0;
  stepCountBase = 0;
  resetStepDetectorRuntimeState();
  saveStepCountToFlash(true);
}

// Stationary-safe, cadence-validated step detector fed by BMI270 3-axis accel (g)
void processStepDetectorSample(float gx, float gy, float gz, uint32_t sampleMs) {
  float mag = sqrtf(gx * gx + gy * gy + gz * gz);
  if (mag < 0.35f || mag > 4.50f) return;

  if (!stepFilterSeeded) {
    stepBaselineMag     = mag;
    stepFilteredMag     = mag;
    stepFilterSeeded    = true;
    stepPeakActive      = false;
    stepValleyDynAcc    = 0.0f;
    stepLastCandidateMs = sampleMs;
    return;
  }

  stepBaselineMag = stepBaselineMag * 0.96f + mag * 0.04f;
  stepFilteredMag = stepFilteredMag * 0.65f + mag * 0.35f;
  float dynAcc = stepFilteredMag - stepBaselineMag;

  // Expire unconfirmed candidate steps after walking cadence timeout
  if ((stepPendingCount > 0 || stepWalkingConfirmed) &&
      (uint32_t)(sampleMs - stepLastCandidateMs) > STEP_CADENCE_MAX_MS) {
    stepPendingCount     = 0;
    stepWalkingConfirmed = false;
  }

  if (!stepPeakActive && dynAcc < stepValleyDynAcc) {
    stepValleyDynAcc = dynAcc;
  }

  if (!stepPeakActive &&
      dynAcc > STEP_PEAK_THRESHOLD_G &&
      (dynAcc - stepValleyDynAcc) >= STEP_SWING_MIN_G &&
      (uint32_t)(sampleMs - lastStepDetectMs) >= STEP_CADENCE_MIN_MS) {
    stepPeakActive   = true;
    lastStepDetectMs = sampleMs;

    if (stepWalkingConfirmed) {
      stepCount++;
    } else {
      if (stepPendingCount > 0 && (uint32_t)(sampleMs - stepLastCandidateMs) > STEP_CADENCE_MAX_MS) {
        stepPendingCount = 0;
      }
      stepPendingCount++;
      if (stepPendingCount >= STEP_CONFIRM_MIN_STEPS) {
        stepCount += stepPendingCount;
        stepPendingCount     = 0;
        stepWalkingConfirmed = true;
      }
    }
    stepLastCandidateMs = sampleMs;
  } else if (stepPeakActive && dynAcc < STEP_VALLEY_THRESHOLD_G) {
    stepPeakActive   = false;
    stepValleyDynAcc = dynAcc;
  }
}

// Background 9-DoF IMU (BMI270) step counter & Accel. sensor sampler (25 Hz when connected)
void updateStepCounter() {
  if (tvOutEnabled || groveBusOwner != GROVE_BUS_I2C || !imuBmi270Ready) return;

  uint32_t now = millis();
  if (now - lastStepPollMs < 40UL) return; // 25 Hz ODR polling
  lastStepPollMs = now;

  float gx = 0.0f, gy = 0.0f, gz = 1.0f;
  if (!pollBmi270AccelG(gx, gy, gz)) return;

  currentAccelX = gx * GRAVITY_MPS2;
  currentAccelY = gy * GRAVITY_MPS2;
  currentAccelZ = gz * GRAVITY_MPS2;

  uint32_t accelSamplePeriod = (currentScreen == SCREEN_ACCEL) ? 200UL : 1000UL;
  if (now - lastAccelSampleMs >= accelSamplePeriod) {
    lastAccelSampleMs = now;
    recordAccelSample(currentAccelX, currentAccelY, currentAccelZ);
  }

  uint32_t prevSteps = stepCount;
  processStepDetectorSample(gx, gy, gz, now);

  // Immediately refresh Steps screen when a new step is counted
  if (stepCount != prevSteps && currentScreen == SCREEN_STEPS && blState != BL_STATE_OFF) {
    renderCurrentScreen();
  }

  // Automatically save step count to Flash every 10 minutes
  if (now - lastStepSaveMs >= STEP_SAVE_INTERVAL_MS) {
    saveStepCountToFlash(false);
  }
}

void enterStepsScreen() {
  currentScreen = SCREEN_STEPS;
  stepsGroveOwnedByApp = (groveBusOwner != GROVE_BUS_I2C);
  if (!tvOutEnabled) {
    cardputerAcquireGroveForI2C();
    probe9DofImuSensor();
  }
}

void exitStepsScreen() {
  saveStepCountToFlash(false);
  if (stepsGroveOwnedByApp && !extRtcPresent && !envSensorPresent && !imu9dofPresent && !tvOutEnabled) {
    if (settingPowerGps) {
      cardputerAcquireGroveForGpsUart();
    } else {
      cardputerReleaseGroveBus();
    }
  }
  stepsGroveOwnedByApp = false;
}

// Digit 0 icon in top-right corner to reset step counter
void drawTopRightZeroIcon() {
  canvas.fillRoundRect(204, 2, 32, 24, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(204, 2, 32, 24, 6, COLOR_WARN);

  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_WARN, COLOR_HEX_FILL);
  canvas.drawString("0", 220, 14);
}

// Draw Step counter screen (SCREEN_STEPS)
void drawStepsScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightZeroIcon();

  canvas.setTextDatum(top_center);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  canvas.drawString("STEP COUNTER", 120, 42);

  canvas.drawCircle(120, 134, 62, COLOR_HEX_BORDER);
  canvas.drawCircle(120, 134, 58, imuBmi270Ready ? COLOR_GREEN : COLOR_ACCENT);

  char stepBuf[16];
  snprintf(stepBuf, sizeof(stepBuf), "%" PRIu32, stepCount);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font6);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.drawString(stepBuf, 120, 128);

  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_GREEN, COLOR_BG);
  canvas.drawString("steps", 120, 166);

  canvas.setTextDatum(bottom_center);
  canvas.setFont(&fonts::Font0);
  if (tvOutEnabled) {
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    canvas.drawString("TV Out active on G1/G2", 120, 228);
  } else if (imuBmi270Ready) {
    canvas.setTextColor(COLOR_GREEN, COLOR_BG);
    canvas.drawString("BMI270 Pedometer (G1/G2)", 120, 228);
  } else if (imuBmi270Present && imuBmi270NeedsInit) {
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    canvas.drawString("BMI270 Needs SparkFun Lib", 120, 228);
  } else {
    canvas.setTextColor(COLOR_RED, COLOR_BG);
    canvas.drawString("9-DoF IMU Not Found (G1/G2)", 120, 228);
  }
}

// Handle touch tap on Step counter screen (SCREEN_STEPS)
void handleStepsScreenTap(int16_t x, int16_t y) {
  if (x <= 44 && y <= 34) {
    exitStepsScreen();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }

  if (x >= 196 && y <= 34) {
    resetStepCounter();
    renderCurrentScreen();
    return;
  }

  // Tap center circle when IMU disconnected -> re-probe Grove I2C
  if (!imuBmi270Ready && y >= 70 && y <= 200) {
    if (!tvOutEnabled) {
      cardputerAcquireGroveForI2C();
      probe9DofImuSensor();
    }
    renderCurrentScreen();
    return;
  }
}

void handleStepsKey(const CardputerKeyEvent &ev) {
  char ch = (ev.code >= 32 && ev.code <= 126) ? (char)ev.code : '\0';
  if (ch == '0' || ch == 'c' || ch == 'C') {
    resetStepCounter();
    renderCurrentScreen();
    return;
  }
  if (ch == 'r' || ch == 'R') {
    if (!tvOutEnabled) {
      cardputerAcquireGroveForI2C();
      probe9DofImuSensor();
    }
    renderCurrentScreen();
    return;
  }
}

#endif // APP_STEP_COUNTER_H
