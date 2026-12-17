# E-Ink Photo Keychain - the pipeline and its phases

How work flows here, and how to tell where it stands from the files alone.

## The loop every part follows

1. **Spec** in `specs/`: requirements, Givens, ACs, builder instructions. Edited only between builds; each edit bumps the version and adds a Changelog line. Lint: `python _tools/lint_spec.py specs/<name>-SPEC.md`.
2. **Build** in a fresh session, from the stage contract below. The build writes code and runs the automated ACs.
3. **Automated check**: the stage's script, recorded as `check.md` in its output folder.
4. **Bench check**: the "needs-device" ACs, run by Tirta, recorded in `bench/`.

A failed check goes back to step 1, never into a patch of the output. Stage 5 breaks this on purpose for its design build; the reason and limits are in its contract.

## Stages, in order

| # | Stage | Contract | Reads from earlier stages |
|---|---|---|---|
| 1 | Upload page | [web/CONTEXT.md](web/CONTEXT.md) | — |
| 2 | Firmware (Arduino, then ESP-IDF) | [firmware/CONTEXT.md](firmware/CONTEXT.md) | `web/index.html`, `out/face.bin` |
| 3 | Bench | [bench/CONTEXT.md](bench/CONTEXT.md) | a firmware image, `out/*.bin`, `frames/` |
| 4 | Module CAD (feeds stage 5) | [cad/CONTEXT.md](cad/CONTEXT.md) | — (independent of stages 1–3; its bench gate AC-10 goes to `bench/`) |
| 5 | Assembly and enclosure | [assembly/CONTEXT.md](assembly/CONTEXT.md) | `cad/module.step`, `cad/module.FCStd` |
| 6 | Custom PCB (built from spec v0.9, rebuild for v0.10's holes) | [pcb/CONTEXT.md](pcb/CONTEXT.md) | the panel datasheet; module CAD Givens; feeds case v2 in stage 5 (`specs/case-v2-SPEC.md`) |

**Invariant broken on purpose:** the stage folders are not numbered (`web/`, `firmware/`, `cad/`, not `01_…`). The page and firmware scripts (`mock_server.py`, `run_tests.py`, `make_fixtures.py`, `contract_test.py`, `build.py`) and both specs (page C10, firmware C21) hard-code these names. Renaming them is a spec change plus a rebuild, not a folder move. This table carries the order instead.

## Project phases (from the plan)

Phases 1–3 map onto stages 1–3. Stage 4 (module CAD) is the reference model the enclosure and the custom PCB are drawn against. Stage 5 (assembly and enclosure) is the start of phase 5, case v1. Phase 6 (custom PCB) started 2026-12-15 as stage 6, `pcb/`, with a draft build spec. Phase 4 (ghosting soak) has no folder yet: create one, with a spec and a `CONTEXT.md`, when the work starts. The phase list lives in [_shared/prototype-plan.md](_shared/prototype-plan.md).

## Status from disk

| Question | Look at |
|---|---|
| Spec versions | first lines of `specs/*-SPEC.md` |
| Upload page automated ACs | `out/check.md`, then `out/test-report.json` |
| Firmware builds present | which of `firmware/arduino/`, `firmware/esp-idf/` exist |
| Firmware automated ACs | `firmware/check.md`, then `firmware/arduino/build/matrix-report.json` |
| Module CAD built | whether `cad/module.FCStd` exists; spec Status line first if not |
| Module CAD automated ACs | `cad/check.md`, then `cad/BUILD-REPORT.md` |
| Custom PCB | Status line of `specs/custom-pcb-SPEC.md` |
| Assembly and enclosure | Status line of `specs/module-assembly-SPEC.md`; then whether `assembly/assembly.FCStd` exists, then `assembly/check.md` |
| Physical parts in hand or still open | `_shared/parts.md` |
| Device ACs | `bench/*.md`, one file per session, AC verdicts inside |
| All of the above, as one page | `status/index.html` ([status/CONTEXT.md](status/CONTEXT.md)) |
