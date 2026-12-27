#ifndef APP_BT_MOUSE_H
#define APP_BT_MOUSE_H

// ============================================================================
// BLUETOOTH MOUSE MODULE (BLE HID MOUSE, CARDPUTER KEYBOARD CURSOR & WHEEL)
// ============================================================================

#define BLE_HID_APPEARANCE_MOUSE    0x03C2
#define BT_MOUSE_BTN_LEFT           0x01
#define BT_MOUSE_BTN_RIGHT          0x02
#define BT_MOUSE_BTN_MIDDLE         0x04
#define BT_MOUSE_DEADZONE_DEG       5.0f
#define BT_MOUSE_REPORT_INTERVAL_MS 25UL
#define BT_MOUSE_UI_INTERVAL_MS     80UL
#define BT_MOUSE_WHEEL_DRAG_STEP_PX 12

// Standard USB HID 1.11 Mouse Report Descriptor (52 bytes: 3 buttons + X + Y + Wheel, Report ID 1)
static const uint8_t BLE_HID_MOUSE_REPORT_MAP[] = {
  0x05, 0x01,       // Usage Page (Generic Desktop)
  0x09, 0x02,       // Usage (Mouse)
  0xA1, 0x01,       // Collection (Application)
  0x85, 0x01,       //   Report ID (1)
  0x09, 0x01,       //   Usage (Pointer)
  0xA1, 0x00,       //   Collection (Physical)
  0x05, 0x09,       //     Usage Page (Buttons)
  0x19, 0x01,       //     Usage Minimum (1 - Left)
  0x29, 0x03,       //     Usage Maximum (3 - Middle)
  0x15, 0x00,       //     Logical Minimum (0)
  0x25, 0x01,       //     Logical Maximum (1)
  0x95, 0x03,       //     Report Count (3)
  0x75, 0x01,       //     Report Size (1)
  0x81, 0x02,       //     Input (Data, Variable, Absolute)
  0x95, 0x01,       //     Report Count (1)
  0x75, 0x05,       //     Report Size (5)
  0x81, 0x01,       //     Input (Constant) - 5-bit button padding
  0x05, 0x01,       //     Usage Page (Generic Desktop)
  0x09, 0x30,       //     Usage (X)
  0x09, 0x31,       //     Usage (Y)
  0x09, 0x38,       //     Usage (Wheel)
  0x15, 0x81,       //     Logical Minimum (-127)
  0x25, 0x7F,       //     Logical Maximum (+127)
  0x75, 0x08,       //     Report Size (8)
  0x95, 0x03,       //     Report Count (3)
  0x81, 0x06,       //     Input (Data, Variable, Relative)
  0xC0,             //   End Collection (Physical)
  0xC0              // End Collection (Application)
};

BLEServer* bleHidMouseServer          = NULL;
BLEHIDDevice* bleHidMouseDevice       = NULL;
BLECharacteristic* bleHidMouseInput   = NULL;
volatile bool bleHidMouseConnected    = false;
volatile bool bleHidMouseUiDirty      = false;
bool btMouseWifiPaused                = false;
bool btMouseWifiWasConnected          = false;
float btMouseZeroX                    = 0.0f;
float btMouseZeroY                    = 0.0f;
int8_t btMouseLastDx                  = 0;
int8_t btMouseLastDy                  = 0;
int8_t btMouseLastWheel               = 0;
uint8_t btMouseLastButtons            = 0;
char btMouseLastAction[20]            = "Ready";
uint32_t lastBtMouseReportMs          = 0;
uint32_t lastBtMouseUiDrawMs          = 0;
bool btMouseWheelDragging             = false;
int16_t btMouseWheelLastY             = -1;
int16_t btMouseWheelAccumY            = 0;
bool btMouseWheelDraggedSteps         = false;
int16_t btMouseWheelVisualPos         = 0;
int32_t btMouseWheelTotal             = 0;

class BleHidMouseServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    (void)pServer;
    bleHidMouseConnected = true;
