# Spec: Keychain Firmware (XIAO ESP32-C6, ESP-IDF and Arduino builds)

Spec version: 0.6 (2026-12-14) · Level: **Full** · Deliverable: **code** · Status: **Ready for a v1 build**

> Process note (Spec-Driven Prototyping): this spec is the only artifact we keep. Fix problems by editing this
> spec, then rebuild from scratch in a fresh session. Do not patch the output.

### Changelog
- **0.6 (2026-12-14):** XIAO bench, ESP-IDF system mode: an Android phone sees the network but reports "connection failure", and the log shows no join. C13 now pins the SoftAP radio settings instead of leaving them at zero; C10 adds probe-request and join/leave logging so the next failure can be diagnosed. Rebuild ESP-IDF now; Arduino stays on its v0.5 build until rebuilt (Tirta, 2026-12-14).
- **0.5 (2026-12-05):** Folder restructure (ICM overlay, no code moved). Paths only, no behaviour change: `waveshare-demo/` is now `_archive/waveshare-demo/` (C7), and `docs/prototype-plan.md` is now `_shared/prototype-plan.md` (G5, Appendix A). Older Changelog entries keep the paths of their time. Routing for builder sessions: `AGENTS.md` and `firmware/CONTEXT.md`.
- **0.4 (2026-12-01):** Panel bring-up on a Raspberry Pi 4 (the XIAO had not arrived), running Waveshare's Raspberry Pi C demo at commit c47e06c, plus a small loader built on the demo's driver to show `.bin` frames.
  - G14 **resolved**: the demo polarity (LOW = busy) is correct for this module. A run of 4 full refreshes took 125 s; with the datasheet polarity every wait would return at once.
  - G11 and G12 **confirmed on hardware**: all six colours correct, and `out/face.bin` displayed upright, matching `out/face.png`.
  - G13 and G15 run correctly on the module: Init/TurnOn/Sleep sequence works, and the demo's power-off ("close 5V") leaves PWR low.
  - AC-5, AC-6 and AC-13 still run on the XIAO build; the Pi results say what they should find.
- **0.3 (2026-11-29):** Q8 answered: no black-then-white clear option (C23 stays `OFF`/`WHITE`), and NG-9 is confirmed.
- **0.2 (2026-11-29):** Waveshare demo, datasheet and schematic reviewed from `waveshare-1in54e/` (Q5). Changes:
  - C7 now points to the local demo snapshot. Panel facts added as G11 to G19: colour codes, packing, command sequence, BUSY polarity conflict, PWR pin, 3.3 V-only supply, SPI settings, datasheet temperatures, factory image.
  - PWR wired to D5 / GPIO23 (G5, A6), and the module is powered off between refreshes (C9).
  - Display test gains the factory-image step (US-2), and AC-13 checks BUSY polarity.
  - Clear-to-white is now a build option, C23 / US-11 (Q6); NG-8 updated.
  - AC-5 and AC-9 thresholds confirmed (Q7).
  - A1 confirmed. Stop conditions in §7 updated.
- **0.1 (2026-11-29):** Initial draft from the 2026-11-29 planning chat, `docs/prototype-plan.md` and `specs/upload-page-SPEC.md` v0.4.

---

## 1. Problem Statement

