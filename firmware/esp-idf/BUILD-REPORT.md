# ESP-IDF keychain firmware: build report

Built 2026-12-06 from `specs/firmware-SPEC.md` **v0.5**, ESP-IDF build (C1), in `firmware/esp-idf/` (C21).
`firmware/CONTRACT.md` and `firmware/contract_test.py` were already on disk (written 2026-11-29) and are used **unchanged**.

## Numbers and assumptions not in the Givens (§7 step 4)

| # | What | Value / choice | Why |
|---|---|---|---|
| 1 | Display-test frame order | boot: six bands → BOOT: factory frame → BOOT: `out/face.bin` → BOOT: bands again, and so on | US-2 names the first two presses; cycling keeps the test going |
| 2 | Band layout | 6 horizontal bands, 40 rows each, top to bottom in G11 order (black, white, yellow, red, blue, green) | US-1; logged per band |
| 3 | SSID suffix source | last 2 bytes of the **base** MAC (the "MAC" esptool prints when flashing) | C13 says "the chip's MAC"; base MAC is the one you can read off the flash log |
| 4 | Sleep → PWR low pause | 2000 ms, from the demo sketch `ESP32.ino:79` | demo; the `200` therefore comes ~2 s after TurnOn ends |
| 5 | `CLEAR_BEFORE_IMAGE=WHITE` | two full C9 cycles (white, then image) with the demo's 1000 ms pause (`ESP32.ino:73`) between | C9 says *every* refresh is a full power cycle |
| 6 | DNS answer TTL | 300 s | ESP-IDF captive_portal example |
| 7 | Sockets | `LWIP_MAX_SOCKETS=16` (example), httpd `max_open_sockets=10`, LRU purge on | 16 − 3 httpd internal − 1 DNS − 2 spare |
| 8 | Page encoding | always `Content-Encoding: gzip`, no identity fallback | C14; every phone browser accepts gzip |
| 9 | Extra detection URL | `/library/test/success.html` (older iOS / macOS), added to the C20 list | same answer as `/hotspot-detect.html` |
| 10 | Plan A answers | detection URLs and any unknown path → `303 See Other`, `Location: http://192.168.4.1/`, with a text body | captive_portal example (iOS needs content, not just a redirect) |
| 11 | Plan B unknown path | `404 not_found`, as the mock | mock `mock_server.py:140` |
| 12 | G4 watchdog scope | also guards display-test refreshes; counts from the upload handler's entry or the BOOT press | G4 says "an upload **or refresh**" |
| 13 | Watchdog reason across restart | kept in RTC no-init RAM and logged again at the next boot | C10 "each watchdog restart, with its reason" |
| 14 | Task priorities | refresh task 2, httpd 5, DNS 5 | C8 / AC-9: the network preempts the frame write |
| 15 | FreeRTOS tick | 1000 Hz; every demo delay waits ≥ its ms (+1 tick) | the demo's 10/20 ms delays are not rounded |
| 16 | BOOT button | GPIO9, polled every 10 ms, 50 ms debounce, one action per press | US-2 |
| 17 | Partition table | single app, 1.5 MB (`PARTITION_TABLE_SINGLE_APP_LARGE`) | no OTA (NG-4) |
| 18 | Pin states at boot | PWR low, RST low, CS high, DC high | the demo powers up at init; C9 needs the module off between refreshes |
| 19 | Console | USB Serial/JTAG primary console, monitor at 115200 | C10. On a USB charger with no host, the log output is discarded |

**[suggested] methods replaced:** the C18 example's DNS server is kept in spirit but rewritten in `main/dns_server.c`. The example appends answers after the whole request, which puts an EDNS OPT record where the answer should be, and it answers AAAA questions with an empty slot while still counting it. Everything else in C18, and C24, is followed as suggested.

## Files

| Path | What |
|---|---|
| `firmware/esp-idf/CMakeLists.txt` | project (`keychain`, version `0.5-idf.1`) |
| `firmware/esp-idf/sdkconfig.defaults` | ESP32-C6, 4 MB flash, USB Serial/JTAG console, 1 kHz tick, sockets |
| `firmware/esp-idf/build.py` | build / flash / AC-1 matrix / AC-3 check; loads the EIM ESP-IDF environment itself |
| `firmware/esp-idf/tools/embed_assets.py` | build-time embedding: gzip of `web/index.html` (C14), factory frame from the demo's `ImageData.cpp` (G19), `out/face.bin`; all size-checked |
| `firmware/esp-idf/main/CMakeLists.txt` | sources and embedded assets per mode |
| `firmware/esp-idf/main/Kconfig.projbuild` | mode (C11), captive plan (C16), `CLEAR_BEFORE_IMAGE` (C23), AC-11 debug hang |
| `firmware/esp-idf/main/config.h` | the one config block: pins, SPI clock, givens, network (C5) |
| `firmware/esp-idf/main/dev_config.c/.h` | port of the demo's `DEV_Config` onto IDF GPIO + hardware SPI |
| `firmware/esp-idf/main/epd_1in54e.c/.h` | port of the demo's `EPD_1in54e.cpp`, G13 one-for-one (AC-14) |
| `firmware/esp-idf/main/refresh.c/.h` | refresh task (C8), C9 power cycle, C23 clear, G3 bookkeeping (C15), G4 watchdog |
| `firmware/esp-idf/main/portal.c/.h` | soft-AP (C13), DHCP option 114, page, `POST /upload` held with async requests (C12), detection URLs (C16/C20) |
| `firmware/esp-idf/main/dns_server.c/.h` | captive DNS |
| `firmware/esp-idf/main/display_test.c/.h` | bands, BOOT stepping, G3 refusal (US-1, US-2) |
| `firmware/esp-idf/main/main.c` | antenna (C6), boot log (C10, US-10), mode dispatch |

