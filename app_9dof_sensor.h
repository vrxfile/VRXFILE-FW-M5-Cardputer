#ifndef APP_9DOF_SENSOR_H
#define APP_9DOF_SENSOR_H

// ============================================================================
// 9-DOF SENSOR MODULE (SCREEN_9DOF_SENSOR)
// M5Stack 9-DoF IMU Unit (SKU: U229, BMI270 + BMM350) on Grove HY2.0-4P Port.A
//   - I2C pins: G1 = SCL, G2 = SDA (shared Grove bus, arbitrated with TV Out / GPS)
//   - BMI270  (6-axis Accel + Gyro): 7-bit I2C addr 0x69 (default) or 0x68, Chip ID 0x24
//       * Note: BMI270 requires Bosch's 8 KB config blob on cold boot.
//         Automatically uses SparkFun_BMI270_Arduino_Library.h if installed via
//         Arduino Library Manager, or optional sketch-local bmi270_config_file.h,
//         and also supports bare-metal I2C reads when INTERNAL_STATUS == 0x01.
//   - BMM350  (3-axis TMR Mag):      7-bit I2C addr 0x14 (fallback 0x15), Chip ID 0x33
//       * 100% bare-metal Wire I2C driver (handles 2-dummy-byte read protocol,
//         bit/magnetic reset, normal mode, 24-bit signed XYZ -> microtesla).
//   - UI analogous to Accel. sensor: 3 colored X/Y/Z curves (60-sample ring buffer),
//     mode switcher (ACC / GYR / MAG), and 3 numeric axis cards below.
// ============================================================================

#if __has_include(<SparkFun_BMI270_Arduino_Library.h>)
#define HAS_SPARKFUN_BMI270 1
#include <SparkFun_BMI270_Arduino_Library.h>
#else
#define HAS_SPARKFUN_BMI270 0
#endif

#if __has_include("bmi270_config_file.h")
#define HAS_BMI270_CONFIG_BLOB 1
#include "bmi270_config_file.h"
#else
#define HAS_BMI270_CONFIG_BLOB 0
#endif

// BMI270 I2C addresses & registers
#define IMU_BMI270_ADDR_PRIMARY    0x69
#define IMU_BMI270_ADDR_ALT        0x68
#define IMU_BMI270_CHIP_ID         0x24
#define IMU_BMI270_REG_CHIP_ID     0x00
#define IMU_BMI270_REG_DATA_8      0x0C // ACC_X_LSB..GYR_Z_MSB (12 bytes)
#define IMU_BMI270_REG_INT_STATUS  0x21
#define IMU_BMI270_REG_ACC_CONF    0x40
#define IMU_BMI270_REG_ACC_RANGE   0x41
#define IMU_BMI270_REG_GYR_CONF    0x42
#define IMU_BMI270_REG_GYR_RANGE   0x43
#define IMU_BMI270_REG_INIT_CTRL   0x59
#define IMU_BMI270_REG_INIT_ADDR_0 0x5B
#define IMU_BMI270_REG_INIT_ADDR_1 0x5C
#define IMU_BMI270_REG_INIT_DATA   0x5E
#define IMU_BMI270_REG_PWR_CONF    0x7C
#define IMU_BMI270_REG_PWR_CTRL    0x7D
#define IMU_BMI270_REG_CMD         0x7E

// BMM350 I2C addresses & registers (all reads prepend 2 dummy bytes)
#define IMU_BMM350_ADDR_PRIMARY    0x14
#define IMU_BMM350_ADDR_ALT        0x15
#define IMU_BMM350_CHIP_ID         0x33
#define IMU_BMM350_DUMMY_BYTES     2
#define IMU_BMM350_REG_CHIP_ID     0x00
#define IMU_BMM350_REG_AGGR_SET    0x04 // PMU_CMD_AGGR_SET (ODR + AVG)
#define IMU_BMM350_REG_AXIS_EN     0x05 // PMU_CMD_AXIS_EN (0x07 = X+Y+Z)
#define IMU_BMM350_REG_PMU_CMD     0x06 // PMU_CMD (0x01=NM, 0x07=BR)
#define IMU_BMM350_REG_MAG_X_XLSB  0x31 // 9 bytes: X/Y/Z 24-bit signed LE
#define IMU_BMM350_REG_OTP_CMD     0x50 // 0x80 = PWR_OFF_OTP
#define IMU_BMM350_REG_CMD         0x7E // 0xB6 = SOFTRESET

// Official Bosch BMM350_SensorAPI default LSB-to-uT conversion factors:
//   power = 1000000 / 2^20, adc_gain = 1/1.5, lut_gain = 0.714607238769531
//   XY: bxy_sens = 14.55, ina_xy_gain_trgt = 19.46 -> 0.0070699787 uT/LSB
//   Z:  bz_sens  = 9.00,  ina_z_gain_trgt  = 31.00 -> 0.0071749641 uT/LSB
#define IMU_BMM350_LSB_TO_UT_XY    0.0070699787f
#define IMU_BMM350_LSB_TO_UT_Z     0.0071749641f

