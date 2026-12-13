# Spec: Photo Upload Page (browser half of the E-Ink Photo Keychain)

Spec version: 0.7 (2026-12-05) · Level: **Full** · Deliverable: **code** · Status: **Ready for a v1 build**

> Process note (Spec-Driven Prototyping): this spec is the only artifact we keep. Fix problems by editing this
> spec, then rebuild from scratch in a fresh session. Do not patch the output.

### Changelog
- **0.7 (2026-12-05):** Folder restructure (ICM overlay, no code moved). Paths only: the palette RAWs and `palette_ab.py` moved from `out/` to `bench/palette/` (Appendix A), and the plan is now `_shared/prototype-plan.md`. C10 now says how `out/` is regenerated and that the firmware build reads `out/face.bin`. No behaviour change. Older Changelog entries keep the paths of their time.
- **0.6 (2026-12-01):** First hardware results, from a Raspberry Pi 4 bench (the ESP32 had not arrived) running Waveshare's C demo at commit c47e06c plus a small loader that sends a `.bin` frame to the panel.
  - G6 colour codes and A1 packing are **confirmed on hardware**: `out/face.bin` displayed matching `out/face.png`, right way up and with no colour swaps.
  - G5: a 1.54" panel measurement from RAW photos gives a **candidate** palette. Yellow and red match the current values; blue and green differ. The candidate is recorded in G5 and Appendix A. G5's working values do not change until Tirta picks old or new on the panel (AC-11).
- **0.5 (2026-11-29):** G6 colour codes and A1 packing order are now settled by Waveshare's demo source in `waveshare-1in54e/repo/` (commit c47e06c), reviewed for `specs/firmware-SPEC.md` v0.2. The values match what the page already uses, so no behaviour changes. The check on real hardware is firmware AC-6.
- **0.4 (2026-11-28):** MCU changed from XIAO ESP32-C3 to XIAO ESP32-C6 (author, 2026-11-28: the C6 is the board stocked and kept on hand). §1 only; nothing the page does depends on the MCU, and no ID changed.
- **0.3 (2026-11-27):** Answers to Q3 and Q6–Q12 (author, 2026-11-27). Stack and folder layout fixed (C3, C10). Page timeout behaviour fixed (C7, A10). Endpoint and the "too soon" exchange confirmed (A6, A7). Crop confirmed as pan + pinch-zoom (US-2). NG-4 changed from a candidate list into five firm non-goals (NG-4 to NG-8), plus no rotate (NG-9) and English only (NG-10). The Decision flip changed from processing time to Send→done ≤ 60 s (AC-13). UI language fixed (C15). Test photos are sourced by the builder (Q7). Mock server language assumed (A9).
- **0.2 (2026-11-27):** Answers to Q1, Q2, Q4, Q5. The device holds the upload response until the refresh finishes (C7). Firmware watchdog 300 s (G9). G5 uses a published measured Spectra 6 palette, and the preview renders in those colours (C8). Added US-8, AC-12, AC-13.
- **0.1 (2026-11-27):** Initial draft from the 2026-11-27 planning chat and project doc `claude/prototype-plan.md`.

---

## 1. Problem Statement

