#ifndef APP_RFID_H
#define APP_RFID_H

// ============================================================================
// RFID MODULE (SCREEN_RFID) — M5Stack RFID 2 Unit (WS1850S / MFRC522-I2C)
// Connected to M5Stack Cardputer side Grove HY2.0-4P port (G1=SCL, G2=SDA):
//   - Fixed I2C 7-bit address: 0x28 @ 100 kHz
//   - Self-contained bare-metal WS1850S / MFRC522-I2C driver (no external libs)
//   - Supports ISO14443A 4-byte & 7-byte UIDs, MIFARE Classic 1K/4K (Read/Write
//     with Block 0 & Sector Trailer safety guard) and MIFARE Ultralight / NTAG21x
//   - 3-page UI (Tab / Fn+Tab): 1/3 READ, 2/3 WRITE (QWERTY), 3/3 DUMP + SAVE
// ============================================================================

#define RFID_WS1850S_ADDR       0x28
#define RFID_PAGE_COUNT         3
#define RFID_DUMP_BLOCKS        8

// WS1850S / MFRC522 Register Addresses
#define WS_REG_COMMAND          0x01
#define WS_REG_COM_IEN          0x02
#define WS_REG_DIV_IEN          0x03
#define WS_REG_COM_IRQ          0x04
#define WS_REG_DIV_IRQ          0x05
#define WS_REG_ERROR            0x06
#define WS_REG_STATUS1          0x07
#define WS_REG_STATUS2          0x08
#define WS_REG_FIFO_DATA        0x09
#define WS_REG_FIFO_LEVEL       0x0A
#define WS_REG_CONTROL          0x0C
#define WS_REG_BIT_FRAMING      0x0D
#define WS_REG_COLL             0x0E
#define WS_REG_MODE             0x11
#define WS_REG_TX_MODE          0x12
#define WS_REG_RX_MODE          0x13
#define WS_REG_TX_CONTROL       0x14
#define WS_REG_TX_ASK           0x15
#define WS_REG_CRC_RESULT_H     0x21
#define WS_REG_CRC_RESULT_L     0x22
#define WS_REG_MOD_WIDTH        0x24
#define WS_REG_RF_CFG           0x26
#define WS_REG_T_MODE           0x2A
#define WS_REG_T_PRESCALER      0x2B
#define WS_REG_T_RELOAD_H       0x2C
#define WS_REG_T_RELOAD_L       0x2D
#define WS_REG_VERSION          0x37

// WS1850S / MFRC522 PCD Commands
#define WS_CMD_IDLE             0x00
#define WS_CMD_CALC_CRC         0x03
#define WS_CMD_TRANSCEIVE       0x0C
#define WS_CMD_MF_AUTHENT       0x0E
#define WS_CMD_SOFT_RESET       0x0F

// ISO14443A / MIFARE PICC Commands
#define PICC_CMD_REQA           0x26
#define PICC_CMD_WUPA           0x52
#define PICC_CMD_CT             0x88
#define PICC_CMD_SEL_CL1        0x93
#define PICC_CMD_SEL_CL2        0x95
#define PICC_CMD_HLTA           0x50
#define PICC_CMD_MF_AUTH_KEY_A  0x60
#define PICC_CMD_MF_READ        0x30
#define PICC_CMD_MF_WRITE       0xA0
#define PICC_CMD_UL_WRITE       0xA2

enum RfidStatusCode : uint8_t {
  RFID_OK = 0,
  RFID_ERR_NO_UNIT,
  RFID_ERR_TIMEOUT,
  RFID_ERR_COLLISION,
  RFID_ERR_CRC,
  RFID_ERR_AUTH,
  RFID_ERR_NAK,
  RFID_ERR_PROTECTED,
  RFID_ERR_VERIFY,
  RFID_ERR_PROTO
};

// Known MIFARE Classic Key A presets (user can cycle with [K])
static const uint8_t RFID_KEY_PRESETS[4][6] = {
  { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, // Factory default
  { 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5 }, // MAD key A
  { 0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7 }, // NFC Forum NDEF key A
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }  // Zero key
};
static const char* const RFID_KEY_NAMES[4] = {
  "FF..FF", "A0..A5", "D3..F7", "00..00"
};

// Safe default MIFARE Classic / Ultralight user data blocks (never Block 0 or sector trailers!)
static const uint8_t RFID_SAFE_BLOCKS[RFID_DUMP_BLOCKS] = { 1, 2, 4, 5, 6, 8, 9, 10 };

// Application state
static uint8_t  rfidPage             = 0;        // 0=READ, 1=WRITE, 2=DUMP
static bool     rfidUnitPresent      = false;
static uint8_t  rfidChipVersion      = 0;
static bool     rfidAutoScan         = true;
static uint8_t  rfidKeyIdx           = 0;
static uint8_t  rfidTargetBlock      = 4;        // Safe data block 4 (Sector 1, Block 0 / UL Page 4)

static bool     rfidHasTag           = false;
static uint8_t  rfidUid[10]          = {0};
static uint8_t  rfidUidLen           = 0;
static uint8_t  rfidAtqa[2]          = {0};
static uint8_t  rfidSak              = 0;
static bool     rfidIsUltralight     = false;
static bool     rfidDataValid        = false;
static uint8_t  rfidBlockData[16]    = {0};

static bool     rfidWriteHexMode     = false;    // false=ASCII TXT (up to 16 chars), true=HEX (32 hex digits)
static char     rfidWriteInput[34]   = "CARDPUTER RFID";
static uint8_t  rfidWriteBytes[16]   = {0};

static uint8_t  rfidDumpData[RFID_DUMP_BLOCKS][16];
static bool     rfidDumpValid[RFID_DUMP_BLOCKS];
static uint8_t  rfidDumpScroll       = 0;

static char     rfidStatusMsg[36]    = "Tap tag to RFID 2 Unit";
static uint16_t rfidStatusCol        = COLOR_SUBTEXT;
static uint32_t rfidLastPollMs       = 0;

// ----------------------------------------------------------------------------
// Safety helpers & payload formatting
// ----------------------------------------------------------------------------

// Guard: never allow writes to Block 0 (UID/Manuf) or MIFARE Classic sector trailers (block%4 == 3)
static bool rfidIsBlockSafeToWrite(uint8_t blockAddr, bool ultralight) {
  if (ultralight) {
    return (blockAddr >= 4 && blockAddr <= 36);
  }
  if (blockAddr == 0 || blockAddr >= 64) return false;
  if ((blockAddr % 4U) == 3U) return false;
  return true;
}

static uint8_t rfidStepSafeBlock(uint8_t cur, int8_t delta, bool ultralight) {
  int16_t b = (int16_t)cur;
  for (uint8_t tries = 0; tries < 64; tries++) {
    b += delta;
    if (ultralight) {
      if (b < 4) b = 36;
      if (b > 36) b = 4;
    } else {
      if (b < 1) b = 62;
      if (b > 62) b = 1;
    }
    if (rfidIsBlockSafeToWrite((uint8_t)b, ultralight)) {
      return (uint8_t)b;
    }
  }
  return 4;
}