#define IMU_9DOF_HISTORY_MAX       60

enum Imu9DofViewMode : uint8_t {
  IMU_VIEW_ACCEL = 0,
  IMU_VIEW_GYRO  = 1,
  IMU_VIEW_MAG   = 2
};

// Shared 9-DoF IMU telemetry state (also consumed by app_accel_sensor.h,
// app_step_counter.h, and app_system_info.h)
static bool     imu9dofPresent     = false; // True if BMI270 or BMM350 responds
static bool     imuBmi270Present   = false; // True if BMI270 CHIP_ID == 0x24
static bool     imuBmi270Ready     = false; // True if BMI270 initialized & streaming
static bool     imuBmi270NeedsInit = false; // True if BMI270 detected but uninitialized
static bool     imuBmm350Present   = false; // True if BMM350 CHIP_ID == 0x33
static bool     imuBmm350Ready     = false; // True if BMM350 configured in Normal Mode

static uint8_t  imuBmi270Addr      = IMU_BMI270_ADDR_PRIMARY;
static uint8_t  imuBmm350Addr      = IMU_BMM350_ADDR_PRIMARY;

// Live scaled readings
static float    imuAccelGx         = 0.0f;
static float    imuAccelGy         = 0.0f;
static float    imuAccelGz         = 1.0f;
static float    imuAccelX          = 0.0f;         // m/s^2
static float    imuAccelY          = 0.0f;         // m/s^2
static float    imuAccelZ          = GRAVITY_MPS2; // m/s^2

static float    imuGyroX           = 0.0f;         // deg/s
static float    imuGyroY           = 0.0f;         // deg/s
static float    imuGyroZ           = 0.0f;         // deg/s

static float    imuMagX            = 0.0f;         // uT
static float    imuMagY            = 0.0f;         // uT
static float    imuMagZ            = 0.0f;         // uT

// 60-sample 3-axis ring buffers for Accel, Gyro, and Mag
static float    imuAccHistX[IMU_9DOF_HISTORY_MAX];
static float    imuAccHistY[IMU_9DOF_HISTORY_MAX];
static float    imuAccHistZ[IMU_9DOF_HISTORY_MAX];
static uint8_t  imuAccHistCount    = 0;

static float    imuGyrHistX[IMU_9DOF_HISTORY_MAX];
static float    imuGyrHistY[IMU_9DOF_HISTORY_MAX];
static float    imuGyrHistZ[IMU_9DOF_HISTORY_MAX];
static uint8_t  imuGyrHistCount    = 0;

static float    imuMagHistX[IMU_9DOF_HISTORY_MAX];
static float    imuMagHistY[IMU_9DOF_HISTORY_MAX];
static float    imuMagHistZ[IMU_9DOF_HISTORY_MAX];
static uint8_t  imuMagHistCount    = 0;

static Imu9DofViewMode imu9dofViewMode = IMU_VIEW_ACCEL;
static bool     imuGroveOwnedByApp     = false;
static uint32_t lastImu9DofSampleMs    = 0;

#if HAS_SPARKFUN_BMI270
static BMI270   imuSparkFunBmi270;
static bool     imuSparkFunBmi270Active = false;
#endif

// ============================================================================
// 1. LOW-LEVEL I2C HELPERS
// ============================================================================

static bool imuI2cReadRegs(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t len) {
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

static bool imuI2cWriteReg(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission(true) == 0);
}

// BMM350 I2C read helper: skips mandatory 2 leading dummy bytes per Bosch datasheet
static bool imuBmm350ReadRegs(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t len) {
  if (len == 0 || len > 16) return false;
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission(true) != 0) return false;
  }
  uint8_t total = (uint8_t)(len + IMU_BMM350_DUMMY_BYTES);
  uint8_t got = (uint8_t)Wire.requestFrom((int)addr, (int)total, (int)true);
  if (got < total) {
    while (Wire.available()) (void)Wire.read();
    return false;
  }
  for (uint8_t d = 0; d < IMU_BMM350_DUMMY_BYTES; d++) {
    (void)Wire.read();
  }
  for (uint8_t i = 0; i < len; i++) {
    buf[i] = (uint8_t)Wire.read();
  }
  return true;
}

// ============================================================================
// 2. BMI270 DRIVER (6-AXIS ACCEL + GYRO)
// ============================================================================

static bool imuBmi270ConfigureBareMetal(uint8_t addr) {
  // Disable advanced power save before configuring sensors
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_PWR_CONF, 0x00)) return false;
  delayMicroseconds(500);
  // ACC_CONF: 100 Hz ODR (0x08), normal BWP (0x20), filter_perf=1 (0x80) -> 0xA8
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_ACC_CONF, 0xA8)) return false;
  // ACC_RANGE: +/-4g (0x01 -> 8192 LSB/g)
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_ACC_RANGE, 0x01)) return false;
  // GYR_CONF: 200 Hz ODR (0x09), normal BWP (0x20), noise_perf+filter_perf (0xC0) -> 0xE9
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_GYR_CONF, 0xE9)) return false;
  // GYR_RANGE: +/-2000 dps (0x00 -> 16.384 LSB/dps)
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_GYR_RANGE, 0x00)) return false;
  // PWR_CTRL: acc_en (0x04) | gyr_en (0x02) | temp_en (0x08) = 0x0E
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_PWR_CTRL, 0x0E)) return false;
  // PWR_CONF: fifo_self_wake_up=1, adv_power_save=0 -> 0x02
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_PWR_CONF, 0x02)) return false;
  delay(2);
  return true;
}

