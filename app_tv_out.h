#pragma once
// ============================================================================
// TV Out (Composite Video CVBS Mirroring) Module (app_tv_out.h)
//   - Mirrors the 240x240 logical display as a 2-bit monochrome composite video
//     (PAL 50 Hz / NTSC 60 Hz / SECAM 50 Hz CVBS) signal on the M5Stack Cardputer
//     side Grove HY2.0-4P Port.A pins G1 (GPIO1) and G2 (GPIO2)
//   - USB Serial / JTAG and USB-C charging stay completely untouched and active
//   - STRICTLY VOLATILE (RAM-only): state is NEVER saved to Flash/NVS, so after
//     every reboot TV Out always starts OFF
//   - 2-bit Resistor DAC wiring (75-ohm CVBS load):
//       * Grove G1 (GPIO1) = LSB / Sync via 1 kOhm resistor (Black/Blanking & Sync)
//       * Grove G2 (GPIO2) = MSB / Luma via 470 Ohm resistor (Brightness / White)
//       * Grove GND        = Common Ground to RCA shield
//       * ESD protection diodes (bidirectional TVS / clamp diodes to GND)
//       * Yellow RCA video plug (TIP = summed CVBS, RING = GND)
//   - Pin swap switch exchanges G1 <=> G2 live in software if the resistors in
//     the adapter cable are soldered swapped
// ============================================================================

#include <driver/gpio.h>
#include <esp_heap_caps.h>
#include <soc/gpio_struct.h>

#define TV_OUT_PIN_G1           1    // Grove Port.A G1 (GPIO1, default LSB / Sync via 1 kOhm)
#define TV_OUT_PIN_G2           2    // Grove Port.A G2 (GPIO2, default MSB / Luma via 470 Ohm)
#define TV_OUT_FB_W             240
#define TV_OUT_FB_H             240
#define TV_OUT_FB_STRIDE        60   // 240 pixels * 2 bits / 8 = 60 bytes per row
#define TV_OUT_FB_BYTES         (TV_OUT_FB_STRIDE * TV_OUT_FB_H) // 14,400 bytes

// Video standard constants (RAM-only, switchable live: PAL 50 Hz -> NTSC 60 Hz -> SECAM 50 Hz)
#define TV_OUT_STD_PAL            0
#define TV_OUT_STD_NTSC           1
#define TV_OUT_STD_SECAM          2
#define TV_OUT_STD_COUNT          3

// PAL 50 Hz non-interlaced 2-bit CVBS timing constants (312 lines, 64.0 us/line)
#define TV_OUT_PAL_TOTAL_LINES    312
#define TV_OUT_PAL_VSYNC_LINES    5
#define TV_OUT_PAL_FIRST_ACT      44
#define TV_OUT_PAL_ACT_LINES      240
#define TV_OUT_PAL_LINE_US        64U

// NTSC 60 Hz non-interlaced 2-bit CVBS timing constants (262 lines, 63.5 us/line)
#define TV_OUT_NTSC_TOTAL_LINES   262
#define TV_OUT_NTSC_VSYNC_LINES   6
#define TV_OUT_NTSC_FIRST_ACT     22
#define TV_OUT_NTSC_ACT_LINES     224
#define TV_OUT_NTSC_SRC_Y_OFF     8    // Centers 224 active NTSC lines inside 240px height

// SECAM 50 Hz (CCIR System D/K/L) non-interlaced 2-bit CVBS timing constants (312 lines, 64.0 us/line)
#define TV_OUT_SECAM_TOTAL_LINES  312
#define TV_OUT_SECAM_VSYNC_LINES  5
#define TV_OUT_SECAM_FIRST_ACT    44
#define TV_OUT_SECAM_ACT_LINES    240
#define TV_OUT_SECAM_LINE_US      64U

#define TV_OUT_HSYNC_US           4U
#define TV_OUT_BACK_PORCH_US      6U

// STRICTLY RAM-ONLY RUNTIME STATE (NEVER PERSISTED TO FLASH / NVS!)
// Always boots with TV Out disabled (tvOutEnabled == false).
volatile bool     tvOutEnabled    = false;
volatile bool     tvOutSwapPins   = false;
volatile uint8_t  tvOutStandard   = TV_OUT_STD_PAL;
volatile bool     tvOutStopReq    = false;
volatile uint32_t tvOutFrameCount = 0;

