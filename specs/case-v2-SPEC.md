# Spec: Case v2 (custom PCB with raw panel and XIAO ESP32-C6, in a 3D-printed clamshell)

Spec version: 0.1 (draft, 2026-12-17) · Level: **Full** · Deliverable: **code** · Status: **Draft — 9 open questions (5 blocking)**

> Process note (Spec-Driven Prototyping, with the design-build exception Tirta approved for the assembly stage on
> 2026-12-12): after the first full build, the same session may adjust the model at Tirta's request (C12 to C16).
> When the design is settled, a new spec is written from this one plus the change log, and a fresh session builds
> that from scratch. Only that final build is 3D printed. The exception overrides rule 1 in `AGENTS.md` for this
> build only.

### Changelog
- **0.1 (2026-12-17):** Initial draft at Tirta's request, for the custom PCB in `pcb/` (custom-pcb spec v0.9, built 2026-12-16). The general goals carry over from the case v1 spec (`module-assembly-SPEC.md` v0.7): 3D printed, a smartwatch protector as the front glass, held through the board's four screw holes, two-part clamshell. Board geometry was measured from `pcb/CustomPCB.step` and `pcb/CustomPCB/CustomPCB.kicad_pcb` on 2026-12-17 (Givens G6 to G8).

---

## 1. Problem Statement

Case v1 holds two bought boards joined by nine bent wires, which makes it 40.2 × 65.0 × 16.9 mm (G14). The custom PCB puts the raw panel on the front of one board and a XIAO ESP32-C6 flat on its back, with no cable and no standoffs. We are producing **a FreeCAD model of that board in a 3D-printable two-part case**, as thin and small as the board allows, with the look rules of case v1.

**Decision:** This model lets Tirta settle the case v2 layout and look on screen. The board is not ordered yet (custom-pcb spec A1, A5, A6), so nothing is printed until the first boards arrive and are measured against the Givens (A2). It goes back to the start on the same triggers as case v1: the parts don't fit, the USB-C can't be plugged in, the case breaks in the drop test (AC-11), or the front fails the flush check (AC-10) or Tirta's look check (AC-6).

## 2. Constraints

**Input**
- C1. Reference geometry: `pcb/CustomPCB.step` (the board with every fitted part; the panel and the protector glass are not in it) and `pcb/CustomPCB/CustomPCB.kicad_pcb` (positions and the outline). The panel is modelled from G3 and G4, its FPC fold from G9.
- C2. Coordinate frame: as in case v1 (`module-cad-SPEC.md` A1). Origin at the centre of the panel's active area, on the panel front. +Y toward the USB-C end of the board, −Y toward the FPC fold, the board at −Z. In the KiCad file this is X = kx − 100, Y = 100 − ky.

**Carried over from case v1** (`module-assembly-SPEC.md` v0.7; the IDs there are written aC-number here)
- C3. [mandated: Tirta, aC18, aC19] The whole protector glass shows. Its top is flush with the frame's front face, its sticky back on a printed lip, with a plastic rim of about 2 mm beside it on the long sides. No plastic covers any part of the glass.
- C4. [mandated: Tirta, aC9, aC21] Structural walls (the outer shell, and walls and bosses that carry screws or the USB load) are 3 mm or more. Other features (rims, lips, ribs, the edges of the USB recess) may go down to 0.80 mm.
- C5. [mandated: Tirta, aC22] Two printed parts: a front frame and a back cover. The case is closed once and never opened. No heat-set inserts: screws go straight into the plastic.
- C6. [mandated: Tirta, aC23] FDM, 0.4 mm nozzle, ABS (PETG as the fallback).
- C7. [suggested, aC24] The USB-C opening is a recess in the wall, at least 13.00 × 7.50 mm, its floor level with the receptacle face or behind it, so any plug within G13 reaches full depth.
- C8. [mandated: Tirta, aD-7] The area above the picture stays plain for now; a keychain loop is added in a later version, at a top corner, clear of the USB-C recess.
- C9. [mandated: Tirta, case v1 aQ12] BOOT, RESET and the LED need not be reachable or visible with the case closed. The test points on the board back are covered too.