#if HAS_BMI270_CONFIG_BLOB
static bool imuBmi270UploadConfigBlob(uint8_t addr) {
  // Soft reset -> disable adv_power_save -> stream bmi270_config_file in 32-byte chunks
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_CMD, 0xB6)) return false;
  delay(5);
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_PWR_CONF, 0x00)) return false;
  delayMicroseconds(500);
  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_INIT_CTRL, 0x00)) return false;

  const size_t totalBytes = sizeof(bmi270_config_file);
  const size_t chunkBytes = 32;
  for (size_t offset = 0; offset < totalBytes; offset += chunkBytes) {
    size_t n = (offset + chunkBytes <= totalBytes) ? chunkBytes : (totalBytes - offset);
    uint16_t wordAddr = (uint16_t)(offset / 2U);
    if (!imuI2cWriteReg(addr, IMU_BMI270_REG_INIT_ADDR_0, (uint8_t)(wordAddr & 0x0FU))) return false;
    if (!imuI2cWriteReg(addr, IMU_BMI270_REG_INIT_ADDR_1, (uint8_t)((wordAddr >> 4) & 0xFFU))) return false;

    Wire.beginTransmission(addr);
    Wire.write(IMU_BMI270_REG_INIT_DATA);
    for (size_t i = 0; i < n; i++) {
      Wire.write(pgm_read_byte(&bmi270_config_file[offset + i]));
    }
    if (Wire.endTransmission(true) != 0) return false;
  }

  if (!imuI2cWriteReg(addr, IMU_BMI270_REG_INIT_CTRL, 0x01)) return false;
  delay(25);

  uint8_t status = 0;
  if (!imuI2cReadRegs(addr, IMU_BMI270_REG_INT_STATUS, &status, 1)) return false;
  return ((status & 0x0FU) == 0x01U);
}
#endif

static bool imuBmi270Init() {
  if (groveBusOwner != GROVE_BUS_I2C) {
    imuBmi270Present   = false;
    imuBmi270Ready     = false;
    imuBmi270NeedsInit = false;
    return false;
  }

  uint8_t addrs[2] = { IMU_BMI270_ADDR_PRIMARY, IMU_BMI270_ADDR_ALT };
  uint8_t foundAddr = 0;
  for (uint8_t i = 0; i < 2; i++) {
    uint8_t cid = 0;
    if (imuI2cReadRegs(addrs[i], IMU_BMI270_REG_CHIP_ID, &cid, 1) && cid == IMU_BMI270_CHIP_ID) {
      foundAddr = addrs[i];
      break;
    }
  }

  if (foundAddr == 0) {
    imuBmi270Present   = false;
    imuBmi270Ready     = false;
    imuBmi270NeedsInit = false;
#if HAS_SPARKFUN_BMI270
    imuSparkFunBmi270Active = false;
#endif
    return false;
  }

  imuBmi270Present = true;
  imuBmi270Addr    = foundAddr;

#if HAS_SPARKFUN_BMI270
  if (imuSparkFunBmi270.beginI2C(foundAddr, Wire) == BMI2_OK) {
    imuSparkFunBmi270Active = true;
    imuBmi270Ready          = true;
    imuBmi270NeedsInit      = false;
    return true;
  }
  imuSparkFunBmi270Active = false;
#endif

  // Check if BMI270 ASIC config is already resident (warm reboot or prior init)
  uint8_t intStatus = 0;
  bool asicOk = (imuI2cReadRegs(foundAddr, IMU_BMI270_REG_INT_STATUS, &intStatus, 1) &&
                 ((intStatus & 0x0FU) == 0x01U));

#if HAS_BMI270_CONFIG_BLOB
  if (!asicOk) {
    asicOk = imuBmi270UploadConfigBlob(foundAddr);
  }
#endif

  if (asicOk && imuBmi270ConfigureBareMetal(foundAddr)) {
    imuBmi270Ready     = true;
    imuBmi270NeedsInit = false;
    return true;
  }

  imuBmi270Ready     = false;
  imuBmi270NeedsInit = true;
  return false;
}