static TaskHandle_t tvOutTaskHandle = NULL;
static uint8_t*     tvOutFrameBuf   = NULL; // 14,400-byte 2-bit mirror buffer (PSRAM preferred, DRAM fallback)
static bool         tvOutBufInPsram = false;

static bool tvOutAllocFramebuffer() {
  if (tvOutFrameBuf != NULL) return true;
  tvOutBufInPsram = false;
  if (psramFound()) {
    tvOutFrameBuf = (uint8_t*)heap_caps_malloc(TV_OUT_FB_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (tvOutFrameBuf != NULL) {
      tvOutBufInPsram = true;
    }
  }
  if (tvOutFrameBuf == NULL) {
    tvOutFrameBuf = (uint8_t*)heap_caps_malloc(TV_OUT_FB_BYTES, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  }
  if (tvOutFrameBuf == NULL) return false;
  memset(tvOutFrameBuf, 0x55, TV_OUT_FB_BYTES); // Level 1 (01 = Black) across all pixels
  return true;
}

static void tvOutFreeFramebuffer() {
  if (tvOutFrameBuf != NULL) {
    heap_caps_free(tvOutFrameBuf);
    tvOutFrameBuf = NULL;
  }
  tvOutBufInPsram = false;
}

// Active pin bitmasks updated whenever tvOutSwapPins toggles
static volatile uint32_t tvOutMaskSync = (1UL << TV_OUT_PIN_G1);
static volatile uint32_t tvOutMaskLuma = (1UL << TV_OUT_PIN_G2);
static volatile uint32_t tvOutMaskBoth = ((1UL << TV_OUT_PIN_G1) | (1UL << TV_OUT_PIN_G2));

static inline uint8_t tvOutGetSyncPin() {
  return tvOutSwapPins ? TV_OUT_PIN_G2 : TV_OUT_PIN_G1;
}

static inline uint8_t tvOutGetLumaPin() {
  return tvOutSwapPins ? TV_OUT_PIN_G1 : TV_OUT_PIN_G2;
}

static void tvOutUpdatePinMasks() {
  uint8_t sPin = tvOutGetSyncPin();
  uint8_t lPin = tvOutGetLumaPin();
  tvOutMaskSync = (1UL << sPin);
  tvOutMaskLuma = (1UL << lPin);
  tvOutMaskBoth = (tvOutMaskSync | tvOutMaskLuma);
}

// Fast cycle-accurate spin wait (works across 80/160/240 MHz ESP32-S3 CPU clocks)
static inline void IRAM_ATTR tvOutWaitCycles(uint32_t startCycle, uint32_t targetCycles) {
  while ((uint32_t)(ESP.getCycleCount() - startCycle) < targetCycles) {
    __asm__ __volatile__("nop");
  }
}

// Drive 2-bit DAC level directly via GPIO W1TS/W1TC registers:
//   level 0 (00): Sync tip  (0.00 V) -> Sync=0, Luma=0
//   level 1 (01): Black     (~0.23 V) -> Sync=1, Luma=0
//   level 2 (10): Mid-Gray  (~0.43 V) -> Sync=0, Luma=1
//   level 3 (11): White     (~0.63 V) -> Sync=1, Luma=1
static inline void IRAM_ATTR tvOutDriveLevel(uint8_t level, uint32_t maskSync, uint32_t maskLuma, uint32_t maskBoth) {
  uint32_t setMask = 0;
  if (level & 0x01U) setMask |= maskSync;
  if (level & 0x02U) setMask |= maskLuma;
  uint32_t clrMask = maskBoth & (~setMask);
  if (clrMask) GPIO.out_w1tc = clrMask;
  if (setMask) GPIO.out_w1ts = setMask;
}

// Snapshot current 240x240 canvas sprite (16-bit RGB565 or 8-bit RGB332) into the 2-bit CVBS mirror buffer.
// Called automatically at the end of renderCurrentScreen() whenever tvOutEnabled == true.
void tvOutCaptureCanvas() {
  if (!tvOutEnabled || tvOutFrameBuf == NULL) return;
  const void* rawBuf = canvas.getBuffer();
  if (!rawBuf) return;

  uint8_t rowBuf[TV_OUT_FB_STRIDE];
  if (canvasIs16Bit) {
    const uint16_t* src = (const uint16_t*)rawBuf;
    for (uint16_t y = 0; y < TV_OUT_FB_H; y++) {
      const uint16_t* rowSrc = src + ((size_t)y * TV_OUT_FB_W);
      for (uint16_t bx = 0; bx < TV_OUT_FB_STRIDE; bx++) {
        uint16_t x0 = (uint16_t)(bx << 2);
        uint8_t packed = 0;
        for (uint8_t k = 0; k < 4; k++) {
          // LovyanGFX 16-bit sprite pixels are stored byte-swapped (big-endian RGB565)
          uint16_t raw = rowSrc[x0 + k];
          uint16_t c = (uint16_t)((raw >> 8) | (raw << 8));
          uint8_t r8 = (uint8_t)(((c >> 11) & 0x1FU) << 3);
          uint8_t g8 = (uint8_t)(((c >> 5) & 0x3FU) << 2);
          uint8_t b8 = (uint8_t)((c & 0x1FU) << 3);
          // ITU-R BT.601 luminance Y = 0.299R + 0.587G + 0.114B
          uint16_t luma = (uint16_t)((r8 * 77U + g8 * 150U + b8 * 29U) >> 8);
          uint8_t lv = (luma >= 168U) ? 3U : ((luma >= 64U) ? 2U : 1U);
          packed = (uint8_t)(packed | (lv << (k << 1)));
        }
        rowBuf[bx] = packed;
      }
      if (tvOutFrameBuf != NULL) {
        memcpy(tvOutFrameBuf + ((size_t)y * TV_OUT_FB_STRIDE), rowBuf, TV_OUT_FB_STRIDE);
      }
    }
  } else {
    // 8-bit RGB332 canvas (used on ESP32-S3FN8 without PSRAM)
    const uint8_t* src = (const uint8_t*)rawBuf;
    for (uint16_t y = 0; y < TV_OUT_FB_H; y++) {
      const uint8_t* rowSrc = src + ((size_t)y * TV_OUT_FB_W);
      for (uint16_t bx = 0; bx < TV_OUT_FB_STRIDE; bx++) {
        uint16_t x0 = (uint16_t)(bx << 2);
        uint8_t packed = 0;
        for (uint8_t k = 0; k < 4; k++) {
          uint8_t p  = rowSrc[x0 + k];
          uint8_t r8 = (uint8_t)((p & 0xE0U) | ((p & 0xE0U) >> 3));
          uint8_t g8 = (uint8_t)(((p & 0x1CU) << 3) | (p & 0x1CU));
          uint8_t b8 = (uint8_t)((p & 0x03U) * 85U);
          uint16_t luma = (uint16_t)((r8 * 77U + g8 * 150U + b8 * 29U) >> 8);
          uint8_t lv = (luma >= 168U) ? 3U : ((luma >= 64U) ? 2U : 1U);
          packed = (uint8_t)(packed | (lv << (k << 1)));
        }
        rowBuf[bx] = packed;
      }
      if (tvOutFrameBuf != NULL) {
        memcpy(tvOutFrameBuf + ((size_t)y * TV_OUT_FB_STRIDE), rowBuf, TV_OUT_FB_STRIDE);
      }
    }
  }
}

// Core 0 real-time PAL 50 Hz / NTSC 60 Hz / SECAM 50 Hz CVBS scanline generator task
static void tvOutScanlineTask(void* param) {
  (void)param;
  while (!tvOutStopReq && tvOutEnabled) {
    uint32_t cpuMhz = getCpuFrequencyMhz();
    if (cpuMhz < 80U) cpuMhz = 80U;
    uint32_t cycPerUs = cpuMhz;

    uint8_t stdMode = tvOutStandard;
    bool isNtsc  = (stdMode == TV_OUT_STD_NTSC);
    bool isSecam = (stdMode == TV_OUT_STD_SECAM);
    uint16_t totalLines = isNtsc ? TV_OUT_NTSC_TOTAL_LINES
                        : (isSecam ? TV_OUT_SECAM_TOTAL_LINES : TV_OUT_PAL_TOTAL_LINES);
    uint16_t vsyncLines = isNtsc ? TV_OUT_NTSC_VSYNC_LINES
                        : (isSecam ? TV_OUT_SECAM_VSYNC_LINES : TV_OUT_PAL_VSYNC_LINES);
    uint16_t firstAct   = isNtsc ? TV_OUT_NTSC_FIRST_ACT
                        : (isSecam ? TV_OUT_SECAM_FIRST_ACT : TV_OUT_PAL_FIRST_ACT);
    uint16_t actLines   = isNtsc ? TV_OUT_NTSC_ACT_LINES
                        : (isSecam ? TV_OUT_SECAM_ACT_LINES : TV_OUT_PAL_ACT_LINES);
    uint16_t srcYOff    = isNtsc ? TV_OUT_NTSC_SRC_Y_OFF : 0U;

    // PAL/SECAM: 64.0 us/line (50 Hz); NTSC: 63.5 us/line (60 Hz)
    uint32_t cycLine       = isNtsc ? ((63U * cycPerUs) + (cycPerUs >> 1))
                           : ((isSecam ? TV_OUT_SECAM_LINE_US : TV_OUT_PAL_LINE_US) * cycPerUs);
    uint32_t cycHSync      = (TV_OUT_HSYNC_US * cycPerUs) + (cycPerUs >> 1); // ~4.5 us
    uint32_t cycBackPorch  = isSecam
                           ? (((TV_OUT_HSYNC_US + TV_OUT_BACK_PORCH_US) * cycPerUs) + (cycPerUs >> 1))
                           : ((TV_OUT_HSYNC_US + TV_OUT_BACK_PORCH_US) * cycPerUs);
    uint32_t cycVSyncBroad = 27U * cycPerUs; // Broad VSync pulse (~27 us)
    // Active window: 240 pixels across ~42 us (fits centered inside 52 us active line)
    uint32_t cycPixStep    = (42U * cycPerUs) / TV_OUT_FB_W;
    if (cycPixStep < 12U) cycPixStep = 12U;

    uint32_t mSync = tvOutMaskSync;
    uint32_t mLuma = tvOutMaskLuma;
    uint32_t mBoth = tvOutMaskBoth;

    for (uint16_t line = 0; line < totalLines; line++) {
      if (tvOutStopReq || !tvOutEnabled) break;

      uint32_t lineStart = ESP.getCycleCount();

      if (line < vsyncLines) {
        // Vertical sync broad pulses (Sync = 0V for ~27 us, then Black for remainder of half-line)
        tvOutDriveLevel(0, mSync, mLuma, mBoth);
        tvOutWaitCycles(lineStart, cycVSyncBroad);
        tvOutDriveLevel(1, mSync, mLuma, mBoth);
        tvOutWaitCycles(lineStart, cycLine >> 1);
        tvOutDriveLevel(0, mSync, mLuma, mBoth);
        tvOutWaitCycles(lineStart, (cycLine >> 1) + cycVSyncBroad);
        tvOutDriveLevel(1, mSync, mLuma, mBoth);
        tvOutWaitCycles(lineStart, cycLine);
      } else if (line >= firstAct && line < (firstAct + actLines)) {
        // Active video scanline: HSync -> Back Porch -> 240 pixels -> Front Porch
        tvOutDriveLevel(0, mSync, mLuma, mBoth);
        tvOutWaitCycles(lineStart, cycHSync);
        tvOutDriveLevel(1, mSync, mLuma, mBoth);

        uint8_t lineBuf[TV_OUT_FB_STRIDE];
        const uint8_t* fb = tvOutFrameBuf;
        uint16_t srcRow = (uint16_t)((line - firstAct) + srcYOff);
        if (fb != NULL && srcRow < TV_OUT_FB_H) {
          memcpy(lineBuf, fb + ((size_t)srcRow * TV_OUT_FB_STRIDE), TV_OUT_FB_STRIDE);
        } else {
          memset(lineBuf, 0x55, TV_OUT_FB_STRIDE);
        }
        tvOutWaitCycles(lineStart, cycBackPorch);

        uint32_t pixTarget = cycBackPorch;
        for (uint16_t bx = 0; bx < TV_OUT_FB_STRIDE; bx++) {
          uint8_t packed = lineBuf[bx];
          for (uint8_t k = 0; k < 4; k++) {
            uint8_t lv = (uint8_t)((packed >> (k << 1)) & 0x03U);
            if (lv == 0U) lv = 1U; // Never emit accidental Sync during active scanline
            tvOutDriveLevel(lv, mSync, mLuma, mBoth);
            pixTarget += cycPixStep;
            tvOutWaitCycles(lineStart, pixTarget);
          }
        }
        // Return to black / front porch before next HSync
        tvOutDriveLevel(1, mSync, mLuma, mBoth);
        tvOutWaitCycles(lineStart, cycLine);
      } else {
        // Blanking line (HSync + Black level)
        tvOutDriveLevel(0, mSync, mLuma, mBoth);
        tvOutWaitCycles(lineStart, cycHSync);
        tvOutDriveLevel(1, mSync, mLuma, mBoth);
        if (line == (totalLines - 2)) {
          // Yield briefly at end of vertical blanking so Core 0 IDLE task feeds WDT
          vTaskDelay(1);
        } else {
          tvOutWaitCycles(lineStart, cycLine);
        }
      }
    }
    tvOutFrameCount = tvOutFrameCount + 1;
  }

  tvOutTaskHandle = NULL;
  vTaskDelete(NULL);
}

// Start TV Out composite video on Grove Port.A G1 (GPIO1) & G2 (GPIO2).
// USB Serial and USB-C charging remain completely unaffected.
void startTvOutMode() {
  if (tvOutEnabled) return;

  // 0. Allocate 14.4 KB 2-bit framebuffer (PSRAM if present, DRAM otherwise)
  if (!tvOutAllocFramebuffer()) return;

  // 1. Acquire Grove G1/G2 from GPS UART / I2C bus arbiter
  cardputerAcquireGroveForTvOut();

  // 2. Configure Grove G1 (GPIO1) and G2 (GPIO2) as high-drive digital outputs
  gpio_reset_pin((gpio_num_t)TV_OUT_PIN_G1);
  gpio_reset_pin((gpio_num_t)TV_OUT_PIN_G2);
  pinMode(TV_OUT_PIN_G1, OUTPUT);
  pinMode(TV_OUT_PIN_G2, OUTPUT);
  gpio_set_drive_capability((gpio_num_t)TV_OUT_PIN_G1, GPIO_DRIVE_CAP_3);
  gpio_set_drive_capability((gpio_num_t)TV_OUT_PIN_G2, GPIO_DRIVE_CAP_3);
  digitalWrite(TV_OUT_PIN_G1, LOW);
  digitalWrite(TV_OUT_PIN_G2, LOW);

  tvOutUpdatePinMasks();
  tvOutStopReq    = false;
  tvOutEnabled    = true;
  tvOutFrameCount = 0;

  // 3. Capture initial display framebuffer immediately before starting scanline task
  tvOutCaptureCanvas();

  if (xTaskCreatePinnedToCore(tvOutScanlineTask, "TvOutCVBS", 4096, NULL,
                              configMAX_PRIORITIES - 2, &tvOutTaskHandle, 0) != pdPASS) {
    tvOutTaskHandle = NULL;
    tvOutEnabled    = false;
    tvOutFreeFramebuffer();
    gpio_reset_pin((gpio_num_t)TV_OUT_PIN_G1);
    gpio_reset_pin((gpio_num_t)TV_OUT_PIN_G2);
    if (groveBusOwner == GROVE_BUS_TV_OUT) {
      groveBusOwner = GROVE_BUS_IDLE;
    }
  }
}

// Stop TV Out composite video on Grove G1/G2 and release the pins cleanly
void stopTvOutMode() {
  if (!tvOutEnabled && tvOutTaskHandle == NULL && tvOutFrameBuf == NULL) return;

  tvOutStopReq = true;
  tvOutEnabled = false;

  uint32_t waitStart = millis();
  while (tvOutTaskHandle != NULL && (millis() - waitStart) < 200UL) {
    delay(2);
  }

  tvOutFreeFramebuffer();

  digitalWrite(TV_OUT_PIN_G1, LOW);
  digitalWrite(TV_OUT_PIN_G2, LOW);
  gpio_reset_pin((gpio_num_t)TV_OUT_PIN_G1);
  gpio_reset_pin((gpio_num_t)TV_OUT_PIN_G2);
  pinMode(TV_OUT_PIN_G1, INPUT);
  pinMode(TV_OUT_PIN_G2, INPUT);

  if (groveBusOwner == GROVE_BUS_TV_OUT) {
    groveBusOwner = GROVE_BUS_IDLE;
  }
}

// Toggle TV Out ON / OFF on Grove G1/G2 (RAM-only, NEVER saved to Flash)
void toggleTvOutMode() {
  if (tvOutEnabled) {
    stopTvOutMode();
    if (settingPowerGps) {
      cardputerAcquireGroveForGpsUart();
    }
  } else {
    startTvOutMode();
  }
}

// Toggle pin assignment G1 <=> G2 (if resistors in adapter cable are swapped)
void toggleTvOutSwapPins() {
  tvOutSwapPins = !tvOutSwapPins;
  tvOutUpdatePinMasks();
}

// Cycle composite video standard: PAL (50 Hz) -> NTSC (60 Hz) -> SECAM (50 Hz) -> PAL (RAM-only)
void toggleTvOutStandard() {
  tvOutStandard = (uint8_t)((tvOutStandard + 1U) % TV_OUT_STD_COUNT);
}

// Draw Grove HY2.0-4P (G1, G2, GND) -> 1k/470 Resistors + ESD Diodes -> Yellow RCA Plug schematic
static void drawTvOutSchematic() {
  const uint16_t SCH_BG     = 0x0841; // Deep blueprint slate
  const uint16_t SCH_WIRE_S = tvOutSwapPins ? COLOR_WARN : COLOR_GREEN;
  const uint16_t SCH_WIRE_L = tvOutSwapPins ? COLOR_GREEN : COLOR_ACCENT;
  const uint16_t SCH_GND    = 0x9492; // Cool metallic gray for GND rail
  const uint16_t SCH_RCA    = 0xFFE0; // Composite Video Yellow RCA plug
  const uint16_t SCH_ESD    = 0xF81F; // Magenta highlight for ESD protection diodes

  canvas.fillRoundRect(6, 104, 228, 132, 6, SCH_BG);
  canvas.drawRoundRect(6, 104, 228, 132, 6, tvOutEnabled ? COLOR_GREEN : COLOR_HEX_BORDER);

  // Schematic header
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_ACCENT, SCH_BG);
  canvas.drawString("Grove(G1,G2,GND) -> R+ESD -> RCA", 120, 113);

  // 1. Grove HY2.0-4P Port.A block (left: x=10..58, y=124..212)
  canvas.fillRoundRect(10, 124, 48, 88, 4, COLOR_HEX_FILL);
  canvas.drawRoundRect(10, 124, 48, 88, 4, COLOR_SUBTEXT);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
  canvas.drawString("GROVE", 34, 132);

  // Pin labels inside Grove block: G1(IO1), G2(IO2), GND
  const int16_t yG1  = 146;
  const int16_t yG2  = 174;
  const int16_t yGnd = 202;

  canvas.setTextDatum(middle_left);
  canvas.setTextColor(SCH_WIRE_S, COLOR_HEX_FILL);
  canvas.drawString("G1:IO1", 13, yG1);
  canvas.fillCircle(58, yG1, 2, SCH_WIRE_S);

  canvas.setTextColor(SCH_WIRE_L, COLOR_HEX_FILL);
  canvas.drawString("G2:IO2", 13, yG2);
  canvas.fillCircle(58, yG2, 2, SCH_WIRE_L);

  canvas.setTextColor(SCH_GND, COLOR_HEX_FILL);
  canvas.drawString("GND", 13, yGnd);
  canvas.fillCircle(58, yGnd, 2, SCH_GND);

  // 2. Series Resistor DAC (x=58..126):
  //    Normal:  G1 (GPIO1) -> 1k (Sync), G2 (GPIO2) -> 470R (Luma)
  //    Swapped: G1 (GPIO1) -> 470R (Luma), G2 (GPIO2) -> 1k (Sync)
  const char* resTopLbl = tvOutSwapPins ? "470" : "1k";
  const char* resBotLbl = tvOutSwapPins ? "1k"  : "470";

  // Upper branch (Grove G1 / GPIO1)
  canvas.drawFastHLine(58, yG1, 12, SCH_WIRE_S);
  canvas.fillRect(70, yG1 - 5, 32, 11, COLOR_HEX_ACTIVE);
  canvas.drawRect(70, yG1 - 5, 32, 11, SCH_WIRE_S);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_ACTIVE);
  canvas.drawString(resTopLbl, 86, yG1);
  canvas.drawFastHLine(102, yG1, 24, SCH_WIRE_S);

  // Lower branch (Grove G2 / GPIO2)
  canvas.drawFastHLine(58, yG2, 12, SCH_WIRE_L);
  canvas.fillRect(70, yG2 - 5, 32, 11, COLOR_HEX_ACTIVE);
  canvas.drawRect(70, yG2 - 5, 32, 11, SCH_WIRE_L);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_ACTIVE);
  canvas.drawString(resBotLbl, 86, yG2);
  canvas.drawFastHLine(102, yG2, 24, SCH_WIRE_L);

  // Summing junction node at x=126 (merges 1k + 470R -> composite CVBS line at y=160)
  const int16_t yCvbs = 160;
  canvas.drawFastVLine(126, yG1, (yG2 - yG1) + 1, COLOR_WARN);
  canvas.fillCircle(126, yCvbs, 3, COLOR_WARN);

  // 3. ESD Protection Diodes (bidirectional TVS clamp between CVBS line and GND at x=148)
  canvas.drawFastHLine(126, yCvbs, 58, SCH_RCA); // CVBS signal to RCA center tip
  canvas.fillCircle(148, yCvbs, 2, SCH_ESD);
  canvas.drawFastVLine(148, yCvbs, yGnd - yCvbs, SCH_ESD);

  // Upper diode triangle pointing down toward cathode bar at y=180
  canvas.fillTriangle(143, 169, 153, 169, 148, 178, SCH_ESD);
  // Shared TVS cathode bar (Zener wings) at y=180
  canvas.drawFastHLine(142, 180, 13, TFT_WHITE);
  canvas.drawPixel(141, 179, TFT_WHITE);
  canvas.drawPixel(155, 181, TFT_WHITE);
  // Lower diode triangle pointing up toward cathode bar at y=180
  canvas.fillTriangle(143, 191, 153, 191, 148, 182, SCH_ESD);

  canvas.setTextDatum(middle_left);
  canvas.setTextColor(SCH_ESD, SCH_BG);
  canvas.drawString("ESD", 156, 176);
  canvas.setTextColor(COLOR_SUBTEXT, SCH_BG);
  canvas.drawString("TVS", 156, 186);

  // Ground rail from Grove GND -> ESD diode -> RCA Shield
  canvas.drawFastHLine(58, yGnd, 126, SCH_GND);
  canvas.fillCircle(148, yGnd, 2, SCH_GND);

  // 4. Yellow RCA Plug block (right: x=184..229, y=144..212)
  canvas.fillRoundRect(184, 144, 45, 68, 5, 0x31A0);
  canvas.drawRoundRect(184, 144, 45, 68, 5, SCH_RCA);
  // RCA center pin & outer shield contacts
  canvas.fillCircle(184, yCvbs, 3, SCH_RCA);
  canvas.fillCircle(184, yGnd, 3, SCH_GND);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(SCH_RCA, 0x31A0);
  canvas.drawString("RCA", 207, 154);
  canvas.setTextColor(COLOR_TEXT, 0x31A0);
  canvas.drawString("VIDEO", 207, 168);
  canvas.setTextColor(SCH_RCA, 0x31A0);
  canvas.drawString("TIP", 207, 182);
  canvas.setTextColor(SCH_GND, 0x31A0);
  canvas.drawString("GND", 207, 200);

  // 5. Active pin-role legend strip at bottom of schematic box (y=224)
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(tvOutSwapPins ? COLOR_WARN : COLOR_SUBTEXT, SCH_BG);
  if (tvOutSwapPins) {
    canvas.drawString("SWAP: G2=1k Sync  G1=470 Luma", 120, 224);
  } else {
    canvas.drawString("G1=1k Sync(LSB)  G2=470 Luma", 120, 224);
  }
}