#if defined(CONFIG_BLUEDROID_ENABLED)
    if (bleHidMouseInput != NULL) {
      BLE2902* desc = (BLE2902*)bleHidMouseInput->getDescriptorByUUID(BLEUUID((uint16_t)0x2902));
      if (desc != NULL) {
        desc->setNotifications(true);
      }
    }
#endif
    bleHidMouseUiDirty = true;
  }

  void onDisconnect(BLEServer* pServer) {
    bleHidMouseConnected = false;
    bleHidMouseUiDirty = true;
    if (bleHidMouseActive && pServer != NULL) {
      pServer->startAdvertising();
    }
  }
};

static BleHidMouseServerCallbacks bleHidMouseServerCb;
static BLESecurity bleHidMouseSecurity;

// Pending keyboard-driven HID mouse velocity step (driven by 56-key matrix Arrows/WASD)
int8_t btMouseKeyDx = 0;
int8_t btMouseKeyDy = 0;

// Reset Cardputer BLE mouse cursor delta & wheel counter
void recenterBtMouseTilt() {
  btMouseKeyDx  = 0;
  btMouseKeyDy  = 0;
  btMouseLastDx = 0;
  btMouseLastDy = 0;
  strncpy(btMouseLastAction, "Zeroed", sizeof(btMouseLastAction) - 1);
  btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
}

// Send raw 4-byte Bluetooth HID Mouse report: [buttons, dx, dy, wheel]
void sendBleHidMouseReport(uint8_t buttons, int8_t dx, int8_t dy, int8_t wheel) {
  btMouseLastButtons = buttons;
  btMouseLastDx      = dx;
  btMouseLastDy      = dy;
  btMouseLastWheel   = wheel;
  if (bleHidMouseActive && bleHidMouseConnected && bleHidMouseInput != NULL) {
    uint8_t rep[4] = {
      (uint8_t)(buttons & 0x07),
      (uint8_t)dx,
      (uint8_t)dy,
      (uint8_t)wheel
    };
    bleHidMouseInput->setValue(rep, sizeof(rep));
    bleHidMouseInput->notify();
  }
}

// Inject a keyboard cursor nudge from Cardputer arrows/WASD
void nudgeBtMouseKeyboard(int8_t dx, int8_t dy) {
  btMouseKeyDx = dx;
  btMouseKeyDy = dy;
  snprintf(btMouseLastAction, sizeof(btMouseLastAction), "Move %+d,%+d", (int)dx, (int)dy);
  sendBleHidMouseReport(0x00, dx, dy, 0);
  bleHidMouseUiDirty = true;
}

// Send single mouse button click (Left / Middle / Right)
void sendBleHidMouseClick(uint8_t buttonMask, const char* label) {
  strncpy(btMouseLastAction, label, sizeof(btMouseLastAction) - 1);
  btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
  sendBleHidMouseReport(buttonMask, 0, 0, 0);
  delay(18);
  sendBleHidMouseReport(0x00, 0, 0, 0);
}

// Send double Left mouse click (two crisp press-release pulses)
void sendBleHidMouseDoubleClickLeft() {
  strncpy(btMouseLastAction, "2x Left", sizeof(btMouseLastAction) - 1);
  btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
  sendBleHidMouseReport(BT_MOUSE_BTN_LEFT, 0, 0, 0);
  delay(18);
  sendBleHidMouseReport(0x00, 0, 0, 0);
  delay(65);
  sendBleHidMouseReport(BT_MOUSE_BTN_LEFT, 0, 0, 0);
  delay(18);
  sendBleHidMouseReport(0x00, 0, 0, 0);
}

// Send scroll wheel step (+1 = up, -1 = down) and advance visual wheel ridges
void sendBleHidMouseWheel(int8_t wheelStep) {
  if (wheelStep == 0) return;
  btMouseWheelTotal += wheelStep;
  btMouseWheelVisualPos = (int16_t)((btMouseWheelVisualPos - wheelStep * 3) % 12);
  if (btMouseWheelVisualPos < 0) btMouseWheelVisualPos += 12;
  snprintf(btMouseLastAction, sizeof(btMouseLastAction),
           (wheelStep > 0) ? "Wheel +%d" : "Wheel %d", (int)wheelStep);
  sendBleHidMouseReport(0x00, 0, 0, wheelStep);
}