static const char* rfidGetTagTypeName(uint8_t sak) {
  switch (sak & 0x7F) {
    case 0x00: return "Ultralight / NTAG";
    case 0x08: return "MIFARE Classic 1K";
    case 0x09: return "MIFARE Mini 0.3K";
    case 0x10:
    case 0x11: return "MIFARE Plus";
    case 0x18: return "MIFARE Classic 4K";
    case 0x20: return "ISO14443-4 / DESFire";
    default:   return "ISO14443A Tag";
  }
}

static int8_t rfidHexNibble(char c) {
  if (c >= '0' && c <= '9') return (int8_t)(c - '0');
  if (c >= 'A' && c <= 'F') return (int8_t)(c - 'A' + 10);
  if (c >= 'a' && c <= 'f') return (int8_t)(c - 'a' + 10);
  return -1;
}

static void rfidRebuildWriteBytes() {
  memset(rfidWriteBytes, 0, sizeof(rfidWriteBytes));
  if (!rfidWriteHexMode) {
    size_t len = strlen(rfidWriteInput);
    if (len > 16) len = 16;
    for (size_t i = 0; i < len; i++) {
      rfidWriteBytes[i] = (uint8_t)rfidWriteInput[i];
    }
  } else {
    uint8_t outIdx = 0;
    int8_t hi = -1;
    for (size_t i = 0; rfidWriteInput[i] != '\0' && outIdx < 16; i++) {
      int8_t nib = rfidHexNibble(rfidWriteInput[i]);
      if (nib < 0) continue;
      if (hi < 0) {
        hi = nib;
      } else {
        rfidWriteBytes[outIdx++] = (uint8_t)((hi << 4) | nib);
        hi = -1;
      }
    }
    if (hi >= 0 && outIdx < 16) {
      rfidWriteBytes[outIdx++] = (uint8_t)(hi << 4);
    }
  }
}

static void rfidFormatBytesHex(const uint8_t* data, uint8_t len, char* out, size_t outSize) {
  size_t pos = 0;
  for (uint8_t i = 0; i < len && pos + 3 < outSize; i++) {
    int n = snprintf(out + pos, outSize - pos, (i + 1 < len) ? "%02X " : "%02X", (unsigned)data[i]);
    if (n > 0) pos += (size_t)n;
  }
  if (pos < outSize) out[pos] = '\0';
}

static void rfidFormatBytesAscii(const uint8_t* data, uint8_t len, char* out, size_t outSize) {
  size_t pos = 0;
  for (uint8_t i = 0; i < len && pos + 1 < outSize; i++) {
    uint8_t b = data[i];
    out[pos++] = (b >= 32 && b <= 126) ? (char)b : '.';
  }
  if (pos < outSize) out[pos] = '\0';
}

static void rfidSetStatus(const char* msg, uint16_t col) {
  strncpy(rfidStatusMsg, msg, sizeof(rfidStatusMsg) - 1);
  rfidStatusMsg[sizeof(rfidStatusMsg) - 1] = '\0';
  rfidStatusCol = col;
}

// ----------------------------------------------------------------------------
// Bare-metal WS1850S (MFRC522-compatible) I2C Register Layer (addr 0x28)
// ----------------------------------------------------------------------------

static bool ws1850sWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(RFID_WS1850S_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission() == 0);
}

static bool ws1850sWriteRegBuf(uint8_t reg, const uint8_t* data, uint8_t len) {
  Wire.beginTransmission(RFID_WS1850S_ADDR);
  Wire.write(reg);
  for (uint8_t i = 0; i < len; i++) Wire.write(data[i]);
  return (Wire.endTransmission() == 0);
}

static uint8_t ws1850sReadReg(uint8_t reg, bool* okOut = NULL) {
  Wire.beginTransmission(RFID_WS1850S_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    if (okOut) *okOut = false;
    return 0;
  }
  if (Wire.requestFrom((uint8_t)RFID_WS1850S_ADDR, (uint8_t)1) != 1) {
    if (okOut) *okOut = false;
    return 0;
  }
  if (okOut) *okOut = true;
  return (uint8_t)Wire.read();
}

static void ws1850sSetBitMask(uint8_t reg, uint8_t mask) {
  uint8_t tmp = ws1850sReadReg(reg);
  ws1850sWriteReg(reg, (uint8_t)(tmp | mask));
}

static void ws1850sClearBitMask(uint8_t reg, uint8_t mask) {
  uint8_t tmp = ws1850sReadReg(reg);
  ws1850sWriteReg(reg, (uint8_t)(tmp & (~mask)));
}

static void ws1850sAntennaOn() {
  uint8_t v = ws1850sReadReg(WS_REG_TX_CONTROL);
  if ((v & 0x03U) != 0x03U) {
    ws1850sWriteReg(WS_REG_TX_CONTROL, (uint8_t)(v | 0x03U));
  }
}

static void ws1850sStopCrypto1() {
  ws1850sClearBitMask(WS_REG_STATUS2, 0x08);
}

// Probe and initialize M5Stack RFID 2 Unit (WS1850S @ I2C 0x28 on Grove G1/G2)
static bool ws1850sProbeAndInit() {
  cardputerAcquireGroveForI2C();
  Wire.beginTransmission(RFID_WS1850S_ADDR);
  if (Wire.endTransmission() != 0) {
    rfidUnitPresent = false;
    rfidChipVersion = 0;
    return false;
  }

  bool ok = false;
  uint8_t ver = ws1850sReadReg(WS_REG_VERSION, &ok);
  if (!ok || ver == 0x00 || ver == 0xFF) {
    rfidUnitPresent = false;
    rfidChipVersion = 0;
    return false;
  }

  // Soft reset WS1850S and wait for oscillator settle
  ws1850sWriteReg(WS_REG_COMMAND, WS_CMD_SOFT_RESET);
  delay(40);

  // Configure internal timer (25 ms timeout), 100% ASK modulation, CRC preset 0x6363, max Rx gain
  ws1850sWriteReg(WS_REG_TX_MODE, 0x00);
  ws1850sWriteReg(WS_REG_RX_MODE, 0x00);
  ws1850sWriteReg(WS_REG_MOD_WIDTH, 0x26);
  ws1850sWriteReg(WS_REG_T_MODE, 0x80);
  ws1850sWriteReg(WS_REG_T_PRESCALER, 0xA9);
  ws1850sWriteReg(WS_REG_T_RELOAD_H, 0x03);
  ws1850sWriteReg(WS_REG_T_RELOAD_L, 0xE8);
  ws1850sWriteReg(WS_REG_TX_ASK, 0x40);
  ws1850sWriteReg(WS_REG_MODE, 0x3D);
  ws1850sWriteReg(WS_REG_RF_CFG, 0x70);
  ws1850sAntennaOn();

  rfidUnitPresent = true;
  rfidChipVersion = ver;
  return true;
}

// Hardware CRC_A computation via WS1850S coprocessor
static RfidStatusCode ws1850sCalculateCRC(const uint8_t* data, uint8_t len, uint8_t outCrc[2]) {
  ws1850sWriteReg(WS_REG_COMMAND, WS_CMD_IDLE);
  ws1850sWriteReg(WS_REG_DIV_IRQ, 0x04);       // Clear CRCIRq
  ws1850sWriteReg(WS_REG_FIFO_LEVEL, 0x80);    // Flush FIFO
  ws1850sWriteRegBuf(WS_REG_FIFO_DATA, data, len);
  ws1850sWriteReg(WS_REG_COMMAND, WS_CMD_CALC_CRC);

  uint32_t startMs = millis();
  while (millis() - startMs < 20UL) {
    uint8_t n = ws1850sReadReg(WS_REG_DIV_IRQ);
    if (n & 0x04U) {
      ws1850sWriteReg(WS_REG_COMMAND, WS_CMD_IDLE);
      outCrc[0] = ws1850sReadReg(WS_REG_CRC_RESULT_L);
      outCrc[1] = ws1850sReadReg(WS_REG_CRC_RESULT_H);
      return RFID_OK;
    }
    delay(1);
  }
  return RFID_ERR_TIMEOUT;
}