The panel (Waveshare 1.54" e-Paper Module (E), Spectra 6) and the board (Seeed XIAO ESP32-C6) arrive together, and Tirta wants firmware ready to flash that day, both to test the display alone and to run the whole keychain. The upload page and a mock of the keychain already exist (`web/index.html`, `web-test/mock_server.py`), and Waveshare's demo code for this panel is in the project folder, but no firmware exists yet. We are producing **firmware for the keychain in two modes (display test and full system), implemented twice: once with ESP-IDF and once with Arduino**.

**Decision:** These builds let Tirta choose which framework to keep developing in, once both pass the device checks. The choice flips on his judgement of which code base is easier to follow (Q2). The display test also confirms on real hardware that the page's colour codes and packing match the panel (G11, G12).

## 2. Constraints

**Language & libraries**
- C1. Two independent implementations, each built in its own session (Q2):
  - **ESP-IDF:** C, latest stable ESP-IDF release at build time.
  - **Arduino:** C++, latest stable `arduino-esp32` core at build time, built with `arduino-cli`.

  Each records the exact toolchain version it used.
- C2. Each implementation is self-contained in its own folder (C21) and shares no source with the other. The only shared file is the contract test (US-9), which the first build creates.
- C3. Third-party libraries: none beyond what the framework ships, except that the Arduino build may use `ESP32Async/ESPAsyncWebServer` and `AsyncTCP`. It needs them because C8 requires a server that keeps answering while a response is held. The builder records the library versions.

**Hardware**
- C4. Target is the Seeed XIAO ESP32-C6 (G7), wired to the Waveshare module as in G5, with the module's VCC on the XIAO's 3V3 pin (G16).
- C5. Every pin is a named constant in one config block per implementation, so the wiring can change without code changes.
- C6. At boot the firmware selects the built-in ceramic antenna explicitly: GPIO3 low, GPIO14 low (G8).
- C7. The panel driver is ported from Waveshare's demo for this exact panel: `waveshare-1in54e/repo/example/ESP32/` (`EPD_1in54e.cpp`, `EPD_1in54e.h`, `DEV_Config.*`; snapshot of `waveshareteam/1.54inch_e-Paper_E` at commit c47e06c, Apache-2.0). The datasheet `waveshare-1in54e/1.54inch_e-Paper_(E).pdf` and the module schematic in `waveshare-1in54e/repo/hardware/schematics/` are reference. The builder:
  - uses the command sequence in G13 exactly and does not invent panel commands
  - does not use `_archive/waveshare-demo/`, Waveshare's general e-Paper library, which has no driver for the 1.54" (E)
  - does not port `GUI_Paint` or the fonts; the frames come ready-made from the page

**Behaviour: both modes**
- C8. The panel refresh runs on its own task or thread. While a refresh runs, the DNS and HTTP servers keep answering every other request.
- C9. Every refresh follows this power cycle:
  1. PWR high
  2. Init (G13)
  3. frame write
  4. TurnOn (G13)
  5. Sleep (G13)
  6. PWR low

  The module is unpowered between refreshes, as in the demo's `DEV_Module_Exit()` and Waveshare's precaution to power off when not refreshing.
- C10. Logs go to USB Serial/JTAG at 115200 baud and cover:
  - boot: framework, version, mode, captive plan, clear option, pins
  - each request: method, path, status
  - each refresh: start, each BUSY wait with its duration in ms and the BUSY level seen, sleep and power-off issued
  - each watchdog restart, with its reason
  - system mode: every probe request the AP receives (sender MAC, RSSI), and every station join and leave with its reason code

**Behaviour: display-test mode** (US-1, US-2)
- C11. The mode is chosen at build time: a Kconfig option for ESP-IDF, a `#define` at the top of the sketch for Arduino. Values are `DISPLAY_TEST` and `SYSTEM`. No WiFi starts in `DISPLAY_TEST`.

**Behaviour: system mode** (US-3 to US-8)
- C12. Upload contract: exactly the one in page spec A6/A7, as implemented by `web-test/mock_server.py` and expected by `web/index.html`. Status codes, plain-text bodies (`bad_size`, `too_soon <s>`, `busy`), the `force=1` query and timings must match the mock, so the page cannot tell the keychain from the mock. The mock's `/__mock` control endpoints are not part of the contract. If the page spec, the page and the mock disagree, the builder stops and reports (§7).
- C13. Open network, no password (Q3). The network name is a configurable prefix plus the last 4 hex digits of the chip's MAC address (A2). Radio settings are explicit, in the one config block (C5): channel 1, beacon interval 100 TU, protocol 802.11b/g/n only (no 802.11ax/HE), 20 MHz bandwidth, PMF off.
- C14. The page is served from flash as a gzipped copy of `web/index.html`, embedded at build time by a script in the implementation's own folder. Rebuilding picks up the current `web/index.html`; nothing is copied by hand.
- C15. The G3 minimum interval is enforced only within one power session (Q4). It is measured from the end of the last completed upload. After a cold boot the firmware has no record of the last refresh, so the first upload never gets `409`.
- C16. Captive-portal behaviour is a build-time switch with two plans (plan risk 1, page spec A5):
  - **Plan A** (popup): DNS answers every name with the keychain's IP, the DHCP server advertises the captive-portal URL, and the phones' detection URLs return the page or a redirect to it with body content.
  - **Plan B** (no popup): the detection URLs return their "online" answers, so no popup appears and the user opens the page in the browser by its URL.

  The default is Plan A (A3).
- C23. Clear-before-image is a build-time option, `CLEAR_BEFORE_IMAGE` = `OFF` (default) or `WHITE` (Q6). With `WHITE`, each upload in system mode runs a full white refresh (the demo's `Clear(WHITE)` sequence) and then the image refresh, both within the same held response. The page receives `200` only after the image refresh. With `WHITE` an upload takes about 2 × G2. The option is not exposed on the page (NG-1).

**Givens**

| ID | Quantity | Value | Unit | Source | Status |
|---|---|---|---|---|---|
| G1 | Frame size | 28,800 | byte | Page spec G4; demo `EPD_1IN54E_FRAME_BYTES` | stated |
| G2 | Full refresh time | 27 | s | Waveshare (E) docs | stated; Pi bench: 4 refreshes in 125 s including demo pauses, consistent |
| G3 | Minimum interval between refreshes | 180 | s | Waveshare (E) precautions; per power session only (Q4) | stated |
| G4 | Watchdog: full restart if an upload or refresh has not completed | 300 | s | Author, 2026-11-27 (page spec G9) | stated |
| G5 | Pins, as module → XIAO pin (C6 GPIO) | DIN → D10 (GPIO18) · CLK → D8 (GPIO19) · CS → D1 (GPIO1) · DC → D2 (GPIO2) · RST → D3 (GPIO21) · BUSY → D4 (GPIO22) · PWR → D5 (GPIO23) · VCC → 3V3 · GND → GND | — | `_shared/prototype-plan.md`; PWR pin added 2026-11-29 (A6) | stated; PWR proposed |
| G6 | SPI | 4-wire (module BS switch on "4-line"), mode 0 (CPOL = 0, CPHA = 0), MSB first | — | Datasheet note 5-5; schematic BS jumper; demo bit-bang `DEV_SPI_WriteByte`; STM32 demo `spi.c` | stated; 4-line hardware SPI works on the Pi bench |
| G7 | Board | Seeed XIAO ESP32-C6, 4 MB flash | — | Seeed XIAO comparison (2026-01-14) | stated |
| G8 | Antenna RF switch | GPIO3 low enables switch control; GPIO14 low = built-in ceramic antenna, high = U.FL | — | Seeed XIAO ESP32-C6 wiki | stated |
| G9 | Module supply voltage (VCC pin) | 3.3 or 5 per Waveshare; **3.3 only on this build** (G16) | V | Waveshare (E) docs; schematic | stated |
| G10 | Board-reserved GPIOs (not to be used for anything else) | GPIO9 BOOT button · GPIO15 user LED · GPIO12/13 USB Serial/JTAG · GPIO3/14 RF switch | — | XIAO C6 pin references | stated |
| G11 | Colour index codes | black 0x0 · white 0x1 · yellow 0x2 · red 0x3 · blue 0x5 · green 0x6 | 4-bit | `EPD_1in54e.h`, `EPD_1IN54E_*` defines. Matches the page's config table | **confirmed on hardware** 2026-12-01 (Pi 4 bench) |
| G12 | Pixel packing | Row-major from the top-left pixel, 120 bytes per row, 240 rows. Even-x (first) pixel of each pair in the high nibble | — | `GUI_Paint.cpp` `Paint_SetPixel` (scale 6) and `EPD_1IN54E_Display` byte order. Matches the page's `firstPixelHigh` | **confirmed on hardware** 2026-12-01 (`out/face.bin` on the Pi 4 bench) |
| G13 | Panel command sequence | **Init:** RST low 20 ms → RST high 20 ms → wait BUSY → 10 ms → wait BUSY → cmd `0xE9`, data `0x01`. **Frame write:** cmd `0x10`, then G1 data bytes. **TurnOn:** cmd `0x04` → wait BUSY → 10 ms → cmd `0x12`, data `0x00` → 10 ms → wait BUSY → cmd `0x02`, data `0x00` → wait BUSY → 20 ms. **Sleep:** cmd `0x07`, data `0xA5`; Init is needed before the next refresh. Commands are sent with DC low, data with DC high, CS low per byte | — | `EPD_1in54e.cpp` (ESP32 demo; identical in the Raspberry Pi C demo) | stated; the Pi C demo's copy runs correctly on this module |
| G14 | BUSY polarity | **LOW = busy, HIGH = idle**, polled every 10 ms then 20 ms settle (demo). Datasheet note 5-4 says the opposite (High = busy) and is wrong for this module | — | `EPD_1IN54E_ReadBusyH`; Pi 4 bench 2026-12-01 | **resolved**: demo polarity confirmed on the module (Pi bench); AC-13 re-checks on the XIAO |
| G15 | PWR pin | 9-pin header: VCC, GND, DIN, CLK, CS, DC, RST, BUSY, PWR. PWR drives the enable of the module's 3.3 V regulator (ME6217C33). High = on (demo `GPIO_Config`), low = module off (demo `DEV_Module_Exit`: "0 power consumption"). The always-on pull-up resistor R12 may not be fitted, so PWR must be driven | — | Module schematic; `DEV_Config.cpp` | stated; Pi bench drove PWR on GPIO18 and powered the module off after each run |
| G16 | VCC must be 3.3 V | The module's TXB0108 level shifter runs its host side at VCC, so VCC = 5 V would put 5 V logic on BUSY into the C6 | — | Module schematic (U2 TXB0108, U3 ME6217C33) | stated (schematic reading) |
| G17 | SPI clock known to work | 10 MHz (Raspberry Pi demo, hardware SPI); 1.125 MHz (STM32 demo); bit-banged (ESP32 demo) | Hz | Demo `DEV_Config.c`, `spi.c` | stated; Pi demo's hardware SPI worked unchanged on the bench |
| G18 | Panel temperatures | Operating 0–50 °C; display quality guaranteed 0–35 °C; storage −25–50 °C; "refresh the display every 24 hours"; store showing white | °C | Datasheet §6.1, notes 6-1 and 6-4 | stated |
| G19 | Factory test frame | `Image6color`, G1 bytes, already packed per G11/G12 | byte | `waveshare-1in54e/repo/example/ESP32/ImageData.cpp` (Apache-2.0) | stated; displayed correctly on the Pi bench |

**Method**
- C17. [mandated: C7] Port the G13 sequence from the demo, not a general-purpose e-paper library. GxEPD2 support for this panel was not found (plan risk 4).
- C18. [suggested] ESP-IDF: start from the official `protocols/http_server/captive_portal` example, which already does DNS, the DHCP captive-portal URL and iOS-compatible redirects. Hold the upload response with the server's asynchronous-request support.
- C19. [suggested] Arduino: `DNSServer` plus `ESPAsyncWebServer`, with the refresh on its own FreeRTOS task.
- C20. [suggested] Phone detection URLs to handle at minimum: `/hotspot-detect.html` (Apple), `/generate_204` and `/gen_204` (Android), `/connecttest.txt` and `/ncsi.txt` (Windows), `/success.txt` and `/canonical.html` (Firefox). The builder may add more if it says why.
- C24. [suggested] Hardware SPI per G6 at 10 MHz (G17), with the clock as a config constant. If frames show corruption, drop to 1 MHz before anything else.

**Repository layout**
- C21. Project root: `C:\Users\imtir\Documents\Personal Projects\E-Ink Photo Keychain\`. There is no git repository; if git is added later, `build/` folders are ignored.
  - `specs/firmware-SPEC.md`: this spec
  - `firmware/esp-idf/`: the ESP-IDF project (its own `build/` is disposable)
  - `firmware/arduino/keychain/`: the Arduino sketch folder
  - `firmware/contract_test.py`: the shared contract test (US-9)
  - `firmware/CONTRACT.md`: the contract as read from the page and the mock, written by the first build
  - **Read-only inputs:** `web/index.html`, `web-test/mock_server.py`, `out/*.bin`, `out/*.png`, everything in `waveshare-1in54e/`

**Rejected approaches (do not retry)**
- C22. Coin-cell or battery power with deep sleep: rejected 2026-11-27. A CR2032's internal resistance cannot supply ESP32 radio peaks.

## 3. User Stories

- **US-1** [must] As Tirta, in display-test mode I see six bands, one per Spectra 6 colour, in G11 order. The log names each band, so I can confirm every code on the real panel.
- **US-2** [must] As Tirta, in display-test mode each BOOT press shows the next embedded frame: first Waveshare's factory frame (G19), which checks the driver alone, then `out/face.bin`, which checks the page's packing end to end. A press within G3 of the last refresh is refused, and the log shows the seconds remaining.
- **US-3** [must] As a recipient, when I plug the keychain into USB-C power, an open WiFi network named per C13 appears and I can join it without a password.
- **US-4** [must] As a recipient, after joining I reach the upload page: through the sign-in popup in Plan A, or by opening its address in Plan B.
- **US-5** [must] As a recipient, when I send a photo the keychain shows it and the page receives "done" only after the refresh has finished (C12).
- **US-6** [must] As a recipient, a second upload within G3 in the same power session makes the page ask me first; confirming refreshes anyway (C12, C15).
- **US-7** [must] As a recipient, if the keychain hangs, it restarts itself within G4 of the upload starting, matching what the page tells me.
- **US-8** [must] As Tirta, a single build-time switch picks Plan A or Plan B (C16), so I can test the iPhone popup both ways.
- **US-9** [must] As Tirta, I run one script, `firmware/contract_test.py`, against the mock or a real keychain by passing its base URL, and it checks the whole upload contract.
- **US-10** [should] As Tirta, the boot log tells me the framework, version, mode, captive plan, clear option and pins, so I know which image is on the board.
- **US-11** [must] As Tirta, I can build the firmware with clear-to-white on or off (C23), to compare image quality without forcing the slower path (Q6).

## 4. Acceptance Criteria

**Tuning and acceptance data**
- No tuning. Acceptance inputs: `web/index.html`, `web-test/mock_server.py`, the `out/*.bin` / `out/*.png` pairs and the G19 factory frame, as they exist at build time. They are never regenerated to make a check pass.

**Automated (no hardware)**
- **AC-1** (C1, C11, C16, C23) Every combination compiles: both modes × both captive plans × both clear options. ESP-IDF builds with `idf.py build`, Arduino with `arduino-cli compile` for the XIAO ESP32-C6 board (A4). 0 errors, and 0 warnings from project code (framework warnings excluded). The app image fits its partition, and the builder reports the percentage used.
- **AC-2** (US-9, C12) `contract_test.py` passes against `mock_server.py`. It covers:
  - `200` after the held response
  - `400 bad_size`
  - `409 too_soon <s>` inside G3, then the `force=1` resend
  - `503 busy` during a running refresh

  This proves the test encodes what the page expects. Timing may be scaled down for the mock only.
- **AC-3** (C14) A build check decompresses the embedded page and compares it with `web/index.html`: byte-identical.
- **AC-4** (C12) `firmware/CONTRACT.md` lists every status code, body format, query parameter and timing that the firmware implements, each with the line in the mock or page it came from.
- **AC-14** (C7, G13) The driver's command bytes, data bytes and delays match G13 one-for-one. The builder shows this as a side-by-side table: demo line → port line.

**On the device** (all "needs-device"; run by Tirta when parts arrive)
- **AC-5** (US-1, C7, C9) Display test, step 1: six bands appear and Tirta confirms each band's colour against its logged name. The log shows:
  - a TurnOn BUSY total within ±30 % of G2 (author-confirmed threshold, Q7)
  - sleep, then PWR low, after the refresh
- **AC-6** (US-2, C15, G19) Display test, steps 2 and 3:
  - BOOT pressed before G3 has passed → no refresh, and the log shows the seconds remaining.
  - After G3: the factory frame appears as Waveshare intends.
  - After another G3: `out/face.bin` appears, and Tirta judges it against `out/face.png`.

  Swapped or wrong colours on either frame fail, and the report must say which values (G11, G12 or the page config) are wrong.
- **AC-7** (US-3, US-10, C6, C13) System mode: a phone sees the open network named per C13 and joins without a password. The boot log shows the antenna pins set per G8.
- **AC-8** (US-5, US-6, C12) `contract_test.py` against the real keychain passes the same cases as AC-2, at real timing.
- **AC-9** (C8) While an upload is held during a refresh, a laptop on the network gets DNS answers within 1 s and `GET /` within 2 s (author-confirmed thresholds, Q7).
- **AC-10** (US-4, US-8, C16) iPhone and Android, each plan:
  - Plan A: the sign-in popup appears and the page loads.
  - Plan B: no popup appears, and the page loads in the browser from its address.

  Record pass/fail per phone; the result answers page spec A5.
- **AC-11** (US-7, G4) A debug build flag makes the refresh never finish. The keychain restarts 300 s ± 10 s after the upload started, and the log shows the reason.
- **AC-12** (US-5) Review gate (judgement): every `out/*.bin` sent through `contract_test.py` shows on the panel as a recognisable match for its `out/*.png`.
- **AC-13** (G14, C10) BUSY polarity: the logs from AC-5 show BUSY going low when each TurnOn step starts and returning high when it ends, with a TurnOn total near G2. If BUSY never goes low, or every wait returns immediately, the polarity in the port is wrong and the test fails. (The module itself was confirmed LOW = busy on the Pi bench, G14.)
- **AC-15** (US-11, C23) With `CLEAR_BEFORE_IMAGE=WHITE`: one upload shows a full white refresh, then the image. The page shows "done" only after the image. The log shows two TurnOn cycles, and the builder reports Send → done time against the page spec's 60 s budget (page spec AC-13).

## 5. Non-Goals

- NG-1. **No changes to the page, the mock or the page spec.** Needed changes are reported (§7), not made.
- NG-2. **No WiFi password and no portal keyword** in v1. The author may add a hard-coded keyword later (Q3).
- NG-3. **No station mode, internet, NTP or cloud.**
- NG-4. **No over-the-air updates.** Flashing is over USB (Q6).
- NG-5. **No Bluetooth, Thread or Zigbee** (Q6).
- NG-6. **No image storage in flash** apart from the fixed test frames. The panel itself holds the image (Q6).
- NG-7. **No battery, deep-sleep or power management** beyond C9 (Q6).
- NG-8. **No forced clear.** Clear-to-white is optional (C23), off by default, and not selectable from the page (Q6).
- NG-9. **No support for the v2 custom PCB**, the KiCad board in plan phase 6 that will replace the XIAO and the Waveshare module (Q6, Q8).
- NG-10. **No port of `GUI_Paint`, fonts or the demo's drawing test** (C7).

## 6. Open Questions / Assumptions

### Questions (answered 2026-11-29)
- **Q1. Hardware on hand.**
  - **Answer:** not yet. Panel and board arrive together; firmware is wanted ready for both display testing and the full system. → C11, US-1, US-2, §1
- **Q2. Framework.**
  - **Answer:** both ESP-IDF and Arduino, to see which is easier to follow. → C1, C2, §1 Decision
- **Q3. Network security.**
  - **Answer:** open network for now; maybe a hard-coded keyword on the portal later. → C13, NG-2
- **Q4. Minimum interval across power cycles.**
  - **Answer:** enforce it only within one power session. → C15, G3
- **Q5. Demo code.**
  - **Answer:** the author added Waveshare's demos and resources to the project folder; they are always given to the builder with the spec. → C7, G11, G12, G13, G14, G15, G16, G17, G18, G19, A1
- **Q6. Proposed non-goals.**
  - **Answer:** agreed, except that clear-to-white before an image becomes a selectable option rather than a non-goal. The author asked what "v2 board" means; NG-9 stays until he answers (answered in Q8). → C23, US-11, NG-4, NG-5, NG-6, NG-7, NG-8, NG-9
- **Q7. Guessed thresholds.**
  - **Answer:** BUSY within ±30 % of G2 and DNS within 1 s: confirmed. → AC-5, AC-9
- **Q8. Follow-ups.**
  - **Answer:** no black-then-white clear value, despite datasheet note 6-4. Keep NG-9. → C23, NG-9

### Open questions
- None blocking.

### Assumptions (treat as true until changed)
- **A1.** ✅ *Confirmed (Q5).* The demo for this panel is at `waveshare-1in54e/repo/example/ESP32/`.
- **A2.** Network name prefix `Keychain-`, followed by the last 4 MAC hex digits (e.g. `Keychain-3F2A`). Up to 4 phones connected at once. AP address `192.168.4.1`. ⚠ *Unconfirmed: spec author's defaults, all configurable; affects C13, AC-7.*
- **A3.** Plan A is the default captive plan. ⚠ *Unconfirmed: AC-10 decides which plan stays; affects C16.*
- **A4.** The Arduino board target for the XIAO ESP32-C6 exists in the current `arduino-esp32` core as `XIAO_ESP32C6`; it appears in that core's build flags. ⚠ *Unconfirmed: the builder checks the exact board ID; affects AC-1.*
- **A5.** ESP-IDF and `arduino-cli` with the ESP32 core are, or can be, installed on Tirta's Windows PC "Zephyr". ⚠ *Unconfirmed: the builder checks first and asks before installing anything; affects AC-1.*
- **A6.** PWR is wired to D5 (GPIO23), a spare pin chosen by the spec author. ⚠ *Unconfirmed: Tirta confirms the wiring when the parts arrive; it is a config constant (C5); affects G5, C9.*
- **A7.** Python 3 is available on Zephyr for `contract_test.py` and the page-embedding scripts (same as page spec A9). ⚠ *Unconfirmed: run `python --version`; affects US-9, C14, AC-2, AC-3.*
- **A8.** Running a clear refresh and an image refresh back to back is safe for the panel, as Waveshare's own demo refreshes repeatedly with 1–3 s gaps. ⚠ *Unconfirmed: watch for artefacts in AC-15; affects C23.*

## 7. Builder Instructions

1. Read the whole spec, then `web/index.html`, `web-test/mock_server.py` and `waveshare-1in54e/repo/example/ESP32/`. Ask only what they do not answer, then wait for "go".
2. Build only the framework named in your kickoff prompt, in its C21 folder, and produce only code (C1, C2). The ESP-IDF build goes first: it also writes `firmware/contract_test.py` and `firmware/CONTRACT.md`. The Arduino build uses both unchanged; if either needs a change, stop and report.
3. Finish and check every [must] before starting any [should].
4. Use only the Givens, the demo files named in C7 and the contract in the mock and page (C12). Replace a [suggested] method only with a stated reason. List any other number or assumption at the top of your output.
5. Stay inside the Non-Goals. Do not retry Rejected approaches (C22). Add no library outside C3.
6. Stop and report instead of improvising when any of these happens:
   - the demo files contradict a Given
   - the page spec, page and mock disagree on the contract
   - a needed toolchain is missing (A5)
   - an automated AC still fails after 3 attempts (one attempt = one code change + a full re-run of the automated ACs)
7. Output, in this order:
   - the files with their paths
   - flashing instructions for each mode, captive plan and clear option
   - a wiring checklist (G5, G6 BS switch, G16 3.3 V only)
   - the toolchain and library versions
   - the AC-14 table
   - a table: AC → pass / fail / needs-device → evidence. AC-5 to AC-13 and AC-15 are always "needs-device".

## Appendix A: Findings so far

- **Waveshare resources (in `waveshare-1in54e/`, collected by Tirta 2026-11-29):**
  - the demo repo snapshot (commit c47e06c, Apache-2.0; the source files also carry an MIT-style notice)
  - the datasheet (rev 1.0, 2026-07-20)
  - the module schematic
  - `RESOURCES.md` with the official page links

  The controller IC is not named anywhere.
- **Review notes (2026-11-29):**
  - The demo's colour codes and packing match the page's config table, so the page spec's G6 and A1 are now settled by source code, pending AC-6 on hardware.
  - The demo's Init is short (reset + `0xE9 0x01`) because the waveform lives in the panel's OTP (datasheet §2).
  - The ESP32 demo bit-bangs SPI; the Raspberry Pi demo runs hardware SPI at 10 MHz.
  - The datasheet lists storage at −25–50 °C, lower than the web page's 60 °C.
  - Datasheet note 6-4 recommends occasionally showing full black and full white to clean the screen. C23 implements white only, as the author asked; a black-then-white value was declined (Q8).
- **Raspberry Pi 4 bench (2026-12-01).** Raspberry Pi OS Trixie (32-bit), SPI enabled, Waveshare's pin map (RST 17, DC 25, CS 8/CE0, BUSY 24, PWR 18, MOSI 10, SCLK 11), module VCC on 3.3 V, BS switch on 4-line. The C demo built with `lgpio` (only harmless macro-redefinition warnings) and ran:
  - 4 full refreshes in 125 s (about 31 s each including demo pauses), so BUSY LOW = busy (G14).
  - Factory image, drawing test and clears all correct; ended with "close 5V" (PWR low).
  - A loader built on the demo's `EPD_1IN54E_Display` showed `out/face.bin` matching `out/face.png` (G11, G12).
  - Note: the Pi demo refreshes several times with short gaps, breaking G3; run it once, not in a loop.
- **ESP-IDF captive portal example** (DNS, DHCP captive-portal URL; notes iOS needs content in the redirect response, not just a redirect): `examples/protocols/http_server/captive_portal` in ESP-IDF.
- **Seeed XIAO ESP32-C6 wiki** (pin map, RF switch GPIO3/GPIO14): https://wiki.seeedstudio.com/xiao_esp32c6_getting_started
- **Upload page build:** `web/index.html`, `web-test/`, `out/` already exist. The contract bodies are plain text: `bad_size`, `too_soon <s>`, `busy`.
- **Project docs:** `_shared/prototype-plan.md` (wiring, risks), `specs/upload-page-SPEC.md` v0.6 (contract C7, A6, A7, A10).