// Disconnect host, stop advertising, deinit BLE HID Mouse, and restore Wi-Fi STA
void stopBleHidMouse() {
  bleHidMouseStartPending  = false;
  bleHidMouseActive        = false;
  btMouseWheelDragging     = false;
  btMouseWheelLastY        = -1;
  btMouseWheelAccumY       = 0;
  btMouseWheelDraggedSteps = false;

  if (bleHidMouseConnected && bleHidMouseInput != NULL) {
    uint8_t releaseRep[4] = {0, 0, 0, 0};
    bleHidMouseInput->setValue(releaseRep, sizeof(releaseRep));
    bleHidMouseInput->notify();
    delay(15);
  }

  if (BLEDevice::getInitialized()) {
    BLEDevice::stopAdvertising();
    if (bleHidMouseServer != NULL && bleHidMouseServer->getConnectedCount() > 0) {
      bleHidMouseServer->disconnect(bleHidMouseServer->getConnId());
      delay(60);
    }
  }

  if (bleHidMouseServer != NULL) {
    bleHidMouseServer->setCallbacks(NULL);
  }
  bleHidMouseServer    = NULL;
  bleHidMouseInput     = NULL;
  bleHidMouseConnected = false;
  bleHidMouseUiDirty   = false;
  btMouseLastButtons   = 0;
  btMouseLastDx        = 0;
  btMouseLastDy        = 0;
  btMouseLastWheel     = 0;

  if (BLEDevice::getInitialized()) {
    BLEDevice::deinit(false);
    delay(80);
  }
  bleStackInitialized = false;

  if (bleHidMouseDevice != NULL) {
    delete bleHidMouseDevice;
    bleHidMouseDevice = NULL;
  }

  if (btMouseWifiPaused) {
    btMouseWifiPaused = false;
    if (settingWifiEnabled) {
      WiFi.mode(WIFI_STA);
      WiFi.setSleep(false);
      delay(40);
      if (btMouseWifiWasConnected) {
        btMouseWifiWasConnected = false;
        WiFi.reconnect();
      }
    } else {
      btMouseWifiWasConnected = false;
    }
  }
}

// Schedule deferred BLE HID Mouse bring-up after stopping touch vibration and painting UI
void requestBleHidMouseStart() {
  stopTouchVibrationNow();
  bleHidMouseActive        = false;
  bleHidMouseConnected     = false;
  bleHidMouseUiDirty       = false;
  btMouseWheelDragging     = false;
  btMouseWheelLastY        = -1;
  btMouseWheelAccumY       = 0;
  btMouseWheelDraggedSteps = false;
  btMouseWheelVisualPos    = 0;
  btMouseWheelTotal        = 0;
  btMouseLastButtons       = 0;
  btMouseLastDx            = 0;
  btMouseLastDy            = 0;
  btMouseLastWheel         = 0;
  btMouseZeroX             = 0.0f;
  btMouseZeroY             = 0.0f;
  btMouseKeyDx             = 0;
  btMouseKeyDy             = 0;
  strncpy(btMouseLastAction, "Starting...", sizeof(btMouseLastAction) - 1);
  btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
  bleHidMouseStartPending  = true;
}

