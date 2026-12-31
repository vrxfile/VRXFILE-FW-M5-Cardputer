# VRXFILE-FW-M5-Cardputer Firmware — User Documentation

Alternative firmware for the **M5Stack Cardputer** (`M5Stamp-S3` / `ESP32-S3FN8`, Version 2.0.0)

| Parameter | Value |
| --- | --- |
| **Firmware Name** | VRXFILE-FW-M5-Cardputer (`VRXFILE-FW-M5-Cardputer.ino` + `cardputer_keyboard.h` + `boot_splash_manul.h` + 70 active modular `app_*.h` files) |
| **Version** | 2.0.0 |
| **Target Device** | M5Stack Cardputer (`M5Stamp-S3`, `ESP32-S3FN8`, 8 MB Flash, 0 MB PSRAM) |
| **Author** | Rostislav Varzar |
| **Contact & Support** | `vrxfile@mail.ru`, `vrxfile1987@gmail.com` |
| **Built-in Applications** | **70 active applications** across 13 main menu pages in 3×2 Icons mode / 9 tabs in Pip-Boy mode (74 total catalog slots; 4 T-Watch-only sensor slots dimmed/disabled) |
| **Display & Input** | 1.14" ST7789V2 `240×135` (native 1:1 `240×18` 16-bit `topBarSprite` + stroke-preserving FIT downsampler) + 56-key `74HC138` hardware keyboard (`Normal` / `Shift` / `Fn` + virtual cursor) |
| **Localization, Styles & UI** | 11 interface languages, 16 color styles, 8 clock faces, Icons (3×2) & Pip-Boy menu designs with smooth horizontal page transitions |

## Table of Contents & Navigation

