# bench - stage 3: run and record the on-device checks

One job: run the "needs-device" ACs from both specs on real hardware and record each verdict, with its evidence, in a file.

## Inputs
- Reference (every run): `../_shared/prototype-plan.md` (wiring tables, risks)
- Reference (every run): `../specs/firmware-SPEC.md` §4 "On the device" (AC-5 to AC-13, AC-15)
- Reference (every run): `../specs/upload-page-SPEC.md` §4 (AC-4, AC-11, AC-13 on the real keychain)
- Working (this session): the firmware image under test, `../out/*.bin` with their `.png`, `../frames/`

Do NOT load: the firmware or page source, `../_archive/`.

## Process
1. Wire per the plan (3.3 V only, BS switch on 4-line) and flash the image named in the session file.
2. Run the ACs the session targets. Capture serial logs at 115200 baud.
3. Write one file per session: `bench/YYYY-MM-DD-<topic>.md`. Put a status line first (`pass`, `fail: <AC ids>` or `partial`), then one row per AC: verdict, evidence, phone model and OS where relevant. Logs and photos go in a sibling folder of the same name.
4. A result that changes a Given goes back into the spec as a version bump (as the Pi bench did for page v0.6 and firmware v0.4).

## Outputs
- `YYYY-MM-DD-<topic>.md` (+ evidence folder) -> `bench/`
- `palette/`: the 2026-12-01 palette measurement (3 DNGs in `palette/RAW/`) and `palette/palette_ab.py`, the A/B frame for the page's AC-11 palette choice. Run it with `python bench/palette/palette_ab.py <out.bin>`.

## Check
Tirta's judgement on the panel and the phones; the session file records it. The 2026-12-01 Pi 4 bench predates this folder: its results are in the specs' Appendix A and the plan.