`build/` is disposable (C21).

## Flashing

From the project root, any terminal (PowerShell is fine; `build.py` loads ESP-IDF itself). Plug the XIAO in by USB-C and find its port: Device Manager → Ports → "USB Serial Device (COMx)". The command builds the variant, flashes it and opens the 115200 monitor; leave the monitor with `Ctrl+]`.

| Build | Command |
|---|---|
| Display test (US-1, US-2) | `python firmware/esp-idf/build.py flash -p COMx --mode display` |
| System, plan A, clear off (**the default**) | `python firmware/esp-idf/build.py flash -p COMx` |
| System, plan B | `python firmware/esp-idf/build.py flash -p COMx --plan b` |
| System, clear to white (AC-15) | `python firmware/esp-idf/build.py flash -p COMx --clear white` |
| Plan B + white | `python firmware/esp-idf/build.py flash -p COMx --plan b --clear white` |
| AC-11 watchdog test | `python firmware/esp-idf/build.py flash -p COMx --hang` (never ship this) |

The options combine freely. Captive plan and clear option are ignored in display-test mode, which starts no WiFi.

If the port does not appear or flashing fails: hold **BOOT**, tap **RESET**, release BOOT, then run the command again.
Already in an ESP-IDF terminal you can also use `idf.py -B firmware/esp-idf/build/<variant> -p COMx flash monitor` after a `build.py` build of that variant.

## Wiring checklist

