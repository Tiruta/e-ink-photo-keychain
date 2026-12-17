# Bench session 2026-12-14: XIAO ESP32-C6 first flash (ESP-IDF, display test)

Status: partial

Firmware spec v0.5. Panel results are as Tirta reported them in the project thread on 2026-12-14 (about 09:00 WIB). Serial log: [display-test.log](2026-12-14-xiao-c6-first-flash/display-test.log) (two runs, saved from Tirta's paste).

## Setup
- Board: Seeed XIAO ESP32-C6 (ESP32-C6FH4 rev v0.2, base MAC a0:f2:62:78:62:e8). Module: Waveshare 1.54" e-Paper Module (E), Spectra 6, BS switch on 4-line.
- Wiring per `../_shared/prototype-plan.md`: VCC→3V3, DIN→D10/GPIO18, CLK→D8/GPIO19, CS→D1/GPIO1, DC→D2/GPIO2, RST→D3/GPIO21, BUSY→D4/GPIO22, PWR→D5/GPIO23. Before soldering, this map was checked against both firmware builds and matched. Boot log confirms the same pins.
- Toolchain: ESP-IDF v6.1.1 (EIM install), esptool v5.7.0, port COM3.
- Image: `python firmware/esp-idf/build.py flash -p COM3 --mode display` (variant `display-planA-off`, app 0.5-idf.1).

## Results

| AC | Verdict | Evidence |
|---|---|---|
| AC-5 bands | pass | Tirta: six bands in the logged order (black, white, yellow, red, blue, green, top to bottom), colours correct. Log: TurnOn BUSY total 28048 ms and 28015 ms (two runs), in the G2 ±30 % window 18.9 to 35.1 s; then Sleep (0x07/0xA5), 2 s later "PWR low issued (GPIO23 reads 0)". |
| AC-6 BOOT stepping | partial | G3 refusal: log shows BOOT refused at 81 s and 124 s with the seconds remaining. Step 2 factory frame: refreshed (TurnOn 28037 ms, PWR low after), Tirta reports it correct. Step 3 `out/face.bin`: not in the log yet, so it is still open (Tirta to judge it against `out/face.png`). |
| AC-13 BUSY polarity | pass | Every TurnOn step (0x04, 0x12, 0x02) starts with BUSY level 0 and ends at 1; the 0x12 wait is ~27.8 s. Total near G2. LOW = busy confirmed on the XIAO. |
| PWR off / VCC back-feed (not an AC) | pending | No multimeter on hand. "GPIO23 reads 0" only shows the pin state, not module VCC. With PWR low, measure module VCC: the ESP-IDF build keeps CS and DC HIGH while PWR is low (found in the 2026-12-14 code check), so check for back-feed through the IO pins. |
| AC-7 to AC-12, AC-15 | not run | Next session: system mode and phone upload. |

Note: in both runs the monitor opening reset the chip (`rst:0x15 USB_UART_HPSYS`) about 0.1 to 0.2 s after the app had started, during panel Init, before any TurnOn. The refresh that followed completed normally. Expected on the C6's USB-Serial/JTAG; no effect on the panel seen.

## Next
1. Press BOOT once more (after 180 s) for `out/face.bin`, judge it against `out/face.png`, and save that log part. Closes AC-6.
2. Measure VCC with PWR low.
3. Flash system mode (`python firmware/esp-idf/build.py flash -p COMx`), then run AC-7 and AC-10 with a phone.