static bool imuBmi270ReadSample(float &outGx, float &outGy, float &outGz,
                                float &outGyrX, float &outGyrY, float &outGyrZ) {
  if (groveBusOwner != GROVE_BUS_I2C || !imuBmi270Ready) return false;

#if HAS_SPARKFUN_BMI270
  if (imuSparkFunBmi270Active) {
    if (imuSparkFunBmi270.getSensorData() != BMI2_OK) {
      imuBmi270Ready          = false;
      imuSparkFunBmi270Active = false;
      return false;
    }
    outGx   = imuSparkFunBmi270.data.accelX;
    outGy   = imuSparkFunBmi270.data.accelY;
    outGz   = imuSparkFunBmi270.data.accelZ;
    outGyrX = imuSparkFunBmi270.data.gyroX;
    outGyrY = imuSparkFunBmi270.data.gyroY;
    outGyrZ = imuSparkFunBmi270.data.gyroZ;
    return true;
  }
#endif

  uint8_t raw[12];
  if (!imuI2cReadRegs(imuBmi270Addr, IMU_BMI270_REG_DATA_8, raw, 12)) {
    imuBmi270Ready = false;
    return false;
  }

  int16_t ax = (int16_t)(((uint16_t)raw[1]  << 8) | raw[0]);
  int16_t ay = (int16_t)(((uint16_t)raw[3]  << 8) | raw[2]);
  int16_t az = (int16_t)(((uint16_t)raw[5]  << 8) | raw[4]);
  int16_t gx = (int16_t)(((uint16_t)raw[7]  << 8) | raw[6]);
  int16_t gy = (int16_t)(((uint16_t)raw[9]  << 8) | raw[8]);
  int16_t gz = (int16_t)(((uint16_t)raw[11] << 8) | raw[10]);

  // +/-4g range -> 8192 LSB/g; +/-2000 dps range -> 16.384 LSB/dps
  outGx   = (float)ax / 8192.0f;
  outGy   = (float)ay / 8192.0f;
  outGz   = (float)az / 8192.0f;
  outGyrX = (float)gx / 16.384f;
  outGyrY = (float)gy / 16.384f;
  outGyrZ = (float)gz / 16.384f;
  return true;
}

// ============================================================================
// 3. BMM350 BARE-METAL I2C DRIVER (3-AXIS TMR MAGNETOMETER, ZERO LIBS)
// ============================================================================

static bool imuBmm350Init() {
  if (groveBusOwner != GROVE_BUS_I2C) {
    imuBmm350Present = false;
    imuBmm350Ready   = false;
    return false;
  }

  uint8_t addrs[2] = { IMU_BMM350_ADDR_PRIMARY, IMU_BMM350_ADDR_ALT };
  uint8_t foundAddr = 0;
  for (uint8_t i = 0; i < 2; i++) {
    uint8_t cid = 0;
    if (imuBmm350ReadRegs(addrs[i], IMU_BMM350_REG_CHIP_ID, &cid, 1) && cid == IMU_BMM350_CHIP_ID) {
      foundAddr = addrs[i];
      break;
    }
  }

  if (foundAddr == 0) {
    imuBmm350Present = false;
    imuBmm350Ready   = false;
    return false;
  }

  imuBmm350Present = true;
  imuBmm350Addr    = foundAddr;

  // Soft reset -> wait 24 ms -> power off OTP -> Bit Reset -> Enable XYZ -> Normal Mode
  if (!imuI2cWriteReg(foundAddr, IMU_BMM350_REG_CMD, 0xB6)) {
    imuBmm350Ready = false;
    return false;
  }
  delay(24);

  // Power off OTP circuitry to enter active PMU control cleanly
  imuI2cWriteReg(foundAddr, IMU_BMM350_REG_OTP_CMD, 0x80);
  delay(2);

  // Magnetic Bit Reset (PMU_CMD = 0x07) while in suspend mode
  imuI2cWriteReg(foundAddr, IMU_BMM350_REG_PMU_CMD, 0x07);
  delay(15);

  // Enable X, Y, Z axes (0x07) and configure ODR = 25 Hz (0x04) + AVG = 4 (0x20) -> 0x24
  imuI2cWriteReg(foundAddr, IMU_BMM350_REG_AXIS_EN, 0x07);
  imuI2cWriteReg(foundAddr, IMU_BMM350_REG_AGGR_SET, 0x24);

  // Enter Normal Mode (PMU_CMD = 0x01)
  if (!imuI2cWriteReg(foundAddr, IMU_BMM350_REG_PMU_CMD, 0x01)) {
    imuBmm350Ready = false;
    return false;
  }
  delay(38);

  imuBmm350Ready = true;
  return true;
}

