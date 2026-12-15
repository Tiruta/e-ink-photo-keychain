# firmware - stage 2: build the keychain firmware

One job: build one firmware implementation (the framework named in the kickoff prompt) from the firmware spec, and prove it with the automated ACs.

## Inputs
- Reference (every run): `../specs/firmware-SPEC.md` (the whole job; §7 is the builder instructions)
- Reference (every run): `../waveshare-1in54e/repo/example/ESP32/` (the demo driver to port, spec C7)
- Reference (every run): `../waveshare-1in54e/RESOURCES.md` (what else is in the panel folder)
- Working (from stage 1): `../web/index.html` (embedded and served, C14)
- Working (from stage 1): `../web-test/mock_server.py` (the contract the firmware must match, C12)
- Working (from stage 1): `../out/face.bin` (embedded test frame, US-2)
- Reference (every run): `CONTRACT.md` and `contract_test.py`, once they exist (written by the first build; later builds use them unchanged)

Do NOT load: `../specs/upload-page-SPEC.md` beyond the clauses the firmware spec cites, `../_archive/` (C7 forbids the general Waveshare library), `arduino/build/` and `esp-idf/build/` (generated, large), the other framework's folder.

## Process
1. If an input is missing, stop and say which. Missing `../out/face.bin`: run `python web-test/run_tests.py` first.
2. Follow the spec's §7. Each framework lives in its own C21 folder:
   - `arduino/` is **built** (from spec v0.5, 2026-12-06; entry point `python firmware/arduino/build.py`).
   - `esp-idf/` is **built** (from spec v0.5, 2026-12-06; entry point `python firmware/esp-idf/build.py`; report in `esp-idf/BUILD-REPORT.md`).
   - Spec v0.6 (2026-12-14) pins the SoftAP radio settings (C13) and adds probe and join logging (C10) after an Android phone failed to join: rebuild `esp-idf/` from it. `arduino/` stays on its v0.5 build until rebuilt.

   The spec's §7 put ESP-IDF first, but the first Arduino build (spec v0.3) wrote `CONTRACT.md` and `contract_test.py`. Every rebuild of either framework uses those two unchanged; if either needs a change, stop and report.
3. Run the automated ACs for the framework you built: `python firmware/arduino/build.py matrix` or `python firmware/esp-idf/build.py matrix` (AC-1, AC-3), then `python firmware/contract_test.py http://127.0.0.1:8800 --min-hold 2` against `python web-test/mock_server.py --delay 3` (AC-2).

## Outputs
- the implementation -> `arduino/` or `esp-idf/`
- `CONTRACT.md`, `contract_test.py` -> `firmware/` (shared, first build only)

## Check
The build's AC table (spec §7 step 7). Record it as `firmware/check.md`, first line `pass` or `fail: <AC ids>`, one line per framework. Update only your framework's line and keep the other's as it is: both builds write this one file. Device ACs (AC-5 to AC-13, AC-15) go to `bench/`.