// Low-level WS1850S Transceive / MFAuthent command execution
static RfidStatusCode ws1850sCommunicate(uint8_t cmd, uint8_t waitIrq,
                                         const uint8_t* sendData, uint8_t sendLen,
                                         uint8_t* backData, uint8_t* backLen,
                                         uint8_t* validBits = NULL, bool checkCrc = false) {
  uint8_t txLastBits = validBits ? (uint8_t)(*validBits & 0x07U) : 0U;
  uint8_t bitFraming = txLastBits;

  ws1850sWriteReg(WS_REG_COMMAND, WS_CMD_IDLE);
  ws1850sWriteReg(WS_REG_COM_IRQ, 0x7F);       // Clear all IRQ flags
  ws1850sWriteReg(WS_REG_FIFO_LEVEL, 0x80);    // Flush FIFO
  if (sendLen > 0) {
    ws1850sWriteRegBuf(WS_REG_FIFO_DATA, sendData, sendLen);
  }
  ws1850sWriteReg(WS_REG_BIT_FRAMING, bitFraming);
  ws1850sWriteReg(WS_REG_COMMAND, cmd);
  if (cmd == WS_CMD_TRANSCEIVE) {
    ws1850sSetBitMask(WS_REG_BIT_FRAMING, 0x80); // StartSend = 1
  }

  uint32_t startMs = millis();
  uint8_t irq = 0;
  bool completed = false;
  while (millis() - startMs < 40UL) {
    irq = ws1850sReadReg(WS_REG_COM_IRQ);
    if (irq & waitIrq) {
      completed = true;
      break;
    }
    if (irq & 0x01U) { // TimerIRq expired
      return RFID_ERR_TIMEOUT;
    }
    delay(1);
  }
  if (!completed) return RFID_ERR_TIMEOUT;

  uint8_t errReg = ws1850sReadReg(WS_REG_ERROR);
  if (errReg & 0x13U) { // BufferOvfl | ParityErr | ProtocolErr
    return RFID_ERR_PROTO;
  }
  if (errReg & 0x08U) { // CollErr
    return RFID_ERR_COLLISION;
  }

  if (backData && backLen) {
    uint8_t n = ws1850sReadReg(WS_REG_FIFO_LEVEL);
    if (n > *backLen) n = *backLen;
    *backLen = n;
    for (uint8_t i = 0; i < n; i++) {
      backData[i] = ws1850sReadReg(WS_REG_FIFO_DATA);
    }
    if (validBits) {
      *validBits = (uint8_t)(ws1850sReadReg(WS_REG_CONTROL) & 0x07U);
    }
    if (checkCrc) {
      if (n < 3) return RFID_ERR_CRC;
      uint8_t crc[2];
      RfidStatusCode st = ws1850sCalculateCRC(backData, (uint8_t)(n - 2), crc);
      if (st != RFID_OK) return st;
      if (backData[n - 2] != crc[0] || backData[n - 1] != crc[1]) {
        return RFID_ERR_CRC;
      }
    }
  }
  return RFID_OK;
}

// Wake / poll any ISO14443A card in field using WUPA (0x52)
static RfidStatusCode ws1850sWakeupA(uint8_t atqaOut[2]) {
  ws1850sClearBitMask(WS_REG_COLL, 0x80);
  uint8_t cmd = PICC_CMD_WUPA;
  uint8_t validBits = 7;
  uint8_t len = 2;
  RfidStatusCode st = ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, &cmd, 1, atqaOut, &len, &validBits, false);
  if (st != RFID_OK) return st;
  if (len != 2 || validBits != 0) return RFID_ERR_PROTO;
  return RFID_OK;
}

// Anti-collision + SELECT supporting both 4-byte (CL1) and 7-byte (CL1+CL2) ISO14443A UIDs
static RfidStatusCode ws1850sSelectTag(uint8_t uidOut[10], uint8_t &uidLenOut, uint8_t &sakOut) {
  uidLenOut = 0;
  sakOut    = 0;
  const uint8_t cascadeCmds[2] = { PICC_CMD_SEL_CL1, PICC_CMD_SEL_CL2 };

  for (uint8_t level = 0; level < 2; level++) {
    uint8_t acCmd[2] = { cascadeCmds[level], 0x20 };
    uint8_t acResp[5] = {0};
    uint8_t acLen = 5;
    uint8_t validBits = 0;
    RfidStatusCode st = ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, acCmd, 2, acResp, &acLen, &validBits, false);
    if (st != RFID_OK || acLen != 5) return (st == RFID_OK) ? RFID_ERR_PROTO : st;

    // Verify BCC XOR checksum
    uint8_t bcc = (uint8_t)(acResp[0] ^ acResp[1] ^ acResp[2] ^ acResp[3]);
    if (bcc != acResp[4]) return RFID_ERR_CRC;

    // Build SELECT frame: [SEL, 0x70, UID0..3, BCC, CRC_L, CRC_H]
    uint8_t selBuf[9];
    selBuf[0] = cascadeCmds[level];
    selBuf[1] = 0x70;
    memcpy(selBuf + 2, acResp, 5);
    st = ws1850sCalculateCRC(selBuf, 7, selBuf + 7);
    if (st != RFID_OK) return st;

    uint8_t sakResp[3] = {0};
    uint8_t sakLen = 3;
    validBits = 0;
    st = ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, selBuf, 9, sakResp, &sakLen, &validBits, true);
    if (st != RFID_OK || sakLen != 3) return (st == RFID_OK) ? RFID_ERR_PROTO : st;

    if (acResp[0] == PICC_CMD_CT && (sakResp[0] & 0x04U)) {
      // Cascade tag: copy 3 UID bytes and proceed to Cascade Level 2
      uidOut[uidLenOut++] = acResp[1];
      uidOut[uidLenOut++] = acResp[2];
      uidOut[uidLenOut++] = acResp[3];
    } else {
      // Final cascade level: copy 4 UID bytes
      uidOut[uidLenOut++] = acResp[0];
      uidOut[uidLenOut++] = acResp[1];
      uidOut[uidLenOut++] = acResp[2];
      uidOut[uidLenOut++] = acResp[3];
      sakOut = sakResp[0];
      return RFID_OK;
    }
  }
  return RFID_ERR_PROTO;
}

static void ws1850sHaltA() {
  uint8_t buf[4] = { PICC_CMD_HLTA, 0x00, 0x00, 0x00 };
  if (ws1850sCalculateCRC(buf, 2, buf + 2) == RFID_OK) {
    uint8_t dummy[2];
    uint8_t dLen = 2;
    ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, buf, 4, dummy, &dLen, NULL, false);
  }
  ws1850sStopCrypto1();
}