static bool imuBmm350ReadSample(float &outMx, float &outMy, float &outMz) {
  if (groveBusOwner != GROVE_BUS_I2C || !imuBmm350Ready) return false;

  uint8_t raw[9];
  if (!imuBmm350ReadRegs(imuBmm350Addr, IMU_BMM350_REG_MAG_X_XLSB, raw, 9)) {
    imuBmm350Ready = false;
    return false;
  }

  // Unpack 24-bit signed two's complement little-endian values for X, Y, Z
  int32_t rx = (int32_t)(((uint32_t)raw[2] << 16) | ((uint32_t)raw[1] << 8) | raw[0]);
  int32_t ry = (int32_t)(((uint32_t)raw[5] << 16) | ((uint32_t)raw[4] << 8) | raw[3]);
  int32_t rz = (int32_t)(((uint32_t)raw[8] << 16) | ((uint32_t)raw[7] << 8) | raw[6]);

  if (rx & 0x800000L) rx -= 0x1000000L;
  if (ry & 0x800000L) ry -= 0x1000000L;
  if (rz & 0x800000L) rz -= 0x1000000L;

  outMx = (float)rx * IMU_BMM350_LSB_TO_UT_XY;
  outMy = (float)ry * IMU_BMM350_LSB_TO_UT_XY;
  outMz = (float)rz * IMU_BMM350_LSB_TO_UT_Z;
  return true;
}

// ============================================================================
// 4. PROBING, RING BUFFERS & LIFECYCLE
// ============================================================================

static void imuAppendTriplet(float *hx, float *hy, float *hz, uint8_t &cnt,
                             float vx, float vy, float vz) {
  if (cnt < IMU_9DOF_HISTORY_MAX) {
    hx[cnt] = vx;
    hy[cnt] = vy;
    hz[cnt] = vz;
    cnt++;
  } else {
    for (uint8_t i = 1; i < IMU_9DOF_HISTORY_MAX; i++) {
      hx[i - 1] = hx[i];
      hy[i - 1] = hy[i];
      hz[i - 1] = hz[i];
    }
    hx[IMU_9DOF_HISTORY_MAX - 1] = vx;
    hy[IMU_9DOF_HISTORY_MAX - 1] = vy;
    hz[IMU_9DOF_HISTORY_MAX - 1] = vz;
  }
}

// Probe M5Stack 9-DoF IMU Unit (BMI270 + BMM350) on active Grove I2C bus
bool probe9DofImuSensor() {
  if (groveBusOwner != GROVE_BUS_I2C) {
    imu9dofPresent     = false;
    imuBmi270Present   = false;
    imuBmi270Ready     = false;
    imuBmi270NeedsInit = false;
    imuBmm350Present   = false;
    imuBmm350Ready     = false;
    return false;
  }

  // Re-verify existing devices or run fresh init
  if (imuBmi270Ready) {
    uint8_t cid = 0;
    if (!imuI2cReadRegs(imuBmi270Addr, IMU_BMI270_REG_CHIP_ID, &cid, 1) || cid != IMU_BMI270_CHIP_ID) {
      imuBmi270Ready   = false;
      imuBmi270Present = false;
    }
  }
  if (!imuBmi270Ready) {
    imuBmi270Init();
  }

  if (imuBmm350Ready) {
    uint8_t cid = 0;
    if (!imuBmm350ReadRegs(imuBmm350Addr, IMU_BMM350_REG_CHIP_ID, &cid, 1) || cid != IMU_BMM350_CHIP_ID) {
      imuBmm350Ready   = false;
      imuBmm350Present = false;
    }
  }
  if (!imuBmm350Ready) {
    imuBmm350Init();
  }

  imu9dofPresent = (imuBmi270Present || imuBmm350Present);
  return imu9dofPresent;
}

bool is9DofImuPresent() {
  return imu9dofPresent;
}

// Read live sample from BMI270 + BMM350 and update 9-DoF history buffers
bool record9DofImuSample() {
  if (groveBusOwner != GROVE_BUS_I2C) {
    imu9dofPresent   = false;
    imuBmi270Present = false;
    imuBmi270Ready   = false;
    imuBmm350Present = false;
    imuBmm350Ready   = false;
    return false;
  }

  bool gotImu = false;
  bool gotMag = false;

  if (imuBmi270Ready) {
    float gx = 0.0f, gy = 0.0f, gz = 1.0f;
    float rx = 0.0f, ry = 0.0f, rz = 0.0f;
    if (imuBmi270ReadSample(gx, gy, gz, rx, ry, rz)) {
      imuAccelGx = gx;
      imuAccelGy = gy;
      imuAccelGz = gz;
      imuAccelX  = gx * GRAVITY_MPS2;
      imuAccelY  = gy * GRAVITY_MPS2;
      imuAccelZ  = gz * GRAVITY_MPS2;
      imuGyroX   = rx;
      imuGyroY   = ry;
      imuGyroZ   = rz;

      currentAccelX = imuAccelX;
      currentAccelY = imuAccelY;
      currentAccelZ = imuAccelZ;

      imuAppendTriplet(imuAccHistX, imuAccHistY, imuAccHistZ, imuAccHistCount,
                       imuAccelX, imuAccelY, imuAccelZ);
      imuAppendTriplet(imuGyrHistX, imuGyrHistY, imuGyrHistZ, imuGyrHistCount,
                       imuGyroX, imuGyroY, imuGyroZ);
      gotImu = true;
    }
  }

  if (imuBmm350Ready) {
    float mx = 0.0f, my = 0.0f, mz = 0.0f;
    if (imuBmm350ReadSample(mx, my, mz)) {
      imuMagX = mx;
      imuMagY = my;
      imuMagZ = mz;
      imuAppendTriplet(imuMagHistX, imuMagHistY, imuMagHistZ, imuMagHistCount,
                       imuMagX, imuMagY, imuMagZ);
      gotMag = true;
    }
  }

  imu9dofPresent = (imuBmi270Present || imuBmm350Present);
  return (gotImu || gotMag);
}