| Section | Subsections & Applications |
| --- | --- |
| [1. Overview & Purpose](#1-overview-and-purpose) | Firmware scope, 73-file modular architecture, no-PSRAM 8-bit canvas + 1:1 status bar, Grove `G1/G2` arbitration (GPS, RFID, ENV III, HYM8563 RTC, 9-DoF IMU, TV Out), and functional domains |
| [2. Installation & First Boot](#2-installation-compilation-and-first-boot) | Arduino IDE settings (`ESP32-S3FN8`), 73-file layout, `LovyanGFX` + optional `SparkFun BMI270`, `WEATHER_API_KEY`, startup splash |
| [3. Hardware Pinout](#3-hardware-architecture-and-pinout) | Schematic-verified pinout (`ST7789V2`, `74HC138` 56-key matrix, shared `GPIO43` audio, shared Grove `G1/G2` bus for GPS/I2C units/TV Out, `IR1`, `WS2812`, `TF-015` SD, `GPIO10` ADC, USB-C) |
| [4. Interface, Keyboard & Power](#4-user-interface-keyboard-navigation-and-power-management) | [4.1 Status Bar, Menu & Viewport Modes](#41-top-status-bar-main-menu-and-viewport-modes), [4.2 56-Key Controls & Virtual Cursor](#42-56-key-hardware-keyboard-controls-and-virtual-cursor), [4.3 Backlight & Light Sleep](#43-backlight-light-sleep-and-wake-conditions), [4.4 Background Services & Storage](#44-background-services-nvs-flash-spiffs-15-mb-and-microsd) |
| [5. Page 1: Utilities & GPS](#5-main-menu-page-1-utilities-and-navigation) | [5.1 Calendar](#51-calendar), [5.2 Calc](#52-calc-scientific-calculator--base-converter), [5.3 Clock](#53-clock-real-time-clock--8-watch-faces), [5.4 GPS (AT6668)](#54-gps-m5stack-gpsbds-unit-v11--at6668), [5.5 IR](#55-ir-remote-control), [5.6 Step counter (BMI270)](#56-step-counter-9-dof-imu-bmi270-pedometer), [5.7 Inclinometer (Disabled)](#57-inclinometer-hardware-disabled), [5.8 Earth / Satellites](#58-earth--satellites), [5.9 Settings](#59-settings) |
| [6. Page 2: Network & Audio](#6-main-menu-page-2-networking-rf-and-audio) | [6.1 Wi-Fi connect](#61-wi-fi-connect), [6.2 Wi-Fi list](#62-wi-fi-list), [6.3 Wi-Fi analyzer](#63-wi-fi-analyzer), [6.4 Wi-Fi info](#64-wi-fi-info), [6.5 Wi-Fi jam detect](#65-wi-fi-jam-detect), [6.6 Hosts scan](#66-hosts-scan), [6.7 Bluetooth scan](#67-bluetooth-scan), [6.8 Sound spectrometer](#68-sound-spectrometer), [6.9 Sound generator](#69-sound-generator) |
| [7. Page 3: References & Telemetry](#7-main-menu-page-3-references-telemetry-and-weather) | [7.1 ASCII table](#71-ascii-table), [7.2 Periodic table](#72-periodic-table), [7.3 Food e-additives](#73-food-e-additives), [7.4 Temp. sensor (S3 + ENV III)](#74-temp-sensor-esp32-s3--env-iii), [7.5 Accel. sensor (BMI270)](#75-accel-sensor-bmi270-3-axis-accelerometer), [7.6 Sun activity](#76-sun-activity-noaa-swpc), [7.7 Weather](#77-weather), [7.8 System info](#78-system-info), [7.9 About firmware](#79-about-firmware) |
| [8. Page 4: Time, Diagnostics & Paint](#8-main-menu-page-4-timekeeping-signaling-diagnostics-and-paint) | [8.1 Alarm](#81-alarm), [8.2 Stopwatch](#82-stopwatch), [8.3 Timer](#83-timer), [8.4 Flashlight](#84-flashlight), [8.5 SOS signal](#85-sos-signal), [8.6 Morse code](#86-morse-code), [8.7 Test Cardputer](#87-test-cardputer-hardware-diagnostics), [8.8 Paint](#88-paint), [8.9 Accel. spectrometer (Disabled)](#89-accel-spectrometer-hardware-disabled) |
| [9. Page 5: BLE HID, Electronics & Wi-Fi SDR](#9-main-menu-page-5-bluetooth-hid-electronics-and-wi-fi-sdr) | [9.1 Bluetooth keyboard](#91-bluetooth-keyboard-ble-hid-keyboard), [9.2 Bluetooth mouse](#92-bluetooth-mouse-ble-hid-mouse), [9.3 Bluetooth presenter](#93-bluetooth-presenter-ble-hid-slide-clicker), [9.4 Color table](#94-color-table-rgb--cmyk-reference), [9.5 Resistor table](#95-resistor-table-iec-60062-decoder), [9.6 Voltage divider](#96-voltage-divider-divider-calculator), [9.7 Note chart](#97-note-chart-musical-frequency-reference), [9.8 PCB trace width](#98-pcb-trace-width-ipc-2221-calculator), [9.9 Wi-Fi SDR](#99-wi-fi-sdr-24-ghz-spectrum-analyzer) |
| [10. Page 6: RF, SoftAP, Decoders & Physics](#10-main-menu-page-6-rf-sensing-softap-space-imagery-decoders-and-physics) | [10.1 Wi-Fi CSI](#101-wi-fi-csi-motion-detector), [10.2 Wi-Fi AP](#102-wi-fi-ap-wireless-access-point), [10.3 NASA EPIC photo](#103-nasa-epic-photo-dscovr-earth-imagery), [10.4 GPS SDR (Disabled)](#104-gps-sdr-hardware-disabled), [10.5 Lora SDR (Disabled)](#105-lora-sdr-hardware-disabled), [10.6 DTMF table](#106-dtmf-table-itu-t-q23-tone-reference), [10.7 DTMF decoder](#107-dtmf-decoder-microphone-goertzel-decoder), [10.8 Morze decoder](#108-morze-decoder-microphone-morse-decoder), [10.9 Standard Model](#109-standard-model-elementary-particles-reference) |
| [11. Page 7: Board, Arcade & Fallout Games](#11-main-menu-page-7-classic-board-arcade-and-fallout-76-games) | [11.1 Chess](#111-chess), [11.2 Checkers](#112-checkers), [11.3 Pac-Man](#113-pac-man), [11.4 Arkanoid](#114-arkanoid), [11.5 Flappy Bird](#115-flappy-bird), [11.6 Space Invaders](#116-space-invaders), [11.7 Tetris](#117-tetris), [11.8 Wastelad](#118-wastelad), [11.9 Atomic Command](#119-atomic-command) |
| [12. Page 8: Holotape Games, Maps, TV Out, Audio, RFID & Files](#12-main-menu-page-8-fallout-76-holotape-games-openstreetmap-tv-out-voice-recorder-rfid-and-file-manager) | [12.1 Zeta Invaders](#121-zeta-invaders), [12.2 Grognak & the Ruby Ruins](#122-grognak--the-ruby-ruins), [12.3 Automatron](#123-automatron), [12.4 Nuka Tapper](#124-nuka-tapper), [12.5 OpenStreetMap](#125-openstreetmap), [12.6 TV Out](#126-tv-out-composite-video-pal--ntsc--secam-on-grove-g1g2), [12.7 Voice Recorder](#127-voice-recorder-ima-adpcm-dictaphone), [12.8 RFID (WS1850S)](#128-rfid-m5stack-rfid-2-unit--ws1850s), [12.9 File Manager](#129-file-manager) |
| [13. Page 9: Grove External Sensors & RTC](#13-main-menu-page-9-grove-external-sensors-and-rtc) | [13.1 ENV sensor (ENV III)](#131-env-sensor-m5stack-env-iii-unit--sht30--qmp6988), [13.2 9-DoF sensor (BMI270 + BMM350)](#132-9-dof-sensor-m5stack-9-dof-imu-unit--bmi270--bmm350), [13.3 External RTC Unit (HYM8563)](#133-external-real-time-clock-m5stack-rtc-unit--hym8563) |
| [14. Troubleshooting](#14-troubleshooting) | Common Cardputer and Grove module symptoms and recommended actions |

---

## 1. Overview and Purpose

**VRXFILE-FW-M5-Cardputer** is a standalone alternative firmware for the **M5Stack Cardputer** pocket computer (built on the **M5Stamp-S3 / ESP32-S3FN8** module), structured as a fully modular Arduino sketch (`VRXFILE-FW-M5-Cardputer.ino`, bare-metal 56-key driver `cardputer_keyboard.h`, `boot_splash_manul.h`, and **70 active pure-ASCII `app_*.h` application headers** — **73 files total**).

Ported directly from `VRXFILE-FW-TWatch-S3` in strict compliance with the official M5Stack Cardputer schematics (`Sch_M5Cardputer.pdf`, `Sch_M5cardputer_Base.pdf`, and `Sch_M5StampS3_v0.2.pdf`), the firmware preserves the rich multifunction engineering, RF diagnostic, environmental/IMU sensing, GNSS navigation, RFID reading/writing, file browsing, mapping, composite video output, audio-recording/decoding, wireless peripheral, classic & Fallout 76 gaming, and everyday utility suite while adapting every hardware layer to the Cardputer architecture:

* **No-PSRAM ESP32-S3FN8 Optimization:** Because `ESP32-S3FN8` integrates 8 MB Flash and **0 MB external PSRAM**, the logical `240×240` offscreen sprite automatically switches to **8-bit RGB332** (`57.6 KB` internal DRAM instead of `115.2 KB`), leaving generous headroom for Wi-Fi TLS, BLE 5.0 scanning & HID, audio FFT, and SPIFFS.
* **Crisp `240×135` `FIT` Rendering & Native 1:1 Top Status Bar:** The top status bar renders at native 1:1 physical resolution into a dedicated **`240×18` 16-bit RGB565 `topBarSprite`** (zero scaling distortion on Wi-Fi/TV/battery icons, clock, and temperature), while the `240×212` application viewport below is downsampled via a **stroke-preserving vertical scaler** (`cardputerDownsampleSpanTo565`) so thin font strokes never disappear. Icons mode displays **3×2** spacious hexagons across **13 pages** (`1/13..13/13` badge in the top-left corner).
* **56-Key Hardware Keyboard (`74HC138`) + Virtual Cursor:** Full bare-metal scanning of all 56 switches (`S1–S56`) with `Normal`, `Shift` (`Aa`), and `Fn` layers, auto-repeat, direct text/numeric entry, `esc` single-key app exit, `tab` / `fn + tab` screen switching, direct arrow navigation, calculator function hotkeys (`F2–F5`), Paint `Fn + arrow` canvas drawing, and an on-screen virtual cursor (`ok` clicks the exact widget under the cursor, including inside Settings sub-windows).
* **Shared `GPIO43` Audio & Shared Grove `G1/G2` Bus Arbitration:** On the Cardputer PCB, `GPIO43` is shared by the **NS4168** speaker `LRCLK` and **SPM1423HM4H-B** PDM microphone `CLK`, while the side **Grove `HY2.0-4P` Port.A (`G1 / G2`)** supports external **M5Stack GPS/BDS Unit v1.1 (`AT6668`)**, shared I2C modules — **M5Stack RFID 2 Unit (`WS1850S`)**, **M5Stack ENV III Unit (`SHT30` + `QMP6988`)**, **M5Stack Real Time Clock (RTC) Unit (`HYM8563`)**, and **M5Stack 9-DoF IMU Unit (`BMI270` + `BMM350`)** (all using non-overlapping I2C addresses so they can run together via a Grove Hub) — as well as **TV Out CVBS** composite video. Automatic bus arbiters ensure clean handoffs with zero pin contention.
* **Cardputer-Native Peripherals:** Full support for the onboard **WS2812 RGB LED (`GPIO21`)**, **IR emitter (`GPIO44`)**, **MicroSD slot (`TF-015`, SPI `G12/14/40/39`)**, **Grove `HY2.0-4P` port (`G1/G2`)**, **`GPIO10` 100K/100K battery voltage divider ADC**, internal ESP32-S3 & external **HYM8563** RTC with Wi-Fi NTP / AT6668 GPS sync, and the dedicated 8-mode **Test Cardputer** diagnostics suite.

Its **70 active applications** across **13 main menu pages** (3×2 Icons mode) or **9 tabs** (Pip-Boy mode) span nine domains:

* **Timekeeping and scheduling:** 8-face clock (`7-Seg`, `Analog`, `Matrix`, `Metro 2033`, `GTA Miami`, `Fallout Pip-Boy`, `Umbrella Corp.`, `New Year`) with automatic external battery-backed **M5Stack HYM8563 RTC** Unit support (I2C `0x51` on Grove `G1/G2`) or internal ESP32-S3 RTC, manual editor, Wi-Fi **NTP** & **GPS** sync, 5-system multi-calendar, 2 alarms, stopwatch, and countdown timer.
* **External Grove sensors, telemetry, and weather:** **ENV sensor** (**M5Stack ENV III Unit** — `SHT30` temperature/humidity + `QMP6988` barometric pressure), dual-trace **Temp. sensor** (ESP32-S3 die + external ENV III ambient), **9-DoF sensor** (**M5Stack 9-DoF IMU Unit** — `BMI270` accel/gyro + `BMM350` magnetometer), active **Accel. sensor** (`BMI270`), active **Step counter** (25 Hz `BMI270` pedometer saved to NVS), WeatherAPI forecasts & astronomy (IP or AT6668 GPS geolocation), NOAA SWPC solar & geomagnetic activity, and 23-row Cardputer System Info.
* **GNSS navigation, maps, space imagery, and orbital tracking:** Active **GPS / BDS** receiver support for the external **M5Stack GPS/BDS Unit v1.1 (`AT6668`)** on Grove `G1/G2` (fixed `G1=RXD, G2=TXD, 115200 8N1`), live **OpenStreetMap** tile viewer, 3D Earth globe with live satellite orbits (Kinosputnik & ISS), and NASA DSCOVR EPIC satellite Earth photos.
* **Networking, SoftAP, and RF / RFID / IR diagnostics:** Wi-Fi station manager, SoftAP hotspot, channel analyzer, deauthentication detector, 2.4 GHz Wi-Fi SDR, Wi-Fi CSI motion detector, LAN ARP host scanner, crash-free 0 MB PSRAM BLE 5.0 scanner, **RFID** reader/writer/dumper (`M5Stack RFID 2 Unit / WS1850S` on Grove `G1/G2`), and 940 nm IR remote control (`GPIO44`).
* **File management, hardware diagnostics, and video output:** **File manager** (drive selection across `SPIFFS` + primary & secondary MBR FAT partitions on MicroSD, folder browser, Open-With dialog, plain-text & HEX+ASCII viewers, direct launch of `.raw`/`.vrxp` in **Paint** and `.wav` in **Voice recorder**), 8-mode **Test Cardputer** hardware diagnostics suite, and live **TV Out** composite video CVBS mirroring (**PAL / NTSC / SECAM**) on side Grove **`G1`/`G2`** (leaving USB-C Serial & charging completely untouched).
* **Wireless Bluetooth HID peripherals:** `Cardputer KB` (104-key BLE HID keyboard forwarding both hardware keys and 8 on-screen pages), `Cardputer Mouse` (keyboard-driven BLE HID mouse & scroll wheel), and `Cardputer Pres` (BLE HID slide presenter).
* **Audio recording, spectral analysis, and acoustic decoding:** **Voice Recorder** (16 kHz Microsoft IMA ADPCM WAV dictaphone stored on MicroSD `/records` or internal `SPIFFS` 1.5 MB fallback), 16 kHz PDM acoustic FFT spectrometer & waterfall, 6-waveform `NS4168` sound generator, ITU-T Q.23 **DTMF table**, real-time microphone **DTMF decoder**, and bilingual (`EN/RU`) microphone **Morze decoder**.
* **Offline scientific references and electronics calculators:** Scientific calculator with arbitrary-base `log_y`, base converter, and dedicated keyboard letter hotkeys (`F2–F5`), ASCII/CP1251, Periodic table, **Standard Model** of elementary particles, food E-additives, RGB/CMYK color table, IEC 60062 resistor decoder, voltage divider calculator, musical note chart, and IPC-2221 PCB trace width calculator.
* **Emergency tools, Paint, classic games, and Fallout 76 holotapes:** 8-color Flashlight synced with the `WS2812` RGB LED, SOS beacon (`NS4168` + strobe + `WS2812` red flash), expanded Morse code table, Paint (SD `/paints` or `SPIFFS` 1.5 MB fallback + `Fn + arrow` drawing), **Chess**, **Checkers**, **Pac-Man**, **Arkanoid**, **Flappy Bird**, **Space Invaders**, **Tetris**, **Wastelad**, **Atomic Command**, **Zeta Invaders**, **Grognak & the Ruby Ruins**, **Automatron**, and **Nuka Tapper**.

*(The 4 menu slots requiring T-Watch-only onboard hardware — `Inclinometer`, `Accel. spectrometer`, `GPS SDR`, and `Lora SDR` — remain visibly dimmed and locked in the main menu.)*

---

## 2. Installation, Compilation, and First Boot

Compile and flash the firmware using the **Arduino IDE** with the ESP32 board support package installed. The codebase supports both **ESP32 Arduino Core 3.x (ESP-IDF v5)** and **Core 2.x**, automatically selecting the appropriate I2S and BLE APIs at compile time.

### Arduino IDE Board Configuration (`M5Stack Cardputer / ESP32-S3FN8`)

| Arduino IDE Setting | Recommended Value | Rationale |
| --- | --- | --- |
| **Board** | `ESP32S3 Dev Module` *(or `M5Cardputer`)* | Target MCU is M5Stamp-S3 (`ESP32-S3FN8`) |
| **Flash Size** | `8MB (64Mb)` | Matches internal 8 MB Flash on `ESP32-S3FN8` |
| **Partition Scheme** | `8M with spiffs (3MB APP/1.5MB SPIFFS)` | Fits all 70 active modules (3 MB APP) + 1.5 MB `SPIFFS` storage for Paint, Voice Recorder, RFID dumps & File Manager |
| **PSRAM** | `Disabled` (**required**) | `ESP32-S3FN8` has **0 MB** external PSRAM; enabling Octal PSRAM conflicts with LCD `GPIO33..37` |
| **USB CDC On Boot** | `Enabled` | Enables USB-C Serial console & flashing over `GPIO19/20` (always stays active even when TV Out is ON) |
| **CPU Frequency** | `240MHz (WiFi)` *(runtime adjustable 80/160/240 MHz)* | Firmware initializes display at 240 MHz, then applies saved speed from Settings |

### Sketch Folder Layout (73 Files)

Place the main `.ino` file and all **72** active header files inside the same Arduino sketch directory (`VRXFILE-FW-M5-Cardputer/`):

| File | Module Scope |
| --- | --- |
| `VRXFILE-FW-M5-Cardputer.ino` | Core hardware setup (`LGFX_M5Cardputer` `240×135`, native 1:1 `240×18` 16-bit `topBarSprite`, stroke-preserving FIT downsampler, 8-bit no-PSRAM canvas), shared `GPIO43` audio & Grove `G1/G2` bus arbiters, external **HYM8563 RTC** driver (`0x51`), `GPIO10` ADC battery, `TF-015` MicroSD, `WS2812`, `G0` Light Sleep, 16 UI styles, 3×2 13-page Icons & 9-tab Pip-Boy menu, and app dispatchers |
| `cardputer_keyboard.h` | Bare-metal `74HC138` 56-key matrix scanner (`G8/9/11` + 7 cols `G13/15/3/4/5/6/7`), `Normal`/`Shift`/`Fn` layers, debounce, auto-repeat, and virtual cursor |
| `boot_splash_manul.h` | Embedded 240×240 baseline JPEG Manul boot splash (`BOOT_SPLASH_MANUL_JPG`, 15,325 bytes in `PROGMEM`) |
| `app_9dof_sensor.h` | **9-DoF sensor** module for **M5Stack 9-DoF IMU Unit** (`SKU: U229`, `BMI270` `0x69`/`0x68` + bare-metal `BMM350` `0x14`/`0x15` on Grove `G1/G2`): 3-axis ACC / GYR / MAG 60-sample plots & numeric cards |
| `app_about_firmware.h` | Firmware name (`VRXFILE-FW-M5-Cardputer`), version (`2.0.0`), target hardware (`M5Stack Cardputer`), and author credits |
| `app_accel_sensor.h` | Live 3-axis accelerometer (`m/s²`, 60-sample X/Y/Z chart) driven by `BMI270` from the connected **M5Stack 9-DoF IMU Unit** on Grove `G1/G2` |
| `app_alarm.h` | Dual independent alarms with Snooze and wake-on-alert modal over `NS4168` speaker |
| `app_arkanoid.h` | Classic Arkanoid brick-breaker (5×9 bricks, angled paddle physics, 3 lives, multi-level progression) |
| `app_ascii_table.h` | 256-code ASCII + Windows-1251 Cyrillic table |
| `app_atomic_command.h` | Fallout 76 Pip-Boy missile defense arcade (defend 4 landmarks from ICBMs, MIRVs, and bombers) |
| `app_automatron.h` | Fallout 4/76 Pip-Boy Robotron-style arena survival shooter (Protectrons, Eyebots, Assaultrons) |
| `app_bt_keyboard.h` | Full 104-key BLE HID keyboard (`Cardputer KB`) forwarding hardware 56-key presses + 8 on-screen pages, sticky modifiers & host LEDs |
| `app_bt_mouse.h` | Keyboard-driven BLE HID mouse (`Cardputer Mouse`) with arrow/WASD cursor control, scroll wheel & buttons |
| `app_bt_presenter.h` | Single-screen BLE HID presentation clicker (`Cardputer Pres`, 9 slide controls + hardware shortcut keys) |
| `app_bt_scan.h` | Crash-free 0 MB PSRAM synchronous 3 s BLE 5.0 scanner (suspends 57.6 KB canvas & Wi-Fi during scan) with detail cards |
| `app_calc.h` | Scientific calculator (`F`–`F4`, incl. arbitrary-base `log_y`) and signed BIN/OCT/DEC/HEX base converter (`F5`) with crisp `Font4` digits and keyboard letter hotkeys on every `F2–F5` button |
| `app_calendar.h` | Multi-calendar engine (Gregorian, Julian, Islamic, Persian, Hebrew via JDN) |
| `app_checkers.h` | 8×8 Checkers (Draughts) with mandatory jumps, multi-jump chains, kings, AI / 2P modes, and `NS4168` sound effects |
| `app_chess.h` | Full-rules 8×8 Chess (check/checkmate/stalemate, castling, en passant, promotion, AI / 2P, and `NS4168` sound effects) |
| `app_clock.h` | 8 selectable clock faces (`7-Seg`, `Analog`, `Matrix`, `Metro 2033`, `GTA Miami`, `Fallout Pip-Boy`, `Umbrella Corp.`, `New Year`) driven by external `HYM8563` or internal ESP32-S3 RTC |
| `app_color_table.h` | 32-color RGB / CMYK / HEX / RGB565 reference table with detail modal |
| `app_dtmf_decoder.h` | Real-time `SPM1423` PDM microphone 8-frequency Goertzel DTMF decoder (with `GPIO43` bus arbitration) |
| `app_dtmf_table.h` | ITU-T Q.23 16-code DTMF frequency table with dual-tone `NS4168` speaker synthesis |
| `app_earth_sat.h` | 3D interactive Earth globe with J2-precessed orbits (Kinosputnik & ISS) |
| `app_env_sensor.h` | Bare-metal **ENV sensor** for **M5Stack ENV III Unit** (`SHT30` `0x44` CRC-8 + `QMP6988` `0x70`/`0x56` OTP-compensated on Grove `G1/G2`): 60-sample chart and TEMP / HUM / PRES cards (`°C/°F`, `%RH`, `hPa/mmHg`) |
| `app_file_manager.h` | File Manager: drive selector (`SPIFFS` + primary & secondary MBR FAT partitions on MicroSD), folder/file browser, Open-With dialog (plain-text viewer, **HEX+ASCII viewer**, and direct launch into **Paint** for `.raw`/`.vrxp` and **Voice recorder** for `.wav`) |
| `app_flappy_bird.h` | Flappy Bird arcade with parallax night sky, dynamic green pipes, `READY` start, medals, and high score |
| `app_flashlight.h` | 8-color screen floodlight synced with the onboard `WS2812` RGB LED (`GPIO21`), brightness slider, and sleep inhibit |
| `app_food_additives.h` | 100-entry offline food E-additives reference (`E100–E967`) |
| `app_gps.h` | Bare-metal NMEA-0183 GNSS module for **M5Stack GPS/BDS Unit v1.1 (`AT6668`)** on Grove `G1/G2` (fixed `G1=RXD, G2=TXD, 115200 8N1`, 4 pages: telemetry, skyplot, SNR, diagnostics) |
| `app_grognak.h` | Fallout 76 Pip-Boy *Grognak & the Ruby Ruins* fantasy dungeon RPG (13×7 map, turn-based combat) |
| `app_hosts_scan.h` | Non-blocking `/24` LAN ARP scanner with NetBIOS, OUI vendor, RTT, and TCP probes |
| `app_ir.h` | Cardputer `IR1` (`GPIO44`) remote transmitter (LEDC 33/36/38 kHz, NEC / RC-5 / RC-6) with direct hex keyboard entry |
| `app_morse_code.h` | 87-character Morse code reference (`EN/RU/0-9/SYM`) with 800 Hz CW playback on `NS4168` |
| `app_morse_decoder.h` | Real-time `SPM1423` PDM microphone adaptive Morse decoder with `EN/RU` toggle |
| `app_nasa_epic.h` | NASA DSCOVR EPIC API downloader and JPEG/image viewer (DRAM-safe when 0 MB PSRAM) |
| `app_note_chart.h` | Equal-temperament (`A4 = 440 Hz`) musical note chart (`C0–B8`) with `NS4168` tone preview |
| `app_nuka_tapper.h` | Fallout 76 Pip-Boy *Nuka Tapper* 4-lane bartender arcade |
| `app_openstreetmap.h` | Live OpenStreetMap raster tile viewer (`tile.openstreetmap.org`, custom Cardputer `User-Agent`, LRU cache, pan/zoom/refresh, GPS/IP LOC) |
| `app_pacman.h` | 15×15 Pac-Man maze with pellets, power pellets, 4 colored ghosts, warp tunnel, and 3 lives |
| `app_paint.h` | 120×86 lossless RLE4+CRC16 editor & gallery (`Fn + arrow` drawing inside canvas; saves to SD `/paints`, or `SPIFFS` 1.5 MB cap if no SD card) |
| `app_pcb_trace.h` | IPC-2221 copper trace width calculator (`EXT`/`INT`, `mm`/`mil`, 10 cm resistance & voltage drop) |
| `app_periodic_table.h` | 4-page 118-element Periodic Table with detail cards |
| `app_resistor_table.h` | Interactive IEC 60062 12-color reference and 4-band / 5-band resistor decoder |
| `app_rfid.h` | Bare-metal **M5Stack RFID 2 Unit (`WS1850S`, I2C `0x28`)** reader, QWERTY TXT/HEX writer (with Block 0/trailer protection & verify), and 8-block dumper on Grove `G1/G2` |
| `app_settings.h` | 17-item system settings (RTC `HYM8563`/ESP32-S3 Clock + NTP/GPS sync, AT6668 GPS power, 70 Start apps, Sound, RGB feedback, Menu design, cursor `OK` widget click) and NVS persistence |
| `app_sos_signal.h` | Continuous ITU SOS beacon (2400 Hz `NS4168` tone, 100% screen strobe, synchronized `WS2812` red flash) |
| `app_sound_generator.h` | 20 Hz–12 kHz 6-waveform `NS4168` I2S synthesizer |
| `app_sound_spectrometer.h` | 16 kHz `SPM1423` PDM mic 256-pt FFT acoustic spectrometer and waterfall |
| `app_space_invaders.h` | Space Invaders arcade with 4×7 alien formation, Mystery UFO, 3 destructible shields, and wave progression |
| `app_standard_model.h` | 2-page Standard Model of Elementary Particles reference (17 particles + Forces & Legend) |
| `app_step_counter.h` | Active 25 Hz stationary-safe pedometer driven by `BMI270` (**M5Stack 9-DoF IMU Unit** on Grove `G1/G2`), auto-saved to NVS `step_cnt` every 10 min, reset via `0`/`C` |
| `app_stopwatch.h` | 0.01 s background stopwatch |
| `app_sun_activity.h` | NOAA SWPC space weather client (automatic DRAM fallback on 0 MB PSRAM) |
| `app_system_info.h` | 23-row M5Stack Cardputer telemetry viewer (`ESP32-S3FN8`, RTC source `HYM8563`/`ESP32 RTC`, S3/ENV3 temp, GPIO10 ADC battery, TP4057, ST7789V2, 74HC138, shared G43 audio, TF-015 SD, live Grove `G1/G2` bus units) |
| `app_temp_sensor.h` | Dual-trace 60-sample (1 Hz, `°C / K / °F`) temperature chart: onboard `ESP32-S3FN8` die (red) + external **M5Stack ENV III (`SHT30`)** ambient (green) when connected |
| `app_test_cardputer.h` | 8-mode Cardputer hardware diagnostics suite (LCD, 74HC138 56-key, NS4168, SPM1423, IR G44, WS2812 G21, MicroSD TF-015, Battery ADC & Grove I2C scanner) |
| `app_tetris.h` | 10×20 Tetris game with wall-kick rotation, ghost piece, and 15 levels |
| `app_timer.h` | Countdown timer (`23:59:59`) with wake-on-finish alert modal |
| `app_tv_out.h` | Composite video CVBS mirroring (**PAL / NTSC / SECAM**) on side Grove **`G1`/`G2`** (`1 kΩ` + `470 Ω` DAC), live `G1 ⇔ G2` pin swap, RAM-only mode (USB-C stays active) |
| `app_voice_recorder.h` | 16 kHz Microsoft IMA ADPCM WAV dictaphone (`SPM1423` record / `NS4168` playback; saves to SD `/records`, or `SPIFFS` 1.5 MB cap if no SD card) |
| `app_voltage_divider.h` | Interactive resistive voltage divider calculator (`Vin`/`R1`/`R2`, schematic, `Vout`, `I`, `P`) |
| `app_wastelad.h` | Fallout 76 Pip-Boy *Wastelad* RPG minigame (13×7 overworld map, turn-based combat, XP/level-up) |
| `app_weather.h` | WeatherAPI client with streaming JSON extraction (automatic DRAM fallback on 0 MB PSRAM; supports AT6668 GPS or IP geolocation) |
| `app_wifi_analyzer.h` | 2.4 GHz Wi-Fi channel occupancy monitor (Ch 1–11) |
| `app_wifi_ap.h` | Wi-Fi SoftAP hotspot controller, Flash credential storage, and active-client sleep guard |
| `app_wifi_connect.h` | Wi-Fi AP scanner (up to 32 APs), hardware/on-screen password entry, and LIFO Flash credentials |
| `app_wifi_csi.h` | Wi-Fi CSI motion detector (`Promiscuous` / `STA` modes, 52 LLTF subcarriers, baseline calibration) |
| `app_wifi_info.h` | 14-metric active Wi-Fi diagnostic viewer with internet probe and OUI vendor |
| `app_wifi_jam.h` | Promiscuous-mode Deauth/Disassoc frame detector (Ch 1–11) |
| `app_wifi_list.h` | Saved Wi-Fi network list manager (up to 64 entries) |
| `app_wifi_sdr.h` | 2.4 GHz promiscuous Wi-Fi SDR spectrum analyzer & 48-row waterfall (Ch 1–13, `SCAN`/`LOCK`) |
| `app_zeta_invaders.h` | Fallout 76 Pip-Boy *Zeta Invaders* retro alien shooter (4×7 Zetans, UFO, bunkers, waves) |

### Required and Optional Libraries

Install **one required** library (and optionally **one recommended** library for the 9-DoF IMU Unit) via the Arduino IDE *Library Manager*:

1. **LovyanGFX** (by `lovyan03`) — *required* — ST7789V2 SPI display driver (`LGFX_M5Cardputer`), `Light_Cardputer` 400 Hz backlight control (`GPIO38` → `U2 SGM2578/WS4622C`), offscreen sprite rendering (`canvas` + 1:1 `topBarSprite`), and JPEG/PNG decoding (boot splash, NASA EPIC, and OpenStreetMap tiles).
2. **SparkFun BMI270 Arduino Library** — *optional (recommended for cold-boot `BMI270` initialization on the **M5Stack 9-DoF IMU Unit**)* — auto-detected at compile time via `#if __has_include(<SparkFun_BMI270_Arduino_Library.h>)` to upload Bosch's 8 KB config blob on cold power-up (powers `9-DoF sensor`, `Accel. sensor`, and `Step counter`). Without it, the sketch still compiles cleanly, `BMM350` magnetometer runs 100% bare-metal, and an already-initialized `BMI270` is read directly over I2C.

All other headers (`Wire`, `SPI`, `SD`, `FS`, `SPIFFS`, `WiFi`, `WiFiUdp`, `WiFiClientSecure`, `HTTPClient`, `Preferences`, `BLEDevice`, `BLEServer`, `BLEHIDDevice`, `esp_sleep.h`, `esp_heap_caps.h`, `driver/ledc.h`, `driver/i2s*`, `driver/gpio.h`) are bundled with the ESP32 Arduino Core. The **AT6668 GPS/BDS** (`app_gps.h`), **WS1850S RFID 2** (`app_rfid.h`), **ENV III `SHT30` + `QMP6988`** (`app_env_sensor.h`), **RTC `HYM8563`** (in `.ino`), and **`BMM350` magnetometer** (`app_9dof_sensor.h`) drivers are 100% self-contained bare-metal implementations (zero third-party libraries required).

### WeatherAPI Key Configuration

For the **Weather** application to work properly, generate your own API key on WeatherAPI and set the `WEATHER_API_KEY` constant near the top of `VRXFILE-FW-M5-Cardputer.ino` before compiling:

```cpp
#define WEATHER_API_KEY "YOUR_WEATHERAPI_KEY"
```

### Startup Sequence

On power-up or reset, the firmware loads saved preferences (and persisted `step_cnt`) from NVS Flash, applies the configured **CPU frequency** (`80 / 160 / 240 MHz`), initializes the `ST7789V2` display (`240×135`, PWM backlight on `GPIO38`), allocates the 8-bit RGB332 offscreen canvas (`57.6 KB` DRAM) and the native 1:1 `240×18` 16-bit `topBarSprite`, and initializes the `74HC138` 56-key matrix, `WS2812` RGB LED (`GPIO21`), `IR1` LEDC carrier (`GPIO44`), `GPIO10` battery ADC, `TF-015` MicroSD (`G12/14/40/39`), and probes the Grove `G1/G2` bus: it first checks I2C for an attached **M5Stack RTC Unit (`HYM8563 @ 0x51`)**, **ENV III Unit (`SHT30/QMP6988`)**, and **9-DoF IMU Unit (`BMI270/BMM350`)** (syncing the ESP32-S3 clock immediately from `HYM8563` if found; otherwise starting AT6668 GPS UART if GPS power is enabled). It briefly flashes the `WS2812` LED, displays the embedded Manul JPEG boot splash (`boot_splash_manul.h`) for **1 second**, brings up Wi-Fi (if enabled), and opens the screen chosen in *Settings → Start application* (default: Main Menu Page 1). **TV Out** always boots **OFF** (RAM-only), while USB-C `GPIO19`/`GPIO20` remains continuously available for **USB Serial**.

### First-Use Notes

* Online and Wi-Fi apps (*Wi-Fi connect/list/analyzer/info/jam/SDR/CSI/AP*, *Hosts scan*, *Weather*, *NASA EPIC photo*, *Sun activity*, *OpenStreetMap*, and NTP clock sync) require Wi-Fi enabled in *Settings → Wi-Fi*.
* For battery-backed timekeeping across power cycles, plug an **M5Stack Real Time Clock (RTC) Unit (`HYM8563`)** into Grove `G1/G2`; otherwise sync the internal ESP32-S3 clock via *Settings → Clock → NTP* (Wi-Fi) or **GPS** (AT6668), or set date/time manually.
* The ST7789V2 display renders the top status bar natively at 1:1 (`240×18`) and scales the `240×212` app viewport with stroke-preserving downsampling; Icons mode organizes all **74 slots** cleanly into **3×2** hexagons across **13 pages** (`1/13..13/13`, Page 13 holds `ENV sensor` and `9-DoF sensor`).

---

## 3. Hardware Architecture and Pinout

All pin definitions and bus parameters strictly match the official M5Stack Cardputer schematics (`Sch_M5Cardputer.pdf`, `Sch_M5cardputer_Base.pdf`, and `Sch_M5StampS3_v0.2.pdf`) directly inside the sketch, requiring no external board configuration files.

| Component / IC | Bus / Interface | GPIO Pins | Operating Parameters |
| --- | --- | --- | --- |
| **M5Stamp-S3 (`ESP32-S3FN8`)** | Dual-core LX7 MCU | Internal 8 MB Flash | 80 / 160 / 240 MHz, 512 KB SRAM, **0 MB PSRAM**, internal RTC & die temp |
| **ST7789V2** 1.14" LCD (`240×135`) | SPI2 (DMA) | `RST: 33`, `DC: 34`, `MOSI: 35`, `SCK: 36`, `CS: 37`, `BL: 38` | Panel `135×240`, offset `52/40`, `invert=true`, `rotation=1`, 27 MHz 4-wire SPI, `Light_Cardputer` 400 Hz BL (`U2`) |
| **56-Key Keyboard (`74HC138` U7)** | 3-to-8 Decoder + 7 Inputs | Addr: `A0=8, A1=9, A2=11`; Cols: `13, 15, 3, 4, 5, 6, 7` | 8 decoder strobes (`Y0..Y7` active LOW) × 7 `INPUT_PULLUP` cols = `S1..S56` |
| **NS4168** 1 W Speaker Amp (U6) | I2S1 (STD TX) | `BCLK: 41`, `LRCLK: 43`, `SDATA: 42` | 22050 / 16000 Hz mono/stereo; **shares `GPIO43` with mic** |
| **SPM1423HM4H-B** PDM Mic (U5) | I2S0 (PDM RX) | `CLK: 43`, `DAT: 46` | 16 kHz, 16-bit mono; **shares `GPIO43` with speaker** |
| **IR1** Infrared Emitter | LEDC PWM | `TX: 44` (`22 Ω` series R14) | 33 / 36 / 38 kHz carrier, NEC / RC-5 / RC-6 |
| **WS2812** Addressable RGB LED (U3) | RMT (`rgbLedWrite`) | `DIN: 21` | Key feedback, Flashlight sync, SOS red strobe, RGB hardware test |
| **TF-015** MicroSD Card Slot (J3) | SPI (`FSPI/HSPI`) | `CS: 12`, `MOSI: 14`, `CLK: 40`, `MISO: 39` | 10–25 MHz SPI, FAT32 card detection & capacity readout |
| **Grove HY2.0-4P** Expansion Port (J2) | Shared UART / I2C / CVBS | `G1: GPIO1`, `G2: GPIO2` | Arbitrated bus: **AT6668 GPS** (`G1=RXD, G2=TXD, 115200 8N1`), shared I2C 100 kHz (`SCL=G1, SDA=G2`) — **WS1850S RFID 2** (`0x28`), **ENV III** (`SHT30 0x44` + `QMP6988 0x70`), **HYM8563 RTC** (`0x51`), **9-DoF IMU** (`BMI270 0x69/0x68` + `BMM350 0x14/0x15`) — or **TV Out CVBS** (`1 kΩ` + `470 Ω` DAC → RCA, `G1 ⇔ G2` swap); `SW2` selects VCC |
| **Battery & Power (`TP4057` / Base)** | ADC1 + DC-DC | `BAT_ADC: 10` (`R8=100K`, `R12=100K`) | `120 mAh` internal + `1400 mAh` base (`1520 mAh`), `2 A` fuse `F1`, `SY7088`/`SY8089` |
| **BTN2 (`G0 / Boot`)** | GPIO (active LOW) | `G0: 0` (10 K pull-up R18) | Hardware Light Sleep / immediate wake toggle |
| **USB-C Port (`D- / D+`)** | USB Serial / JTAG & Power | `D-: 19`, `D+: 20`, `GND` | Dedicated to USB Serial console, flashing & battery charging (never interrupted by TV Out) |

### Shared `GPIO43` Audio Bus Arbitration

Because `NS4168` (`LRCLK`) and `SPM1423HM4H-B` (`CLK`) share `GPIO43` on the Cardputer mainboard, both peripherals cannot drive `GPIO43` simultaneously. The firmware enforces strict single-owner arbitration:

* Calling `releaseSharedAudioBusForSpeaker()` (invoked inside `setSpeakerAmpPower(true)`) halts any active PDM capture (`Sound spectrometer`, `DTMF decoder`, `Morze decoder`, `Voice Recorder` recording) before starting `NS4168` I2S TX.
* Calling `releaseSharedAudioBusForMic()` halts active speaker playback (`Sound generator`, CW/DTMF tones, game SFX, `Voice Recorder` playback) before starting `SPM1423` PDM RX.

### Shared Grove Port.A (`G1 / G2`) Bus Arbitration

The side Grove `HY2.0-4P` connector (`GPIO1` / `GPIO2`) supports three electrical bus modes managed automatically by the firmware's Grove bus arbiter (`cardputerAcquireGroveForGpsUart()`, `cardputerAcquireGroveForI2C()`, `cardputerAcquireGroveForTvOut()`, `cardputerReleaseGroveBus()`):

* **I2C Mode (`SCL = G1`, `SDA = G2`, `100 kHz`):** Supports four M5Stack sensor/unit families using **non-overlapping 7-bit I2C addresses** (usable individually or simultaneously through a passive Grove Hub):
  * **M5Stack Real Time Clock (RTC) Unit (`HYM8563`):** address `0x51` (auto-probed on boot & wake, backs the system clock).
  * **M5Stack ENV III Unit (`SHT30` + `QMP6988`):** addresses `0x44` and `0x70` (fallback `0x56`) — powers **ENV sensor** and the secondary ambient trace in **Temp. sensor**.
  * **M5Stack 9-DoF IMU Unit (`BMI270` + `BMM350`):** addresses `0x69`/`0x68` and `0x14`/`0x15` — powers **9-DoF sensor**, **Accel. sensor**, and the background 25 Hz **Step counter**.
  * **M5Stack RFID 2 Unit (`WS1850S`):** address `0x28` — powers **RFID** (and visible in *Test Cardputer → 8. Battery ADC & Grove*).
* **GPS / BDS Mode (`AT6668`):** Configures `UART1` with fixed parameters **`G1 = RXD`**, **`G2 = TXD`**, **`115200 bps`**, **`8N1`** whenever GPS power is ON and neither I2C units nor TV Out own the port.
* **TV Out CVBS Mode:** Cleanly releases GPS UART / I2C and drives the 2-bit resistor DAC on **`G1` / `G2`** (`PAL / NTSC / SECAM`). Disabling TV Out releases the pins cleanly.

### `74HC138` 56-Key Matrix Wiring (`S1–S56`)

The 3 address lines (`A0=GPIO8`, `A1=GPIO9`, `A2=GPIO11`) select one active-LOW strobe (`Y0..Y7`), while 7 column GPIOs (`G13, G15, G3, G4, G5, G6, G7`) read two interleaved keys per row (`even` keys on `Y7/Y6/Y5/Y4`, `odd` keys on `Y3/Y2/Y1/Y0`), forming the 4×14 physical keyboard layout:

* **Row 0 (`S1–S14`):** `` ` ``, `1`, `2`, `3`, `4`, `5`, `6`, `7`, `8`, `9`, `0`, `-`, `=`, `del`
* **Row 1 (`S15–S28`):** `tab`, `q`, `w`, `e`, `r`, `t`, `y`, `u`, `i`, `o`, `p`, `[`, `]`, `\`
* **Row 2 (`S29–S42`):** `fn`, `shift`, `a`, `s`, `d`, `f`, `g`, `h`, `j`, `k`, `l`, `;`, `'`, `ok`
* **Row 3 (`S43–S56`):** `ctrl`, `opt`, `alt`, `z`, `x`, `c`, `v`, `b`, `n`, `m`, `,`, `.`, `/`, `space`

---

## 4. User Interface, Keyboard Navigation, and Power Management

### 4.1 Top Status Bar, Main Menu, and Viewport Modes

A persistent status bar occupies the top of the screen, rendered at **native 1:1 physical resolution (`240×18` 16-bit RGB565 `topBarSprite`)** with zero vertical scaling distortion:

1. **Top-Left Action / Page Badge:** Inside Main Menu, the top-left displays the current **Main Menu screen number badge** (`1/13..13/13` in Icons mode or `1/9..9/9` in Pip-Boy mode — the legacy `<` / `>` top-bar arrow buttons have been removed). Inside applications, it displays the `X` close button (or `<` native back icon in nested sub-views).
2. **Wi-Fi status icon:** Green when connected, gray with a red slash when disconnected.
3. **TV Out status icon:** Active green **`TV`** icon when Grove `G1/G2` composite CVBS output is ON, or gray crossed-out **`TV`** (with a red slash) when TV Out is OFF.
4. **Current RTC time:** `HH:MM` centered in crisp native typography (sourced from external `HYM8563` when attached, else internal ESP32-S3 RTC).
5. **ESP32-S3 die temperature:** Live readout in `°C` (cyan `< 48 °C`, amber `48–64 °C`, red `≥ 65 °C`).
6. **Battery icon with % inside:** Derived from `GPIO10` ADC (`100K/100K` divider, `3.30–4.20 V` LiPo curve); green above 20%, red at or below 20%, yellow frame + lightning bolt when USB power is detected.

The main menu organizes all **74 catalog slots** (**70 active apps** + **4 dimmed T-Watch-only sensor slots**) into a spacious **3×2** hexagonal **Icons** grid spanning **13 pages** (6 tiles/page with an orange keyboard focus ring; Page 13 holds `ENV sensor` and `9-DoF sensor`), or a **9-tab** (`1/9..9/9`, Tab 9 = `SENS`) Fallout **Pip-Boy** phosphor-green list UI under *Settings → Menu design*. Page flips animate smoothly (`220 ms` cubic ease-out, clipped below the status bar). All labels and palettes follow the selected **Interface language** (**11 languages**) and **Interface style** (**16 themes**).

**Crisp `240×135` `FIT` Display Pipeline (`240×240` → `240×135` ST7789V2 LCD):**

* **Native 1:1 Top Bar (`topBarSprite`):** Eliminates dropped pixels in top-bar icons, clock digits, temperature, and battery percentage.
* **Stroke-Preserving FIT Downsampler (`cardputerDownsampleSpanTo565`):** Fits the `240×212` application viewport cleanly into the lower `240×117` LCD area while preserving bright glyph strokes against dark backgrounds (no missing horizontal bars on `0–9`, `=`, `+`, `-`, etc.).

**Hardware- & State-Gated Icons:**
* **Permanently disabled (T-Watch-only hardware absent on Cardputer):** `Inclinometer`, `Accel. spectrometer`, `GPS SDR`, and `Lora SDR` (4 slots). *(**`Step counter`** and **`Accel. sensor`** are active and powered by the external **M5Stack 9-DoF IMU Unit** on Grove `G1/G2`.)*
* **Wi-Fi-gated:** Disabling *Settings → Wi-Fi* dims all 13 Wi-Fi/online apps and *Wi-Fi autoconnect*.
* **Grove `G1/G2` shared port:** **GPS**, **RFID**, **ENV sensor**, **9-DoF sensor**, **Accel. sensor**, **Step counter**, and **TV Out** are always selectable and automatically arbitrate ownership of the side Grove port (`G1/G2`). **TV Out** is never locked out by USB charging.

### 4.2 56-Key Hardware Keyboard Controls and Virtual Cursor

Every application is fully operable from the 56-key Cardputer keyboard (`cardputer_keyboard.h`):

| Key / Combo | Global / Menu Action | In-App Action |
| --- | --- | --- |
| `esc` (no `Fn`) | Return to Page 1 | Exit any active app directly to Main Menu (`X`) |
| `tab` / `fn + tab` | Switch Main Menu screens forward / backward (13 pages or 9 Pip-Boy tabs) | Switch in-app screens/modes forward / backward whenever a top-right switcher button is present |
| `▲` / `▼` / `◀` / `▶` (no `Fn`) | Move 3×2 icon focus ring directly (wraps across 13 pages) | Select list items (`▲` / `▼`), steer games, move virtual cursor (including inside Settings sub-windows and Paint) |
| `ok` (`Enter`) / `spc` | Launch focused app | Open selected list item / folder / file, confirm, or **click the exact widget under the virtual cursor** (Settings sub-windows, Paint toolbar, etc.) |
| `1` – `6` | Launch slot 1–6 on current 3×2 menu page | Direct numeric input (Calc, IR, Password, Games) |
| `del` (`Backspace`) | — | Delete character, cancel Settings sub-window back to list, or go up one level in **File manager** |
| `Shift` (`Aa`) | Shift layer (`A–Z`, `!@#$%^&*()_+`, `: < > ? ~`) | Uppercase / symbol layer |
| `Fn` | `Fn + tab` (previous screen); `Fn` + arrows/esc emit `; , . /` and `` ` `` | Previous app screen (`Fn + tab`), punctuation `; , . /`, and **draw dots/strokes in Paint** when cursor is inside the canvas (`y = 28..199`) |
| `G0` (side button) | Enter ESP32-S3 Light Sleep / Wake | Enter ESP32-S3 Light Sleep / Wake |

### 4.3 Backlight, Light Sleep, and Wake Conditions

Display and CPU power management operates across three states configured under **Settings**:

* **Active (Full Brightness):** `5%–100%` user brightness on `GPIO38` PWM (default `94%`, hardware floor `13/255`).
* **Dimmed (Half Brightness):** Drops to 50% after 10 s of inactivity (or half the timeout if `< 10 s`). Any keypress restores full brightness immediately.
* **Screen Off (`BL_STATE_OFF` — ESP32-S3 Light Sleep):** Entered automatically after the configured timeout (default `30 s`; `0 s` = `NEVER OFF`) or immediately when pressing the side **`G0`** button (`GPIO0`). On wake via **`G0`** (or enabled keyboard wake), the LCD backlight and active screen resume instantaneously, and any attached external **HYM8563 RTC** re-syncs the system clock.

Auto-sleep is inhibited while **Flashlight** is ON, during an active **SOS signal**, while an **Alarm / Timer** alert is ringing, while **Voice Recorder** is recording, and while **Wi-Fi AP** has connected stations.

### 4.4 Background Services, NVS Flash, SPIFFS (1.5 MB), and MicroSD

Background tasks run continuously regardless of the active screen: 1 Hz RTC (`HYM8563` / ESP32-S3), `GPIO10` battery ADC, ESP32-S3 die temperature, and connected **ENV III (`SHT30/QMP6988`)** polling; 25 Hz background **`BMI270` step counting** (auto-saved to NVS `step_cnt` every 10 minutes) whenever a **9-DoF IMU Unit** is connected; AT6668 NMEA stream ingestion when GPS UART owns Grove `G1/G2`; alarm, snooze, and countdown timer monitoring; and 60-second Wi-Fi auto-reconnect (automatically paused during scanning, audio, SDR/CSI, SoftAP, and BLE sessions).

| Storage Area | Stored Data and Behavior |
| --- | --- |
| **NVS `watch_cfg`** | All 17 system settings (including AT6668 GPS power), step counter (`step_cnt`), selected clock face (`clk_face`), Weather / NASA EPIC / OpenStreetMap preferences, Wi-Fi AP SSID/password/channel, both alarm schedules, and timer ringtone. *(**TV Out** state is strictly RAM-only.)* |
| **NVS `wifi_creds`** | Up to 64 saved Wi-Fi SSID/password pairs in LIFO order. |
| **MicroSD (`TF-015`)** | Primary media storage when a FAT card is inserted (`CS=12, MOSI=14, CLK=40, MISO=39`): **Paint** saves `.vrxp` drawings to **`/paints`**, **Voice Recorder** saves `.wav` recordings to **`/records`**, **RFID** saves tag dumps, and **File manager** browses primary and secondary MBR FAT16/FAT32 partitions. |
| **SPIFFS (`1.5 MB`)** | Automatic fallback when no MicroSD card is present (partition `8M with spiffs (3MB APP/1.5MB SPIFFS)`): **Paint** (`/paints/P_*.vrxp`), **Voice Recorder** (`/records/R_*.wav`), and **RFID** dumps share internal `SPIFFS` capped at **1.5 MB** (`1,572,864` bytes), fully inspectable in **File manager**. |

---

## 5. Main Menu Page 1: Utilities and Navigation

### 5.1 Calendar

Multi-system monthly calendar (`Mo–Su`) spanning years 2000–2099 with exact Julian Day Number (JDN) conversion. Navigate years and months via arrows or on-screen triangles; weekends highlight red and today's RTC date is outlined in cyan. Cycles **5 calendar systems**: **GRE** (Gregorian), **JUL** (Julian), **ISL** (Islamic Hijri), **PER** (Persian Jalali), and **HEB** (Hebrew).

### 5.2 Calc (Scientific Calculator & Base Converter)

Up to 12 significant digits, signed infinities (`∞`, `−∞`), and complex outputs, rendered with crisp `Font4` digits and geometric vector operators. Supports direct hardware keyboard entry across all **5 pages** (`tab` / `fn + tab` cycles `F → F2 → F3 → F4 → F5`), with a yellow letter hotkey badge printed on every function button on `F2–F5`:

* **`F` (Basic Arithmetic):** `0–9`, `.`, `C` (`del`), `+/-`, `%`, `+`, `−`, `×`, `÷`, `=` (`ok`).
* **`F2` (Scientific — 16 letter hotkeys):** `Q`=`n!`, `W`=`√x`, `E`=`ln`, `R`=`lg`, `A`=`e^x`, `S`=`2^x`, `D`=`10^x`, `F`=`1/x`, `Z`=`x²`, `X`=`log_y`, `C`=`x^y`, `V`=`ʸ√x`, `T`=`π`, `Y`=`e`, `G`=`|x|`, `H`=`rnd`.
* **`F3` (Trigonometry & Hyperbolic — 14 letter hotkeys, radians):** `Q`=`sin`, `W`=`cos`, `E`=`tan`, `R`=`cot`, `A`=`asin`, `S`=`acos`, `D`=`atan`, `F`=`acot`, `Z`=`sinh`, `X`=`cosh`, `C`=`tanh`, `V`=`coth`, `T`=`sech`, `Y`=`csch`.
* **`F4` (Inverse Hyperbolic — 6 letter hotkeys):** `Q`=`asinh`, `W`=`acosh`, `A`=`atanh`, `S`=`acoth`, `Z`=`asech`, `X`=`acsch`.
* **`F5` (Number Base Converter):** Signed integer & fractional conversion across **BIN** (`Q`), **OCT** (`W`), **DEC** (`R`), and **HEX** (`T`), with direct `0–9`, `A–F`, `.`, `del`, and `C`/`CLR` input, auto-syncing with `F`.

### 5.3 Clock (Real-Time Clock — 8 Watch Faces)

Displays live time and date across **8 selectable faces** (`app_clock.h`), persisted to NVS (`clk_face`). Whenever an external **M5Stack Real Time Clock (RTC) Unit (`HYM8563`, I2C `0x51` on Grove `G1/G2`)** is attached, the firmware automatically uses it as the primary clock source; otherwise it falls back seamlessly to the internal ESP32-S3 RTC:

1. **7-Segment Digital (`1/8`):** High-contrast `HH:MM:SS`, UTC offset, date, and weekday.
2. **Classic Analog (`2/8`):** 60-tick analog dial with hour/minute/second hands and date window.
3. **Matrix Digital Rain (`3/8`):** Falling green glyph columns behind a digital time HUD.
4. **Metro 2033 Nixie (`4/8`):** Armored bezel, orange Nixie tubes, stealth LED, gas-mask filter bar, and Geiger readout.
5. **GTA Vice City / Miami 86 (`5/8`):** Synthwave sunset, palms, neon grid horizon, and wanted stars.
6. **Fallout Pip-Boy 3000 Mk IV (`6/8`):** Phosphor-green CRT watch face with Vault-Boy, scanlines, and HP/AP bars.
7. **Umbrella Corporation (`7/8`):** 8-segment red/white emblem and Bio-Level 4 terminal readout.
8. **New Year (`8/8`):** Winter night scene with multi-color garland, decorated spruce trees, falling snowflakes, golden year, and midnight `HH:MM:SS` card.

*(Manual time/date editing, UTC timezone offset, and one-key **NTP** / **GPS** synchronization are located under **Settings → Clock** and automatically write back to any attached `HYM8563` RTC Unit.)*

### 5.4 GPS (M5Stack GPS/BDS Unit v1.1 — AT6668)

Active bare-metal NMEA-0183 GNSS receiver module (`app_gps.h`, zero external libraries) supporting the external **M5Stack GPS/BDS Unit v1.1 (`AT6668`)** connected to the Cardputer's side **Grove `HY2.0-4P` Port.A**:

* **Fixed UART Configuration:** **`G1 = RXD`** (`GPIO1`), **`G2 = TXD`** (`GPIO2`), **`115200 bps`**, **`8N1`**. Automatically arbitrates the Grove port with I2C units and **TV Out**.
* **4 Interactive Pages (`tab` / `fn + tab` or `◀` / `▶`):**
  1. **`1/4` Telemetry:** Fix status (`NO FIX` / `2D` / `3D`), latitude/longitude, altitude (m), speed (km/h), course (°), UTC date/time, HDOP, and active/visible satellite counts.
  2. **`2/4` Polar Skyplot:** Azimuth/elevation radar plot color-coded by constellation: **GPS (`G`, green)**, **GLONASS (`R`, cyan)**, **Galileo (`E`, amber)**, and **BeiDou/QZSS (`B`, magenta)**.
  3. **`3/4` SNR Bar Chart:** Live per-satellite signal-to-noise ratio (`dB-Hz`) with active-in-fix markers.
  4. **`4/4` AT6668 Diagnostics:** Fixed Grove UART settings (`G1=RXD, G2=TXD, 115200 8N1`), received byte/sentence counters, checksum error count, PDOP/HDOP/VDOP, and `$xxTXT` module status banner.
* **Cross-App Integration:** Valid GPS UTC timestamps synchronize the RTC in *Settings → Clock → GPS*, and valid GPS coordinates automatically feed **Weather** and **OpenStreetMap** (`LOC`).

### 5.5 IR remote control

Transmits custom hex codes (up to 8 hex digits) via the onboard **Cardputer `IR1` emitter (`GPIO44`, `22 Ω` series resistor)**. Enter hex codes directly from the hardware keyboard (`0–9`, `A–F`, `del`, `ok` to send) or the on-screen keypad. Includes **Test LED** (5 flashes of 150 ms visible on a phone camera) and settings for protocol (**NEC** 32-bit, **RC-5** 14-bit, **RC-6** Mode 0) and LEDC carrier frequency (**33, 36, or 38 kHz**).

### 5.6 Step counter (9-DoF IMU BMI270 Pedometer)

Active pedometer (`app_step_counter.h`) driven by an attached **M5Stack 9-DoF IMU Unit (`BMI270`, I2C `0x69`/`0x68`)** on Grove `G1/G2`:

* **Detection Algorithm:** Polls `BMI270` 3-axis acceleration in the background at **25 Hz** using a stationary-safe, cadence-validated filter (`280–1600 ms` step cadence, 3-step confirmation burst) to eliminate phantom desk steps.
* **Persistence:** Automatically saves step counts to NVS (`watch_cfg / step_cnt`) every 10 minutes, on screen exit, and on reset.
* **Controls & Status:** Press **`0`** / **`C`** (or click the top-right **`0`** button) to reset to zero; press **`R`** (or click the center ring) to re-probe Grove I2C. The bottom status banner displays `BMI270 Pedometer (G1/G2)`, `BMI270 Needs SparkFun Lib`, `9-DoF IMU Not Found (G1/G2)`, or `TV Out active on G1/G2`.

### 5.7 Inclinometer *(Hardware Disabled)*

Dimmed and disabled on M5Stack Cardputer because no onboard chassis `BMA423` tilt sensor is installed.

### 5.8 Earth / Satellites

Interactive 3D globe (72×64 continent bitmap, sunlight, twilight, atmospheric glow, 7 continents, 7 cities; `app_earth_sat.h`). Rotate using directional keys or virtual cursor; toggle **S** to overlay live J2-precessed orbital tracks for **Kinosputnik** (cyan dashed, 97.77°) and the **ISS** (NORAD 25544, orange dashed, 51.63°).

### 5.9 Settings

Scrollable list of **17 system items** (`app_settings.h`; **OK** saves to NVS Flash, **Cancel** discards). Inside any Settings sub-window, use the arrow keys (`▲/▼/◀/▶`) to move the virtual cursor over any toggle, slider, `+/-` control, **OK**, or **Cancel** button and press **`ok`** (`Enter`) to click the exact widget under the cursor (`del` acts as quick **Cancel** back to the Settings list):

| # | Setting | Range / Options (Default) | Description |
| --- | --- | --- | --- |
| 1 | **Wi-Fi** | `ON / OFF` (`ON`); Autoconnect `ON / OFF` (`ON`) | Master Wi-Fi power switch and 60 s background auto-reconnect. Turning Wi-Fi OFF disables all 13 online app icons. |
| 2 | **Display light intensity** | `5%–100%` (`94%`) | Active `ST7789V2` backlight PWM (`GPIO38`) with live preview. |
| 3 | **Display light time** | `0..180 s` (`30 s`) | Inactivity timeout before Light Sleep (`0 s` = `NEVER OFF`). |
| 4 | **Key / RGB feedback** | `ON / OFF` (`ON`) | Brief `WS2812` (`GPIO21`) RGB flash confirmation on key input (replaces T-Watch haptic feedback). |
| 5 | **Input sensitivity** | `30–80` (`50`); cursor step | Virtual cursor / key repeat tuning saved in NVS. |
| 6 | **Charge current** | `TP4057 HW (fixed)` | Informational on Cardputer (`TP4057` charge current is set in hardware by `R5 = 3.3 kΩ`). |
| 7 | **Power settings** | **GPS (`AT6668`) `ON / OFF`** | Enables/disables Grove `G1/G2` fixed UART polling (`115200 8N1`) for the external AT6668 GPS/BDS Unit (`LoRa` remains absent). |
| 8 | **Wake condition** | `G0 Button` / `Keyboard` | Selects active wake sources from ESP32-S3 Light Sleep. |
| 9 | **Interface language** | **11 languages** (`English`) | English, Russian, Simplified Chinese, Arabic, Persian (Farsi), Hebrew, French, German, Italian, Spanish, Polish. |
| 10 | **Interface style** | **16 themes** (`Color`) | 10 classic palettes + 6 thematic styles (**Matrix**, **Metro 2033**, **GTA Miami**, **Fallout Pip-Boy**, **Umbrella Corp.**, **New Year**). |
| 11 | **Lora frequency** | `433 / 868 / 915 / 920 MHz` | Retained in NVS for compatibility (`Lora SDR` hardware absent on Cardputer). |
| 12 | **CPU frequency** | `80 / 160 / 240 MHz` (`80 MHz`) | Live ESP32-S3FN8 CPU clock applied via `setCpuFrequencyMhz()`. |
| 13 | **Clock** | Date/time, `UTC-12..+14`, **NTP**, **GPS** | Clock editor displaying active source (`RTC: HYM8563 (G1/G2)` or `RTC: ESP32-S3 INT`) plus **NTP** / **GPS** sync (automatically writes updates to `HYM8563`). |
| 14 | **Start application** | **Main menu** or any of 70 active apps | Selects which screen launches automatically after the 1-second boot splash (`start_app`, incl. `ENV sensor`, `9-DoF sensor`, `Accel. sensor`, `Step counter`, `File manager`, `RFID`, `GPS`). |
| 15 | **Sound** | `ON / OFF` (`ON`); `0%–100%` | Global audio enable and volume slider for UI and game sound effects on `NS4168`. |
| 16 | **Menu transitions** | `ON / OFF` (`OFF`) | Smooth horizontal menu page slide toggle (`touch_swipe`). |
| 17 | **Menu design** | `Icons` / `Pip-Boy` (`Icons`) | Switches main menu between **3×2** hexagonal icons (13 pages) and Fallout **Pip-Boy** 9-tab list mode. |

---

## 6. Main Menu Page 2: Networking, RF, and Audio

### 6.1 Wi-Fi connect

Releases BLE cleanly and scans up to 32 nearby 2.4 GHz APs sorted by RSSI with encryption lock badges. Encrypted APs accept passwords directly from the **56-key hardware keyboard** (as well as the 4-page on-screen keypad). Successful joins save credentials in LIFO order to `wifi_creds`.

### 6.2 Wi-Fi list

Lists up to 64 saved networks (newest first) with **OK**, **Connect**, and **Delete** actions.

### 6.3 Wi-Fi analyzer

Monitors 2.4 GHz channel congestion across channels 1–11 every 2.5 s, weighting RSSI and adjacent-channel overlap (`±1`, `±2`). Color scale: green (`<35%`), orange (`35–69%`), red (`≥70%`).

### 6.4 Wi-Fi info

Scrollable 14-metric diagnostics for the active connection: SSID, saved password, internet reachability (TCP port 53 probe to `1.1.1.1`/`8.8.8.8`), PHY modes (`802.11 b/g/n/LR`), RSSI, gateway IP, local IP, channel/width, BSSID, OUI vendor, auth mode, WPS state, and unicast/group ciphers.

### 6.5 Wi-Fi jam detect

Promiscuous-mode channel hopper (Ch 1–11, 200 ms dwell) counting **Deauthentication** (`0x0C`) and **Disassociation** (`0x0A`) frames (`0–250 pkt/s`; `≥30 pkt/s` triggers `WI-FI JAM ALERT`). Restores Wi-Fi STA automatically on exit.

### 6.6 Hosts scan

Non-blocking `/24` LAN ARP scanner (up to 32 hosts, gateway and Cardputer pinned first) with NetBIOS (`UDP 137`), OUI vendor lookup, RTT (ms), and TCP probes on ports `80`, `443`, `22`, `53`, and `8080`.

### 6.7 Bluetooth scan

3-second active BLE 5.0 scanner (`app_bt_scan.h`, up to 32 devices sorted by RSSI) engineered specifically for **0 MB PSRAM (`ESP32-S3FN8`)** stability: before starting Bluedroid, it temporarily powers off Wi-Fi, suspends the `57.6 KB` offscreen sprite while the LCD holds *"Scanning BLE..."* in ST7789V2 GRAM, boosts CPU ≥ 160 MHz, and runs a safe synchronous scan before deinitializing BLE and restoring the canvas and Wi-Fi cleanly. Detail cards display device name, MAC, vendor (Bluetooth SIG Company ID / OUI), RSSI, TX power, address type, GAP appearance, and Service UUID.

### 6.8 Sound spectrometer

Real-time acoustic FFT spectrum analyzer and Spectroid-style waterfall driven by the onboard **SPM1423HM4H-B PDM microphone** (`GPIO43 CLK`, `GPIO46 DAT`, 16 kHz, 256-point Hann FFT, ≈18 Hz refresh). Automatically calls `releaseSharedAudioBusForMic()` on entry. Plots 112 logarithmic bands (`62.5 Hz–8000 Hz`) with Peak Hold above a 32-color Inferno/Magma waterfall.

### 6.9 Sound generator

Continuous **NS4168** I2S synthesizer (`GPIO41/43/42`, 22050 Hz, Core 0 FreeRTOS task; acquires `GPIO43` cleanly): frequency `20–12000 Hz` (`±1 / ±10 / ±100 / ±1000 Hz` steps), volume `0–100%`, 6 waveforms (`Sine`, `Square`, `Tri`, `Saw`, `White`, `Pink`), and `SOUND: ON/OFF`.

---

## 7. Main Menu Page 3: References, Telemetry, and Weather

### 7.1 ASCII table

Full 256-code table covering ASCII (`0–127`, incl. control mnemonics `NUL–US`, `SP`, `DEL`) and Windows-1251 Cyrillic (`128–255`), navigable across 32 pages of 8 rows (`DEC`, `HEX`, `CHR`).

### 7.2 Periodic table

All 118 chemical elements across 4 color-coded pages (10 categories) with property cards showing symbol, name, category, atomic number, atomic mass (u), STP density (g/cm³), melting point, and boiling point (°C).

### 7.3 Food e-additives

Offline database of 100 food additives (`E100–E967`, 20 pages of 5 rows) with color-coded hazard ratings (Safe / Low / Moderate / High) and detail cards.

### 7.4 Temp. sensor (ESP32-S3 + ENV III)

Dual-trace auto-scaled 60-sample (1 Hz) live temperature chart (`app_temp_sensor.h`):

* **Onboard Sensor (`ESP32-S3FN8`):** Red trace showing internal MCU die temperature (`temperatureRead()`).
* **External `M5Stack ENV III` (`SHT30` on Grove `G1/G2`):** Whenever ENV III is connected, a **green ambient temperature trace** is plotted alongside the red die trace, and the three bottom **`°C`**, **`K`**, and **`°F`** cards display both values simultaneously (`S3 / ENV`).
* **Keyboard Controls:** `◀`/`▶`, `ok`, `space`, or `1`/`2`/`3` (`C`/`K`/`F`) switch chart units live; **`R`** re-probes Grove I2C for an attached `ENV III`.

### 7.5 Accel. sensor (BMI270 3-Axis Accelerometer)

Active 3-axis accelerometer monitor (`app_accel_sensor.h`, units `m/s²`) powered by an attached **M5Stack 9-DoF IMU Unit (`BMI270`)** on Grove `G1/G2`:

* Plots a live 60-sample auto-scaled chart for all three axes (**X — red**, **Y — green**, **Z — cyan**, minimum `2.0 m/s²` span, 5 Hz on-screen updates) above three numeric X/Y/Z cards.
* Displays a clear status prompt (`9-DOF IMU NOT FOUND` / `BMI270 NEEDS INIT`) if the unit is disconnected or uninitialized; press **`R`** (or click the plot area) to re-probe Grove I2C.

### 7.6 Sun activity (NOAA SWPC)

Fetches live space weather over HTTPS from `services.swpc.noaa.gov` (Wi-Fi required; `User-Agent: Cardputer-FW/2.0`, automatic internal DRAM fallback on 0 MB PSRAM) across 3 views:

* **Now:** Planetary `Kp` (`1–9`), NOAA R/S/G scales, solar wind (km/s), IMF `Bt/Bz` (nT), `F10.7` flux (sfu), Kyoto `Dst` (nT), and **REFRESH**.
* **3d:** Observed/predicted 3-hour `Kp` timeline (storm line `Kp = 5`) and 3-day NOAA forecast table.
* **Dst:** 30-day 10.7 cm solar radio flux chart and 24-hour Kyoto Dst bar chart.

### 7.7 Weather

Fetches current weather, astronomy, and a 7-day forecast from **WeatherAPI** (Wi-Fi required; streaming zero-copy JSON parser sized safely for `ESP32-S3FN8` DRAM). Supports **AUTO** (live AT6668 GPS coordinates if available, else Wi-Fi IP geolocation) and **MANUAL** selection from **53 world capitals**, showing temperature, feels-like, humidity, wind, pressure, sunrise/sunset, moon phase, and a `7d` forecast view.

> **API Key Requirement:** Set your personal WeatherAPI key in `WEATHER_API_KEY` inside `VRXFILE-FW-M5-Cardputer.ino` before compiling.

### 7.8 System info

Scrollable **23-row live Cardputer telemetry viewer** (`app_system_info.h`): Device (`M5Stack Cardputer`), Firmware (`VRXFILE-FW-M5-Cardputer`), Version (`2.0.0`), RTC Time with active source (`Time (HYM8563)` or `Time (ESP32 RTC)`), Date/Timezone, Wi-Fi status & IP/RSSI, ESP32-S3 eFuse Serial, CPU model/cores/frequency, Heap RAM, PSRAM (`0 MB (ESP32-S3FN8)`), Flash size & speed (`8 MB`), Temperature (`Temp (S3 / ENV3)` when ENV III is connected, else `ESP32 Temp`), Battery (`1520 mAh`, % & USB charging state), `VBAT ADC (G10)` voltage in V/mV, Charger IC (`TP4057 + SY7088/SY8089`), Display `ST7789V2 (240x135 G33..G38)`, 56-Key Keyboard (`74HC138 G8/9/11 + 7C`), Audio (`NS4168+SPM1423 Shared G43`), IR/RGB (`IR:G44 | WS2812:G21`), MicroSD `TF-015` mount status & MB capacity, and live Grove `HY2.0-4P (G1/G2)` bus mode (`GPS UART 115K`, detected I2C units `HYM8563` / `ENV III` / `9-DoF`, `TV Out`, or idle).

### 7.9 About firmware

Displays firmware name (`VRXFILE-FW-M5-Cardputer`), version (`2.0.0`), target device (`M5Stack Cardputer`), author (`Rostislav Varzar`), and contact emails (`vrxfile@mail.ru`, `vrxfile1987@gmail.com`).

---

## 8. Main Menu Page 4: Timekeeping, Signaling, Diagnostics, and Paint

### 8.1 Alarm

Two independent alarms (**ALARM 1** and **ALARM 2**) with time editor, `ON/OFF` toggle, ringtone (`Beep` 2400 Hz or `Bell` 880 Hz via `NS4168`), and **Snooze** (`5–30 min`). Wakes the screen with a pulsing modal offering **Cancel** and **Snooze**.

### 8.2 Stopwatch

0.01 s precision (20 Hz refresh), auto-switches to `HH:MM:SS` past 1 hour, 60-second progress bar, **Start/Stop/Reset** controls, and background counting.

### 8.3 Timer

Countdown up to `23:59:59` with `Beep`/`Bell` ringtone selection and **Start/Pause/Reset** controls. Wakes the display on finish with a `TIMER FINISHED` modal.

### 8.4 Flashlight

8-color screen floodlight (`White`, `Red`, `Green`, `Blue`, `Yellow`, `Orange`, `Pink`, `Cyan`) with independent `5%–100%` brightness slider — **synchronized in real time with the onboard `WS2812` RGB LED (`GPIO21`)** scaled to the selected color and brightness. Inhibits auto-sleep while ON and restores normal brightness + turns off the RGB LED on exit.

### 8.5 SOS signal

Immediately transmits continuous ITU `... --- ...` (160 ms unit) across three synchronized channels: maximum-volume 2400 Hz dual-harmonic tone on the **`NS4168` speaker**, 100% screen strobe, and synchronized high-intensity red pulsing on the **`WS2812` RGB LED (`GPIO21`)**. Press Esc / **X** to stop.

### 8.6 Morse code

Expanded interactive table of **87 entries**: 26 English (`EN`), 33 Russian (`RU`), 10 Digits (`0-9`), and 18 Punctuation marks (`SYM`). Selecting any row plays 800 Hz CW on the `NS4168` speaker with synchronized visual element highlighting.

### 8.7 Test Cardputer (Hardware Diagnostics)

Dedicated **8-mode M5Stack Cardputer hardware diagnostics suite** (`app_test_cardputer.h`) presented as a scrollable menu:

1. **Display ST7789V2:** Cycles solid R/G/B/W/K fills, color bars, gradients, and checkerboard alignment tests on `G33..G38`.
2. **56-Key Matrix 74HC138:** Displays live switch index (`S1–S56`), active `74HC138` strobe (`Y0–Y7`), column GPIO (`G13..G7`), and resolved Normal/Shift/Fn character for every key pressed.
3. **Speaker NS4168 I2S:** Acquires `GPIO43` and plays ascending test tones & melodies on `G41/G43/G42`.
4. **Mic SPM1423 PDM:** Acquires `GPIO43` (`G43/G46`), captures 16 kHz PDM audio, and renders a live VU meter, peak hold, and 32-sample waveform.
5. **IR Emitter GPIO44:** Fires 5×150 ms 38 kHz LEDC test bursts on `IR1` (`GPIO44`), verifiable through a smartphone camera.
6. **WS2812 RGB GPIO21:** Cycles Red, Green, Blue, White, and smooth Rainbow sweeps on the onboard M5Stamp-S3 `WS2812` LED.
7. **MicroSD TF-015 SPI:** Probes the `TF-015` slot (`CS=12, MOSI=14, CLK=40, MISO=39`), reporting card type, total MB capacity, and read/mount verification.
8. **Battery ADC & Grove:** Displays live `GPIO10` ADC millivolts (`100K/100K` divider), estimated battery %, charging state, and performs a live `0x08–0x77` I2C bus scan on the **Grove `HY2.0-4P` port (`SCL=1, SDA=2`)**.

### 8.8 Paint

120×86 lossless RLE4+CRC16 canvas editor and thumbnail gallery (`app_paint.h`). Includes `CLR`, 10 brush colors (`COL`), 6 backgrounds (`BG`), 4 widths (`2px–12px`), 4 brush styles (`RND`, `SQR`, `SPR`, `DSH`), `SAVE`, and `GAL`. Move the cursor with direct arrow keys (`▲/▼/◀/▶`); when the cursor is inside the drawing area (`y = 28..199`), holding **`Fn` + arrow** draws dots and continuous strokes directly on the canvas, while **`ok`/`space`** stamps a dot or activates toolbar buttons (`tab` switches to Gallery). When a **MicroSD** card is inserted, drawings save to **`/paints`** (`SD/paints`); without an SD card, Paint falls back to internal **SPIFFS** capped at **1.5 MB** (`SPIFFS1.5M`).

### 8.9 Accel. spectrometer *(Hardware Disabled)*

Dimmed and disabled on M5Stack Cardputer because no `BMA423` accelerometer is fitted.

---

## 9. Main Menu Page 5: Bluetooth HID, Electronics, and Wi-Fi SDR

> **Bluetooth HID Radio & Security Note (9.1–9.3):** While any BLE HID app is active, Wi-Fi STA is temporarily paused to free internal DRAM and eliminate 2.4 GHz radio contention. All HID profiles use LE Secure Connections + Bonding (compatible with Windows, Android, iOS, macOS, and Linux). Exiting cleanly disconnects BLE HID and restores Wi-Fi.

### 9.1 Bluetooth keyboard (BLE HID Keyboard)

Advertises as **`Cardputer KB`** and acts as a full 104-key wireless PC keyboard. Typing directly on the **Cardputer's 56-key hardware keyboard** transmits standard USB HID usage codes straight to the paired host, while the 8 on-screen pages (`1/8–8/8`) provide sticky modifiers (**Ctrl, Shift, Alt, Win**), host Lock LED feedback (`Caps`, `NumLk`, `ScrLk`), function keys `F1–F12`, navigation cluster, and full numeric keypad (`KP0–KP9`).

### 9.2 Bluetooth mouse (BLE HID Mouse)

Advertises as **`Cardputer Mouse`**. Replaces T-Watch tilt motion with responsive **hardware keyboard cursor control** (direct arrow keys `▲/▼/◀/▶` or `W/A/S/D` nudges with smooth acceleration), plus left click (**L CLICK**), double-click (**2x L**), interactive scroll wheel (**WHL**), right click (**R CLICK**), and middle click (**M CLICK**).

### 9.3 Bluetooth presenter (BLE HID Slide Clicker)

Single-screen slide remote advertised as **`Cardputer Pres`** (BLE HID Keyboard profile) with 9 large controls (`< Left`, `Right >`, `Page Up`, `Page Down`, `F5`, `Shift + F5`, `Esc`, `B`, `.`), also triggerable directly from the Cardputer keyboard.

### 9.4 Color table (RGB / CMYK Reference)

Directory of **32 named colors** with swatches, `#RRGGBB`, `RGB`, `CMYK`, and 16-bit `RGB565` (`0xXXXX`) encodings.

### 9.5 Resistor table (IEC 60062 Decoder)

Interactive 12-color **IEC 60062** reference and live **4-band (`4B`) / 5-band (`5B`)** axial resistor calculator (`Ohm` to `GOhm` + tolerance).

### 9.6 Voltage divider (Divider Calculator)

Interactive resistive divider calculator (`Vout = Vin · R2 / (R1 + R2)`) with live mini schematic, `Vout`, transfer ratio (`%`), current `I`, and dissipated power `P` across 48 standard E-series values.

### 9.7 Note chart (Musical Frequency Reference)

Equal-temperament (`A4 = 440.00 Hz`) reference covering **9 octaves (`C0–B8`)** with note name, solfège (`Do–Si`), MIDI number, exact frequency (Hz), and toggleable 320 ms tone preview on the `NS4168` speaker.

### 9.8 PCB trace width (IPC-2221 Calculator)

Calculates minimum copper trace width per **IPC-2221** for External (`EXT`) and Internal (`INT`) layers in **mm** and **mil**, plus 10 cm trace resistance and voltage drop (`I: 0.1–30.0 A`, `ΔT`, copper `0.5–4.0 oz`).

### 9.9 Wi-Fi SDR (2.4 GHz Spectrum Analyzer)

Promiscuous-mode 2.4 GHz RF spectrum analyzer and 48-row Inferno/Magma waterfall across Wi-Fi **channels 1–13** (`2407–2477 MHz`, 52 bins) with Peak Hold, `M / D / C` frame counters, **SCAN / LOCK**, **CH− / CH+**, **PK RST**, and optional `NS4168` audio demodulation (**AUD**).

---

## 10. Main Menu Page 6: RF Sensing, SoftAP, Space Imagery, Decoders, and Physics

### 10.1 Wi-Fi CSI (Motion Detector)

Real-time Channel State Information (CSI) motion detector across 52 802.11n LLTF subcarriers with AGC-invariant normalization, **Promiscuous** (fast default) and **STA** modes, live subcarrier profile, scrolling motion history, and **Set Baseline** calibration.

### 10.2 Wi-Fi AP (Wireless Access Point)

Turns the M5Stack Cardputer into a standalone 2.4 GHz Wi-Fi SoftAP (`192.168.4.1`, channels 1–13) with customizable SSID and WPA2 password (editable from the 56-key hardware keyboard and saved to `watch_cfg`), connected station counter (`STA: N`), active-client sleep guard, and automatic Wi-Fi STA restoration on exit.

### 10.3 NASA EPIC photo (DSCOVR Earth Imagery)

Downloads and renders near-real-time full-disc Earth satellite photographs from `https://epic.gsfc.nasa.gov/api/...` (`User-Agent: Cardputer-FW/2.0`, automatic DRAM allocation when 0 MB PSRAM is present). Supports **AUTO** (Wi-Fi IP) or **MANUAL** (53 world capitals) longitude matching and **natural**, **aerosol**, or **cloud** layers.

### 10.4 GPS SDR *(Hardware Disabled)*

Dimmed and disabled on M5Stack Cardputer (`MIA-M10Q` GNSS receiver absent).

### 10.5 Lora SDR *(Hardware Disabled)*

Dimmed and disabled on M5Stack Cardputer (`SX1262` Sub-GHz transceiver absent).

### 10.6 DTMF table (ITU-T Q.23 Tone Reference)

Interactive 16-code (`0–9, A–D, *, #`) ITU-T Q.23 frequency table (`697–941 Hz` × `1209–1633 Hz`) with live dual-sine synthesis on the `NS4168` speaker.

### 10.7 DTMF decoder (Microphone Goertzel Decoder)

Real-time 8-frequency Goertzel DTMF decoder capturing 16 kHz audio from the **`SPM1423HM4H-B` PDM microphone** (with automatic `GPIO43` bus arbitration), SNR/twist noise rejection, live detected symbol, measured frequency pair, scrolling transcript, and **CLR**.

### 10.8 Morze decoder (Microphone Morse Decoder)

Real-time adaptive acoustic CW/Morse decoder driven by the **`SPM1423HM4H-B` PDM microphone** with adaptive noise floor, WPM speed tracking, **`EN / RU`** bilingual table toggle, and **CLR**.

### 10.9 Standard Model (Elementary Particles Reference)

Interactive 2-page reference covering all **17 elementary particles** (6 Quarks, 6 Leptons, 4 Gauge Bosons, Higgs Boson) with property cards (Mass, Charge, Spin, Forces, Discovery) and a Forces & Fermion/Boson summary page.

---

## 11. Main Menu Page 7: Classic Board, Arcade, and Fallout 76 Games

All nine games on Page 7 use unified non-blocking scheduling, `NS4168` sound effects honoring *Settings → Sound*, direct hardware keyboard controls (arrows/`WASD`, `Space`/`ok` action, `Esc` exit), top-right **RST**, and a **Game Over** modal:

### 11.1 Chess

Full-rules 8×8 chess engine (`app_chess.h`) with check/checkmate/stalemate, 50-move/material draw, castling, en passant, queen promotion, 2-ply AI or **2P** pass-and-play, legal-move highlighting, and sound effects.

### 11.2 Checkers

Classic 8×8 draughts (`app_checkers.h`) with mandatory jumps, automatic multi-jump chains, king crowning, **AI / 2P** modes, and sound effects.

### 11.3 Pac-Man

15×15 maze (`app_pacman.h`) with pellets, 4 Power Pellets, 4 colored ghosts, horizontal warp tunnel, 3 lives, and progressive level speedups.

### 11.4 Arkanoid

Brick-breaker arcade (`app_arkanoid.h`) with 5×9 colored brick wall, angled paddle deflection physics, 3 lives, and multi-level progression.

### 11.5 Flappy Bird

Night-sky side-scroller (`app_flappy_bird.h`) with hovering `READY` start, narrowing green pipes, accelerating scroll speed, session `BEST`, and Bronze/Silver/Gold medals.

### 11.6 Space Invaders

Retro shooter (`app_space_invaders.h`) with 4×7 alien formation, Mystery UFO (`+100`), 3 destructible shields, and wave-clear bonuses.

### 11.7 Tetris

Classic 10×20 puzzle (`app_tetris.h`) with 7 tetrominoes, wall-kick rotation, ghost landing preview, `NEXT` piece window, and 15 speed levels.

### 11.8 Wastelad

Fallout 76 Pip-Boy holotape RPG (`app_wastelad.h`): explore a 13×7 phosphor-green wasteland, collect caps & stimpaks, and fight turn-based encounters (`ATK`, `HEAL`, `RUN`) with XP leveling.

### 11.9 Atomic Command

Fallout 76 Pip-Boy missile defense arcade (`app_atomic_command.h`): defend 4 iconic landmarks from ICBMs, splitting MIRVs, and bombers using chain-reaction interceptor blasts.

---

## 12. Main Menu Page 8: Fallout 76 Holotape Games, OpenStreetMap, TV Out, Voice Recorder, RFID, and File Manager

| Grid Position (Pip-Boy Tab 8 / 3×2 Pages 11–12) | Application | Summary |
| --- | --- | --- |
| Slots 1–3 | Zeta Invaders / Grognak & the Ruby Ruins / Automatron | Fallout 76 Pip-Boy holotape arcade & dungeon RPG minigames |
| Slots 4–6 | Nuka Tapper / OpenStreetMap / **TV Out** | 4-lane Pip-Boy arcade, live OSM tile map, Grove `G1/G2` composite CVBS video out |
| Slots 7–9 | **Voice Recorder** / **RFID** / **File manager** | 16 kHz IMA ADPCM dictaphone, `WS1850S` RFID reader/writer, SPIFFS + SD FAT file manager |

### 12.1 Zeta Invaders

Fallout 76 Pip-Boy retro alien shooter (`app_zeta_invaders.h`): 4×7 Zetan formation, UFO flyovers, and destructible bunkers across escalating waves.

### 12.2 Grognak & the Ruby Ruins

Fallout 76 Pip-Boy fantasy dungeon RPG (`app_grognak.h`): 13×7 dungeon exploration with treasure chests, potions, turn-based monster/boss combat, and HP/MP/XP progression.

### 12.3 Automatron

Fallout 4/76 Pip-Boy Robotron-style arena survival shooter (`app_automatron.h`): survive waves of Protectrons, Eyebots, and Assaultrons with directional movement and rapid laser fire.

### 12.4 Nuka Tapper

Fallout 76 Pip-Boy 4-lane bartender arcade (`app_nuka_tapper.h`): serve chilled Nuka-Cola across 4 counters, catch returning empty mugs, and collect bottle-cap tips.

### 12.5 OpenStreetMap

Live raster map viewer (`app_openstreetmap.h`, *requires Wi-Fi enabled*):

* **OSM Tile Usage Policy Compliance:** Downloads PNG map tiles from `https://tile.openstreetmap.org/{z}/{x}/{y}.png` using the mandatory custom HTTP `User-Agent` (`VRXFILE-FW-M5-Cardputer/2.0 (M5Stack Cardputer; contact: vrxfile@mail.ru)`), enforces `120 ms` request pacing, respects `Cache-Control` / `ETag` (`If-None-Match`) revalidation, and maintains an LRU tile cache (automatically sized for available memory).
* **Controls:** Pan (`<`, `^`, `v`, `>`), Zoom (`-` / `+`, levels `2–18`, default `15`), Auto-Refresh (`OFF`, `15s`, `30s`, `60s`, `5m`), and **LOC** (re-center on live AT6668 GPS fix if available, otherwise Wi-Fi IP / saved city coordinates).

### 12.6 TV Out (Composite Video PAL / NTSC / SECAM on Grove `G1/G2`)

Live composite video (CVBS) mirroring (`app_tv_out.h`) over the Cardputer's side **Grove `HY2.0-4P` Port.A pins `G1` (`GPIO1`)** and **`G2` (`GPIO2`)**:

* **USB-C Untouched & Volatile (RAM-Only):** Because TV Out uses side Grove **`G1`/`G2`**, USB-C Serial (`GPIO19`/`GPIO20`) and USB-C charging remain completely active and **never** interrupt or lock out TV Out. TV Out state is strictly RAM-only (never saved to Flash), so rebooting always starts with TV Out **OFF**. The top status bar reflects state live: green **`TV`** when active, gray crossed-out **`TV`** (red slash) when OFF.
* **Pin Swap (`G1 ⇔ G2`) & Video Standard:** Live software pin swap and **PAL 50Hz** / **NTSC 60Hz** / **SECAM 50Hz** selection.
* **2-Bit Resistor DAC (`Grove G1/G2/GND -> R+ESD -> RCA`):** **`G1` (`GPIO1`)** via **`1 kΩ`** (Sync/LSB) + **`G2` (`GPIO2`)** via **`470 Ω`** (Luma/MSB) summed into the Yellow RCA center pin (`75 Ω` load) with common `GND` and ESD TVS protection.

### 12.7 Voice Recorder (IMA ADPCM Dictaphone)

Built-in digital voice recorder (`app_voice_recorder.h`) utilizing both the **`SPM1423HM4H-B` PDM microphone** (`GPIO43/46`) and **`NS4168` speaker amplifier** (`GPIO41/43/42`) with automatic shared `GPIO43` bus arbitration:

* **Audio Format:** 16 kHz, Mono, **Microsoft IMA ADPCM (`0x0011`)** wrapped in standard RIFF/WAVE containers (60-byte header, 256-byte blocks, 505 samples/block, `~8.1 KB/s`).
* **Storage:** When a **MicroSD** card is inserted, recordings are saved inside **`/records`** (`SD/records`); when no SD card is present, Voice Recorder automatically uses internal **SPIFFS** capped at **1.5 MB** (`SPIFFS 1.5M`, partition `8M with spiffs (3MB APP/1.5MB SPIFFS)`), with up to 48 recordings and an 8 KB internal DRAM ring buffer on `ESP32-S3FN8`.
* **Controls:** **REC / STOP** records with live VU level and elapsed timer (inhibiting auto-sleep while recording); select any saved recording from the list to **PLAY / STOP** over the `NS4168` speaker or **DEL** to erase it.

### 12.8 RFID (M5Stack RFID 2 Unit — WS1850S)

Bare-metal ISO14443A tag reader, writer, and block dumper (`app_rfid.h`, zero external libraries) for the external **M5Stack RFID 2 Unit (`WS1850S`, I2C `0x28` @ 100 kHz)** plugged into the side **Grove `HY2.0-4P` Port.A (`SCL = G1`, `SDA = G2`)**. Automatically arbitrates the Grove port with GPS and TV Out, across **3 pages** (`tab` / `fn + tab`):

* **`1/3` READ:** Detects 4-byte & 7-byte UIDs (`ATQA`, `SAK`), identifies **MIFARE Classic 1K/4K** and **MIFARE Ultralight / NTAG21x**, and reads 16-byte user data blocks in HEX + ASCII. Controls: `▲`/`▼` selects target safe block, `ok`/`space`/`R` reads immediately, `A` toggles auto-scan, `K` cycles 4 Key A presets (`FF..FF`, `A0..A5`, `D3..F7`, `00..00`), `C` copies read payload to the Write buffer.
* **`2/3` WRITE (QWERTY):** Type up to 16 ASCII characters (`TXT`) or 32 hex digits (`HEX`; switch mode with `◀`/`▶`) directly on the 56-key keyboard, choose safe block with `▲`/`▼`, and press **`ok`** to write with automatic **read-back verification**. Enforces strict **Block 0 & Sector Trailer write protection** so tags cannot be accidentally bricked.
* **`3/3` DUMP + SAVE:** Dumps 8 safe user data blocks (`1, 2, 4, 5, 6, 8, 9, 10`) on `ok`/`D`, scrolls with `▲`/`▼`, and saves text dumps to MicroSD or SPIFFS (`S`).

### 12.9 File Manager

Built-in storage explorer (`app_file_manager.h`) with direct keyboard navigation, an **Open-With** dialog, plain-text and HEX viewers, and direct target-app launching:

* **Screen 1 — Drive Selector:** Lists internal **`SPIFFS (Flash)`** plus all detected **MBR FAT16 / FAT32 / exFAT partitions on MicroSD** (primary partition via Arduino `SD`, plus secondary MBR FAT16/FAT32 partitions via raw sector `SD.readRAW()` BPB parsing), showing filesystem type and capacity. Select with `▲`/`▼` and press **`ok`** to browse (`R` rescans drives).
* **Screen 2 — Directory & File List:** Displays folders (sorted first) and files with human-readable sizes (Paint and Voice Recorder files get color-coded icons). Press **`▲`/`▼`** to move selection, **`ok`** to enter a folder or open the **Open-With** dialog on a file, and **`del`** to return to the parent directory (or back to Drive Selector from `/`).
* **Open-With Dialog (`Open file with:`):**
  * For **`.raw`** and **`.vrxp`** drawings (**Paint**): choose between **1. Text viewer**, **2. Paint** (loads both `VRXP` lossless drawings and raw 5,160-byte 4-bit `.raw` canvas dumps directly into the editor), and **3. HEX viewer**.
  * For **`.wav`** recordings (**Voice recorder**): choose between **1. Text viewer**, **2. Voice recorder** (opens and plays valid 16 kHz IMA ADPCM `.wav` files from `SPIFFS` or primary SD FAT, even outside `/records`), and **3. HEX viewer**.
  * For **all other files**: choose between **1. Text viewer** and **2. HEX viewer**.
  * Controls inside dialog: **`▲`/`▼`** + **`ok`**, direct hotkeys **`1`–`3`**, or cursor click; press **`del`** to dismiss back to the file list.
* **Plain-Text File Viewer:** Displays up to 8 KB / 320 wrapped lines (36 chars/line) cleanly in dynamically allocated DRAM. Scroll line-by-line with **`▲`/`▼`**, page-by-page (10 lines) with **`◀`/`▶`**, return to the file list with **`del`**, or exit directly to Main Menu with **`esc`**.
* **HEX + ASCII Viewer:** Displays a 5-digit hex offset, 8 hex bytes per row (two 4-byte groups with dimmed `00` bytes), and an 8-character ASCII column on the right. Uses a sliding 8 KB DRAM window on `SPIFFS` and primary SD FAT so large files can be inspected end-to-end. Controls: **`▲`/`▼`** (row / 8 bytes), **`◀`/`▶`** (page / 80 bytes), **`Shift + ◀`/`▶`** (512-byte fast jump), **`del`** to return to the file list, or **`esc`** to exit to Main Menu.

---

## 13. Main Menu Page 9: Grove External Sensors and RTC

Page 9 (Tab 9 `SENS` in Pip-Boy / Page 13 in 3×2 Icons mode) hosts external M5Stack I2C sensor applications connected to the side **Grove `HY2.0-4P` Port.A (`G1 = SCL`, `G2 = SDA`, 100 kHz)**. Because `ENV III` (`0x44`/`0x70`), `9-DoF IMU` (`0x69`/`0x14`), `HYM8563 RTC` (`0x51`), and `RFID 2` (`0x28`) use distinct 7-bit I2C addresses, multiple I2C units can operate simultaneously on the same bus via a Grove Hub.

### 13.1 ENV sensor (M5Stack ENV III Unit — SHT30 + QMP6988)

Self-contained bare-metal environmental monitor (`app_env_sensor.h`, zero external libraries) for the **M5Stack ENV III Unit**:

* **Sensors:** **`SHT30`** digital temperature/humidity sensor (I2C `0x44`, high-repeatability single-shot measurement verified with **CRC-8 `0x31/0xFF`**) and **`QMP6988`** barometric pressure sensor (I2C `0x70` / fallback `0x56`, `Chip ID 0x5C`, 25-byte factory OTP compensation).
* **Interface:** Auto-scaled 60-sample (1 Hz) plot above three interactive metric cards (**TEMP**, **HUM**, **PRES**). Live `SHT30` temperature is also shared automatically with **Temp. sensor** (green ambient trace) and **System info**.
* **Controls:** `◀`/`▶` or `1`/`2`/`3` select Temperature, Humidity, or Pressure plot; `ok`/`space`/`U` (or top-right unit badge) cycle display units (**`°C / hPa`** → **`°C / mmHg`** → **`°F / hPa`**); **`R`** forces a Grove I2C re-probe; `esc` returns to Main Menu.

### 13.2 9-DoF sensor (M5Stack 9-DoF IMU Unit — BMI270 + BMM350)

9-axis inertial and magnetometer telemetry suite (`app_9dof_sensor.h`) for the **M5Stack 9-DoF IMU Unit (`SKU: U229`)**, styled identically to **Accel. sensor**:

* **Sensors:**
  * **`BMI270` (6-axis Accelerometer + Gyroscope):** I2C `0x69` (fallback `0x68`), `Chip ID 0x24`. Automatically uses `SparkFun BMI270 Arduino Library` (when installed via Arduino Library Manager, detected via `#if __has_include`) to upload Bosch's 8 KB cold-boot configuration blob, and also supports direct bare-metal I2C reads whenever `INTERNAL_STATUS == 0x01`. Also feeds **Accel. sensor** and the background 25 Hz **Step counter**.
  * **`BMM350` (3-axis TMR Magnetometer):** I2C `0x14` (fallback `0x15`), `Chip ID 0x33`. 100% bare-metal Wire I2C driver (zero external libraries): handles soft reset + magnetic reset, Normal Mode configuration, mandatory 2-dummy-byte read skipping, and 24-bit signed X/Y/Z scaling to microtesla (`µT`).
* **Interface & Controls:** 60-sample 3-axis chart (**X — red**, **Y — green**, **Z — cyan**), 3 numeric X/Y/Z cards below, and top-right **`ACC` (`m/s²`) / `GYR` (`deg/s`) / `MAG` (`µT`)** mode badge. Switch modes with `tab`/`fn + tab`, `◀`/`▶`, `ok`/`space`, or direct keys **`1`/`A`** (ACC), **`2`/`G`** (GYR), **`3`/`M`** (MAG); press **`R`** to re-probe Grove I2C.

### 13.3 External Real Time Clock (M5Stack RTC Unit — HYM8563)

The core sketch includes a built-in bare-metal BCD I2C driver for the **`HYM8563`** real-time clock IC (I2C `0x51` @ 100 kHz on Grove `G1 = SCL`, `G2 = SDA`, zero external libraries):

* **Auto-Detection & Sync:** On boot and when waking from ESP32-S3 Light Sleep, the firmware probes `0x51`. When `HYM8563` responds with its backup-voltage-low flag (`VL`) clear, date and time are loaded immediately into the ESP32-S3 system clock (if `VL = 1`, the chip is seeded once from current system time so it begins ticking accurately).
* **Automatic Write-Back:** Any manual time edit or **NTP** / **GPS** sync performed in *Settings → Clock* writes the updated timestamp straight to `HYM8563`.
* **UI Indicators:** *Settings → Clock* shows `RTC: HYM8563 (G1/G2)` (instead of `RTC: ESP32-S3 INT`), and *System info* shows `Time (HYM8563)` alongside the Grove I2C device status.

---

## 14. Troubleshooting

| Symptom / Indicator | Likely Cause | Recommended Action |
| --- | --- | --- |
| Blank display / backlight stays OFF or PSRAM boot crash | Arduino IDE `PSRAM` left enabled (conflicts with LCD `GPIO33..37`) | Set **Board = `ESP32S3 Dev Module`** (or `M5Cardputer`), **Flash Size = `8MB (64Mb)`**, **PSRAM = `Disabled`**, **Partition Scheme = `8M with spiffs (3MB APP/1.5MB SPIFFS)`**, and reflash. |
| Main menu shows 6 icons instead of 9 | Icons mode uses a **3×2** layout across **13 pages** for `240×135` FIT legibility (top-left shows `1/13..13/13`) | Use `1–6`, direct arrows (`▲/▼/◀/▶`), or `tab` / `fn + tab` to navigate all 13 pages (or switch to Pip-Boy 9-tab layout in *Settings → Menu design*). |
| Speaker stops when opening Mic app (or vice versa) | `NS4168` `LRCLK` and `SPM1423` `CLK` share **`GPIO43`** | Normal hardware arbitration — the firmware automatically switches `GPIO43` ownership between TX and RX. |
| `GPS` shows no data / I2C sensors not found / `TV Out` conflicts | **GPS (`AT6668`)**, **I2C units (`RFID`, `ENV III`, `HYM8563`, `9-DoF IMU`)**, and **TV Out** share the side **Grove `HY2.0-4P` (`G1/G2`)** port | Do not mix UART-GPS or TV Out with I2C units at the same time; I2C units (`0x28`, `0x44/0x70`, `0x51`, `0x69/0x14`) can share the bus via a Grove Hub. For GPS, confirm *Settings → Power settings → GPS = ON* (`115200 8N1`). Verify I2C addresses in *Test Cardputer → 8. Battery ADC & Grove*. |
| *9-DoF sensor*, *Accel. sensor*, or *Step counter* shows `BMI270 NEEDS INIT` / `BMI270 Needs SparkFun Lib` | `BMI270` was detected (`0x69`/`0x68`) but requires Bosch's 8 KB config upload after a cold power-up | Install **`SparkFun BMI270 Arduino Library`** via Arduino IDE Library Manager and recompile — the firmware auto-detects it and initializes `BMI270` automatically (`BMM350` magnetometer works without it). |
| `Inclinometer`, `Accel. spectrometer`, `GPS SDR`, or `Lora SDR` icon is dimmed | Those T-Watch-only onboard sensors are absent on M5Stack Cardputer | Expected behavior; those 4 T-Watch-only slots are locked to prevent hardware errors (`Step counter` and `Accel. sensor` are active via the external 9-DoF IMU Unit). |
| Clock resets after full power loss | ESP32-S3 internal RTC is not coin-cell backed | Plug an **M5Stack RTC Unit (`HYM8563`)** into Grove `G1/G2` for battery-backed timekeeping, or sync via *Settings → Clock → NTP* / *GPS* / manual edit. |
| Wi-Fi apps, *Weather*, *NASA EPIC*, *Sun activity*, or *OpenStreetMap* are dimmed | Master Wi-Fi switch is OFF in *Settings → Wi-Fi* | Enable **Wi-Fi** in *Settings → Wi-Fi*, verify `INTERNET` in *Wi-Fi info*, and set your personal `WEATHER_API_KEY` for *Weather*. |
| Screen freezes briefly on *"Scanning BLE..."* during *Bluetooth scan* | Normal 0 MB PSRAM DRAM-saving scan on `ESP32-S3FN8` | The firmware temporarily suspends Wi-Fi and the `57.6 KB` offscreen canvas for 3 seconds to prevent OOM reboots, then restores everything automatically. |
| Host won't reconnect to *BLE HID* after reflashing | Stale bonding keys cached on host OS | Remove ("Forget") `Cardputer KB` / `Cardputer Mouse` / `Cardputer Pres` in host Bluetooth settings and pair again. |
| MicroSD shows `No card` in *System info* / *File manager* | Card not seated or formatted NTFS | Format the MicroSD card as **FAT32** (or FAT16), reinsert firmly into the `TF-015` slot, and verify via *Test Cardputer → 7. MicroSD TF-015 SPI*. |
| Display is asleep and doesn't wake immediately | Device entered ESP32-S3 Light Sleep | Press the side **`G0`** button (`GPIO0`) to wake immediately. |