// Authenticate MIFARE Classic block with Key A
static RfidStatusCode ws1850sAuthClassicKeyA(uint8_t blockAddr, const uint8_t keyA[6],
                                             const uint8_t* uid, uint8_t uidLen) {
  if (uidLen < 4) return RFID_ERR_AUTH;
  uint8_t buf[12];
  buf[0] = PICC_CMD_MF_AUTH_KEY_A;
  buf[1] = blockAddr;
  memcpy(buf + 2, keyA, 6);
  // MIFARE Classic authentication uses last 4 UID bytes
  memcpy(buf + 8, uid + (uidLen - 4), 4);

  RfidStatusCode st = ws1850sCommunicate(WS_CMD_MF_AUTHENT, 0x10, buf, 12, NULL, NULL, NULL, false);
  if (st != RFID_OK) return RFID_ERR_AUTH;
  uint8_t st2 = ws1850sReadReg(WS_REG_STATUS2);
  return (st2 & 0x08U) ? RFID_OK : RFID_ERR_AUTH;
}

// Read 16 bytes (1 MIFARE Classic block or 4 consecutive Ultralight/NTAG pages)
static RfidStatusCode ws1850sReadBlock16(uint8_t blockAddr, uint8_t out16[16]) {
  uint8_t cmd[4] = { PICC_CMD_MF_READ, blockAddr, 0x00, 0x00 };
  RfidStatusCode st = ws1850sCalculateCRC(cmd, 2, cmd + 2);
  if (st != RFID_OK) return st;

  uint8_t resp[18];
  uint8_t respLen = 18;
  uint8_t validBits = 0;
  st = ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, cmd, 4, resp, &respLen, &validBits, true);
  if (st != RFID_OK || respLen != 18) return (st == RFID_OK) ? RFID_ERR_PROTO : st;
  memcpy(out16, resp, 16);
  return RFID_OK;
}

// Write 16 bytes to a MIFARE Classic data block (with 4-bit ACK check)
static RfidStatusCode ws1850sWriteClassicBlock16(uint8_t blockAddr, const uint8_t data16[16]) {
  if (!rfidIsBlockSafeToWrite(blockAddr, false)) return RFID_ERR_PROTECTED;

  uint8_t cmd[4] = { PICC_CMD_MF_WRITE, blockAddr, 0x00, 0x00 };
  RfidStatusCode st = ws1850sCalculateCRC(cmd, 2, cmd + 2);
  if (st != RFID_OK) return st;

  uint8_t ack[2] = {0};
  uint8_t ackLen = 2;
  uint8_t validBits = 0;
  st = ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, cmd, 4, ack, &ackLen, &validBits, false);
  if (st != RFID_OK || ackLen != 1 || validBits != 4 || (ack[0] & 0x0FU) != 0x0AU) {
    return RFID_ERR_NAK;
  }

  uint8_t frame[18];
  memcpy(frame, data16, 16);
  st = ws1850sCalculateCRC(frame, 16, frame + 16);
  if (st != RFID_OK) return st;

  ackLen = 2;
  validBits = 0;
  st = ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, frame, 18, ack, &ackLen, &validBits, false);
  if (st != RFID_OK || ackLen != 1 || validBits != 4 || (ack[0] & 0x0FU) != 0x0AU) {
    return RFID_ERR_NAK;
  }
  return RFID_OK;
}

// Write 4 bytes to a single MIFARE Ultralight / NTAG21x page (0xA2)
static RfidStatusCode ws1850sWriteUltralightPage4(uint8_t pageAddr, const uint8_t data4[4]) {
  if (!rfidIsBlockSafeToWrite(pageAddr, true)) return RFID_ERR_PROTECTED;

  uint8_t frame[8];
  frame[0] = PICC_CMD_UL_WRITE;
  frame[1] = pageAddr;
  memcpy(frame + 2, data4, 4);
  RfidStatusCode st = ws1850sCalculateCRC(frame, 6, frame + 6);
  if (st != RFID_OK) return st;

  uint8_t ack[2] = {0};
  uint8_t ackLen = 2;
  uint8_t validBits = 0;
  st = ws1850sCommunicate(WS_CMD_TRANSCEIVE, 0x30, frame, 8, ack, &ackLen, &validBits, false);
  if (st != RFID_OK || ackLen != 1 || validBits != 4 || (ack[0] & 0x0FU) != 0x0AU) {
    return RFID_ERR_NAK;
  }
  return RFID_OK;
}

// ----------------------------------------------------------------------------
// High-level RFID Operations (Read, Write + Verify, Dump, Save to SD/SPIFFS)
// ----------------------------------------------------------------------------

static bool rfidReadTagOnce(bool quietIfNoTag) {
  if (!rfidUnitPresent && !ws1850sProbeAndInit()) {
    rfidSetStatus("No WS1850S @ 0x28 (G1/G2)", COLOR_RED);
    return false;
  }

  ws1850sStopCrypto1();
  uint8_t atqa[2] = {0};
  if (ws1850sWakeupA(atqa) != RFID_OK) {
    if (!quietIfNoTag) {
      rfidSetStatus("No tag detected", COLOR_WARN);
    }
    return false;
  }

  uint8_t uid[10] = {0};
  uint8_t uidLen  = 0;
  uint8_t sak     = 0;
  if (ws1850sSelectTag(uid, uidLen, sak) != RFID_OK) {
    ws1850sHaltA();
    rfidSetStatus("Tag select error", COLOR_RED);
    return false;
  }

  rfidHasTag       = true;
  rfidUidLen       = uidLen;
  memcpy(rfidUid, uid, sizeof(rfidUid));
  rfidAtqa[0]      = atqa[0];
  rfidAtqa[1]      = atqa[1];
  rfidSak          = sak;
  rfidIsUltralight = ((sak & 0x7FU) == 0x00U);

  if (!rfidIsBlockSafeToWrite(rfidTargetBlock, rfidIsUltralight)) {
    rfidTargetBlock = 4;
  }

  uint8_t buf16[16] = {0};
  RfidStatusCode st = RFID_OK;
  if (rfidIsUltralight) {
    st = ws1850sReadBlock16(rfidTargetBlock, buf16);
  } else {
    st = ws1850sAuthClassicKeyA(rfidTargetBlock, RFID_KEY_PRESETS[rfidKeyIdx], uid, uidLen);
    if (st == RFID_OK) {
      st = ws1850sReadBlock16(rfidTargetBlock, buf16);
    }
  }
  ws1850sHaltA();

  if (st == RFID_OK) {
    memcpy(rfidBlockData, buf16, 16);
    rfidDataValid = true;
    char msg[36];
    snprintf(msg, sizeof(msg), "READ OK (%s %u)", rfidIsUltralight ? "PG" : "BLK", (unsigned)rfidTargetBlock);
    rfidSetStatus(msg, COLOR_GREEN);
    setCardputerRgbLed(0, 48, 16);
    touchVibActive = true;
    touchVibEndMs  = millis() + 90UL;
    return true;
  }

  rfidDataValid = false;
  rfidSetStatus((st == RFID_ERR_AUTH) ? "UID OK | Key A auth failed" : "UID OK | Block read error", COLOR_WARN);
  return true;
}