// Draw full TV Out control & schematic screen (240x240)
void drawTvOutScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightModeBadge(tvOutEnabled ? "TV ON" : "OFF", tvOutEnabled ? COLOR_GREEN : COLOR_SUBTEXT);

  // 1. Mode Toggle Card (y=28..64): TV Out ON / OFF on Grove G1/G2 (RAM-only)
  uint16_t modeCardBord = tvOutEnabled ? COLOR_GREEN : COLOR_HEX_BORDER;
  canvas.fillRoundRect(6, 28, 228, 36, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(6, 28, 228, 36, 6, modeCardBord);

  canvas.setTextDatum(middle_left);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(tvOutEnabled ? COLOR_GREEN : COLOR_TEXT, COLOR_HEX_FILL);
  canvas.drawString(tvOutEnabled ? "TV Out: ON" : "TV Out: OFF", 14, 40);

  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
  if (tvOutEnabled) {
    canvas.drawString(tvOutBufInPsram ? "Grove G1/G2 | PSRAM" : "Grove G1/G2 | DRAM", 14, 55);
  } else {
    canvas.drawString("Grove G1/G2 | RAM only", 14, 55);
  }

  // Interactive slide switch (x=172..228, y=34..58)
  uint16_t swTrackCol = tvOutEnabled ? 0x0A43 : COLOR_TOPBAR;
  canvas.fillRoundRect(172, 34, 56, 24, 12, swTrackCol);
  canvas.drawRoundRect(172, 34, 56, 24, 12, tvOutEnabled ? COLOR_GREEN : COLOR_SUBTEXT);
  if (tvOutEnabled) {
    canvas.fillCircle(216, 46, 9, COLOR_GREEN);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_GREEN, swTrackCol);
    canvas.drawString("ON", 180, 46);
  } else {
    canvas.fillCircle(184, 46, 9, COLOR_SUBTEXT);
    canvas.setTextDatum(middle_right);
    canvas.setTextColor(COLOR_SUBTEXT, swTrackCol);
    canvas.drawString("OFF", 222, 46);
  }

  // 2. Row 2 (y=68..100): Left = Pin Swap (G1 <=> G2), Right = PAL / NTSC / SECAM switch
  uint16_t swapBord = tvOutSwapPins ? COLOR_WARN : COLOR_HEX_BORDER;
  canvas.fillRoundRect(6, 68, 134, 32, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(6, 68, 134, 32, 6, swapBord);

  canvas.setTextDatum(middle_left);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
  canvas.drawString("G1 <=> G2", 11, 77);
  canvas.setTextColor(tvOutSwapPins ? COLOR_WARN : COLOR_GREEN, COLOR_HEX_FILL);
  canvas.drawString(tvOutSwapPins ? "G2:1k G1:470" : "G1:1k G2:470", 11, 90);

  // Swap pill inside left card (x=98..136, y=72..96)
  canvas.fillRoundRect(98, 72, 38, 24, 5, tvOutSwapPins ? 0x4200 : COLOR_HEX_ACTIVE);
  canvas.drawRoundRect(98, 72, 38, 24, 5, tvOutSwapPins ? COLOR_WARN : COLOR_ACCENT);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(tvOutSwapPins ? COLOR_WARN : COLOR_ACCENT, tvOutSwapPins ? 0x4200 : COLOR_HEX_ACTIVE);
  canvas.drawString(tvOutSwapPins ? "SWP*" : "SWAP", 117, 84);

  // Right card (x=144..234, y=68..100): PAL 50Hz -> NTSC 60Hz -> SECAM 50Hz switch
  uint8_t stdMode = tvOutStandard;
  uint16_t stdCol = (stdMode == TV_OUT_STD_NTSC)  ? 0xF81F
                  : ((stdMode == TV_OUT_STD_SECAM) ? COLOR_WARN : COLOR_ACCENT);
  uint16_t stdBg  = (stdMode == TV_OUT_STD_NTSC)  ? 0x3010
                  : ((stdMode == TV_OUT_STD_SECAM) ? 0x4200 : COLOR_HEX_ACTIVE);
  const char* stdLbl = (stdMode == TV_OUT_STD_NTSC)  ? "NTSC 60Hz"
                     : ((stdMode == TV_OUT_STD_SECAM) ? "SECAM 50Hz" : "PAL 50Hz");
  canvas.fillRoundRect(144, 68, 90, 32, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(144, 68, 90, 32, 6, stdCol);

  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
  canvas.drawString("PAL/NTSC/SEC", 189, 76);

  canvas.fillRoundRect(148, 82, 82, 15, 4, stdBg);
  canvas.drawRoundRect(148, 82, 82, 15, 4, stdCol);
  canvas.setTextColor(stdCol, stdBg);
  canvas.drawString(stdLbl, 189, 89);

  // 3. Hardware Wiring Schematic (Grove G1, G2, GND -> Resistors + ESD Diodes -> RCA Plug)
  drawTvOutSchematic();
}

// Handle touch input on TV Out screen
void handleTvOutScreenTap(int16_t x, int16_t y) {
  // Top-left X -> return to Main Menu Page 8 (keeps active TV Out mirroring running!)
  if (x <= 42 && y <= 32) {
    mainMenuPage = 7;
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }

  // Row 1 (y=28..66): toggle TV Out ON / OFF (RAM-only)
  if (y >= 28 && y <= 66) {
    toggleTvOutMode();
    renderCurrentScreen();
    return;
  }

  // Row 2 (y=68..102): Left = swap G1 <=> G2, Right = cycle PAL / NTSC / SECAM
  if (y >= 68 && y <= 102) {
    if (x < 142) {
      toggleTvOutSwapPins();
    } else {
      toggleTvOutStandard();
    }
    renderCurrentScreen();
    return;
  }
}