**New for this board**
- C10. [mandated: Tirta, 2026-12-17] The case is held together through the board's four Ø2.50 holes (G5).
- C11. [suggested] Screws go in from the back: through the back cover and the board hole, tapping into a boss on the front frame. No screw head shows on the front. The board is clamped between the front-frame bosses and the back-cover bosses. (Q1, Q2)
- C12. [suggested] No standoffs: the bosses replace them. (Q5)
- C13. [suggested] Nothing printed touches the panel or its FPC. The panel is held only by its tape to the board (G4); the frame clears the panel glass by 0.20 mm or more on every side and in front.
- C14. [suggested] The protector glass is centred on the panel glass, not on the picture, so the lip has the same width beyond the panel at the top and the bottom. The picture then sits 2.76 mm above the glass centre. (Q4)
- C15. [suggested] The joint between frame and cover is a stepped lap, so no straight line of sight runs from outside into the case. The faces of the lap touch (AC-1). Lesson from the case v1 build, where the 0.20 mm gap left an open seam that showed the board edge.
- C16. [suggested] Size the space behind the board for the thickest board the fab may deliver (G2), not the nominal one.
- C17. [suggested] The back cover is flat. Making it thinner away from the XIAO would save little: the XIAO's USB-C, at the top end, already sets the thickness. (Q7)

**Iteration in the build session** (exception to the no-patching rule; same rules as case v1)
- C18. Iteration starts only after the first full build exists and its automated ACs have been run and reported.
- C19. Allowed: changes Tirta asks for in the session, such as "1 mm lower", a size, a radius. The builder may suggest a change but makes it only after Tirta agrees.
- C20. Directions are read as seen from the front, the picture facing the viewer, the USB-C end up: right = +X, up = +Y, toward the viewer = +Z. If a request could mean two directions, the builder asks.
- C21. The board, the panel and the other Givens are real parts and don't change. If a request would break a Given, a [mandated] item or an AC, the builder says which one and by how much before changing anything, and Tirta decides.
- C22. [suggested] Keep the case dimensions in one FreeCAD spreadsheet that drives the model, so a small change is one cell.

**Repository layout**
- C23. Outputs live in `assembly/v2/`: `case-v2.FCStd`, `case-v2.step`, `CHANGES.md`, `BUILD-REPORT.md`, `check.md`. The build writes no other folder. The case v1 files in `assembly/` are not touched.

**Givens**

Board values were measured on 2026-12-17 from `pcb/CustomPCB.step` (bounding boxes, OpenCascade) and `pcb/CustomPCB/CustomPCB.kicad_pcb`, in the C2 frame. "Depth" is measured from the board's back face toward −Z; the STEP adds 0.085 mm of pad and solder under every part, included here. IDs from the custom-pcb spec are written cG-number.

