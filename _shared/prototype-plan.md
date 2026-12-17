# E-Ink Photo Keychain — Prototype Plan

_Last updated: 2026-12-12 (phase 5 only)_

## Locked decisions
| Area | Decision | Why |
|---|---|---|
| Panel | Waveshare 1.54" e-Paper Module (E), Spectra 6, 240×240, 4 bpp | Only 1.54" option that renders photos acceptably. Full refresh 27 s, <40 mW. Datasheet: operating 0–50 °C (quality guaranteed 0–35 °C), storage −25–50 °C |
| Power | **No battery.** Powered only via USB-C during an update (charger / power bank / USB-C phone) | E-paper holds the image with zero power; a coin cell can't supply ESP32 radio peaks; removes sleep firmware and LiPo safety concerns |
| MCU | **Seeed XIAO ESP32-C6** (v1, the board stocked and kept on hand, decided 2026-11-28). v2 custom-PCB module: not decided | Earlier pick was the C3 (cheapest). Switched so one board covers bench stock; costs about $0.30 more. Built-in ceramic antenna avoids routing a flex antenna in the v1 case. The upload page does not depend on the MCU |
| Upload UX | ESP32 SoftAP + web page; crop/dither/pack in the browser, send a raw 28,800-byte buffer | No app, works on iOS + Android; no JPEG decoding on the MCU |
| Form reference | Kodak Slidetag (shape only) | — |

## Bench wiring (XIAO ESP32-C6 ↔ module)
| Module | XIAO pin | C6 GPIO | Note |
|---|---|---|---|
| VCC | 3V3 | — | **3.3 V only, never 5 V** (see below) |
| GND | GND | — | |
| DIN | D10 | 18 | SPI MOSI |
| CLK | D8 | 19 | SPI SCK |
| CS | D1 | 1 | |
| DC | D2 | 2 | |
| RST | D3 | 21 | |
| BUSY | D4 | 22 | |
| PWR | D5 | 23 | Enables the module's 3.3 V regulator; high = on. Firmware powers the module off between refreshes |

The D-pin wiring is the same as the earlier C3 plan, but the GPIO numbers are different. Firmware and demo pin defines use the GPIO column.
Board-reserved C6 GPIOs (not on the D pins): GPIO9 = BOOT, GPIO15 = user LED, GPIO12/13 = USB Serial/JTAG, GPIO3/14 = antenna RF switch (GPIO14 low = built-in ceramic antenna, the default; high = U.FL). MISO (D9) isn't needed.

**Why 3.3 V only:** the module's TXB0108 level shifter runs its host side at VCC, so VCC = 5 V would put 5 V on BUSY into the C6 (module schematic, `waveshare-1in54e/repo/hardware/schematics/`).
**PWR must be driven:** the 9-pin header is VCC, GND, DIN, CLK, CS, DC, RST, BUSY, PWR, and the always-on pull-up resistor (R12) may not be fitted.
**Before first power-up:** set the module's BS switch to 4-line SPI.

## Interim bench: Raspberry Pi 4 (used 2026-12-01 while the XIAO ships)
Waveshare's Pi pin map, Raspberry Pi OS Trixie (32-bit), SPI enabled, Waveshare's C demo at commit c47e06c built with `lgpio`.

| Module | Pi physical pin | BCM |
|---|---|---|
| VCC | 17 (3.3 V) | — |
| GND | 20 | — |
| DIN | 19 | GPIO10 (MOSI) |
| CLK | 23 | GPIO11 (SCLK) |
| CS | 24 | GPIO8 (CE0) |
| DC | 22 | GPIO25 |
| RST | 11 | GPIO17 |
| BUSY | 18 | GPIO24 |
| PWR | 12 | GPIO18 |

Results:
- Demo: 4 refreshes in 125 s, all colours, factory image and drawing correct, PWR low at exit. BUSY is LOW = busy (the datasheet note is wrong for this module).
- `showbin` (a ~30-line loader on the demo driver, in the demo's `c` folder) displays any 28,800-byte `.bin`; `--clear` shows white. `out/face.bin` matched `out/face.png`, confirming the page's colour codes and packing.
- Palette: RAW photos of a six-patch frame show yellow and red match the published palette; blue and green differ (candidate values in page spec G5, Appendix A). Being judged on the panel with `bench/palette/palette_ab.py` (RAWs in `bench/palette/RAW/`).

## Open risks / tests
1. **iOS captive-portal popup (CNA)** is a restricted browser. Test whether `<input type=file accept="image/*">` + upload works in it. Fallback: answer Apple's hotspot check with "Success" (no popup) + printed QR card (WiFi QR + URL).
2. **Static image for months.** Waveshare says refresh ≥ once per 24 h and store showing white. Bench test: leave a photo for 2–4 weeks, then refresh and check for ghosting. Mitigation: the firmware's `CLEAR_BEFORE_IMAGE=WHITE` build option (+27 s per upload). The datasheet also recommends occasional full-black and full-white screens.
3. **Unplugging mid-refresh.** The web page shows a "don't unplug" state while the refresh runs; firmware puts the panel to sleep right after refresh.
4. **No GxEPD2 support seen** for the 1.54" Spectra 6 → resolved: the firmware ports the Waveshare demo driver (`waveshare-1in54e/`). Its colour codes match the page. BUSY polarity → resolved 2026-12-01 on the Pi bench: the demo is right (LOW = busy); firmware AC-13 re-checks on the XIAO.
5. **Heat:** the datasheet's storage limit is 50 °C (the web page says 60 °C); a car dashboard in the sun goes well past that.
6. **Palette accuracy.** Blue and green on this panel look lighter and greyer than the published 7.3" values. Black and white are not yet measured (glare from the background swamped the dark patch); reshoot with the panel filling the frame and printer paper at the edge.

## Phases
1. Bench bring-up: Waveshare (E) ESP32 demo on the XIAO with the wiring above; measure refresh time/current. **Panel half done early on the Pi 4 bench (2026-12-01)**: driver, colour codes, packing, BUSY polarity and refresh time confirmed. Still to do on the XIAO: the ESP32 port, refresh current.
2. Browser tool: crop + Spectra 6 dither + 4 bpp pack. Spec ready: `specs/upload-page-SPEC.md` (v0.7); built 2026-11-28.
3. Firmware: `specs/firmware-SPEC.md` (v0.5): display-test and system modes, ESP-IDF and Arduino builds, upload contract per the page spec, 300 s watchdog. Test on iPhone + Android.
4. Ghosting soak test (runs in background for weeks).
5. Case v1 (printed). **Started 2026-12-12** as the assembly and enclosure: [specs/module-assembly-SPEC.md](../specs/module-assembly-SPEC.md), stage folder `assembly/`. It holds the whole display module and the XIAO, not the raw panel this line first named (changed 2026-12-06, module CAD spec Q15). Whether it counts as case v1 is that spec's Q24.
6. Custom PCB: FPC connector + panel boost circuit + ESP32 module (C6 or C3, not decided) + USB-C → case v2. **Started 2026-12-15**; draft build spec: [specs/custom-pcb-SPEC.md](../specs/custom-pcb-SPEC.md), stage folder `pcb/`.
