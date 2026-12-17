# pcb - stage 6: the custom PCB (raw panel + Espressif module on one board)

One job: build the custom PCB from `../specs/custom-pcb-SPEC.md`. Plan phase 6; it feeds a case v2 in `../assembly/`.

**Where it stands:** the Status line of `../specs/custom-pcb-SPEC.md`. v0.9 (2026-12-16) is built: a XIAO ESP32-C6 carrier for JLCPCB in `CustomPCB/`; checks and what to confirm before ordering are in `check.md`. Bench ACs are open. Spec v0.10 (2026-12-17) widens the four holes to Ø2.70 for case v2, so the board is rebuilt before the first order. `custom-pcb-SPEC.html` is still the v0.9 copy until it is regenerated.

## Inputs
- Reference (every run): `../specs/custom-pcb-SPEC.md` (decisions, Givens, open questions in §6, builder instructions in §7, research in the appendices)
- Reference (panel circuit and pinout): `../waveshare-1in54e/1.54inch_e-Paper_(E).pdf` §5 and §7; the module schematic in `../waveshare-1in54e/repo/hardware/schematics/`
- Reference (panel and FPC sizes): `../specs/module-cad-SPEC.md` Givens G1 to G21 and G38 to G40 only
- Reference (XIAO outline and pads, AC-14): `../cad/Seeed Studio XIAO ESP32-C6.step`
- Reference (web, approved by Tirta 2026-12-16): Seeed's wiki for the XIAO C3 and C6 GPIO numbers (D-5); JLCPCB's rules and part pages (AC-3, AC-10)

USB-C on the XIAO faces the top board edge (+Y), away from the panel FPC (Tirta, 2026-12-16).

Do NOT load: `../firmware/` (re-targeted later by a firmware spec bump), `../web/`, `../assembly/` builds, any `_archive/`.

## Process

While the spec is a Draft:
1. Read its §6. Ask Tirta the blocking questions first, at most five at a time, each with a suggestion.
2. Put every answer in the spec: route it to the IDs it changes, bump the version, add a Changelog line. A chosen physical item gets a row in `../_shared/parts.md`.
3. Run `python _tools/lint_spec.py specs/custom-pcb-SPEC.md`. Set the Status to Ready only when no blocking question is left and Tirta agrees.

Once it is Ready, in a fresh session:
4. Build per the spec's §7. Needs-device ACs go to `../bench/`.

## Outputs
Set with the deliverable (spec Q8, C15). Expected: the board's design files, a BOM, a pin map for the firmware spec, a STEP model, and `check.md` with the automated checks.
- `custom-pcb-SPEC.html`: reader copy of the spec for Tirta, regenerated after each version bump; never edited by hand.