| ID | Quantity | Value | Unit | Source | Status |
|---|---|---|---|---|---|
| G1 | Board outline | 33.00 (X) × 48.00 (Y), R2.50 corners, X ±16.50, Y +21.24 / −26.76; notch at the −Y edge 16.50 wide × 2.00 deep (notch bottom Y −24.76) | mm | cG17; KiCad board file | measured |
| G2 | Board thickness | 1.60 nominal; up to 1.76 at the fab's ±10 % (the STEP models 1.51) | mm | custom-pcb spec C17; JLCPCB's stated tolerance, not re-read 2026-12-17 | stated |
| G3 | Panel glass, on the board front | 31.80 × 37.32 × 0.85, centred on the board: X ±15.90, Y +15.90 / −21.42 | mm | cG2, cG17 | stated |
| G4 | Panel front to board front | 1.15 (0.85 glass + 0.30 tape) | mm | cG18 | measured |
| G5 | Board holes | 4, Ø2.50, non-plated, at X ±14.00, Y +18.74 / −24.26, each concentric with its R2.50 corner | mm | cG20; KiCad board file | measured |
| G6 | XIAO on the board back | board X ±8.89, Y −1.28 to +19.68, depth 1.335; shield X ±6.30, Y +2.37 to +12.97, depth 3.335; USB-C X ±4.47, Y +13.89 to +21.19 (face at +21.19, 0.05 inside the board edge), depth 0.345 to 4.545 | mm | board STEP | measured |
| G7 | Other parts on the board back | L1 X −14.60 to −10.60, Y −12.20 to −8.20, depth 3.085; J1 (FPC connector) X ±7.75, Y −23.00 to −17.60, depth 2.085, mouth toward −Y; all others 1.345 deep or less; test points flat | mm | board STEP | measured |
| G8 | Stack, panel front to the USB-C top | 7.295 nominal (1.15 + 1.60 + 4.545); 7.455 with a 1.76 board | mm | arithmetic from G2, G4, G6 | derived |
| G9 | FPC fold | round the −Y edge through the notch; outside of the fold flush with Y −26.76, the real fold bulging up to about 1.0 further | mm | mG34 (module CAD spec) | stated |
| G10 | USB-C centre, Z | −5.195 (depth 0.345 to 4.545 behind the board back at −2.75) | mm | derived from G4, G2 (nominal), G6 | derived |
| G11 | Front glass, Apple Watch Ultra 49 mm protector | about 35.3 (X) × 42.7 (Y) × 0.33, corner radius unknown | mm | aG17 | assumed (A3) |
| G12 | Screws | M2.5 button head, head Ø4.70 × 1.50 | mm | aG19 | stated |
| G13 | USB-C plug overmold limit | 12.35 (W) × 6.50 (H) | mm | aG20 (USB-IF) | stated |
| G14 | Case v1 outside size | 40.2 × 65.0 × 16.9 | mm | `assembly/BUILD-REPORT.md`, first build 2026-12-15 | measured |

## 3. Deliverables

- **D-1** [must] One FreeCAD model holding the board (from C1), the panel (G3, G4), the FPC fold (G9), the protector glass (G11) and both case parts.
- **D-2** [must] A front frame with the glass pocket and lip (C3) and four screw bosses (C11).
- **D-3** [must] A back cover with four screw bosses and the USB-C recess (C7) at the +Y end.
- **D-4** [must] The case closes with screws through the four board holes only (C10). No glue on the board.
- **D-5** [must] A change log of the iterations, complete enough to write the final spec from it without opening the model.
- **D-6** [should] A separate test coupon of the glass pocket, lip and rim, about 1.5 mm thick, printed first to check the ABS shrinkage (as aD-10).
- **D-7** [should] The case as small as the board allows: the build report gives the outside size and names the dimension that sets each of the three.

## 4. Acceptance Criteria

- **AC-1** (D-1 to D-3) No two parts overlap. Printed parts keep 0.20 mm or more from the board, the panel, the FPC fold and each other, except where they are meant to touch: the boss faces on the board, the glass on its lip, the screws, and the lap faces of C15.
- **AC-2** (D-3, C7) Judged on the printed final build. Plug a USB-C cable in and pull it out 10 times by hand: the board does not move, and the plug reaches full depth every time.
- **AC-3** (D-1, C13) No printed part touches the panel glass or the FPC, measured on the model.
- **AC-4** (D-2, D-3, C4) No structural wall thinner than 3.00 mm and no other feature thinner than 0.80 mm, measured on the model, except where Tirta relaxed it in §6.
- **AC-5** (D-3, C7) A box of G13's size, on the USB-C axis, from the receptacle face outward, touches no printed part.
- **AC-6** (D-1) Bench gate, Tirta: accepts or rejects the look of the model at the end of the iterations.
- **AC-7** (D-5, C19, C21) The change log has one line per accepted change: number, what Tirta asked, the part and dimension, old → new value in mm, and any AC or constraint relaxed. Every logged final value equals the value in the saved model.
- **AC-8** (D-1, C18) After the last change, all automated ACs are run again on the saved model and reported.
- **AC-9** (D-2, C3, C14) The frame has a pocket for the glass at G11 plus 0.20 mm per side; the glass covers the whole 27.00 × 27.00 mm picture; no plastic lies in front of the glass.
- **AC-10** (D-2, C3) On the model, the glass top is level with the frame face (0.00 mm). On the printed final build, the step between them is 0.15 mm or less and the gap round the glass 0.30 mm or less.
- **AC-11** (D-2 to D-4) Judged on the printed final build. Five drops from 1.0 m onto a hard floor (front, back, a long side, two corners): no crack in the case or the glass, the glass stays stuck, the parts stay closed and the keychain still updates.
- **AC-12** (D-1, C16) With the board at 1.76 mm (G2), AC-1 still passes behind the board.

