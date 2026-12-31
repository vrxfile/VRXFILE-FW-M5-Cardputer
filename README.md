# VRXFILE-FW-M5-Cardputer v2.0.0 — Documentation

Alternative modular firmware for **M5Stack Cardputer** (`M5Stamp-S3` / `ESP32-S3FN8`), ported from `VRXFILE-FW-TWatch-S3` strictly according to the official hardware schematics (`Sch_M5Cardputer.pdf`, `Sch_M5cardputer_Base.pdf`, `Sch_M5StampS3_v0.2.pdf`).

## Manuals

| Document | Language | Formats |
| --- | --- | --- |
| **User Documentation (EN)** | English | [VRXFILE-FW-M5-Cardputer-manual-eng.md](./VRXFILE-FW-M5-Cardputer-manual-eng.md) · [VRXFILE-FW-M5-Cardputer-manual-eng.pdf](./VRXFILE-FW-M5-Cardputer-manual-eng.pdf) |
| **Пользовательская документация (RU)** | Русский | [VRXFILE-FW-M5-Cardputer-manual-rus.md](./VRXFILE-FW-M5-Cardputer-manual-rus.md) · [VRXFILE-FW-M5-Cardputer-manual-rus.pdf](./VRXFILE-FW-M5-Cardputer-manual-rus.pdf) |

---

## Hardware Pinout Summary (M5Stack Cardputer)

| Subsystem | Chip / Module | ESP32-S3FN8 Pins | Notes |
| --- | --- | --- | --- |
| **MCU** | M5Stamp-S3 (`ESP32-S3FN8`) | 240 MHz, 8 MB Flash, 512 KB SRAM | **0 MB PSRAM** — 8-bit RGB332 canvas (57.6 KB DRAM) + native 1:1 `240×18` 16-bit `topBarSprite` |
| **Display** | 1.14" ST7789V2 `240×135` | `RST=33, DC=34, MOSI=35, SCK=36, CS=37, BL=38` | Panel `135×240`, offset `52/40`, `invert=true`, `rotation=1`, 27 MHz 4-wire SPI, `Light_Cardputer` 400 Hz BL (`U2 SGM2578/WS4622C`), stroke-preserving FIT downsampler |
| **Keyboard** | 56-Key Matrix + `74HC138` (U7) | `A0=8, A1=9, A2=11`; cols `13, 15, 3, 4, 5, 6, 7` | Bare-metal driver `cardputer_keyboard.h` (`Normal` / `Shift` / `Fn`) |
| **Speaker** | `NS4168` (U6, 1W Class-D) | `BCLK=41, LRCLK=43, SDATA=42` | Shares `GPIO43` with microphone (automatic bus arbitration) |
| **Microphone** | `SPM1423HM4H-B` (U5, PDM) | `CLK=43, DAT=46` | 16 kHz PDM RX with automatic `GPIO43` bus arbitration |
| **IR Emitter** | `IR1` (940 nm, 22 Ω) | `GPIO44` | LEDC 33 / 36 / 38 kHz (`NEC`, `RC-5`, `RC-6`) |
| **RGB LED** | `WS2812` (U3) | `GPIO21` | `rgbLedWrite()`, synced with Flashlight, SOS, and key feedback |
| **MicroSD** | `TF-015` (J3) | `CS=12, MOSI=14, CLK=40, MISO=39` | SPI bus (10–25 MHz); Paint saves to `/paints`, Voice Recorder saves to `/records`, File Manager browses primary + secondary MBR FAT partitions |
| **Grove Port.A** | `HY2.0-4P` (J2) — Shared Bus | `G1 (GPIO1)`, `G2 (GPIO2)` | Automatic bus arbitration between **AT6668 GPS/BDS Unit** (fixed UART `G1=RXD, G2=TXD, 115200 8N1`), shared **I2C 100 kHz (`SCL=G1, SDA=G2`)** units — **WS1850S RFID 2** (`0x28`), **ENV III** (`SHT30 0x44` + `QMP6988 0x70`), **HYM8563 RTC** (`0x51`), and **9-DoF IMU** (`BMI270 0x69/0x68` + `BMM350 0x14/0x15`, usable together via a Grove Hub) — and **TV Out CVBS** (2-bit DAC `G1`/`G2`, live `G1 ⇔ G2` swap) |
| **Battery & Charger** | `TP4057` + 120 mAh + 1400 mAh | `ADC=GPIO10` (`100K/100K` R8/R12 divider) | Dual-pack `1520 mAh`, 2 A base fuse (`F1`), `SY7088` / `SY8089` |
| **User / Boot Button** | `BTN2` (`G0/Boot`) | `GPIO0` | Light Sleep / immediate wake |
| **USB-C** | USB Serial / JTAG & Charging | `D-=GPIO19`, `D+=GPIO20` | Always remains active for USB Serial & charging (unaffected by TV Out) |

---

## Arduino IDE Build Settings

Place `VRXFILE-FW-M5-Cardputer.ino`, `cardputer_keyboard.h`, `boot_splash_manul.h`, and all **70** active `app_*.h` modules (**73 files total**) inside one sketch folder named `VRXFILE-FW-M5-Cardputer/`:

