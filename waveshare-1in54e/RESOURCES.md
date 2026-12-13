# Waveshare 1.54inch e-Paper (E) / Module (E): offline resources

Panel: E Ink Spectra 6, 240x240, 6 colours, SPI. SKU 35201 (raw) / 35486 (module with driver board).
Collected 2026-11-29.

## Official pages (the (E) product, not the B/W wiki page)
- Overview: https://docs.waveshare.com/1.54inch_e-Paper_E
- ESP32 / ESP32-S3: https://docs.waveshare.com/1.54inch_e-Paper_E/ESP32
- Arduino: https://docs.waveshare.com/1.54inch_e-Paper_E/Arduino
- Raspberry Pi: https://docs.waveshare.com/1.54inch_e-Paper_E/Raspberry-Pi
- Jetson Nano: https://docs.waveshare.com/1.54inch_e-Paper_E/Jetson_Nano
- STM32: https://docs.waveshare.com/1.54inch_e-Paper_E/STM32
- Resources: https://docs.waveshare.com/1.54inch_e-Paper_E/Resources-And-Documents

## Included in this folder
- `repo/`: snapshot of https://github.com/waveshareteam/1.54inch_e-Paper_E
  (commit c47e06c, 2026-09-24). `example/` has ESP32, ESP32-S3, Arduino_R4,
  RaspberryPi_JetsonNano (C + Python) and STM32-F103ZET6 projects.
  `hardware/schematics/` has the module schematic PDF.

- `1.54inch_e-Paper_(E).pdf`: datasheet / user manual (18 pages, rev 1.0, 2026/07/20).
- `Image2Lcd.7z`: bitmap conversion tool (archive header checks pass; not extracted).

## NOT included
- Zimo221.7z (Chinese font tool, not needed for photos): https://files.waveshare.com/wiki/common/Zimo221.7z

## ESP32 example pin map (Waveshare's, NOT the XIAO ESP32-C6)
DIN IO14, CLK IO13, CS IO15, DC IO27, RST IO26, BUSY IO25, PWR IO33.
Change in `repo/example/ESP32/DEV_Config.h` for the XIAO C6. Project wiring (XIAO pin → C6 GPIO): DIN D10 → 18, CLK D8 → 19, CS D1 → 1, DC D2 → 2, RST D3 → 21, BUSY D4 → 22, PWR D5 → 23. VCC on 3V3 only. Full table: `_shared/prototype-plan.md`.