// Start Bluetooth HID Mouse mode (pauses Wi-Fi for DRAM/RF safety, full NULL guards)
void startBleHidMouse() {
  bleHidMouseStartPending = false;
  stopTouchVibrationNow();
  if (currentScreen != SCREEN_BT_MOUSE) return;

  stopBluetoothScan();
  if (bleHidKbActive || bleHidKbStartPending) {
    stopBleHidKeyboard();
  }
  if (wifiBgScanning) {
    WiFi.scanDelete();
    wifiBgScanning = false;
  }

  // Pause Wi-Fi STA while BLE HID is active: frees ~65 KB internal DRAM and avoids radio/coex aborts
  if (!btMouseWifiPaused) {
    btMouseWifiWasConnected = (WiFi.status() == WL_CONNECTED);
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_OFF);
    btMouseWifiPaused = true;
    delay(50);
  }

  if (BLEDevice::getInitialized()) {
    BLEDevice::stopAdvertising();
    BLEDevice::deinit(false);
    delay(80);
  }

  BLEDevice::init("Cardputer Mouse");
  delay(50);
  bleStackInitialized = BLEDevice::getInitialized();
  if (!bleStackInitialized) {
    stopBleHidMouse();
    strncpy(btMouseLastAction, "BLE Init Err", sizeof(btMouseLastAction) - 1);
    btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
    if (currentScreen == SCREEN_BT_MOUSE) renderCurrentScreen();
    return;
  }

  // Enable LE Secure Connections + Bonding required by Android 13/14, Windows, iOS, macOS, and Linux HID hosts
#if defined(ESP_LE_AUTH_REQ_SC_BOND)
  bleHidMouseSecurity.setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
#else
  bleHidMouseSecurity.setAuthenticationMode(ESP_LE_AUTH_BOND);
#endif
  bleHidMouseSecurity.setCapability(ESP_IO_CAP_NONE);
  bleHidMouseSecurity.setKeySize(16);
  bleHidMouseSecurity.setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
  bleHidMouseSecurity.setRespEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
#if defined(CONFIG_BLUEDROID_ENABLED)
  esp_ble_gap_config_local_icon(BLE_HID_APPEARANCE_MOUSE);
#endif

  bleHidMouseServer = BLEDevice::createServer();
  if (bleHidMouseServer == NULL) {
    stopBleHidMouse();
    strncpy(btMouseLastAction, "BLE Srv Err", sizeof(btMouseLastAction) - 1);
    btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
    if (currentScreen == SCREEN_BT_MOUSE) renderCurrentScreen();
    return;
  }
  bleHidMouseServer->setCallbacks(&bleHidMouseServerCb);

  bleHidMouseDevice = new BLEHIDDevice(bleHidMouseServer);
  if (bleHidMouseDevice == NULL) {
    stopBleHidMouse();
    strncpy(btMouseLastAction, "BLE HID Err", sizeof(btMouseLastAction) - 1);
    btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
    if (currentScreen == SCREEN_BT_MOUSE) renderCurrentScreen();
    return;
  }

  bleHidMouseInput = bleHidMouseDevice->inputReport(1);
  if (bleHidMouseInput == NULL) {
    stopBleHidMouse();
    strncpy(btMouseLastAction, "BLE Rep Err", sizeof(btMouseLastAction) - 1);
    btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
    if (currentScreen == SCREEN_BT_MOUSE) renderCurrentScreen();
    return;
  }

  // Version-agnostic raw buffer setValue avoids Core 2.x std::string vs Core 3.x String conflicts
  BLECharacteristic* pMfg = bleHidMouseDevice->manufacturer();
  if (pMfg != NULL) {
    pMfg->setValue((uint8_t*)"VRXFILE", 7);
  }
  bleHidMouseDevice->pnp(0x02, 0xE502, 0xA112, 0x0210);
  bleHidMouseDevice->hidInfo(0x00, 0x01);
  bleHidMouseDevice->reportMap((uint8_t*)BLE_HID_MOUSE_REPORT_MAP, sizeof(BLE_HID_MOUSE_REPORT_MAP));
  // Set initial battery level BEFORE startServices() to avoid premature notify() during startup
  bleHidMouseDevice->setBatteryLevel((uint8_t)constrain(batteryPercent, 0, 100));
  bleHidMouseDevice->startServices();
  delay(30);

  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  BLEService* pHidSvc = bleHidMouseDevice->hidService();
  if (pAdvertising == NULL || pHidSvc == NULL) {
    stopBleHidMouse();
    strncpy(btMouseLastAction, "BLE Adv Err", sizeof(btMouseLastAction) - 1);
    btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
    if (currentScreen == SCREEN_BT_MOUSE) renderCurrentScreen();
    return;
  }
  pAdvertising->setAppearance(BLE_HID_APPEARANCE_MOUSE);
  pAdvertising->addServiceUUID(pHidSvc->getUUID());
  pAdvertising->setScanResponse(true);