- **Board**: `ESP32S3 Dev Module` (or `M5Cardputer`)
- **Flash Size**: `8MB (64Mb)`
- **Partition Scheme**: `8M with spiffs (3MB APP/1.5MB SPIFFS)`
- **PSRAM**: `Disabled` (**required** — `ESP32-S3FN8` has no external PSRAM and uses `GPIO33..37` for the LCD!)
- **USB CDC On Boot**: `Enabled`
- **Required Library**: `LovyanGFX` (by `lovyan03`) — all core dependencies (`WiFi`, `BLE`, `SD`, `SPIFFS`, `Preferences`, `Wire`, `SPI`) are bundled with ESP32 Arduino Core 3.x / 2.x. Zero external libraries are required for GPS (`AT6668`), RFID (`WS1850S`), ENV III (`SHT30`/`QMP6988`), RTC (`HYM8563`), or magnetometer (`BMM350`).
- **Optional Library (Recommended for 9-DoF IMU cold boot)**: `SparkFun BMI270 Arduino Library` — automatically detected at compile time via `__has_include` to upload Bosch's 8 KB `BMI270` configuration blob on cold power-up (powers `9-DoF sensor`, `Accel. sensor`, and `Step counter`).

---

## 56-Key Hardware Keyboard Controls

- `esc` (top-left key, no `Fn`) — Exit any active application back to Main Menu
- `tab` / `fn + tab` — Switch Main Menu screens forward / backward, and switch screens inside apps with a top-right page/mode button
- `▲` / `▼` / `◀` / `▶` (direct arrow keys without `Fn`) — Navigate 3×2 Main Menu icons, select list items (`▲` / `▼`), steer games, and move virtual cursor (`Fn + arrow` types `; , . /` in text contexts and draws dots/strokes inside **Paint**'s canvas)
- `ok` (`Enter`) / `spc` — Launch focused 3×2 tile, open selected list item / folder / file, or click the widget under the cursor (including inside **Settings** sub-windows)
- `1–6` — Quick-launch tiles on the current 3×2 Main Menu page (13 pages in Icons mode; current page number `1/13..13/13` shown in top-left badge)
- `del` (`Backspace`) — Delete character, cancel inside Settings sub-windows, or step up one folder / back to drives in **File manager**
- `G0` (side button) — Enter ESP32-S3 Light Sleep / wake immediately

---

## Application Inventory (70 Active Modules + 4 Hardware-Disabled Slots)

Across **13 Main Menu pages** in 3×2 Icons mode (`1/13..13/13`) or **9 tabs** in Pip-Boy mode (`1/9..9/9`, **74 catalog slots** total):

- **70 Active Modules**: Calendar, Calc (scientific + base converter with keyboard letter hotkeys on `F2–F5`), Clock (8 faces, automatic external **HYM8563 RTC** Unit support on Grove `G1/G2`), **GPS** (`AT6668` on Grove `G1=RXD, G2=TXD, 115200 8N1`), IR remote (`GPIO44`), **Step counter** (25 Hz `BMI270` pedometer with NVS persistence), Earth/Sat, Settings (17 items), Wi-Fi suite (Connect, List, Analyzer, Info, Jam Detect, Hosts Scan, Wi-Fi SDR, Wi-Fi CSI, SoftAP), Bluetooth suite (crash-free 0 MB PSRAM BLE 5.0 Scan, `Cardputer KB`, `Cardputer Mouse`, `Cardputer Pres`), Audio suite (Sound Spectrometer, Sound Generator, DTMF Table, DTMF Decoder, Morse Code, Morze Decoder, **Voice Recorder** 16 kHz IMA ADPCM), References & Calculators (ASCII/CP1251, Periodic Table, Food E-Additives, Standard Model, Color Table, Resistor Table, Voltage Divider, Note Chart, PCB Trace Width), Sensors, Telemetry & Maps (dual-trace **Temp. Sensor** ESP32-S3 + ENV III, **Accel. Sensor** via `BMI270`, **ENV sensor** for M5Stack ENV III `SHT30`+`QMP6988`, **9-DoF sensor** for M5Stack 9-DoF IMU `BMI270`+`BMM350`, Sun Activity, Weather, NASA EPIC, OpenStreetMap), Tools & Diagnostics (System Info, About Firmware, Alarm, Stopwatch, Timer, Flashlight + WS2812, SOS Signal + WS2812, **Test Cardputer** 8-mode diagnostics, Paint, **TV Out** on Grove `G1/G2`, **RFID** `WS1850S` reader/writer/dumper on Grove `G1/G2`, **File manager** for SPIFFS + SD FAT partitions with Open-With dialog, Text/HEX viewers, and direct launch into **Paint** for `.raw`/`.vrxp` and **Voice Recorder** for `.wav`), and **13 Games** (Chess, Checkers, Pac-Man, Arkanoid, Flappy Bird, Space Invaders, Tetris, Wastelad, Atomic Command, Zeta Invaders, Grognak & the Ruby Ruins, Automatron, Nuka Tapper).
- **4 Disabled T-Watch-Only Slots** (automatically dimmed in Main Menu because onboard `BMA423` high-rate FFT/tilt, `MIA-M10Q` SDR, and `SX1262` are not present on M5Stack Cardputer): `Inclinometer`, `Accel. spectrometer`, `GPS SDR`, and `Lora SDR`.
