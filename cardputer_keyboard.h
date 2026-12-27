#ifndef CARDPUTER_KEYBOARD_H
#define CARDPUTER_KEYBOARD_H

// ============================================================================
// M5STACK CARDPUTER 56-KEY HARDWARE KEYBOARD DRIVER (74HC138 + 7 GPIO COLS)
// Verified against Sch_M5Cardputer.pdf (Page 2):
//   - U7 74HC138 3-to-8 Decoder (active-LOW Y0..Y7 via 22R R27..R34):
//       A0 = GPIO8, A1 = GPIO9, A2 = GPIO11
//       Y7 = Row 0 odd  (S1,S3,S5,S7,S9,S11,S13)   -> cols 0,2,4,6,8,10,12
//       Y3 = Row 0 even (S2,S4,S6,S8,S10,S12,S14)  -> cols 1,3,5,7,9,11,13
//       Y6 = Row 1 odd  (S15..S27)                 -> cols 0,2,4,6,8,10,12
//       Y2 = Row 1 even (S16..S28)                 -> cols 1,3,5,7,9,11,13
//       Y5 = Row 2 odd  (S29..S41)                 -> cols 0,2,4,6,8,10,12
//       Y1 = Row 2 even (S30..S42)                 -> cols 1,3,5,7,9,11,13
//       Y4 = Row 3 odd  (S43..S55)                 -> cols 0,2,4,6,8,10,12
//       Y0 = Row 3 even (S44..S56)                 -> cols 1,3,5,7,9,11,13
//   - 7 Input Sense Columns (INPUT_PULLUP, active LOW when switch closed):
//       colPair 0 = GPIO13, 1 = GPIO15, 2 = GPIO3, 3 = GPIO4,
//       colPair 4 = GPIO5,  5 = GPIO6,  6 = GPIO7
// ============================================================================

#define CARDPUTER_KB_ROWS     4
#define CARDPUTER_KB_COLS     14
#define CARDPUTER_KB_ADDR_A0  8
#define CARDPUTER_KB_ADDR_A1  9
#define CARDPUTER_KB_ADDR_A2  11

static const uint8_t CARDPUTER_KB_COL_PINS[7] = { 13, 15, 3, 4, 5, 6, 7 };

// Map 74HC138 decoder code (0..7) -> (physicalRow 0..3, oddEvenOffset 0=odd/left, 1=even/right)
// Per Sch_M5Cardputer Page 2:
//   Y7(7)->R0 odd, Y3(3)->R0 even, Y6(6)->R1 odd, Y2(2)->R1 even,
//   Y5(5)->R2 odd, Y1(1)->R2 even, Y4(4)->R3 odd, Y0(0)->R3 even
static const uint8_t CARDPUTER_Y_TO_ROW[8] = { 3, 2, 1, 0, 3, 2, 1, 0 };
static const uint8_t CARDPUTER_Y_TO_PAR[8] = { 1, 1, 1, 1, 0, 0, 0, 0 };

// Special key codes (above printable ASCII)
enum CardputerKeyCode : uint8_t {
  CP_KEY_NONE      = 0x00,
  CP_KEY_BACKSPACE = 0x08,
  CP_KEY_TAB       = 0x09,
  CP_KEY_ENTER     = 0x0D,
  CP_KEY_ESC       = 0x1B,
  CP_KEY_FN        = 0x80,
  CP_KEY_SHIFT     = 0x81,
  CP_KEY_CTRL      = 0x82,
  CP_KEY_OPT       = 0x83,
  CP_KEY_ALT       = 0x84,
  CP_KEY_UP        = 0x90,
  CP_KEY_DOWN      = 0x91,
  CP_KEY_LEFT      = 0x92,
  CP_KEY_RIGHT     = 0x93,
  CP_KEY_DEL       = 0x7F
};

struct CardputerKeyLegend {
  uint8_t base;
  uint8_t shifted;
  uint8_t fn;
  const char* label;
};