#if defined(CONFIG_BLUEDROID_ENABLED)
  pAdvertising->setAdvertisementType(ADV_TYPE_IND);
#endif
  pAdvertising->setMinInterval(0x20);
  pAdvertising->setMaxInterval(0x40);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMaxPreferred(0x12);

  // Explicit <=31-byte Android/iOS-compliant primary ADV + scan response
  BLEAdvertisementData advData;
  advData.setFlags(0x06);
  advData.setAppearance(BLE_HID_APPEARANCE_MOUSE);
  advData.setCompleteServices(BLEUUID((uint16_t)0x1812));
  advData.setName("Cardputer Mouse");

  BLEAdvertisementData scanRespData;
  scanRespData.setName("Cardputer Mouse");
  scanRespData.setAppearance(BLE_HID_APPEARANCE_MOUSE);
  scanRespData.setCompleteServices(BLEUUID((uint16_t)0x1812));

  pAdvertising->setAdvertisementData(advData);
  pAdvertising->setScanResponseData(scanRespData);
  delay(20);
  pAdvertising->start();

  bleHidMouseActive        = true;
  bleHidMouseConnected     = false;
  bleHidMouseUiDirty       = false;
  btMouseZeroX             = 0.0f;
  btMouseZeroY             = 0.0f;
  btMouseKeyDx             = 0;
  btMouseKeyDy             = 0;
  lastBtMouseReportMs      = millis();
  lastBtMouseUiDrawMs      = millis();
  strncpy(btMouseLastAction, "WASD/Arrows", sizeof(btMouseLastAction) - 1);
  btMouseLastAction[sizeof(btMouseLastAction) - 1] = '\0';
  if (currentScreen == SCREEN_BT_MOUSE) {
    renderCurrentScreen();
  }
}

// Periodic UI refresh for Cardputer keyboard-driven BLE HID Mouse
void updateBluetoothMouse() {
  if (!bleHidMouseActive || currentScreen != SCREEN_BT_MOUSE) return;

  uint32_t now = millis();
  if (now - lastBtMouseReportMs >= BT_MOUSE_REPORT_INTERVAL_MS) {
    lastBtMouseReportMs = now;
    if (btMouseKeyDx != 0 || btMouseKeyDy != 0) {
      btMouseLastDx = btMouseKeyDx;
      btMouseLastDy = btMouseKeyDy;
      btMouseKeyDx = 0;
      btMouseKeyDy = 0;
      lastTouchMs = now;
      bleHidMouseUiDirty = true;
    }
  }

  if (bleHidMouseUiDirty && blState != BL_STATE_OFF && (now - lastBtMouseUiDrawMs >= BT_MOUSE_UI_INTERVAL_MS)) {
    lastBtMouseUiDrawMs = now;
    bleHidMouseUiDirty  = false;
    renderCurrentScreen();
  }
}