- [ ] DIN → D10 (GPIO18) · CLK → D8 (GPIO19) · CS → D1 (GPIO1) · DC → D2 (GPIO2) · RST → D3 (GPIO21) · BUSY → D4 (GPIO22) · **PWR → D5 (GPIO23)** (G5; PWR pin is A6, confirm it)
- [ ] Module **VCC → XIAO 3V3**, never 5V (G16: VCC sets the level shifter's host side, so 5 V would put 5 V on BUSY) · GND → GND
- [ ] Module **BS switch on "4-line"** (G6)
- [ ] PWR wired: the module's R12 pull-up may not be fitted, so PWR must be driven (G15)
- [ ] Nothing else on GPIO3, GPIO9, GPIO12/13, GPIO14, GPIO15 (G10)
- [ ] Antenna: built-in ceramic is selected in firmware (GPIO3 = 0, GPIO14 = 0); no U.FL antenna needed

## Toolchain and library versions

| Item | Version |
|---|---|
| ESP-IDF | **v6.1.1** (EIM install, `C:\esp\v6.1.1\esp-idf`) |
| Compiler | riscv32-esp-elf-gcc 15.2.0 (crosstool-NG esp-15.2.0_20251204), with ccache |
| CMake | 4.0.3 (ESP-IDF tools) |
| Python | ESP-IDF venv 3.13 for the build; system Python 3.10.11 for `build.py` and `contract_test.py` |
| Third-party libraries | none (C3): only ESP-IDF's own `esp_http_server`, `esp_wifi`, `esp_netif`, `lwip`, `esp_driver_spi`, `esp_driver_gpio`, `nvs_flash`, `esp_timer` |

## AC-14: driver vs demo, one for one

Demo = `waveshare-1in54e/repo/example/ESP32/EPD_1in54e.cpp` (and `ESP32.ino`, `DEV_Config.cpp` where named). Port = `firmware/esp-idf/main/epd_1in54e.c` unless named.

| G13 step | Demo line | Port line | Same? |
|---|---|---|---|
| Command: DC low, CS low, byte, CS high | `:9-12` | `:16-19` | yes |
| Data: DC high, CS low, byte, CS high | `:17-20` | `:24-27` | yes |
| BUSY wait: while BUSY low, wait 10 ms | `:34-35` `while(!DEV_Digital_Read(BUSY)) DEV_Delay_ms(10)` | `:37-38` | yes (G14 LOW = busy) |
| BUSY wait: 20 ms settle | `:38` | `:42` | yes |
| Init/Reset: RST low, 20 ms | `:44-45` | `:51-52` | yes |
| Init/Reset: RST high, 20 ms | `:46-47` | `:53-54` | yes |
| Init/Reset: wait BUSY, 10 ms | `:48-49` | `:55-56` | yes |
| Init: wait BUSY | `:72` | `:83` | yes |
| Init: cmd `0xE9`, data `0x01` | `:74-75` | `:85-86` | yes |
| Frame write: cmd `0x10` | `:100` (Display) / `:84` (Clear) | `:101` (WriteFrame) / `:92` (WriteFill) | yes |
| Frame write: 28,800 data bytes in order | `:103` `Image[i + j*Width]`, j < 240, i < 120 | `:103` `image[i]`, i < 28,800 | yes, same order |
| Clear data byte | `:87` `(color<<4)\|color` | `:91,94` | yes |
| TurnOn: cmd `0x04` → wait BUSY → 10 ms | `:54-56` | `:63-65` | yes |
| TurnOn: cmd `0x12`, data `0x00` → 10 ms → wait BUSY | `:58-61` | `:67-70` | yes |
| TurnOn: cmd `0x02`, data `0x00` → wait BUSY → 20 ms | `:63-66` | `:72-75` | yes |
| Sleep: cmd `0x07`, data `0xA5` | `:112-113` | `:109-110` | yes |
| Sleep → power off pause | `ESP32.ino:79` 2000 ms | `refresh.c:123` `DEMO_SLEEP_TO_POWEROFF_MS` | yes |
| Power off: PWR low, RST low | `DEV_Config.cpp:125-126` | `dev_config.c:79-80` | yes |
| Power on: PWR high | `DEV_Config.cpp:46` | `dev_config.c:71` | yes (per refresh, C9) |
| Clear → next Init pause | `ESP32.ino:73` 1000 ms | `refresh.c:146` `DEMO_CLEAR_TO_IMAGE_MS` | yes |

The only changes are around the bytes, never in them: the demo's `Display()` and `Clear()` are split into frame write + `TurnOnDisplay()` so each C9 step can be logged, and each BUSY wait logs its duration and level. Bit-banged SPI is replaced by hardware SPI, mode 0, MSB first, 10 MHz (G6, G17, C24), with CS still toggled per byte by hand as in the demo.

## Acceptance criteria

| AC | Result | Evidence |
|---|---|---|
| AC-1 | **pass** | `python firmware/esp-idf/build.py matrix`: all 8 variants (2 modes × 2 plans × 2 clear options) built with `idf.py build`, 0 errors, 0 warnings from project code (0 warnings in total). App size: display test 259,200 B = **16.9 %**, system 1,016,848–1,018,512 B = **66.2–66.3 %** of the 1,536,000 B app partition. The AC-11 `--hang` variant also builds: 0 / 0, 65.9 %. Per-variant logs in `build/<variant>/build.log`, summary in `build/matrix-report.json` |
| AC-2 | **pass** | `python firmware/contract_test.py http://127.0.0.1:8800 --min-hold 2` against `python web-test/mock_server.py --delay 3`: 11 checks, 0 failed, 10.6 s (page, 3 × bad_size, upload 200 after 3.0 s, too_soon 1, force 200, busy ×3, held 200) |
| AC-3 | **pass** | `build.py` reads `_binary_index_html_gz_start/_end` back out of each system-mode `keychain.elf`, gunzips it and compares: 13,130 B gzip → 37,875 B, byte-identical to `web/index.html`, in all 4 system variants. Display variants: embedded factory frame == demo `Image6color` and embedded face == `out/face.bin` |
| AC-4 | **pass** | `firmware/CONTRACT.md` (from the first build, unchanged) lists every status, body, query and timing, each with its mock/page line. This build implements exactly those: `portal.c` `upload_post` follows its "Order of checks" |
| AC-14 | **pass** | table above: every command byte, data byte and delay of G13 matches the demo one for one |
| AC-5 | needs-device | display test step 1; the log prints each band's name, every BUSY wait and the TurnOn total checked against 27 s ± 30 % |
| AC-6 | needs-device | BOOT presses; refusals log the seconds remaining |
| AC-7 | needs-device | boot log shows `antenna: GPIO3=0 … GPIO14=0` and the SSID |
| AC-8 | needs-device | `python firmware/contract_test.py http://192.168.4.1` while joined to the keychain |
| AC-9 | needs-device | DNS / `GET /` timing during a held upload |
| AC-10 | needs-device | iPhone and Android × plan A and B |
| AC-11 | needs-device | flash `--hang`; expect a restart about 300 s after Send, and the reason logged before and after the restart |
| AC-12 | needs-device | `contract_test.py --frame out/<name>.bin` for each frame |
| AC-13 | needs-device | from the AC-5 log: each `turnon` BUSY wait should start at level 0 (busy) and end at level 1 |
| AC-15 | needs-device | flash `--clear white`; expect two TurnOn cycles in the log, then report Send → done against 60 s. The expected time is about 2 × (27 s + 2 s demo pause) + 1 s ≈ 60 s, so it may land right on the budget |