// Exact 4x14 physical key layout of M5Stack Cardputer (S1..S56)
// Direct navigation without Fn:
//   - S1 (Row 0 Col 0): ESC (without Fn), '~' with Shift, '`' with Fn
//   - S40 (Row 2 Col 11): UP arrow (without Fn), ':' with Shift, ';' with Fn
//   - S53 (Row 3 Col 10): LEFT arrow (without Fn), '<' with Shift, ',' with Fn
//   - S54 (Row 3 Col 11): DOWN arrow (without Fn), '>' with Shift, '.' with Fn
//   - S55 (Row 3 Col 12): RIGHT arrow (without Fn), '?' with Shift, '/' with Fn
static const CardputerKeyLegend CARDPUTER_KEYMAP[CARDPUTER_KB_ROWS][CARDPUTER_KB_COLS] = {
  // Row 0: S1..S14
  {
    { CP_KEY_ESC, '~', '`', "ESC" },
    { '1', '!', '1', "1" },
    { '2', '@', '2', "2" },
    { '3', '#', '3', "3" },
    { '4', '$', '4', "4" },
    { '5', '%', '5', "5" },
    { '6', '^', '6', "6" },
    { '7', '&', '7', "7" },
    { '8', '*', '8', "8" },
    { '9', '(', '9', "9" },
    { '0', ')', '0', "0" },
    { '-', '_', '-', "-" },
    { '=', '+', '=', "=" },
    { CP_KEY_BACKSPACE, CP_KEY_BACKSPACE, CP_KEY_DEL, "DEL" }
  },
  // Row 1: S15..S28
  {
    { CP_KEY_TAB, CP_KEY_TAB, CP_KEY_TAB, "TAB" },
    { 'q', 'Q', 'q', "Q" },
    { 'w', 'W', 'w', "W" },
    { 'e', 'E', 'e', "E" },
    { 'r', 'R', 'r', "R" },
    { 't', 'T', 't', "T" },
    { 'y', 'Y', 'y', "Y" },
    { 'u', 'U', 'u', "U" },
    { 'i', 'I', 'i', "I" },
    { 'o', 'O', 'o', "O" },
    { 'p', 'P', 'p', "P" },
    { '[', '{', '[', "[" },
    { ']', '}', ']', "]" },
    { '\\', '|', '\\', "\\" }
  },
  // Row 2: S29..S42
  {
    { CP_KEY_FN, CP_KEY_FN, CP_KEY_FN, "FN" },
    { CP_KEY_SHIFT, CP_KEY_SHIFT, CP_KEY_SHIFT, "SHF" },
    { 'a', 'A', 'a', "A" },
    { 's', 'S', 's', "S" },
    { 'd', 'D', 'd', "D" },
    { 'f', 'F', 'f', "F" },
    { 'g', 'G', 'g', "G" },
    { 'h', 'H', 'h', "H" },
    { 'j', 'J', 'j', "J" },
    { 'k', 'K', 'k', "K" },
    { 'l', 'L', 'l', "L" },
    { CP_KEY_UP, ':', ';', "UP" },
    { '\'', '"', '\'', "'" },
    { CP_KEY_ENTER, CP_KEY_ENTER, CP_KEY_ENTER, "ENT" }
  },
  // Row 3: S43..S56
  {
    { CP_KEY_CTRL, CP_KEY_CTRL, CP_KEY_CTRL, "CTR" },
    { CP_KEY_OPT, CP_KEY_OPT, CP_KEY_OPT, "OPT" },
    { CP_KEY_ALT, CP_KEY_ALT, CP_KEY_ALT, "ALT" },
    { 'z', 'Z', 'z', "Z" },
    { 'x', 'X', 'x', "X" },
    { 'c', 'C', 'c', "C" },
    { 'v', 'V', 'v', "V" },
    { 'b', 'B', 'b', "B" },
    { 'n', 'N', 'n', "N" },
    { 'm', 'M', 'm', "M" },
    { CP_KEY_LEFT, '<', ',', "LFT" },
    { CP_KEY_DOWN, '>', '.', "DWN" },
    { CP_KEY_RIGHT, '?', '/', "RGT" },
    { ' ', ' ', ' ', "SPC" }
  }
};