// Top-right ZERO calibration button for Bluetooth mouse BMA423 neutral tilt
void drawTopRightBtMouseZeroIcon() {
  canvas.fillRoundRect(202, 2, 34, 24, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(202, 2, 34, 24, 6, COLOR_ACCENT);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
  canvas.drawString("ZERO", 219, 14);
}

// Render Bluetooth HID Mouse screen (SCREEN_BT_MOUSE)
void drawBluetoothMouseScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightBtMouseZeroIcon();

  // Status & live BMA423 tilt telemetry card (y = 31..65)
  canvas.fillRoundRect(6, 31, 228, 34, 5, COLOR_TOPBAR);
  canvas.drawRoundRect(6, 31, 228, 34, 5, bleHidMouseConnected ? COLOR_GREEN : COLOR_HEX_BORDER);

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(top_left);
  if (bleHidMouseConnected) {
    canvas.setTextColor(COLOR_GREEN, COLOR_TOPBAR);
    canvas.drawString("BLE HID: Connected", 11, 35);
  } else if (bleHidMouseStartPending) {
    canvas.setTextColor(COLOR_WARN, COLOR_TOPBAR);
    canvas.drawString("BLE HID: Starting...", 11, 35);
  } else if (bleHidMouseActive) {
    canvas.setTextColor(COLOR_WARN, COLOR_TOPBAR);
    canvas.drawString("BLE HID: Pairing", 11, 35);
  } else {
    canvas.setTextColor(COLOR_RED, COLOR_TOPBAR);
    canvas.drawString("BLE HID: Error", 11, 35);
  }

  char accelBuf[26];
  snprintf(accelBuf, sizeof(accelBuf), "KB dx:%+d dy:%+d (WASD)", (int)btMouseLastDx, (int)btMouseLastDy);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
  canvas.drawString(accelBuf, 11, 50);

  // Last mouse action readout (left of direction indicator)
  canvas.setTextDatum(top_right);
  canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
  canvas.drawString(btMouseLastAction, 198, 35);

  char whlBuf[14];
  snprintf(whlBuf, sizeof(whlBuf), "W:%+ld", (long)btMouseWheelTotal);
  canvas.setTextColor(COLOR_WARN, COLOR_TOPBAR);
  canvas.drawString(whlBuf, 198, 50);

  // Mini live keyboard cursor direction crosshair indicator (cx = 217, cy = 48, r = 13)
  int16_t rcx = 217, rcy = 48, rr = 13;
  canvas.drawCircle(rcx, rcy, rr, COLOR_HEX_BORDER);
  canvas.drawFastHLine(rcx - 9, rcy, 19, COLOR_HEX_FILL);
  canvas.drawFastVLine(rcx, rcy - 9, 19, COLOR_HEX_FILL);
  int16_t dotX = (int16_t)(rcx + constrain((int16_t)btMouseLastDx, (int16_t)-9, (int16_t)9));
  int16_t dotY = (int16_t)(rcy + constrain((int16_t)btMouseLastDy, (int16_t)-9, (int16_t)9));
  uint16_t dotCol = (btMouseLastDx != 0 || btMouseLastDy != 0) ? COLOR_GREEN : COLOR_ACCENT;
  canvas.fillCircle(dotX, dotY, 3, dotCol);

  // Left Column (x = 6..84): Single Left Click (top) & Double Left Click (bottom)
  canvas.fillRoundRect(6, 70, 78, 79, 8, COLOR_HEX_FILL);
  canvas.drawRoundRect(6, 70, 78, 79, 8, COLOR_ACCENT);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
  canvas.drawString("L CLICK", 45, 102);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
  canvas.drawString("1x LEFT", 45, 124);

  canvas.fillRoundRect(6, 154, 78, 79, 8, COLOR_HEX_ACTIVE);
  canvas.drawRoundRect(6, 154, 78, 79, 8, COLOR_GREEN);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_GREEN, COLOR_HEX_ACTIVE);
  canvas.drawString("2x L", 45, 186);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_ACTIVE);
  canvas.drawString("DBL CLICK", 45, 208);

  // Center Column (x = 90..150, y = 70..233): Interactive Scroll Wheel (drag or tap up/down)
  canvas.fillRoundRect(90, 70, 60, 163, 12, COLOR_TOPBAR);
  canvas.drawRoundRect(90, 70, 60, 163, 12, btMouseWheelDragging ? COLOR_GREEN : COLOR_ACCENT);

  // Upper scroll-up cap (y = 70..103)
  canvas.fillTriangle(120, 78, 107, 94, 133, 94, COLOR_ACCENT);
  canvas.drawFastHLine(96, 103, 48, COLOR_HEX_BORDER);

  // Ribbed cylindrical scroll wheel drum (y = 106..196)
  canvas.fillRoundRect(97, 107, 46, 88, 8, COLOR_HEX_FILL);
  canvas.drawRoundRect(97, 107, 46, 88, 8, COLOR_HEX_BORDER);
  for (int16_t ry = (int16_t)(111 + (btMouseWheelVisualPos % 12)); ry <= 190; ry += 12) {
    uint16_t ridgeCol = (ry > 134 && ry < 168) ? COLOR_ACCENT : COLOR_SUBTEXT;
    canvas.drawFastHLine(104, ry, 32, ridgeCol);
    canvas.drawFastHLine(106, ry + 1, 28, COLOR_BG);
  }
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
  canvas.drawString("WHL", 120, 151);

  // Lower scroll-down cap (y = 199..233)
  canvas.drawFastHLine(96, 199, 48, COLOR_HEX_BORDER);
  canvas.fillTriangle(120, 224, 107, 208, 133, 208, COLOR_ACCENT);

  // Right Column (x = 156..234): Single Right Click (top) & Single Middle Click (bottom)
  canvas.fillRoundRect(156, 70, 78, 79, 8, COLOR_HEX_FILL);
  canvas.drawRoundRect(156, 70, 78, 79, 8, COLOR_ACCENT);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
  canvas.drawString("R CLICK", 195, 102);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
  canvas.drawString("1x RIGHT", 195, 124);

  canvas.fillRoundRect(156, 154, 78, 79, 8, COLOR_HEX_FILL);
  canvas.drawRoundRect(156, 154, 78, 79, 8, COLOR_WARN);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(COLOR_WARN, COLOR_HEX_FILL);
  canvas.drawString("M CLICK", 195, 186);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
  canvas.drawString("1x MID", 195, 208);
}