static bool rfidWriteTagNow() {
  if (!rfidUnitPresent && !ws1850sProbeAndInit()) {
    rfidSetStatus("No WS1850S @ 0x28 (G1/G2)", COLOR_RED);
    return false;
  }

  rfidRebuildWriteBytes();
  ws1850sStopCrypto1();

  uint8_t atqa[2] = {0};
  if (ws1850sWakeupA(atqa) != RFID_OK) {
    rfidSetStatus("Hold tag near RFID 2 Unit!", COLOR_WARN);
    return false;
  }

  uint8_t uid[10] = {0};
  uint8_t uidLen  = 0;
  uint8_t sak     = 0;
  if (ws1850sSelectTag(uid, uidLen, sak) != RFID_OK) {
    ws1850sHaltA();
    rfidSetStatus("Tag select error", COLOR_RED);
    return false;
  }

  bool isUl = ((sak & 0x7FU) == 0x00U);
  rfidHasTag       = true;
  rfidUidLen       = uidLen;
  memcpy(rfidUid, uid, sizeof(rfidUid));
  rfidAtqa[0]      = atqa[0];
  rfidAtqa[1]      = atqa[1];
  rfidSak          = sak;
  rfidIsUltralight = isUl;

  if (!rfidIsBlockSafeToWrite(rfidTargetBlock, isUl)) {
    ws1850sHaltA();
    rfidSetStatus("Protected block (0/Trailer)", COLOR_RED);
    return false;
  }

  RfidStatusCode st = RFID_OK;
  if (isUl) {
    // Write 16 bytes across 4 consecutive 4-byte user pages (rfidTargetBlock .. +3)
    for (uint8_t p = 0; p < 4 && st == RFID_OK; p++) {
      st = ws1850sWriteUltralightPage4((uint8_t)(rfidTargetBlock + p), rfidWriteBytes + p * 4);
    }
  } else {
    st = ws1850sAuthClassicKeyA(rfidTargetBlock, RFID_KEY_PRESETS[rfidKeyIdx], uid, uidLen);
    if (st == RFID_OK) {
      st = ws1850sWriteClassicBlock16(rfidTargetBlock, rfidWriteBytes);
    }
  }

  // Read-back verification
  uint8_t verifyBuf[16] = {0};
  if (st == RFID_OK) {
    st = ws1850sReadBlock16(rfidTargetBlock, verifyBuf);
    if (st == RFID_OK && memcmp(verifyBuf, rfidWriteBytes, 16) != 0) {
      st = RFID_ERR_VERIFY;
    }
  }
  ws1850sHaltA();

  if (st == RFID_OK) {
    memcpy(rfidBlockData, verifyBuf, 16);
    rfidDataValid = true;
    char msg[36];
    snprintf(msg, sizeof(msg), "WRITE + VERIFY OK (%s %u)", isUl ? "PG" : "BLK", (unsigned)rfidTargetBlock);
    rfidSetStatus(msg, COLOR_GREEN);
    setCardputerRgbLed(0, 56, 0);
    touchVibActive = true;
    touchVibEndMs  = millis() + 140UL;
    return true;
  }

  if (st == RFID_ERR_AUTH)        rfidSetStatus("WRITE ERR: Key A auth fail", COLOR_RED);
  else if (st == RFID_ERR_VERIFY) rfidSetStatus("WRITE ERR: Verify mismatch", COLOR_RED);
  else if (st == RFID_ERR_NAK)    rfidSetStatus("WRITE ERR: Tag NAK / Locked", COLOR_RED);
  else                            rfidSetStatus("WRITE ERR: RF comm fail", COLOR_RED);
  return false;
}

// Copy last read 16-byte block into the Write editor buffer for easy tag cloning
static void rfidCopyReadToWriteBuffer() {
  if (!rfidDataValid) {
    rfidSetStatus("Read a tag first", COLOR_WARN);
    return;
  }
  if (rfidWriteHexMode) {
    char hexBuf[34];
    for (uint8_t i = 0; i < 16; i++) {
      snprintf(hexBuf + i * 2, 3, "%02X", (unsigned)rfidBlockData[i]);
    }
    hexBuf[32] = '\0';
    strncpy(rfidWriteInput, hexBuf, sizeof(rfidWriteInput) - 1);
    rfidWriteInput[sizeof(rfidWriteInput) - 1] = '\0';
  } else {
    uint8_t pos = 0;
    for (uint8_t i = 0; i < 16; i++) {
      if (rfidBlockData[i] == 0) break;
      uint8_t b = rfidBlockData[i];
      rfidWriteInput[pos++] = (b >= 32 && b <= 126) ? (char)b : '.';
    }
    rfidWriteInput[pos] = '\0';
  }
  rfidRebuildWriteBytes();
  rfidPage = 1;
  rfidSetStatus("Copied read block -> WRITE", COLOR_ACCENT);
}

// Read all 8 safe user blocks into the Dump table
static bool rfidDumpBlocksNow() {
  if (!rfidUnitPresent && !ws1850sProbeAndInit()) {
    rfidSetStatus("No WS1850S @ 0x28 (G1/G2)", COLOR_RED);
    return false;
  }
  memset(rfidDumpValid, 0, sizeof(rfidDumpValid));
  ws1850sStopCrypto1();

  uint8_t atqa[2] = {0};
  if (ws1850sWakeupA(atqa) != RFID_OK) {
    rfidSetStatus("Hold tag to dump blocks", COLOR_WARN);
    return false;
  }
  uint8_t uid[10] = {0};
  uint8_t uidLen  = 0;
  uint8_t sak     = 0;
  if (ws1850sSelectTag(uid, uidLen, sak) != RFID_OK) {
    ws1850sHaltA();
    rfidSetStatus("Tag select error", COLOR_RED);
    return false;
  }

  rfidHasTag       = true;
  rfidUidLen       = uidLen;
  memcpy(rfidUid, uid, sizeof(rfidUid));
  rfidAtqa[0]      = atqa[0];
  rfidAtqa[1]      = atqa[1];
  rfidSak          = sak;
  rfidIsUltralight = ((sak & 0x7FU) == 0x00U);

  uint8_t okCount = 0;
  for (uint8_t i = 0; i < RFID_DUMP_BLOCKS; i++) {
    uint8_t blk = rfidIsUltralight ? (uint8_t)(4U + i * 4U) : RFID_SAFE_BLOCKS[i];
    RfidStatusCode st = RFID_OK;
    if (!rfidIsUltralight) {
      st = ws1850sAuthClassicKeyA(blk, RFID_KEY_PRESETS[rfidKeyIdx], uid, uidLen);
    }
    if (st == RFID_OK) {
      st = ws1850sReadBlock16(blk, rfidDumpData[i]);
      if (st == RFID_OK) {
        rfidDumpValid[i] = true;
        okCount++;
      }
    }
  }
  ws1850sHaltA();

  char msg[36];
  snprintf(msg, sizeof(msg), "DUMP OK: %u/%u blocks", (unsigned)okCount, (unsigned)RFID_DUMP_BLOCKS);
  rfidSetStatus(msg, okCount > 0 ? COLOR_GREEN : COLOR_WARN);
  return (okCount > 0);
}