struct CardputerKeyEvent {
  uint8_t code;
  uint8_t rawAscii; // Underlying printable ASCII for dual-use keys (e.g. '.' / '/' in Calc)
  uint8_t row;
  uint8_t col;
  bool fn;
  bool shift;
  bool ctrl;
  bool opt;
  bool alt;
};

// Live matrix state (exposed for Test Cardputer live visualizer & games)
static bool     cardputerKeyMatrix[CARDPUTER_KB_ROWS][CARDPUTER_KB_COLS];
static bool     cardputerKeyPrev[CARDPUTER_KB_ROWS][CARDPUTER_KB_COLS];
static uint32_t cardputerKeyDownMs[CARDPUTER_KB_ROWS][CARDPUTER_KB_COLS];
static uint32_t cardputerKeyLastRepMs[CARDPUTER_KB_ROWS][CARDPUTER_KB_COLS];
static uint8_t  cardputerLastYCode = 0;
static uint8_t  cardputerLastColPin = 0;
static char     cardputerLastKeyLabel[12] = "---";

// Permanent FIT display mode (240x240 offscreen canvas scaled to 240x135 ST7789V2) & virtual pointer
#define CARDPUTER_VIEW_FIT    0
static int16_t  cardputerCursorX      = 120; // Virtual pointer X (0..239)
static int16_t  cardputerCursorY      = 120; // Virtual pointer Y (0..239)
static bool     cardputerCursorShown  = false;
static uint32_t cardputerCursorHideMs = 0;
static uint8_t  cardputerMenuFocusIdx = 0;   // Highlighted icon index 0..5 on current 3x2 Main Menu page

// Per-list focused row indices for Up/Down + OK keyboard selection across all list apps
static int16_t  pipBoySelectedIdx     = 0;
static int16_t  settingsFocusIdx      = 0;
static int16_t  wifiScanFocusIdx      = 0;
static int16_t  wifiListFocusIdx      = 0;
static int16_t  btListFocusIdx        = 0;
static int16_t  hostsListFocusIdx     = 0;
static int16_t  eAddFocusIdx          = 0;
static int16_t  colorTableFocusIdx    = 0;
static int16_t  resistorFocusIdx      = 0;
static int16_t  morseFocusIdx         = 0;
static int16_t  dtmfFocusIdx          = 0;
static int16_t  paintGalleryFocusIdx  = 0;
static int16_t  vrecListFocusIdx      = 0;
static int16_t  weatherCityFocusIdx   = 0;
static int16_t  nasaEpicCityFocusIdx  = 0;

// Reusable cyclic screen/page index helper (Tab = +1, Fn+Tab = -1)
static inline uint8_t cardputerStepCyclic(uint8_t current, uint8_t count, int8_t delta) {
  if (count == 0) return 0;
  int16_t v = (int16_t)(((int16_t)current + (int16_t)delta) % (int16_t)count);
  if (v < 0) v = (int16_t)(v + (int16_t)count);
  return (uint8_t)v;
}