void handleBtMouseScreenTap(int16_t x, int16_t y) {
  // Top-left X -> disconnect and disable Bluetooth HID Mouse, then return to main menu
  if (x <= 44 && y <= 34) {
    stopBleHidMouse();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  // Top-right ZERO badge (or tapping the tilt radar) -> re-center BMA423 neutral tilt
  if ((x >= 196 && y <= 34) || (x >= 198 && y >= 31 && y <= 66)) {
    recenterBtMouseTilt();
    renderCurrentScreen();
    return;
  }
  // Left column (x = 6..84): Single Left Click (top) and Double Left Click (bottom)
  if (x >= 4 && x <= 86 && y >= 68 && y <= 151) {
    sendBleHidMouseClick(BT_MOUSE_BTN_LEFT, "1x Left");
    renderCurrentScreen();
    return;
  }
  if (x >= 4 && x <= 86 && y >= 152 && y <= 236) {
    sendBleHidMouseDoubleClickLeft();
    renderCurrentScreen();
    return;
  }
  // Center column (x = 88..152, y = 68..236): Interactive Scroll Wheel (drag or tap up/down)
  if (x >= 88 && x <= 152 && y >= 68 && y <= 236) {
    btMouseWheelDragging     = true;
    btMouseWheelLastY        = y;
    btMouseWheelAccumY       = 0;
    btMouseWheelDraggedSteps = false;
    if (y <= 104) {
      sendBleHidMouseWheel(1);
      btMouseWheelDraggedSteps = true;
    } else if (y >= 199) {
      sendBleHidMouseWheel(-1);
      btMouseWheelDraggedSteps = true;
    }
    renderCurrentScreen();
    return;
  }
  // Right column (x = 154..236): Single Right Click (top) and Single Middle Click (bottom)
  if (x >= 154 && x <= 236 && y >= 68 && y <= 151) {
    sendBleHidMouseClick(BT_MOUSE_BTN_RIGHT, "1x Right");
    renderCurrentScreen();
    return;
  }
  if (x >= 154 && x <= 236 && y >= 152 && y <= 236) {
    sendBleHidMouseClick(BT_MOUSE_BTN_MIDDLE, "1x Mid");
    renderCurrentScreen();
    return;
  }
}

#endif // APP_BT_MOUSE_H