// Fast BMI270 accelerometer-only poll for Step counter & Accel. sensor (returns true on valid sample)
bool pollBmi270AccelG(float &outGx, float &outGy, float &outGz) {
  if (groveBusOwner != GROVE_BUS_I2C || !imuBmi270Ready) return false;
  float rx = 0.0f, ry = 0.0f, rz = 0.0f;
  if (!imuBmi270ReadSample(outGx, outGy, outGz, rx, ry, rz)) {
    return false;
  }
  imuAccelGx = outGx;
  imuAccelGy = outGy;
  imuAccelGz = outGz;
  imuAccelX  = outGx * GRAVITY_MPS2;
  imuAccelY  = outGy * GRAVITY_MPS2;
  imuAccelZ  = outGz * GRAVITY_MPS2;
  imuGyroX   = rx;
  imuGyroY   = ry;
  imuGyroZ   = rz;
  return true;
}

static const char* imuGetViewBadge() {
  if (imu9dofViewMode == IMU_VIEW_GYRO) return "GYR";
  if (imu9dofViewMode == IMU_VIEW_MAG)  return "MAG";
  return "ACC";
}

void enter9DofSensorScreen() {
  currentScreen = SCREEN_9DOF_SENSOR;
  imuGroveOwnedByApp = (groveBusOwner != GROVE_BUS_I2C);
  if (!tvOutEnabled) {
    cardputerAcquireGroveForI2C();
    if (probe9DofImuSensor()) {
      record9DofImuSample();
    }
  }
  lastImu9DofSampleMs = millis();
}

void exit9DofSensorScreen() {
  if (imuGroveOwnedByApp && !extRtcPresent && !envSensorPresent && !imu9dofPresent && !tvOutEnabled) {
    if (settingPowerGps) {
      cardputerAcquireGroveForGpsUart();
    } else {
      cardputerReleaseGroveBus();
    }
  }
  imuGroveOwnedByApp = false;
}

// ============================================================================
// 5. 9-DOF SENSOR SCREEN RENDERER (ANALOGOUS TO ACCEL. SENSOR)
// ============================================================================