// Reusable list selection step helper (clamps selection and auto-scrolls visible window)
static inline bool cardputerStepListSelection(int16_t &selectedIdx, int16_t &scrollOffset,
                                              int16_t totalItems, int16_t visibleRows,
                                              int8_t delta) {
  if (totalItems <= 0) return false;
  if (selectedIdx < 0) selectedIdx = 0;
  if (selectedIdx >= totalItems) selectedIdx = (int16_t)(totalItems - 1);
  int16_t next = (int16_t)(selectedIdx + delta);
  if (next < 0) next = 0;
  if (next >= totalItems) next = (int16_t)(totalItems - 1);
  bool changed = (next != selectedIdx);
  selectedIdx = next;
  if (selectedIdx < scrollOffset) {
    scrollOffset = selectedIdx;
    changed = true;
  } else if (selectedIdx >= scrollOffset + visibleRows) {
    scrollOffset = (int16_t)(selectedIdx - visibleRows + 1);
    changed = true;
  }
  int16_t maxScroll = (totalItems > visibleRows) ? (int16_t)(totalItems - visibleRows) : 0;
  if (scrollOffset < 0) scrollOffset = 0;
  if (scrollOffset > maxScroll) scrollOffset = maxScroll;
  return changed;
}

static inline uint8_t cardputerResolveRawAscii(uint8_t r, uint8_t c, bool modShift) {
  const CardputerKeyLegend &leg = CARDPUTER_KEYMAP[r][c];
  if (modShift && leg.shifted >= 32 && leg.shifted <= 126) return leg.shifted;
  if (leg.base >= 32 && leg.base <= 126) return leg.base;
  if (leg.fn >= 32 && leg.fn <= 126) return leg.fn;
  return 0;
}

// Initialize 74HC138 address lines (G8/G9/G11) and 7 pull-up sense columns
void initCardputerKeyboard() {
  pinMode(CARDPUTER_KB_ADDR_A0, OUTPUT);
  pinMode(CARDPUTER_KB_ADDR_A1, OUTPUT);
  pinMode(CARDPUTER_KB_ADDR_A2, OUTPUT);
  digitalWrite(CARDPUTER_KB_ADDR_A0, LOW);
  digitalWrite(CARDPUTER_KB_ADDR_A1, LOW);
  digitalWrite(CARDPUTER_KB_ADDR_A2, LOW);

  for (uint8_t c = 0; c < 7; c++) {
    pinMode(CARDPUTER_KB_COL_PINS[c], INPUT_PULLUP);
  }
  memset(cardputerKeyMatrix, 0, sizeof(cardputerKeyMatrix));
  memset(cardputerKeyPrev, 0, sizeof(cardputerKeyPrev));
  memset(cardputerKeyDownMs, 0, sizeof(cardputerKeyDownMs));
  memset(cardputerKeyLastRepMs, 0, sizeof(cardputerKeyLastRepMs));
}

static inline void select74HC138Output(uint8_t yCode) {
  digitalWrite(CARDPUTER_KB_ADDR_A0, (yCode & 0x01) ? HIGH : LOW);
  digitalWrite(CARDPUTER_KB_ADDR_A1, (yCode & 0x02) ? HIGH : LOW);
  digitalWrite(CARDPUTER_KB_ADDR_A2, (yCode & 0x04) ? HIGH : LOW);
}

// Poll full 56-key matrix through 74HC138 (returns true if any key is currently held)
bool pollCardputerKeyboardRaw() {
  bool anyPressed = false;
  for (uint8_t y = 0; y < 8; y++) {
    select74HC138Output(y);
    delayMicroseconds(12); // Settling time through 74HC138 + 22R + trace capacitance
    uint8_t row = CARDPUTER_Y_TO_ROW[y];
    uint8_t par = CARDPUTER_Y_TO_PAR[y];
    for (uint8_t c = 0; c < 7; c++) {
      bool down = (digitalRead(CARDPUTER_KB_COL_PINS[c]) == LOW);
      uint8_t col = (uint8_t)(c * 2U + par);
      cardputerKeyMatrix[row][col] = down;
      if (down) {
        anyPressed = true;
        cardputerLastYCode = y;
        cardputerLastColPin = CARDPUTER_KB_COL_PINS[c];
      }
    }
  }
  return anyPressed;
}

