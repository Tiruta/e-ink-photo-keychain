# assembly - stage 5: both boards and the printed enclosure, in FreeCAD

One job: build the FreeCAD model of the display module and the XIAO back to back, the cable space between them and the 3D-printable enclosure, from the assembly spec.

**Where it stands:** case v1: the Status line of `../specs/module-assembly-SPEC.md`; v0.7 was built as a design build on 2026-12-15 (files in this folder). Case v2, for the custom PCB in `../pcb/`: `../specs/case-v2-SPEC.md`, v0.3 Ready for its design build (2026-12-17), a fork beside case v1, not its replacement; its build goes in `v2/` and reads `../pcb/CustomPCB.step` in place of the module and XIAO files below. The glass size must be measured before anything is printed, not before a build.

## Inputs
- Reference (every run): `../specs/module-assembly-SPEC.md` (the whole job: decisions, Givens, open questions in §6, builder instructions in §7, findings in Appendix A)
- Reference (every run): `../_shared/parts.md` (the real items in the unit, which are in hand and which are only candidates)
- Working (from stage 4): `../cad/module.step`, `../cad/module.FCStd` (display module; part names exist only in the `.FCStd`)
- Working (vendor CAD): `../cad/` file "Seeed Studio XIAO ESP32-C6.step" (the spaces keep the link checker from testing it)

Do NOT load: `../specs/module-cad-SPEC.md` (the Givens it needs are repeated in the assembly spec; its A1 only if the frame is unclear), `../_shared/prototype-plan.md` (the wire list is Given G12), `../cad/xiao-nrf52840-plus-v2.step` (wrong board), `../firmware/`, `../web/`, any `_archive/`.

## Process

While the spec is a Draft:
1. Read its §6. Ask Tirta the blocking questions first, at most five at a time, each with a suggestion.
2. Put every answer in the spec: route it to the IDs it changes, bump the version, add a Changelog line. A new physical item also gets a row in `../_shared/parts.md`.
3. Run `python _tools/lint_spec.py specs/module-assembly-SPEC.md`. Set the Status to Ready only when no blocking question is left and Tirta agrees.

Once it is Ready, in a fresh session:
4. Check that stage 4 is closed: its AC-10 (display model against the real module) needs Tirta's verdict in `bench/`. If it is not there, ask before building, since every size here rests on that model.
5. Check FreeCAD is connected (`mcp__freecad__get_connection_status`); if not, stop and say so.
6. Build per the spec's §7, then adjust the model with Tirta in that same session.

**Invariant broken on purpose:** elsewhere a build is never patched. Here the first build may be adjusted in its own session, because Tirta is also judging looks (approved 2026-12-12; limits in the spec, C12 to C16). The change log then feeds a new spec, a fresh session builds that from scratch, and only that build is printed. Before it starts, move the design build into `_archive/`, in a subfolder named for its spec version.

## Outputs
- `assembly.FCStd`, `assembly.step` -> `assembly/`
- `CHANGES.md` (the iteration log, spec D-8) -> `assembly/`
- `BUILD-REPORT.md` (AC table with evidence) -> `assembly/`

## Check
The build's AC table, recorded as `assembly/check.md`, first line `pass` or `fail: <AC ids>`. Tirta judges the look on the model (AC-6). The USB plug test (AC-2) waits for the printed final build and goes to `bench/`.

## Words
Tirta often dictates. In dictated messages "shell" has meant the XIAO, and "STD" the Spec-Driven (SDD) process. Ask if the meaning is not clear.