// Save last read/dumped RFID tag to MicroSD /rfid/ (or SPIFFS fallback)
static void rfidSaveDumpToStorage() {
  if (!rfidHasTag) {
    rfidSetStatus("Nothing to save yet", COLOR_WARN);
    return;
  }
  char uidHex[24] = "";
  for (uint8_t i = 0; i < rfidUidLen && i < 10; i++) {
    char tmp[4];
    snprintf(tmp, sizeof(tmp), "%02X", (unsigned)rfidUid[i]);
    strncat(uidHex, tmp, sizeof(uidHex) - strlen(uidHex) - 1);
  }
  char path[48];
  bool useSd = sdCardMounted;
  if (useSd) {
    if (!SD.exists("/rfid")) SD.mkdir("/rfid");
    snprintf(path, sizeof(path), "/rfid/tag_%s.txt", uidHex);
  } else {
    if (!flashFsEnsureMounted()) {
      rfidSetStatus("No SD / SPIFFS storage", COLOR_RED);
      return;
    }
    snprintf(path, sizeof(path), "/rfid_%s.txt", uidHex);
  }

  File f = useSd ? SD.open(path, FILE_WRITE) : flashFs().open(path, FILE_WRITE);
  if (!f) {
    rfidSetStatus("Save open failed", COLOR_RED);
    return;
  }
  f.printf("UID: %s\nType: %s\nSAK: 0x%02X ATQA: %02X %02X\n",
           uidHex, rfidGetTagTypeName(rfidSak), (unsigned)rfidSak,
           (unsigned)rfidAtqa[0], (unsigned)rfidAtqa[1]);
  char hexLine[56], ascLine[20];
  for (uint8_t i = 0; i < RFID_DUMP_BLOCKS; i++) {
    if (!rfidDumpValid[i]) continue;
    uint8_t blk = rfidIsUltralight ? (uint8_t)(4U + i * 4U) : RFID_SAFE_BLOCKS[i];
    rfidFormatBytesHex(rfidDumpData[i], 16, hexLine, sizeof(hexLine));
    rfidFormatBytesAscii(rfidDumpData[i], 16, ascLine, sizeof(ascLine));
    f.printf("BLK %02u: %s | %s\n", (unsigned)blk, hexLine, ascLine);
  }
  if (rfidDataValid) {
    rfidFormatBytesHex(rfidBlockData, 16, hexLine, sizeof(hexLine));
    rfidFormatBytesAscii(rfidBlockData, 16, ascLine, sizeof(ascLine));
    f.printf("LAST BLK %02u: %s | %s\n", (unsigned)rfidTargetBlock, hexLine, ascLine);
  }
  f.close();
  rfidSetStatus(useSd ? "Saved to SD /rfid/" : "Saved to SPIFFS", COLOR_GREEN);
}

// ----------------------------------------------------------------------------
// Lifecycle: Enter, Periodic Poll, Exit (strict Grove G1/G2 bus arbitration)
// ----------------------------------------------------------------------------

void enterRfidScreen() {
  rfidPage = 0;
  rfidRebuildWriteBytes();
  currentScreen = SCREEN_RFID;
  cardputerAcquireGroveForI2C();
  if (ws1850sProbeAndInit()) {
    char msg[36];
    snprintf(msg, sizeof(msg), "WS1850S 0x28 v%02X Ready", (unsigned)rfidChipVersion);
    rfidSetStatus(msg, COLOR_GREEN);
  } else {
    rfidSetStatus("Connect RFID 2 Unit (G1/G2)", COLOR_WARN);
  }
  rfidLastPollMs = millis();
}

void exitRfidScreen() {
  if (rfidUnitPresent && groveBusOwner == GROVE_BUS_I2C) {
    ws1850sStopCrypto1();
    ws1850sClearBitMask(WS_REG_TX_CONTROL, 0x03); // Turn off 13.56 MHz RF field
  }
  if (settingPowerGps) {
    cardputerAcquireGroveForGpsUart();
  } else {
    cardputerReleaseGroveBus();
  }
}

void updateRfid() {
  if (currentScreen != SCREEN_RFID || blState == BL_STATE_OFF) return;
  uint32_t now = millis();
  if (rfidPage == 0 && rfidAutoScan && (now - rfidLastPollMs >= 600UL)) {
    rfidLastPollMs = now;
    if (rfidReadTagOnce(true)) {
      renderCurrentScreen();
    }
  }
}

// ----------------------------------------------------------------------------
// UI Rendering (3 pages: 1/3 READ, 2/3 WRITE, 3/3 DUMP)
// ----------------------------------------------------------------------------