bool isCardputerKeyHeld(uint8_t row, uint8_t col) {
  if (row >= CARDPUTER_KB_ROWS || col >= CARDPUTER_KB_COLS) return false;
  return cardputerKeyMatrix[row][col];
}

// Scan keyboard and emit at most one debounced/auto-repeating key event per poll
bool readCardputerKeyEvent(CardputerKeyEvent &ev) {
  memset(&ev, 0, sizeof(ev));
  pollCardputerKeyboardRaw();

  bool modFn    = cardputerKeyMatrix[2][0];
  bool modShift = cardputerKeyMatrix[2][1];
  bool modCtrl  = cardputerKeyMatrix[3][0];
  bool modOpt   = cardputerKeyMatrix[3][1];
  bool modAlt   = cardputerKeyMatrix[3][2];
  uint32_t now  = millis();

  bool emitted = false;
  for (uint8_t r = 0; r < CARDPUTER_KB_ROWS; r++) {
    for (uint8_t c = 0; c < CARDPUTER_KB_COLS; c++) {
      bool cur  = cardputerKeyMatrix[r][c];
      bool prev = cardputerKeyPrev[r][c];
      cardputerKeyPrev[r][c] = cur;

      uint8_t base = CARDPUTER_KEYMAP[r][c].base;
      bool isModifierOnly = (base == CP_KEY_FN || base == CP_KEY_SHIFT ||
                             base == CP_KEY_CTRL || base == CP_KEY_ALT);

      if (cur && !prev) {
        cardputerKeyDownMs[r][c] = now;
        cardputerKeyLastRepMs[r][c] = now;
        if (!emitted && !isModifierOnly) {
          uint8_t resolved = modFn ? CARDPUTER_KEYMAP[r][c].fn
                                   : (modShift ? CARDPUTER_KEYMAP[r][c].shifted : base);
          ev.code     = resolved;
          ev.rawAscii = cardputerResolveRawAscii(r, c, modShift);
          ev.row      = r;
          ev.col      = c;
          ev.fn       = modFn;
          ev.shift    = modShift;
          ev.ctrl     = modCtrl;
          ev.opt      = modOpt;
          ev.alt      = modAlt;
          strncpy(cardputerLastKeyLabel, CARDPUTER_KEYMAP[r][c].label, sizeof(cardputerLastKeyLabel) - 1);
          cardputerLastKeyLabel[sizeof(cardputerLastKeyLabel) - 1] = '\0';
          emitted = true;
        }
      } else if (cur && prev && !emitted && !isModifierOnly) {
        // Key auto-repeat (380 ms initial delay, 95 ms repeat cadence)
        if ((now - cardputerKeyDownMs[r][c] >= 380UL) &&
            (now - cardputerKeyLastRepMs[r][c] >= 95UL)) {
          cardputerKeyLastRepMs[r][c] = now;
          uint8_t resolved = modFn ? CARDPUTER_KEYMAP[r][c].fn
                                   : (modShift ? CARDPUTER_KEYMAP[r][c].shifted : base);
          ev.code     = resolved;
          ev.rawAscii = cardputerResolveRawAscii(r, c, modShift);
          ev.row      = r;
          ev.col      = c;
          ev.fn       = modFn;
          ev.shift    = modShift;
          ev.ctrl     = modCtrl;
          ev.opt      = modOpt;
          ev.alt      = modAlt;
          emitted = true;
        }
      }
    }
  }
  return emitted;
}

// Move virtual pointer by (dx, dy) within logical 240x240 FIT canvas
void cardputerMoveCursor(int16_t dx, int16_t dy) {
  cardputerCursorX = constrain((int16_t)(cardputerCursorX + dx), (int16_t)4, (int16_t)235);
  cardputerCursorY = constrain((int16_t)(cardputerCursorY + dy), (int16_t)4, (int16_t)235);
  cardputerCursorShown = true;
  cardputerCursorHideMs = millis() + 4500UL;
}

#endif // CARDPUTER_KEYBOARD_H
