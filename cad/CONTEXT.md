# cad - stage 4: build the display module CAD model

One job: build the FreeCAD model of the Waveshare 1.54" e-Paper Module (E) from the module CAD spec, and prove it with the automated ACs.

**Pending (2026-12-16):** the spec is at v0.8 and waiting for a rebuild. The build here is v0.7, which has the ribbon's contact pads facing the PCB; they face away from it (spec Q23).

## Inputs
- Reference (every run): `../specs/module-cad-SPEC.md` (the whole job; §7 is the builder instructions, the Givens table holds every dimension)
- Reference (only to see which edge a Given refers to, spec C3): `../waveshare-1in54e/1.54inch_e-Paper_(E).pdf`, PDF page 7 only

Do NOT load: the rest of the datasheet, `../waveshare-1in54e/repo/` (driver code, not geometry), `../_shared/prototype-plan.md` (wiring, not geometry), `../firmware/`, `../web/`, `../_archive/`, `_archive/` (earlier CAD builds).

## Process
1. If the spec's Status is not `Ready for a v1 build`, stop and say so: the build waits on measurements.
2. Check FreeCAD is connected (`mcp__freecad__get_connection_status`); if not, stop and say so.
3. Follow the spec's §7, building from scratch in a new document. Never open and edit an earlier `module.FCStd`; before building, move the earlier build (its model, STEP, reports and backups) into a new subfolder of `_archive/` named for its spec version. Done so far: the v0.5 build is in `_archive/freecad-v0.5/` (2026-12-07).
4. Run the spec's automated ACs on the built model with the MCP tools.

## Outputs
- `module.FCStd`, `module.step` -> `cad/`
- `BUILD-REPORT.md` (FreeCAD version, extra numbers, AC table) -> `cad/`

Also kept here, not outputs: the vendor STEP files "Seeed Studio XIAO ESP32-C6.step" (read by stage 5, `../assembly/`) and `xiao-nrf52840-plus-v2.step` (a different board, used by nothing). A rebuild leaves them where they are.

## Check
The build's AC table, recorded as `cad/check.md`, first line `pass` or `fail: <AC ids>`. AC-10 (model vs the real module) is Tirta's, recorded in `bench/` with the date.