static void drawTopRightRfidPageIcon() {
  uint16_t col = (rfidPage == 0) ? COLOR_ACCENT : ((rfidPage == 1) ? COLOR_WARN : COLOR_GREEN);
  const char* lbl = (rfidPage == 0) ? "1/3" : ((rfidPage == 1) ? "2/3" : "3/3");
  canvas.fillRoundRect(204, 2, 32, 24, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(204, 2, 32, 24, 6, col);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(col, COLOR_HEX_FILL);
  canvas.drawString(lbl, 220, 14);
}

void drawRfidScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightRfidPageIcon();

  char buf[52];

  // Header strip
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  if (rfidPage == 0)      canvas.drawString("RFID 2 READ (WS1850S)", 8, 36);
  else if (rfidPage == 1) canvas.drawString("RFID 2 WRITE (QWERTY)", 8, 36);
  else                    canvas.drawString("RFID 2 MEMORY DUMP", 8, 36);

  canvas.setTextDatum(middle_right);
  canvas.setTextColor(rfidUnitPresent ? COLOR_GREEN : COLOR_RED, COLOR_BG);
  if (rfidUnitPresent) {
    snprintf(buf, sizeof(buf), "0x28 v%02X", (unsigned)rfidChipVersion);
    canvas.drawString(buf, 234, 36);
  } else {
    canvas.drawString("NO UNIT", 234, 36);
  }

  if (rfidPage == 0) {
    // Card 1: Tag UID, Type, SAK/ATQA, Target Block
    canvas.fillRoundRect(6, 46, 228, 66, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(6, 46, 228, 66, 6, rfidHasTag ? COLOR_GREEN : COLOR_HEX_BORDER);
    canvas.setTextDatum(top_left);
    if (rfidHasTag) {
      char uidStr[32];
      rfidFormatBytesHex(rfidUid, rfidUidLen, uidStr, sizeof(uidStr));
      canvas.setFont(&fonts::Font2);
      canvas.setTextColor(COLOR_GREEN, COLOR_HEX_FILL);
      canvas.drawString(uidStr, 12, 52);

      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
      snprintf(buf, sizeof(buf), "%s  (%uB UID)", rfidGetTagTypeName(rfidSak), (unsigned)rfidUidLen);
      canvas.drawString(buf, 12, 74);

      canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
      snprintf(buf, sizeof(buf), "SAK:%02X ATQA:%02X%02X  %s:%u Key:%s",
               (unsigned)rfidSak, (unsigned)rfidAtqa[0], (unsigned)rfidAtqa[1],
               rfidIsUltralight ? "PG" : "BLK", (unsigned)rfidTargetBlock, RFID_KEY_NAMES[rfidKeyIdx]);
      canvas.drawString(buf, 12, 92);
    } else {
      canvas.setFont(&fonts::Font2);
      canvas.setTextColor(COLOR_WARN, COLOR_HEX_FILL);
      canvas.drawString("Present 13.56MHz Tag", 12, 56);
      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
      snprintf(buf, sizeof(buf), "Target %s:%u  KeyA:%s  Auto:%s",
               rfidIsUltralight ? "PG" : "BLK", (unsigned)rfidTargetBlock,
               RFID_KEY_NAMES[rfidKeyIdx], rfidAutoScan ? "ON" : "OFF");
      canvas.drawString(buf, 12, 86);
    }

    // Card 2: 16-byte HEX + ASCII preview
    canvas.fillRoundRect(6, 118, 228, 64, 6, COLOR_TOPBAR);
    canvas.drawRoundRect(6, 118, 228, 64, 6, rfidDataValid ? COLOR_ACCENT : COLOR_HEX_BORDER);
    canvas.setTextDatum(top_left);
    canvas.setFont(&fonts::Font0);
    if (rfidDataValid) {
      char h1[28], h2[28], asc[20];
      rfidFormatBytesHex(rfidBlockData, 8, h1, sizeof(h1));
      rfidFormatBytesHex(rfidBlockData + 8, 8, h2, sizeof(h2));
      rfidFormatBytesAscii(rfidBlockData, 16, asc, sizeof(asc));
      canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
      canvas.drawString(h1, 12, 124);
      canvas.drawString(h2, 12, 138);
      canvas.setTextColor(COLOR_TEXT, COLOR_TOPBAR);
      snprintf(buf, sizeof(buf), "ASCII: %s", asc);
      canvas.drawString(buf, 12, 158);
    } else {
      canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
      canvas.drawString("No block data read yet", 12, 136);
      canvas.drawString("Up/Down: Block  OK: Scan", 12, 154);
    }

    // Status strip
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(rfidStatusCol, COLOR_BG);
    canvas.drawString(rfidStatusMsg, 120, 190);

    // Bottom action buttons: READ [OK] | ->WRITE [C] | KEY [K]
    canvas.fillRoundRect(6, 200, 74, 34, 6, COLOR_HEX_ACTIVE);
    canvas.drawRoundRect(6, 200, 74, 34, 6, COLOR_GREEN);
    canvas.setTextColor(COLOR_GREEN, COLOR_HEX_ACTIVE);
    canvas.drawString("READ [OK]", 43, 217);

    canvas.fillRoundRect(84, 200, 74, 34, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(84, 200, 74, 34, 6, COLOR_ACCENT);
    canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
    canvas.drawString("->WR [C]", 121, 217);

    canvas.fillRoundRect(162, 200, 72, 34, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(162, 200, 72, 34, 6, COLOR_WARN);
    canvas.setTextColor(COLOR_WARN, COLOR_HEX_FILL);
    canvas.drawString("KEY [K]", 198, 217);
    return;
  }

  if (rfidPage == 1) {
    rfidRebuildWriteBytes();

    // Target block & mode bar
    canvas.fillRoundRect(6, 46, 228, 32, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(6, 46, 228, 32, 6, COLOR_WARN);
    canvas.setTextDatum(middle_left);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_TEXT, COLOR_HEX_FILL);
    snprintf(buf, sizeof(buf), "Target %s:%u (Up/Dn)  Key:%s",
             rfidIsUltralight ? "PG" : "BLK", (unsigned)rfidTargetBlock, RFID_KEY_NAMES[rfidKeyIdx]);
    canvas.drawString(buf, 12, 62);

    canvas.setTextDatum(middle_right);
    canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
    canvas.drawString(rfidWriteHexMode ? "HEX" : "TXT", 226, 62);

    // Direct QWERTY text/hex input box
    canvas.fillRoundRect(6, 84, 228, 40, 6, COLOR_TOPBAR);
    canvas.drawRoundRect(6, 84, 228, 40, 6, COLOR_ACCENT);
    canvas.setTextDatum(top_left);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    canvas.drawString(rfidWriteHexMode ? "Type 32 HEX chars (DEL=erase):" : "Type ASCII (16B max, DEL=erase):", 12, 88);
    canvas.setFont(&fonts::Font2);
    canvas.setTextColor(COLOR_TEXT, COLOR_TOPBAR);
    snprintf(buf, sizeof(buf), "%s_", rfidWriteInput);
    canvas.drawString(buf, 12, 102);

    // Live 16-byte HEX preview
    canvas.fillRoundRect(6, 130, 228, 48, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(6, 130, 228, 48, 6, COLOR_HEX_BORDER);
    char h1[28], h2[28];
    rfidFormatBytesHex(rfidWriteBytes, 8, h1, sizeof(h1));
    rfidFormatBytesHex(rfidWriteBytes + 8, 8, h2, sizeof(h2));
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
    canvas.drawString(h1, 12, 136);
    canvas.drawString(h2, 12, 152);
    canvas.setTextColor(COLOR_GREEN, COLOR_HEX_FILL);
    canvas.drawString("Safe guard: Block 0 & Trailers locked", 12, 166);

    // Status message
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(rfidStatusCol, COLOR_BG);
    canvas.drawString(rfidStatusMsg, 120, 189);

    // Bottom buttons: MODE | WRITE [OK] | CLR
    canvas.fillRoundRect(6, 200, 66, 34, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(6, 200, 66, 34, 6, COLOR_ACCENT);
    canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
    canvas.drawString(rfidWriteHexMode ? "TXT" : "HEX", 39, 217);

    canvas.fillRoundRect(78, 200, 96, 34, 6, COLOR_HEX_ACTIVE);
    canvas.drawRoundRect(78, 200, 96, 34, 6, COLOR_WARN);
    canvas.setTextColor(COLOR_WARN, COLOR_HEX_ACTIVE);
    canvas.drawString("WRITE [OK]", 126, 217);

    canvas.fillRoundRect(180, 200, 54, 34, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(180, 200, 54, 34, 6, COLOR_RED);
    canvas.setTextColor(COLOR_RED, COLOR_HEX_FILL);
    canvas.drawString("CLR", 207, 217);
    return;
  }

  // Page 3: Multi-block DUMP + Save to SD/SPIFFS
  const uint8_t visibleRows = 4;
  if (rfidDumpScroll + visibleRows > RFID_DUMP_BLOCKS) {
    rfidDumpScroll = (uint8_t)(RFID_DUMP_BLOCKS - visibleRows);
  }
  for (uint8_t r = 0; r < visibleRows; r++) {
    uint8_t idx = (uint8_t)(rfidDumpScroll + r);
    int16_t ry  = (int16_t)(46 + r * 34);
    uint8_t blk = rfidIsUltralight ? (uint8_t)(4U + idx * 4U) : RFID_SAFE_BLOCKS[idx];

    canvas.fillRoundRect(6, ry, 228, 30, 5, COLOR_TOPBAR);
    canvas.drawRoundRect(6, ry, 228, 30, 5, rfidDumpValid[idx] ? COLOR_ACCENT : COLOR_HEX_BORDER);
    canvas.setTextDatum(top_left);
    canvas.setFont(&fonts::Font0);
    if (rfidDumpValid[idx]) {
      char h1[28], asc[18];
      rfidFormatBytesHex(rfidDumpData[idx], 8, h1, sizeof(h1));
      rfidFormatBytesAscii(rfidDumpData[idx], 16, asc, sizeof(asc));
      snprintf(buf, sizeof(buf), "B%02u: %s", (unsigned)blk, h1);
      canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
      canvas.drawString(buf, 11, ry + 4);
      snprintf(buf, sizeof(buf), "TXT: %s", asc);
      canvas.setTextColor(COLOR_TEXT, COLOR_TOPBAR);
      canvas.drawString(buf, 11, ry + 17);
    } else {
      snprintf(buf, sizeof(buf), "B%02u: -- (press OK to dump)", (unsigned)blk);
      canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
      canvas.drawString(buf, 11, ry + 11);
    }
  }

  canvas.setTextDatum(middle_center);
  canvas.setTextColor(rfidStatusCol, COLOR_BG);
  canvas.drawString(rfidStatusMsg, 120, 190);

  canvas.fillRoundRect(6, 200, 110, 34, 6, COLOR_HEX_ACTIVE);
  canvas.drawRoundRect(6, 200, 110, 34, 6, COLOR_GREEN);
  canvas.setTextColor(COLOR_GREEN, COLOR_HEX_ACTIVE);
  canvas.drawString("DUMP [OK]", 61, 217);

  canvas.fillRoundRect(124, 200, 110, 34, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(124, 200, 110, 34, 6, COLOR_ACCENT);
  canvas.setTextColor(COLOR_ACCENT, COLOR_HEX_FILL);
  canvas.drawString("SAVE [S]", 179, 217);
}

// ----------------------------------------------------------------------------
// Input Handlers (Tap & Direct 56-Key Cardputer Keyboard)
// ----------------------------------------------------------------------------

void handleRfidScreenTap(int16_t x, int16_t y) {
  if (x <= 44 && y <= 34) {
    exitRfidScreen();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  if (x >= 196 && y <= 34) {
    rfidPage = (uint8_t)((rfidPage + 1U) % RFID_PAGE_COUNT);
    renderCurrentScreen();
    return;
  }

  if (rfidPage == 0 && y >= 196) {
    if (x <= 80) {
      rfidReadTagOnce(false);
    } else if (x <= 158) {
      rfidCopyReadToWriteBuffer();
    } else {
      rfidKeyIdx = (uint8_t)((rfidKeyIdx + 1U) % 4U);
      rfidSetStatus("Key A preset switched", COLOR_ACCENT);
    }
    renderCurrentScreen();
    return;
  }

  if (rfidPage == 1 && y >= 196) {
    if (x <= 72) {
      rfidWriteHexMode = !rfidWriteHexMode;
      rfidWriteInput[0] = '\0';
      rfidRebuildWriteBytes();
      rfidSetStatus(rfidWriteHexMode ? "Switched to HEX mode" : "Switched to TXT mode", COLOR_ACCENT);
    } else if (x <= 176) {
      rfidWriteTagNow();
    } else {
      rfidWriteInput[0] = '\0';
      rfidRebuildWriteBytes();
      rfidSetStatus("Write buffer cleared", COLOR_SUBTEXT);
    }
    renderCurrentScreen();
    return;
  }

  if (rfidPage == 2 && y >= 196) {
    if (x <= 118) {
      rfidDumpBlocksNow();
    } else {
      rfidSaveDumpToStorage();
    }
    renderCurrentScreen();
    return;
  }
}

void handleRfidKey(const CardputerKeyEvent &ev) {
  char ch = (ev.code >= 32 && ev.code <= 126) ? (char)ev.code : '\0';

  if (rfidPage == 1) {
    // Page 2 (WRITE): Up/Down selects safe block/page, Enter writes, Backspace deletes, printable chars type!
    if (ev.code == CP_KEY_UP) {
      rfidTargetBlock = rfidStepSafeBlock(rfidTargetBlock, +1, rfidIsUltralight);
      renderCurrentScreen();
      return;
    }
    if (ev.code == CP_KEY_DOWN) {
      rfidTargetBlock = rfidStepSafeBlock(rfidTargetBlock, -1, rfidIsUltralight);
      renderCurrentScreen();
      return;
    }
    if (ev.code == CP_KEY_LEFT || ev.code == CP_KEY_RIGHT) {
      rfidWriteHexMode = !rfidWriteHexMode;
      rfidWriteInput[0] = '\0';
      rfidRebuildWriteBytes();
      rfidSetStatus(rfidWriteHexMode ? "HEX input mode" : "ASCII TXT input mode", COLOR_ACCENT);
      renderCurrentScreen();
      return;
    }
    if (ev.code == CP_KEY_ENTER) {
      rfidWriteTagNow();
      renderCurrentScreen();
      return;
    }
    if (ev.code == CP_KEY_BACKSPACE) {
      size_t len = strlen(rfidWriteInput);
      if (len > 0) {
        rfidWriteInput[len - 1] = '\0';
        rfidRebuildWriteBytes();
        renderCurrentScreen();
      }
      return;
    }
    if (ch >= 32 && ch <= 126) {
      size_t len = strlen(rfidWriteInput);
      if (rfidWriteHexMode) {
        if (rfidHexNibble(ch) >= 0 && len < 32) {
          char up = (ch >= 'a' && ch <= 'f') ? (char)(ch - 'a' + 'A') : ch;
          rfidWriteInput[len]     = up;
          rfidWriteInput[len + 1] = '\0';
          rfidRebuildWriteBytes();
          renderCurrentScreen();
        }
      } else if (len < 16) {
        rfidWriteInput[len]     = ch;
        rfidWriteInput[len + 1] = '\0';
        rfidRebuildWriteBytes();
        renderCurrentScreen();
      }
      return;
    }
    return;
  }

  if (rfidPage == 0) {
    if (ev.code == CP_KEY_UP) {
      rfidTargetBlock = rfidStepSafeBlock(rfidTargetBlock, +1, rfidIsUltralight);
      renderCurrentScreen();
      return;
    }
    if (ev.code == CP_KEY_DOWN) {
      rfidTargetBlock = rfidStepSafeBlock(rfidTargetBlock, -1, rfidIsUltralight);
      renderCurrentScreen();
      return;
    }
    if (ev.code == CP_KEY_ENTER || ch == ' ' || ch == 'r' || ch == 'R') {
      rfidReadTagOnce(false);
      renderCurrentScreen();
      return;
    }
    if (ch == 'c' || ch == 'C') {
      rfidCopyReadToWriteBuffer();
      renderCurrentScreen();
      return;
    }
    if (ch == 'k' || ch == 'K') {
      rfidKeyIdx = (uint8_t)((rfidKeyIdx + 1U) % 4U);
      rfidSetStatus("Key A preset switched", COLOR_ACCENT);
      renderCurrentScreen();
      return;
    }
    if (ch == 'a' || ch == 'A') {
      rfidAutoScan = !rfidAutoScan;
      rfidSetStatus(rfidAutoScan ? "Auto-scan ON" : "Auto-scan OFF", COLOR_ACCENT);
      renderCurrentScreen();
      return;
    }
    return;
  }

  // Page 3 (DUMP)
  if (ev.code == CP_KEY_UP && rfidDumpScroll > 0) {
    rfidDumpScroll--;
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_DOWN && rfidDumpScroll + 4 < RFID_DUMP_BLOCKS) {
    rfidDumpScroll++;
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_ENTER || ch == ' ' || ch == 'd' || ch == 'D') {
    rfidDumpBlocksNow();
    renderCurrentScreen();
    return;
  }
  if (ch == 's' || ch == 'S') {
    rfidSaveDumpToStorage();
    renderCurrentScreen();
    return;
  }
}

#endif // APP_RFID_H
