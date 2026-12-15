# Build report: module assembly and enclosure (first design build)

- FreeCAD 1.1.4 (build 20260928), modelled through the FreeCAD MCP tools
- Spec: `specs/module-assembly-SPEC.md` v0.6, built 2026-12-14. Not for printing (NG-2).
- Outputs: `assembly.FCStd`, `assembly.step`, [CHANGES.md](CHANGES.md), [check.md](check.md), this report
- Also here, not a listed output: `assembly_work.FCStd`, the construction steps (boxes, cylinders, booleans). Edit this to change the design.

Directions as seen from the front: +X right, +Y up (9-pin end), +Z toward the viewer.

## The result

| | mm |
|---|---|
| Outside size | 40.2 (X) × 65.0 (Y) × 17.75 (Z) |
| Depth | Z −14.55 (back) to +3.2 (front) |
| Parts to print | `Back_Cover`, `Front_Frame` |

The spec estimated 40 × 65 × 17.6. The 0.2 extra width keeps the standoff hex corners 0.2 off the walls. The 0.15 extra depth keeps a 0.2 air gap over the panel with a full 3 mm front.

- **Parts in the model:** `Display_Panel`, `Display_Picture`, `Display_PCB`, `Display_Connectors`, `Display_Passives`, `Display_FPC`, `Standoffs`, `XIAO_ESP32C6`, `Back_Cover`, `Front_Frame`, `Front_Glass`, `Screws_Front`, `Screws_Back`.
- **Reserved spaces, hidden by default:** `Cable_Space`, `Plug_Seated`, `USB_Plug_Body`.
- **XIAO:** flat side toward the display, 0.2 off the passives block; USB out of the left wall; antenna end toward the middle. D0 to D6 row at +Y, next to the 9-pin connector.
- **XIAO mount:** four corner posts on the cover, not a closed pocket, so wires can reach the pads. The posts take the plug push; the left wall takes the pull.
- **BOOT and RESET:** two 1.4 mm pin holes through the back, each with a guide tube ending 2.9 mm short of its button.
- **Joint:** the cover's 1.5 mm lip sits inside a rebate in the frame, with four snap beads. The lip is left out beside the four standoffs and beside the XIAO so both can go in.
- **Screws:** four M2.5 button heads from each side into the same four standoffs. The front heads sit in pockets under the frame; none show on the front.
- **Loop:** a 3.5 mm tunnel through the top-right corner, from the top face to the right face, with 3.1 mm of material outside it at mid-length. The front stays flat.

## Extra numbers (§7 step 4)

All are in the `Params` spreadsheet. The ones that are assumptions, not choices:

| Number | Why |
|---|---|
| M2.5 button head 4.7 × 1.5 | vendor listings: [Accu](https://accu-components.com/us/socket-button-screws/8089-SSB-M2-5-3-A2) 4.7, [Zoro](https://www.zoro.com/zoro-select-m25-045-socket-head-cap-screw-button-black-oxide-steel-6-mm-length-10-pk-bhs7002506-010p1/i/G1874713/) 4.5; both 1.5 tall (G19) |
| Front screw 4 long, back screw 6 long | not specified. Engagement 2.4 and 2.6. **A front screw of 5 mm or more would meet the back screw.** |
| USB plug body 12 × 7 | placeholder (G20) |
| Glass corner radius 8 | unknown (G17) |

Builder's choices: split plane Z −1.0; outer corner radius 4; lip 1.5 thick × 2.0 tall; 0.15 snap gap; beads 0.3 proud at Y +12 and −15 on both sides; screw-hole 2.9, back counterbore 5.5 × 2.4; loop tunnel exits 9.2 from the corner.

## Limits and departures

1. **`Params` records the dimensions but does not drive the model** (C16, suggested). The MCP tools bind one property per call and need an alias for every derived value. A change is made to the solids in `assembly_work.FCStd`, the affected boolean steps are re-run, and the part is copied back into `assembly.FCStd`.
2. **The STEP has no part names**, as with the display module's. Names are in the `.FCStd`.
3. **Display parts are grouped** (panel, PCB, connectors and so on), copied from `cad/module.FCStd`, which was not saved. `KeepOut_Back` is left out: it is a reserved space that the XIAO and cover are meant to occupy.
4. **The glass is shown as wireframe**, since the tools have no transparency setting.
5. **Clearances and thickness were measured with a read-only script** run in FreeCAD's command-line program; the MCP tools have no distance measurement.
6. **Routing files** (`AGENTS.md`, `specs/CONTEXT.md`) still say nothing is built; the build writes only `assembly/` (C11).

## Not verified

- **Putting the XIAO in.** Its USB sticks past the board into the wall, so it has to go in tilted, nose first. This motion was not simulated. The display board's straight drop was checked (smallest gap 0.213).
- **Snap fit.** Whether it holds and how hard it opens depends on the printer. There is no pry notch.
- **Wires.** Modelled as a space 18 wide, not as nine wires; the last drop from that space to the pads is not modelled. Assembly order with soldered wires was not checked.
- **Glass.** Size and corner radius are not measured (A5).

## Acceptance criteria

All lengths in mm, measured on the saved `assembly.FCStd`.

| AC | Result | Evidence |
|---|---|---|
| AC-1 no overlap, 0.2 clearance | pass | 0 mm³ common volume in every near pair. Pairs under 0.199 apart are all contacts meant to touch (screw seats, standoff seats, XIAO supports, frame joint, glass seat, plug faces, cable against the back wall). Each seat, moved off its contact face, leaves at least 0.200. Pairs inside the real display module are not rechecked. |
| AC-2 plug and pull | not this build | judged on the printed final build |
| AC-3 cable space | pass | 18 wide for nine 2 mm wires; bend 8.0 outside (Z −11.55 to −3.55), reaching Y 31.04; plug seated 1.0 past the connector; 2.0 deep over the XIAO for the crossing wires, 1.59 from the XIAO at the nearest point; no overlap with any part |
| AC-4 wall thickness | pass, see below | side walls 3.00, back 3.00, front 3.00 over the panel; thinnest lip, rim or skin 1.50 |
| AC-5 USB plug | pass, plug size assumed | opening 12.4 × 7.4; the 12 × 7 body reaches the receptacle face, 1.69 inside the outer face, with 0.200 clearance |
| AC-6 area above the picture | needs Tirta | flat face, loop tunnel top right |
| AC-7 change log | no changes yet | [CHANGES.md](CHANGES.md) |
| AC-8 rerun after last change | first build done | to be rerun after the last change |
| AC-9 glass seat | pass, glass size assumed | seat 35.7 × 43.1 (35.3 × 42.7 + 0.2 per side); glass ±17.65 × ±21.35 covers the ±13.5 picture |

### AC-4 detail

| Feature | Thickness |
|---|---|
| Front, under the glass (0.33 seat in a 3.0 face, C24) | 2.67 |
| Skin over the front screw heads | 2.65 |
| Frame skin over the snap rebate, under the glass | 1.72 |
| Frame skirt around the rebate | 1.65 |
| Cover lip; skin behind each snap groove; post rims; pin-tube wall | 1.50 |

Three features are under 1.5 and are read as not being walls, lips or skins. Change this reading if you disagree:

- **Snap beads:** 0.6 tall and 0.3 proud.
- **Snap catch:** the frame skirt below each groove is 1.0 tall (1.65 thick).
- **Loop tunnel mouths:** where an angled hole meets a flat face, the edge tapers to under 0.3 at the very rim.