## 5. Non-Goals

- NG-1. **No board changes in this build.** A board change (the hole size of Q2, for example) is a custom-pcb spec bump.
- NG-2. **No print from this build.** The printed model is the final build, made from the next spec after the first boards are measured (A2).
- NG-3. **No keychain loop yet** (C8).

## 6. Open Questions / Assumptions

### Open questions

Blocking: a wrong guess changes the case's shape.

- **Q1. Front-frame boss size.** The front bosses sit between the panel and the board corner: 2.84 mm from the hole centre to the panel glass in Y, and the R2.50 board corner. That leaves a boss of about Ø5.2 with 0.2 mm clearance to the panel, a wall of about 1.5 mm round a Ø2.2 tapping hole: below the 3 mm rule (C4) for walls that carry screws. Accept about 1.5 mm for these four bosses? *(owner: Tirta)*
  - The back-cover bosses have room for the full 3 mm wall (nothing tall within 4 mm of the holes), so they can take the screw thread instead, with the heads on the front. That shows four heads, two through the glass.
  - Suggested: accept about 1.5 mm on the front bosses and keep the heads on the back (C11). The board, clamped across the boss face, carries most of the load.
- **Q2. Board hole size.** G5 is Ø2.50, the same as an M2.5 screw's nominal size: a real M2.5 thread measures about 2.38 to 2.48 mm, and the fab's drill tolerance is about ±0.05 to 0.08 mm, so some screws may bind in some holes. The board is not ordered yet. *(owner: Tirta)*
  - Suggested: bump the custom-pcb spec to Ø2.70 non-plated holes at the same centres before the first order (1.15 mm left to the board edge). This case is drawn for Ø2.70 either way; the screw fits a Ø2.50 hole only if it is threaded through.
- **Q3. Front plate over the board margins.** Above and below the panel, the frame's front plate sits over the bare board front. With the glass top at Z +0.53 (C3, 0.20 above the panel), the plate there can be at most about 1.5 mm thick before it reaches the board. Rule it non-structural (C4 lets it go to 0.8 mm), or keep 3 mm, which raises the front 1.1 mm and puts the picture 1.65 mm behind the glass front? *(owner: Tirta)*
  - Case v1 faced the same choice and kept 3 mm because the space existed. Here 3 mm makes the case about 12.1 mm thick instead of about 11.0.
  - Suggested: non-structural, about 1.5 mm, backed by the board itself.
- **Q4. Glass position.** The panel is not centred on the picture: it reaches 15.90 above the picture centre and 21.42 below it. Centred on the picture, the glass's bottom edge would lie over the panel, with nothing to stick to. *(owner: Tirta)*
  - Suggested: centre the glass on the panel glass (C14): lips 2.7 mm beyond the panel at both ends, the picture 2.76 mm above the glass centre. The panel's own border shows through clear glass anyway, so the glass then frames the panel.
- **Q5. Standoffs.** The new board has bare holes and no standoffs. Confirm none are wanted, and that the board is clamped between the printed bosses (C12)? *(owner: Tirta)*

Needed before a build, but they do not change the overall shape.

- **Q6. Case v1.** Will case v1 still get its final spec and print, or does v2 replace it? *(owner: Tirta)*
  - Suggested: v2 replaces it. Case v1's model stays in `assembly/` as the record of the design build.
- **Q7. Back cover shape.** Flat (C17), or stepped so it is thinner away from the XIAO? *(owner: Tirta)*
- **Q8. The custom-pcb spec files.** `specs/custom-pcb-SPEC.md` and `module-cad-SPEC.md` v0.8 are not in the repository; only the HTML reader copy in `pcb/` is. Push them, so the cG references resolve? *(owner: Tirta)*
- **Q9. USB-C at the top end.** The board fixes the USB-C at the +Y end, centred (custom-pcb spec, 2026-12-16), where case v1 had it on a long side. The keychain loop then goes at a top corner beside the recess (C8). Accept? *(owner: Tirta)*