void draw9DofSensorScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightModeBadge(imuGetViewBadge(), COLOR_ACCENT);

  // 3-axis legend (X - red, Y - green, Z - cyan) and active sensor/unit label
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);
  canvas.fillCircle(44, 35, 3, COLOR_RED);
  canvas.setTextColor(COLOR_RED, COLOR_BG);
  canvas.drawString("X", 50, 35);

  canvas.fillCircle(72, 35, 3, COLOR_GREEN);
  canvas.setTextColor(COLOR_GREEN, COLOR_BG);
  canvas.drawString("Y", 78, 35);

  canvas.fillCircle(100, 35, 3, COLOR_ACCENT);
  canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
  canvas.drawString("Z", 106, 35);

  const char* rightTitle = "ACCEL (m/s2)";
  const char* unitLabel  = "m/s2";
  const float* seriesX   = imuAccHistX;
  const float* seriesY   = imuAccHistY;
  const float* seriesZ   = imuAccHistZ;
  uint8_t histCnt        = imuAccHistCount;
  float curVals[3]       = { imuAccelX, imuAccelY, imuAccelZ };
  float minSpan          = 2.0f;
  bool modeReady         = imuBmi270Ready;
  bool modeNeedsInit     = (imuBmi270Present && imuBmi270NeedsInit);
  const char* valFmt     = "%+.2f";

  if (imu9dofViewMode == IMU_VIEW_GYRO) {
    rightTitle    = "GYRO (deg/s)";
    unitLabel     = "dps";
    seriesX       = imuGyrHistX;
    seriesY       = imuGyrHistY;
    seriesZ       = imuGyrHistZ;
    histCnt       = imuGyrHistCount;
    curVals[0]    = imuGyroX;
    curVals[1]    = imuGyroY;
    curVals[2]    = imuGyroZ;
    minSpan       = 20.0f;
    modeReady     = imuBmi270Ready;
    modeNeedsInit = (imuBmi270Present && imuBmi270NeedsInit);
    valFmt        = "%+.1f";
  } else if (imu9dofViewMode == IMU_VIEW_MAG) {
    rightTitle    = "MAG (uT)";
    unitLabel     = "uT";
    seriesX       = imuMagHistX;
    seriesY       = imuMagHistY;
    seriesZ       = imuMagHistZ;
    histCnt       = imuMagHistCount;
    curVals[0]    = imuMagX;
    curVals[1]    = imuMagY;
    curVals[2]    = imuMagZ;
    minSpan       = 10.0f;
    modeReady     = imuBmm350Ready;
    modeNeedsInit = false;
    valFmt        = "%+.1f";
  }

  canvas.setTextDatum(middle_right);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  canvas.drawString(rightTitle, 233, 35);

  // Plot area in center of screen (identical geometry to app_accel_sensor.h)
  const int16_t gx = 42, gy = 43, gw = 192, gh = 131;
  canvas.fillRoundRect(gx, gy, gw, gh, 4, COLOR_TOPBAR);
  canvas.drawRoundRect(gx, gy, gw, gh, 4, COLOR_HEX_BORDER);

  const int16_t plotTop = gy + 8;
  const int16_t plotBot = gy + gh - 8;
  const int16_t plotMid = (plotTop + plotBot) / 2;

  if (!modeReady) {
    canvas.setTextDatum(middle_center);
    canvas.setFont(&fonts::Font2);
    canvas.setTextColor(COLOR_WARN, COLOR_TOPBAR);
    if (tvOutEnabled) {
      canvas.drawString("TV OUT ON G1/G2", gx + gw / 2, gy + 38);
    } else if (modeNeedsInit) {
      canvas.drawString("BMI270 NEEDS INIT", gx + gw / 2, gy + 38);
    } else {
      canvas.drawString("9-DOF IMU NOT FOUND", gx + gw / 2, gy + 38);
    }

    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_TOPBAR);
    if (modeNeedsInit) {
      canvas.drawString("BMI270 found on Grove I2C", gx + gw / 2, gy + 64);
      canvas.drawString("Install SparkFun BMI270 lib", gx + gw / 2, gy + 80);
      canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
      canvas.drawString("Tab -> MAG (BMM350 ready)", gx + gw / 2, gy + 100);
    } else {
      canvas.drawString("Connect M5 9-DoF IMU Unit", gx + gw / 2, gy + 64);
      canvas.drawString("Grove G1=SCL / G2=SDA", gx + gw / 2, gy + 80);
      canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
      canvas.drawString("BMI270 0x69 | BMM350 0x14", gx + gw / 2, gy + 100);
    }
  } else {
    // Auto-scale Y axis across X, Y, Z curves
    float minVal = curVals[0];
    float maxVal = curVals[0];
    for (uint8_t a = 1; a < 3; a++) {
      if (curVals[a] < minVal) minVal = curVals[a];
      if (curVals[a] > maxVal) maxVal = curVals[a];
    }
    for (uint8_t i = 0; i < histCnt; i++) {
      float vx = seriesX[i], vy = seriesY[i], vz = seriesZ[i];
      if (vx < minVal) minVal = vx;
      if (vx > maxVal) maxVal = vx;
      if (vy < minVal) minVal = vy;
      if (vy > maxVal) maxVal = vy;
      if (vz < minVal) minVal = vz;
      if (vz > maxVal) maxVal = vz;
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
    float midVal = (minVal + maxVal) * 0.5f;

    // Horizontal dotted grid
    for (int16_t x = gx + 4; x < gx + gw - 4; x += 6) {
      canvas.drawPixel(x, plotTop, COLOR_HEX_BORDER);
      canvas.drawPixel(x, plotMid, COLOR_HEX_BORDER);
      canvas.drawPixel(x, plotBot, COLOR_HEX_BORDER);
    }

    // Left Y-axis labels
    char scaleBuf[12];
    const char* scaleFmt = (imu9dofViewMode == IMU_VIEW_ACCEL) ? "%.1f" : "%.0f";
    canvas.setTextDatum(middle_right);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    snprintf(scaleBuf, sizeof(scaleBuf), scaleFmt, maxVal);
    canvas.drawString(scaleBuf, gx - 4, plotTop);
    snprintf(scaleBuf, sizeof(scaleBuf), scaleFmt, midVal);
    canvas.drawString(scaleBuf, gx - 4, plotMid);
    snprintf(scaleBuf, sizeof(scaleBuf), scaleFmt, minVal);
    canvas.drawString(scaleBuf, gx - 4, plotBot);

    // Draw 3 curves: X (red), Y (green), Z (cyan)
    if (histCnt > 0) {
      const int16_t plotLeft  = gx + 5;
      const int16_t plotRight = gx + gw - 5;
      const float denom = maxVal - minVal;
      uint8_t denomIdx = (histCnt > 1) ? (uint8_t)(histCnt - 1) : 1;

      const float* series[3]   = { seriesX, seriesY, seriesZ };
      const uint16_t colors[3] = { COLOR_RED, COLOR_GREEN, COLOR_ACCENT };

      for (uint8_t axis = 0; axis < 3; axis++) {
        int16_t prevPx = plotLeft;
        int16_t prevPy = plotMid;
        for (uint8_t i = 0; i < histCnt; i++) {
          float v = series[axis][i];
          float norm = (denom > 1e-4f) ? ((v - minVal) / denom) : 0.5f;
          if (norm < 0.0f) norm = 0.0f;
          if (norm > 1.0f) norm = 1.0f;

          int16_t px = (histCnt == 1)
                         ? (int16_t)((plotLeft + plotRight) / 2)
                         : (int16_t)(plotLeft + ((int32_t)i * (plotRight - plotLeft)) / denomIdx);
          int16_t py = (int16_t)(plotBot - (int16_t)(norm * (float)(plotBot - plotTop) + 0.5f));

          if (i > 0) {
            canvas.drawLine(prevPx, prevPy, px, py, colors[axis]);
            canvas.drawLine(prevPx, prevPy - 1, px, py - 1, colors[axis]);
          }
          prevPx = px;
          prevPy = py;
        }
        canvas.fillCircle(prevPx, prevPy, 3, colors[axis]);
      }
    }
  }

  // Bottom 3 numeric boxes for X, Y, Z axes (identical geometry to app_accel_sensor.h)
  const char* axisNames[3]   = { "X", "Y", "Z" };
  const uint16_t axisCols[3] = { COLOR_RED, COLOR_GREEN, COLOR_ACCENT };

  char valBuf[16];
  for (uint8_t u = 0; u < 3; u++) {
    int16_t bx = (int16_t)(6 + u * 77);
    int16_t by = 179;
    int16_t bw = 74;
    int16_t bh = 56;

    canvas.fillRoundRect(bx, by, bw, bh, 6, COLOR_HEX_FILL);
    canvas.drawRoundRect(bx, by, bw, bh, 6, modeReady ? axisCols[u] : COLOR_HEX_BORDER);

    canvas.setTextDatum(top_center);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(axisCols[u], COLOR_HEX_FILL);
    canvas.drawString(axisNames[u], bx + bw / 2, by + 5);

    if (modeReady) {
      snprintf(valBuf, sizeof(valBuf), valFmt, curVals[u]);
    } else {
      snprintf(valBuf, sizeof(valBuf), "--.-");
    }
    canvas.setTextDatum(middle_center);
    canvas.setFont(&fonts::Font2);
    canvas.setTextColor(modeReady ? COLOR_TEXT : COLOR_SUBTEXT, COLOR_HEX_FILL);
    canvas.drawString(valBuf, bx + bw / 2, by + 29);

    canvas.setTextDatum(bottom_center);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
    canvas.drawString(unitLabel, bx + bw / 2, by + bh - 4);
  }
}