Tirta is building battery-free e-ink photo keychains (Waveshare 1.54" Spectra 6 panel + XIAO ESP32-C6) to give as gifts, and the recipients must be able to put their own photo on one from any phone without installing an app. When the keychain is plugged into USB-C power it will run a WiFi hotspot and serve a web page, which does not exist yet. We are producing **a self-contained web page that turns a phone photo into the panel's 28,800-byte frame buffer, simulates how it will look on the panel, and sends it to the keychain**.

**Decision:** This output lets Tirta confirm browser-side processing as the v1 upload path and freeze the upload interface before the firmware spec is written. The choice flips if tapping Send → success takes more than 60 s on the oldest test phone with the real keychain (AC-13, Q12). The author notes this criterion is subjective (Q5).

## 2. Constraints

**Language & libraries**
- C1. Runs in a phone browser with no app install: iOS Safari and Android Chrome (author requirement, 2026-11-27). No minimum versions are set. Test phones are whatever Tirta has, with model and OS version recorded at test time (Q6).
- C2. No internet at run time. The phone is joined to the keychain's own hotspot, so the page cannot load anything from a CDN, a web font service or a remote API. Every asset ships inside what the device serves.
- C3. The shipped page is one self-contained `index.html`: inline CSS and JavaScript, plain JavaScript, no build step, no third-party libraries (Q3). The test page and the mock server run only on Tirta's PC and are never shipped. They also use no third-party dependencies; for the mock server's language see A9.

**Input**
- C4. Input is one photo the user picks through the browser file picker, from the gallery or the camera. The original file is never uploaded and never modified. Formats: whatever the browser can decode to a canvas (see A4 for iPhone HEIC).

**Output**
- C5. Output is one frame of G1 × G2 pixels at G3 bits per pixel, two pixels per byte, exactly G4 bytes. Pixel order and nibble order: A1.
- C6. One config table at the top of `index.html` holds every panel and timing fact:
  - colour index codes (G6, from the Waveshare (E) demo header)
  - palette RGB values (G5)
  - nibble order (A1) and panel rotation
  - timing constants: the refresh time (G7), the 60 s "taking longer" threshold (A10), the watchdog time (G9) and its margin (A10)

  Nothing in that list is hard-coded anywhere else (US-6). Tests may override the timing constants to run faster. The shipped defaults are the values above.
- C7. Upload interface. This spec defines the contract the firmware will implement (Q1). The endpoint and codes are in A6 (confirmed). The device holds the HTTP response open until the panel refresh has finished, then answers `200`; that response is the page's only "done" signal (Q1). The page does not give up early. It keeps telling the user to wait until the firmware watchdog (G9) would have restarted the keychain (Q9). Exact messages and times: A10.

**Behaviour**
- C8. The preview is a simulation of the panel. It is drawn from the same packed buffer that gets sent (unpacked again for display) and painted in the measured G5 colours, not pure sRGB primaries, so the user sees roughly the muted colours the panel will show (Q2, Q4).
- C9. A full panel refresh takes G7. While the upload response is pending, the page tells the user not to unplug the keychain. Inside the G8 interval neither the page nor the firmware refuses a refresh; they ask the user instead, as in A7 (Q1, Q10).
- C15. All user-visible text is in English and lives in one strings table in `index.html` (Q8).

**Repository layout**
- C10. Project root: `C:\Users\imtir\Documents\Personal Projects\E-Ink Photo Keychain\` on Tirta's PC "Zephyr" (Q3). There is no git repository yet, so nothing is git-ignored. If git is added later, `out/` is ignored.
  - `specs/upload-page-SPEC.md`: this spec, the only file kept across rebuilds
  - `web/index.html`: the only file shipped to the device
  - `web-test/`: the test page, the automated tests and the mock server
  - `web-test/fixtures/`: generated test images (AC-3, AC-5, AC-6, AC-12)
  - `web-test/fixtures/photos/`: the Q7 reference photos plus `SOURCES.md`
  - `out/`: generated `.bin`/`.png` files and timing reports. Disposable: `python web-test/run_tests.py` regenerates it. The firmware build embeds `out/face.bin` (firmware spec C14, US-2), so after clearing `out/`, re-run the tests before building firmware.
  - `bench/`: hardware evidence (palette RAWs, A/B frame script). Not disposable.

**Givens**

| ID | Quantity | Value | Unit | Source | Status |
|---|---|---|---|---|---|
| G1 | Panel width | 240 | px | Waveshare 1.54" e-Paper (E) docs | stated |
| G2 | Panel height | 240 | px | Waveshare 1.54" e-Paper (E) docs | stated |
| G3 | Bits per pixel (6-colour mode) | 4 | bit | Waveshare (E) docs: "4 bits per pixel, one byte holds 2 pixels" | stated |
| G4 | Frame size | 28,800 | byte | G1 × G2 × G3 / 8 | computed |
| G5 | Palette RGB (dithering + preview) | black (26, 13, 35) · white (185, 202, 205) · yellow (202, 184, 0) · red (121, 9, 0) · blue (0, 69, 139) · green (40, 82, 57). **1.54" candidate (2026-12-01):** blue (46, 99, 175) · green (81, 104, 102); other four unchanged | sRGB 8-bit | `OpenDisplay-org/epaper-dithering` v0.6.3, `palettes.py` `SPECTRA_7_3_6COLOR` (MIT). Measured 2026-02-03 on a **7.3"** Spectra 6 panel: iPhone 15 Pro Max RAW under 6500 K light, normalised to a white-paper reference. Candidate: Tirta's RAW photos of this 1.54" panel, method and limits in Appendix A | published measurement, other panel size; 1.54" candidate pending AC-11 |
| G6 | Colour index codes | black 0x0 · white 0x1 · yellow 0x2 · red 0x3 · blue 0x5 · green 0x6 | 4-bit | `waveshare-1in54e/repo/example/ESP32/EPD_1in54e.h` (`EPD_1IN54E_*` defines, commit c47e06c) | **confirmed on hardware** 2026-12-01 (Pi 4 bench, `face.bin`) |
| G7 | Full refresh time | 27 | s | Waveshare (E) docs | stated |
| G8 | Minimum interval between refreshes | 180 | s | Waveshare (E) docs, precautions | stated |
| G9 | Firmware watchdog: restarts all processes if an operation has not completed | 300 | s | Author, 2026-11-27 (Q1). Firmware behaviour, recorded here because it bounds the page's waiting (C7) | stated |

**Method**
- C11. [mandated: architecture agreed 2026-11-27; the firmware stays minimal and never decodes images] All decoding, cropping, resizing, brightness/contrast, dithering and packing happens in the browser. The device receives only the finished G4-byte buffer.
- C12. [suggested] Error-diffusion dithering (Floyd–Steinberg or similar) against the G5 palette, with colour distance measured in a perceptual space (e.g. OKLab or CIELAB) rather than raw sRGB. Reference implementation: `epaper-dithering` (Appendix A). The builder may choose another method if it states why.

**Rejected approaches (do not retry)**
- C13. Native iOS/Android app: rejected by the author (recipients must not need to install anything).
- C14. Bluetooth upload through the browser (Web Bluetooth): rejected 2026-11-27 because iOS Safari does not support Web Bluetooth (stated in chat, not re-verified).

## 3. User Stories

*The author has not ranked the [must] items against each other (Q11). If time runs short, ask before dropping any.*

- **US-1** [must] As a recipient, I pick a photo from my phone's gallery or take one with the camera.
- **US-2** [must] As a recipient, I choose which square part of my photo goes on the keychain by panning and pinch-zooming over a square frame (Q11).
- **US-3** [must] As a recipient, I see a simulation of how the photo will look on the panel (C8) before I send it.
- **US-4** [must] As a recipient, I send the photo to the keychain and the page tells me when it is safe to unplug.
- **US-5** [must] As a recipient, when something fails (keychain not reachable, upload rejected, taking longer than expected, keychain restarted) I get a message in plain words that says what to do next.
- **US-6** [must] As Tirta, I can change the palette RGB values, colour index codes, nibble order, rotation and timing constants in one config table (C6), without touching the processing code, so measured values for the 1.54" panel drop in after hardware bring-up.
- **US-7** [should] As Tirta, I can download the packed `.bin` frame and the preview PNG with no device present, so I can test the page and feed the bring-up firmware before the upload firmware exists.
- **US-8** [must] As a recipient, I adjust brightness and contrast with two sliders and the simulation updates as I move them (Q4).

## 4. Acceptance Criteria

**Tuning and acceptance data**
- Tuning set: any images the builder generates, plus the AC-3 test card. Acceptance set: the photos in `web-test/fixtures/photos/` (Q7) plus the AC-3 test card. Thresholds in this section are fixed and are never changed to pass.

- **AC-1** (US-6, C5, C8) Pack round-trip. For each acceptance image: the buffer the page sends or downloads is exactly G4 bytes. Unpacking it with the configured index codes and nibble order reproduces the displayed preview with 0 mismatched pixels out of 57,600. Run as an automated test in a desktop browser.
- **AC-2** (US-3, C8) Palette purity. Every pixel of the preview is exactly one of the six G5 RGB values (0 pixels of any other colour). Automated.
- **AC-3** (C5, C6) Known pattern. A generated 240 × 240 test card of six vertical bars, one per palette colour in config order, packs to a byte sequence equal to an expected sequence that the builder computes by hand from the config table and writes into the test. Then change one index code in the config; the test must show the matching bytes changed and nothing else.
- **AC-4** (US-1, C1, C4) Photo picking on real phones. On an iPhone (iOS Safari) and an Android phone (Chrome): pick a gallery photo, then take a camera photo; both reach the crop step. Include one iPhone HEIC photo. Manual test by Tirta; pass/fail recorded per phone with model and OS version (Q6).
- **AC-5** (US-2) Crop correctness. Input: a 1000 × 500 px image whose left half is pure red and right half pure blue. Panning to the left-most square gives a preview whose pixels are ≥ 95 % palette red; the right-most square gives ≥ 95 % palette blue. Zooming in 2× on the centre of a 1000 × 1000 four-quadrant image (red, green, blue, yellow) keeps all four colours visible and centred. *(The 95 % threshold is a guess the author has not confirmed.)*
- **AC-6** (US-1, C4) Orientation. A portrait JPEG carrying EXIF orientation 6 (rotate 90°) previews upright.
- **AC-7** (US-4, C7, C9) Upload against a mock. The mock implements A6 and A7 and holds its `200` for a configurable delay (default G7). It receives one request whose body is byte-identical to the AC-1 buffer. The page shows the "don't unplug" state for the whole time the response is pending, then a success state. Second case: the mock answers `409`; the page asks per A7 and, on confirm, sends the identical body to the force URL.
- **AC-8** (US-5, C7) Failure paths against the same mock, with timing constants scaled down for the test. The cases:
  - (a) server unreachable
  - (b) `400` or `503`
  - (c) response held past the A10 "taking longer" time: the "taking longer, keep it plugged in" message appears at that time and stays until G9 + margin, then the "keychain restarted" message appears
  - (d) connection dropped mid-request (simulates a G9 restart): the "restarted or connection lost" message appears

  Each case shows its own plain-language message from the C15 strings table, the page does not crash, and the user can retry without reloading.
- **AC-9** (C2) Offline. With the computer's internet disconnected and only the mock server running, the page loads and completes AC-7. The browser network log shows no request to any host other than the mock's origin.
- **AC-10** (US-7) Download. The downloaded `.bin` is byte-identical to the AC-1 buffer; the downloaded PNG is pixel-identical to the preview.
- **AC-11** (US-3, C12) Review gate (judgement, not pass/fail). Tirta judges the simulations of the acceptance photos on a phone screen. A second judgement on the real panel happens after hardware bring-up and may change G5, never the code.
- **AC-12** (US-8, C8) Adjustments.
  - (a) With both sliders at neutral, the buffer is byte-identical to the buffer produced with adjustments disabled.
  - (b) On a uniform mid-grey (128, 128, 128) input, raising brightness never decreases the count of G5-white pixels, and lowering it never decreases the count of G5-black pixels, checked at 5 slider steps each way.
  - (c) Moving a slider updates the simulation without re-picking the photo.

  (a) and (b) are automated; (c) is also checked during AC-4.
- **AC-13** (US-4, C11) Send time, the Decision's flip test. Tapping Send → success state ≤ 60 s (Q12). Measured by Tirta on the oldest test phone with the real keychain once the firmware exists. Until then the builder reports, against the AC-7 mock with its default G7 hold, in desktop Chrome with 6× CPU throttling:
  - the Send → success time
  - photo selected → first simulation
  - slider release → updated simulation

  The last two have no threshold (Q12); they are reported only.

## 5. Non-Goals

- NG-1. **No firmware.** No ESP32 code, no hotspot, DNS, captive-portal or watchdog logic. This spec covers the browser half only (author, 2026-11-27).
- NG-2. **No native app** and no app-store distribution (C13).
- NG-3. **No cloud, accounts or internet services** (C2).
- NG-4. **No slideshow or multiple photos.** One photo per upload (Q11).
- NG-5. **No text or sticker overlays** (Q11).
- NG-6. **No decorative frames or borders** drawn into the image (Q11).
- NG-7. **No AI image generation** (Q11; also impossible offline, C2).
- NG-8. **No photo history** kept on the keychain or in the page (Q11).
- NG-9. **No rotate control** in the crop step (Q4, Q11).
- NG-10. **No other UI languages** in v1 (Q8, C15).

## 6. Open Questions / Assumptions

### Questions (answered 2026-11-27)
- **Q1. Upload interface.**
  - **Answer:** this spec owns the contract. The device holds the response until the refresh has finished. The firmware restarts all processes after 300 s if things don't look right. Inside G8, the firmware and the page ask instead of blocking. → C7, C9, G9, AC-7, AC-8
- **Q2. Palette RGB values.**
  - **Answer:** start with a published measured palette: `epaper-dithering` `SPECTRA_7_3_6COLOR`. → G5, C8, AC-2
- **Q3. Stack and repository.**
  - **Answer:** stack as proposed (self-contained `index.html`, plain JS, no build, no libraries). Project lives in a new folder under `Documents\Personal Projects` on Zephyr. → C3, C10
- **Q4. Scope.**
  - **Answer:** crop with pan and pinch-zoom, no rotate. Brightness and contrast sliders: yes. Wants a simulation of how the photo will look. → US-2, US-3, US-8, C8, NG-9, AC-12
- **Q5. Solution-love probe.**
  - **Answer:** unsure. For now the approach is dropped if it is unreasonably slow (acknowledged as subjective); made concrete in Q12. → §1 Decision, AC-13
- **Q6. Target devices.**
  - **Answer:** whatever phones Tirta has; models are noted at test time. → C1, AC-4
- **Q7. Reference photos.**
  - **Answer:** the builder finds free-licence photos. → AC-1, AC-11, §7 step 8
- **Q8. UI language.**
  - **Answer:** English. → C15, NG-10
- **Q9. Page timeout.**
  - **Answer:** option 1: the page says "keep waiting until it restarts"; users may wait up to 5 minutes. → C7, A10, AC-8
- **Q10. Endpoint and the G8 "ask" exchange.**
  - **Answer:** confirmed as proposed. → A6, A7, C9
- **Q11. Scope confirmation.**
  - **Answer:** US-2 is pan and pinch-zoom with no rotate. Exclude all five NG-4 candidates. Cut-first ranking and the AC-5 95 % threshold were not answered; both stay as stated, with that noted. → US-2, NG-4, NG-5, NG-6, NG-7, NG-8, NG-9, AC-5
- **Q12. Processing-time thresholds.**
  - **Answer:** per-step thresholds can't be set yet; an upload taking more than a minute is too much. → AC-13, §1 Decision

### Open questions
- None blocking. AC-5's 95 % threshold and the ranking of [must] items are recorded as not confirmed (Q11).
- G5: keep the published palette or switch blue and green to the 1.54" candidate. Decided by Tirta's AC-11 side-by-side on the panel; black and white are not yet measured on this panel (Appendix A).

### Assumptions (treat as true until changed)
- **A1.** ✅ *Confirmed 2026-11-29 from the demo source:* `GUI_Paint.cpp` `Paint_SetPixel` (scale 6) and `EPD_1IN54E_Display`. 4-bit packing is row-major from the top-left pixel, the first pixel of each pair in the high nibble. ✅ *Confirmed on hardware 2026-12-01* (Pi 4 bench: `out/face.bin` displayed upright and matching `out/face.png`). Kept configurable through C6.
- **A2.** The page is served by the keychain itself, so the upload endpoint is same-origin and no CORS handling is needed. ⚠ *Unconfirmed: confirm when the firmware spec is written; affects C7, AC-7, AC-9.*
- **A3.** ✅ *Confirmed (Q3).* Stack as in C3.
- **A4.** iOS Safari hands a HEIC photo picked through `<input type="file" accept="image/*">` to the page in a format the canvas can decode. ⚠ *Unconfirmed: checked by AC-4 on a real iPhone; affects US-1, C4.*
- **A5.** The page may open inside the iOS captive-portal popup instead of full Safari, and file picking inside that popup is unverified (plan risk 1). ⚠ *Unconfirmed: checked by AC-4 once the firmware hotspot exists; affects US-1, AC-4. If it fails, the fallback lives in the firmware spec, not here.*
- **A6.** ✅ *Confirmed (Q10).* `POST /upload` with `Content-Type: application/octet-stream` and a body of exactly G4 bytes. The device answers:
  - `200` after the refresh has finished
  - `400` for a wrong body size
  - `409` for "too soon" (A7)
  - `503` if busy with another refresh

  Error bodies carry a short machine-readable reason.
- **A7.** ✅ *Confirmed (Q10).* On `409`, the page shows how long ago the last refresh was and asks whether to refresh anyway. On confirm it resends the same body to `POST /upload?force=1`.
- **A8.** A browser keeps a held HTTP request open for at least G7 plus margin (≥ 60 s) on iOS Safari and Android Chrome. The page's waiting messages run on a wall clock started at Send, not on the request's lifetime, so a dropped request is handled as AC-8 (d). ⚠ *Unconfirmed: check on real phones over the hotspot; affects C7, AC-7.*
- **A9.** The mock server is a single Python 3 script using only the standard library (`python web-test/mock_server.py`). ⚠ *Unconfirmed: check that Python 3 is installed on Zephyr; if not, the builder asks before switching to Node; affects C3, AC-7, AC-8, AC-9.*
- **A10.** Waiting messages after Send:
  - 0 s to 60 s: "Updating your keychain… keep it plugged in."
  - 60 s to G9 + 30 s: "Taking longer than expected. Keep it plugged in. It will restart itself within 5 minutes if something went wrong."
  - After G9 + 30 s, or when the connection drops: "The keychain restarted or the connection was lost. Reconnect to its WiFi and try again. If your photo already appeared, you're done."

  The 60 s and 30 s values are the spec author's proposal and live in C6. ⚠ *Unconfirmed: Tirta reviews the wording and times during AC-8; affects C7, US-5, AC-8.*

## 7. Builder Instructions

1. Read the whole spec. Ask only what it does not answer, then wait for "go".
2. Produce only code for the page, its automated tests (AC-1, AC-2, AC-3, AC-5, AC-6, AC-10, AC-12) and the mock server (AC-7 to AC-9), in the C10 layout. No firmware (NG-1).
3. Finish and check every [must] before starting any [should].
4. Use only the Givens and the C6 config table for panel and timing facts. Replace the [suggested] dithering method only with a stated reason. List any other number or assumption at the top of your output.
5. Stay inside the Non-Goals. Do not retry Rejected approaches (C13, C14). Add no third-party dependency (C3).
6. Stop and report instead of improvising when: an AC still fails after 3 attempts (one attempt = one code change + a full re-run of the automated ACs); the C7 contract is ambiguous; a Given looks wrong; or meeting an AC would need a non-goal.
7. Output: the files with their paths, a short run guide (open the page, run the tests, start the mock), the AC-13 desktop timings, then a table: AC → pass / fail / needs-device → evidence. AC-4, AC-11 and the real-keychain half of AC-13 are always "needs-device".
8. Test photos (Q7): put at least 4 CC0 or public-domain photos (a face, a sky gradient, a saturated scene, a dark scene) in `web-test/fixtures/photos/`. List each one's source URL and licence in `SOURCES.md` there.

## Appendix A: Findings so far

- Waveshare 1.54" e-Paper (E) docs (resolution, 4 bpp format, refresh time, precautions): https://docs.waveshare.com/1.54inch_e-Paper_E
- Soldered Inkplate Image Uploader: a precedent for this architecture. The page scales and crops in the browser and posts to an ESP32 running its own access point: https://docs.soldered.com/inkplate/projects/image-uploader/
- `OpenDisplay-org/epaper-dithering` (MIT): source of G5 and a reference for perceptual-space error diffusion and measured palettes: https://github.com/OpenDisplay-org/epaper-dithering
- `aitjcize/esp32-photoframe`, `docs/MEASURED_PALETTE.md`: why to dither against measured colours. Its own measured values came from a Waveshare 7-colour panel, not Spectra 6, so they were not used: https://github.com/aitjcize/esp32-photoframe/blob/main/docs/MEASURED_PALETTE.md
- iOS captive-portal popup limits: reported to show only limited HTML pages and to block camera access (`getUserMedia`). File picking there is untested (A5).
- Project doc `_shared/prototype-plan.md`: locked hardware decisions, risks 1–5, phases.
- **1.54" palette measurement (2026-12-01).** A six-patch frame (black, white, yellow / red, blue, green) was shown on the panel and photographed in RAW (3 DNGs in `bench/palette/RAW/`). Method: linear develop with camera white balance, patches found automatically, median of each patch centre, all three shots agree within 1–7 counts.
  - Limits: the bright coffee-filter background added lens glare that lifts dark patches (black read about 3× too light). The glare was estimated as a uniform veil (5–7 % of panel white, near-neutral) and subtracted, assuming this panel's black-to-white contrast equals the 7.3" reference. So black and white were **not** measured, only assumed. The filter is cream-tinted, so values were anchored to the panel's own white rather than the paper.
  - Result (glare-corrected, anchored to G5 white): yellow (207, 201, 18) and red (132, 13, 0) match the current values; blue (46, 99, 175) and green (81, 104, 102) are lighter and greyer. An earlier JPEG-based check also found green greyer and bluer.
  - To measure black and white: reshoot with the panel filling most of the frame and plain printer paper only at the edge.
  - A/B frame: `bench/palette/palette_ab.py` renders six target bands (green ramp, foliage, sky, denim, skin, grey) dithered with the old palette on the left half and the candidate on the right, for the AC-11 panel judgement. Its dithering approximates the page's; it is for comparison only.