### Assumptions (treat as true until changed)
- **A1.** The panel front to board front is 1.15 mm on the new board too (the same tape as v1, G4). ⚠ *Unconfirmed: measure the first assembled board; affects G4, G8, AC-3.*
- **A2.** The first boards match the KiCad file and the STEP within 0.3 mm, and the panel fold fits as in G9 (custom-pcb check, "Read before ordering" 2). ⚠ *Unconfirmed: measure the first boards before the final spec; affects G1 to G9, NG-2.*
- **A3.** The protector is about 35.3 × 42.7 × 0.33 mm, flat and clear to the edge. ⚠ *Unconfirmed: buy one and measure it, including its corner radius, before the final spec; affects G11, C3, C14, AC-9, D-6.*

## 7. Builder Instructions

Build only while the Status says Ready.

1. Read the whole spec. Ask only what it does not answer, then wait for "go".
2. Produce only the FreeCAD model and its case parts, in `assembly/v2/` (C23). If what you are asked for doesn't fit, stop and say so.
3. First build: finish and check every [must] before any [should]. Run the automated ACs and report them.
4. Use only the Givens and the [mandated] items. Replace a [suggested] item only with a stated reason. List any other number at the top of the build report.
5. Stay inside the Non-Goals.
6. Then iterate with Tirta in the same session, within C18 to C22. For each change: make it, re-check the ACs it can affect, show the result, add the log line (AC-7).
7. Stop and report instead of improvising when: a Given is missing or contradicted by the STEP; a structural wall has to go below 3 mm beyond what §6 allows; a printed part has to touch the panel or the FPC; an AC of the first build still fails after 3 attempts (one attempt = one change + all automated ACs re-run).
8. When Tirta says the design is settled: run AC-8, save, and hand over. Don't write the final spec and don't export for printing.
9. Output: the model files (C23), the change log, and a build report ending with a table: AC → pass/fail → evidence.

## Appendix A: Findings so far

- **Size estimate** (2026-12-17, spec author; the clearances are assumed):
  - Thickness: glass top at Z +0.53 (0.20 gap and 0.33 glass over the panel front) down to the USB-C top at Z −7.295 (G8), 0.20 clearance, 3.00 back wall: **about 11.0 mm**, 11.2 with a 1.76 board. Q3 at 3 mm adds 1.1.
  - Width: 35.3 glass + 2 × 0.20 gap + 2 × 2.15 rim = **about 40.0 mm**, the same as case v1. The board needs only 33.0 + 2 × 0.20 + 2 × 3.00 = 39.4.
  - Length: USB-C end Y +21.24 + 0.20 + 3.00 wall; fold end Y −26.76 − 1.00 bulge − 0.20 − 3.00 wall: **about 55.4 mm**.
  - So about **40 × 55.4 × 11 mm**, against 40.2 × 65.0 × 16.9 for case v1: 15 % shorter and 35 % thinner.
- **What sets each size:** thickness by the XIAO's USB-C (G6) and the 3 mm back wall; width by the glass and its rim, not the board; length by the board, the fold bulge and the walls.
- **The custom-pcb AC-4 figure (7.205 mm) uses the STEP's 1.51 mm board.** With the 1.60 board the stack is 7.295, 0.085 over that spec's 7.21 target; with the fab's +10 % it is 7.455. It matters for the case (C16, AC-12), not for the board's function.
- **Holes and the panel:** each hole is 2.84 mm from the panel glass in Y (Y +18.74 against +15.90, Y −24.26 against −21.42) and 2.50 from the two board edges at its corner. That room sets the front boss size (Q1).
- **Glass over the holes:** centred on the panel (C14), the glass spans Y +15.90 + 2.70 = +18.60 to −24.12, X ±17.65. All four front bosses sit at its edge or under its lip, so with screws from the back nothing shows on the front but the glass, the rim and the plain band above.
- **Antenna:** the XIAO's antenna end faces −Y, about mid-board, behind the panel. The case is plastic; the custom-pcb AC-8 range test (1 m, in case v2) covers it.