void handle9DofSensorScreenTap(int16_t x, int16_t y) {
  // Top-left X -> return to main menu
  if (x <= 44 && y <= 34) {
    exit9DofSensorScreen();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  // Top-right ACC/GYR/MAG badge -> cycle active 3-axis view
  if (x >= 184 && y <= 34) {
    imu9dofViewMode = (Imu9DofViewMode)(((uint8_t)imu9dofViewMode + 1U) % 3U);
    renderCurrentScreen();
    return;
  }
  // Tap plot area when sensor missing -> force Grove I2C re-probe
  if (!imu9dofPresent && y >= 43 && y <= 174) {
    if (!tvOutEnabled) {
      cardputerAcquireGroveForI2C();
      if (probe9DofImuSensor()) {
        record9DofImuSample();
      }
    }
    renderCurrentScreen();
    return;
  }
  // Tap bottom cards -> cycle mode (ACC / GYR / MAG)
  if (y >= 176) {
    if (x < 82) {
      imu9dofViewMode = IMU_VIEW_ACCEL;
    } else if (x < 158) {
      imu9dofViewMode = IMU_VIEW_GYRO;
    } else {
      imu9dofViewMode = IMU_VIEW_MAG;
    }
    renderCurrentScreen();
    return;
  }
}

void handle9DofSensorKey(const CardputerKeyEvent &ev) {
  char ch = (ev.code >= 32 && ev.code <= 126) ? (char)ev.code : '\0';
  if (ev.code == CP_KEY_LEFT) {
    imu9dofViewMode = (Imu9DofViewMode)(((uint8_t)imu9dofViewMode + 2U) % 3U);
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_RIGHT || ev.code == CP_KEY_ENTER || ch == ' ') {
    imu9dofViewMode = (Imu9DofViewMode)(((uint8_t)imu9dofViewMode + 1U) % 3U);
    renderCurrentScreen();
    return;
  }
  if (ch == '1' || ch == 'a' || ch == 'A') {
    imu9dofViewMode = IMU_VIEW_ACCEL;
    renderCurrentScreen();
    return;
  }
  if (ch == '2' || ch == 'g' || ch == 'G') {
    imu9dofViewMode = IMU_VIEW_GYRO;
    renderCurrentScreen();
    return;
  }
  if (ch == '3' || ch == 'm' || ch == 'M') {
    imu9dofViewMode = IMU_VIEW_MAG;
    renderCurrentScreen();
    return;
  }
  if (ch == 'r' || ch == 'R') {
    if (!tvOutEnabled) {
      cardputerAcquireGroveForI2C();
      if (probe9DofImuSensor()) {
        record9DofImuSample();
      }
    }
    renderCurrentScreen();
    return;
  }
}

#endif // APP_9DOF_SENSOR_H
