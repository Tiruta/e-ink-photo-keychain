# Spec: Module Assembly and Enclosure (display module + XIAO ESP32C6, back to back, in a 3D-printed case)

Spec version: 0.7 (2026-12-15) · Level: **Full** · Deliverable: **code** · Status: **Ready for the design build — no blocking question; glass size G17 assumed (A5), to be measured before anything is printed**

> Process note (Spec-Driven Prototyping, **with an exception approved by Tirta on 2026-12-12**): normally a build is
> never patched. This one is a design build: after the first full build, the same session may adjust the model at
> Tirta's request (C12 to C16). When the design is settled, a new spec is written from this one plus the change log,
> and a fresh session builds that from scratch. Only that final build is 3D printed. For this build, the exception
> overrides rule 1 in `AGENTS.md` ("a build never patches its own output").

### Changelog
- **0.7 (2026-12-15):** Merged with a second v0.6 written in another session on 2026-12-14 (Tirta's local copy). This spec stays the base, at Tirta's choice; three items come from the other copy: room for the crossing wires in AC-3, a gap between the XIAO and the display board's parts (C8, C25), and a 1.50 mm screw head height (G19). The other copy's conflicting answers (window, snap-fit, pin holes, PETG, 1.5 mm features, loop now) are not taken; Tirta confirmed this spec's answers on all of them on 2026-12-15.
- **0.6 (2026-12-13):** Tirta's answers to every open question (Q6, Q11 to Q15, Q17 to Q25) and to A1, A3, A4. Status set to Ready for the design build.
  - Front: the whole protector shows, its top flush with the frame face, held on a printed lip, with a plastic rim of about 2 mm beside it (C18 to C20, G18, AC-9, AC-10). No plastic over the glass.
  - Case: two printed parts, 3 mm structural walls (thinner allowed for non-structural features, C9, C21), never opened, no heat-set inserts, screws tap straight into the print (C22). Screws may show front or back. FDM with a 0.4 mm nozzle, ABS (C23).
  - Screws: M2.5 button head on both ends of the standoffs (G19). The heads stand 0.23 mm above the panel glass and two sit under the protector (Appendix A).
  - USB-C: a recess round the port so any standard cable fits (C24, AC-5).
  - Area above the picture left blank for v1; the loop comes later (D-7). This is case v1; the rejection triggers are written into the Decision line. Pass/fail thresholds set (AC-1, AC-2, AC-10, AC-11).
  - New D-10: a small test-fit coupon of the glass seat, for ABS shrinkage.
- **0.5 (2026-12-12):** Stage folder `assembly/` set up with its contract; C11 names the output files. Physical items are listed in `_shared/parts.md`. Suggestions already made to Tirta are written into Q13, Q18, Q19 and Q25; none is decided.
- **0.4 (2026-12-12):** Front glass added at Tirta's request: an off-the-shelf tempered glass smartwatch protector (C17, G17, D-9, AC-9, A5, Q25). Q20 is narrowed to what the frame covers. Size comparison in Appendix A.
- **0.3 (2026-12-12):** Workflow exception added at Tirta's request: the builder may adjust the model in the same session, mainly for looks, and the result feeds a new spec for the final, printed build.
  - Process note, C12 to C16, D-8, AC-7, AC-8 and section 7 describe it. AC-2 moves to the printed final build. The Decision line is filled in part (Q24).
- **0.2 (2026-12-12):** Tirta's answers to the first round (Q1 to Q5, Q7 to Q10, Q16).
  - Scope grew: the output is a FreeCAD model of the whole assembly plus a 3D-printable enclosure (D-5, D-6, D-7). Level is Full and the deliverable is `code`, as for the module CAD; section 7 added.
  - The XIAO starts between the two connectors and may cross the standoff tip plane (C5). USB-C comes out of a long side (C6).
  - The link is nine loose, stiff wires about 2 mm thick, soldered flat, bent 180° within an 8 to 10 mm gap (C4, C7, G13 to G16).
  - The XIAO sits in a printed pocket, fixed with hot glue or tape (C8). Walls are 3 mm or more, ideally 5 (C9).
  - New questions Q17 to Q24. Q6 is narrowed to the thread and the front screws.
- **0.1 (2026-12-12):** Initial draft from Tirta's request in chat, `module-cad-SPEC.md` v0.7, and measurements of the XIAO STEP file (C1).

---

## 1. Problem Statement

The display module and the XIAO ESP32C6 are two loose boards joined by wires, and the XIAO has no mounting holes, so nothing fixes one to the other or protects them. We are producing **a FreeCAD model of the full assembly: both boards back to back, the cable space, and a 3D-printable enclosure that holds them**.

**Decision:** This model lets Tirta settle the layout and the look on screen, before the final spec is written and printed. It is case v1 (phase 5 of the plan). The design goes back to the start if the parts don't fit together, the USB-C can't be plugged in, the case breaks in the drop test (AC-11), or the front doesn't pass the flush check (AC-10) or Tirta's look check (AC-6). (Q24)

## 2. Constraints

**Input**
- C1. Reference geometry: `cad/module.FCStd` / `cad/module.step` (display module, spec v0.7) and `cad/Seeed Studio XIAO ESP32-C6.step`. `cad/xiao-nrf52840-plus-v2.step` is a different board and is not an input.
- C2. Coordinate frame: the display module's (`module-cad-SPEC.md` A1). Origin at the active-area centre on the panel front, +Y toward the 9-pin connector (above the picture), −Y toward the FPC fold, the board at −Z.

**Layout**
- C3. [mandated: Tirta's request] The two boards sit back to back: the XIAO's flat side faces the display module's component side.
- C4. [mandated: Tirta's request, "for now"] The only electrical link is the cable from the 9-pin connector: nine loose wires, small gauge, stiff sheath. It leaves past the +Y edge, turns 180° and comes back to the XIAO. (Q3)
- C5. The XIAO sits between the two connector blocks in Y. In Z it may cross the standoff tip plane; the cover makes room for it. It is not placed wholly behind the standoffs. (Q1)
- C6. The XIAO's USB-C comes out of a long side (±X). (Q2)
- C7. Wires are soldered flat to the XIAO pads: no headers, no plug. Some wires have to cross the XIAO to reach the far pad row; the layout leaves their full thickness (G13) above or below it. (Q4)

**Enclosure**
- C8. [suggested] XIAO mounting: a raised pocket in the shape of the XIAO on the back cover. The board goes in, held by hot glue or by tape on top, between the display module and the cover (C25). The tape on its flat side also insulates it from the display board (A1). (Q9, Q10)
- C9. [mandated: Tirta, Q13] Structural walls (the outer shell, and the walls and bosses that carry screws or the USB load) are 3 mm or more. Start at 3 mm. (Q5, Q13, Q21)
- C10. [suggested] The pocket walls and the enclosure wall, not the glue, take the push and pull of the USB plug. (Q10)

- C17. [suggested] The front glass is a ready-made tempered glass screen protector, larger than the display and smaller than the case front. First choice: the clear, flat type for the Apple Watch Ultra 49 mm (G17). Not cut acrylic: it scratches.
- C18. [mandated: Tirta, Q20] The whole protector shows. No plastic covers any part of it: no bezel or ledge stacked over the glass edge.
- C19. [mandated: Tirta, Q20, Q25] The glass sits in a pocket in the front frame, its top flush with the frame's front face, its sticky back on a printed lip round the pocket. The frame beside the glass (the rim) is about 2 mm wide; the 3 mm wall stays under it, so the rim is not a wall under C9. Glass to the case edge with no rim was rejected (2026-12-13): it leaves 1.5 mm side walls and an unprotected glass edge.
- C20. [suggested] Under the glass, the lip sets the glass back 0.20 mm or more from the tallest thing below it (the screw heads, G19), so the glass does not rest on them.
- C21. [mandated: Tirta, Q21] Non-structural features (pocket rims, lips, ribs, the edges of the USB recess) may be thinner than 3 mm, down to 0.80 mm (two lines of a 0.4 mm nozzle).
- C22. [mandated: Tirta, Q15, Q19] Two printed parts: the front frame and the back cover with the XIAO pocket. The case is closed once and never opened. No heat-set inserts: screws go into the standoffs or tap straight into the plastic. Screw heads may show on the front or the back.
- C23. [mandated: Tirta, Q15] Printed by FDM with a 0.4 mm nozzle, in ABS (PETG as the fallback). ABS shrinks by roughly 0.5 to 0.8 % as it cools, which matters only at the glass seat (D-10).
- C24. [suggested] USB-C: the case wall has a rectangular recess round the port, at least 13.00 × 7.50 mm, deep enough that its floor is level with the receptacle's face or behind it. Then the body of any cable that meets the USB-C plug limit (12.35 × 6.50 mm overmold) never touches the case. The thin floor and edges fall under C21. (Q23)
- C25. [suggested] The pocket holds the XIAO with a gap of 0.20 mm or more to the display board's parts (G5, G6); it does not press the board onto them.

**Iteration in the build session** (exception to the no-patching rule)
- C12. Iteration starts only after the first full build exists and its automated ACs have been run and reported. Until then the normal rules apply.
- C13. Allowed: changes Tirta asks for in the session, such as "1 mm lower", "3 mm to the right", a size, a radius, an engraving. The builder may suggest a change but makes it only after Tirta agrees.
- C14. Directions are read as seen from the front, the picture facing the viewer and the cable side up: right = +X, up = +Y, toward the viewer = +Z. If a request could mean two directions (for example "lower" on a side view), the builder asks.
- C15. The boards, the standoffs and the other Givens are real parts and don't change. If a request would break a Given, a [mandated] item or an AC (a wall under 3 mm, an overlap, less cable space), the builder says which one and by how much before changing anything, and Tirta decides.
- C16. [suggested] Keep the enclosure's dimensions in one FreeCAD spreadsheet that drives the model, so a small change is one cell and not a rebuild.

**Repository layout**
- C11. Outputs live in `assembly/` (stage contract `assembly/CONTEXT.md`): `assembly.FCStd`, `assembly.step`, `CHANGES.md` (the D-8 log), `BUILD-REPORT.md`, `check.md`. The build writes no other folder.

**Givens**

Display module values are repeated from `module-cad-SPEC.md` v0.7, with its G-id there written as mG-number in the source column. XIAO values were read from the STEP file with FreeCAD 1.1.4 on 2026-12-12; Tirta confirmed that CAD matches the real board (Q8).

| ID | Quantity | Value | Unit | Source | Status |
|---|---|---|---|---|---|
| G1 | Display board outline | 33.00 (X) × 48.00 (Y); Y +21.24 / −26.76 | mm | mG25, mG27 | measured |
| G2 | Display board back face; standoff tips | Z −2.75; Z −8.75 | mm | mG28, mG36 | measured |
| G3 | Standoffs | 4, hex 5.00 across flats, Ø2.50 bore, 6.00 long, female-female, at X ±14.00, Y +18.74 / −24.26 | mm | mG29, mG36 | measured |
| G4 | Free width between standoffs, any hex rotation | 22.23 (X) × 37.23 (Y) | mm | derived from G3 | derived |
| G5 | Connector blocks, the tallest parts on the board back | both X ±8.25, 3.60 tall; 9-pin Y +16.64 to +21.24, FPC Y −23.06 to −18.46; 35.10 between them | mm | mG30, mG31; Tirta (Q7) | measured |
| G6 | Passives block between the connectors | 20.00 × 26.00 × 1.00 tall | mm | mG41; Tirta (Q7): use the CAD block | stated |
| G7 | XIAO board | 20.95 × 17.78 × 1.25 | mm | XIAO STEP (C1); Tirta (Q8) | measured |
| G8 | XIAO total height, flat side to USB top; length with USB | 4.46; 22.46 (the USB overhangs the board by 1.51) | mm | XIAO STEP (C1); Tirta (Q8) | measured |
| G9 | XIAO heights above its component face | USB 3.21, shield 2.00, buttons 0.53, antenna 0.60 | mm | XIAO STEP (C1) | stated |
| G10 | XIAO bare corners, antenna end | 2 corners, each about 2.0 × 3.1, clear of pads, antenna and U.FL | mm | derived from the XIAO STEP (C1) | derived |
| G11 | XIAO bare corners, USB end | about 2.2 long, but the two buttons sit there, 0.07 from the short edge and 1.0 from the long edges | mm | derived from the XIAO STEP (C1) | derived |
| G12 | Wires needed | 9: five on the D0 to D6 edge (D1 to D5), four on the 5V to D7 edge (GND, 3V3, D10, D8) | – | `_shared/prototype-plan.md`, bench wiring | stated |
| G13 | Wire diameter over the sheath | about 2 | mm | Tirta (Q3) | stated |
| G14 | Seated plug past the 9-pin connector's outer face | about 1, within the connector's own width and height | mm | Tirta (Q3) | stated |
| G15 | Gap the 180° bend needs | 8 minimum, 10 accepted; read as outside to outside of the wire (A3) | mm | Tirta (Q3) | stated |
| G16 | Extra length past the +Y board edge for plug and bend | about 10 | mm | Tirta (Q3) | stated |
| G17 | Front glass, Apple Watch Ultra 49 mm protector | about 35.3 (X) × 42.7 (Y) × 0.33, rounded corners (radius unknown) | mm | size: one retail listing (Spigen, 1.39 × 1.68 in); thickness: Supershieldz listing; both 2026-12-12 | assumed (A5) |
| G18 | Rim beside the glass, on the long sides | about 2 (40.0 case − 35.3 glass − 2 × 0.20 gap, halved = 2.15) | mm | Tirta (Q25), drawing of 2026-12-13 | stated |
| G19 | Standoff screws, both ends | M2.5 button head (ISO 7380): head Ø4.70 × 1.50 tall | mm | Tirta (Q6); ISO 7380 gives 4.70 × 1.38 at most, vendor listings (Accu, Zoro, 2026-12-14) give 1.50 tall: the larger is used | stated |
| G20 | USB-C plug overmold limit | 12.35 (W) × 6.50 (H) | mm | USB Type-C Cable and Connector Specification (USB-IF) | stated |

## 3. Deliverables

- **D-1** [must] The position and orientation of both boards in one assembly.
- **D-2** [must] A way to clamp the XIAO, which has no mounting holes.
- **D-3** [must] The space reserved at the 9-pin end (+Y) for the plug and the cable bend.
- **D-4** [should] The enclosure and the boards are held together through the display module's standoffs, with no other fasteners. Glue or tape is allowed for the XIAO only (C8).
- **D-5** [must] One FreeCAD model holding the whole assembly: display module, XIAO, cable space and every enclosure part.
- **D-6** [must] A 3D-printable enclosure around the assembly, longer toward the cable side (+Y).
- **D-7** [must] The area above the picture stays a plain, blank surface in v1. The keychain loop is added in a later version; keep the area free of features so it can go there. (Q18)
- **D-8** [must] A change log of the iterations, complete enough to write the final spec from it without opening the model.
- **D-9** [must] A hard, scratch-resistant glass front over the picture, seated flush in the front frame (C17 to C20).
- **D-10** [should] A separate small test-fit coupon in the same model: only the glass pocket, lip and rim, cut from the front frame, about 1.5 mm thick. When the final build is printed, the coupon goes first and is fitted with the real glass, to check the ABS shrinkage (C23).

## 4. Acceptance Criteria

Thresholds were proposed by the assistant on 2026-12-13 and accepted by Tirta (Q14).

- **AC-1** (D-1, D-2, D-5, D-6) No two parts of the assembly overlap. Printed parts keep 0.20 mm or more from the boards and from each other, except where they are meant to touch (the screws, the pocket floor, the glass lip).
- **AC-2** (D-2, D-4, C10) Judged on the printed final build, not on this one. Plug a USB-C cable in and pull it out 10 times by hand: the XIAO does not move in its pocket, and the plug reaches full depth every time.
- **AC-3** (D-3, C4) The model holds a clear space at the +Y end for nine wires of G13 bent 180° within G15, with the plug seated (G14), and G13 of room over the XIAO for the crossing wires (C7).
- **AC-4** (D-6, C9, C21) No structural wall is thinner than 3.00 mm and no other feature thinner than 0.80 mm, measured on the model.
- **AC-5** (D-6, C6, C24) A box of G20's size, on the USB axis, from the receptacle face outward, touches no printed part.
- **AC-6** (D-6, D-7, D-9) Bench gate, Tirta: accepts or rejects the look of the model at the end of the iterations.
- **AC-7** (D-8, C13, C15) The change log has one line per accepted change: number, what Tirta asked, the part and dimension, old value → new value in mm, and any AC or constraint Tirta chose to relax. Every logged final value equals the value in the saved model.
- **AC-8** (D-5, D-6, C12) After the last change, all automated ACs are run again on the saved model and reported, not only those the last change touched.
- **AC-9** (D-9, C17 to C20) The front frame has a pocket for the glass at G17 plus a 0.20 mm gap per side, the glass covers the whole 27.00 × 27.00 mm picture, no plastic lies in front of the glass, and the glass back clears every screw head by 0.20 mm or more.
- **AC-10** (D-9, C19) On the model, the glass top is level with the frame face (0.00 mm). On the printed final build, the step between them is 0.15 mm or less and the gap round the glass 0.30 mm or less, by caliper or feeler gauge.
- **AC-11** (D-6) Judged on the printed final build. Five drops from 1.0 m onto a hard floor, on the front, the back, a long side and two corners: no crack in the case or the glass, the glass stays stuck, the parts stay closed and the keychain still updates.

## 5. Non-Goals

- NG-1. **No board-to-board connector or custom PCB.** Wires only, for now (C4). The custom PCB is phase 6 of the plan.
- NG-2. **No print from this build.** The model that gets printed is the final build, made from the new spec.

## 6. Open Questions / Assumptions

### Questions (answered 2026-12-12)
- **Q1. Where the XIAO sits.**
  - **Answer:** not forced into the 6 mm gap, which is too tight for printed parts, and not wholly behind the standoffs: it may cross the tip plane and the cover adjusts. → C5
- **Q2. USB-C direction.**
  - **Answer:** a long side, if it fits better that way. It does: at the +Y end it would share the cable bend, at the −Y end it passes the FPC fold. → C6
- **Q3. Cable.**
  - **Answer:** loose, small-gauge wires with a very stiff sheath, about 2 mm thick. Plug sticks out about 1 mm within the connector's outline. 180° bend in an 8 mm gap at least, 10 mm is fine. The bend adds about 10 mm to the length. Connector pitch does not matter. → C4, G13, G14, G15, G16
- **Q4. Cable at the XIAO end.**
  - **Answer:** soldered flat; some wires end up on the other side of the XIAO, which then sits above or below them. → C7
- **Q5. Scope and deliverable.**
  - **Answer:** a FreeCAD model with the full assembly and a 3D-printer-friendly enclosure. What it decides is still open (Q24). → D-5, D-6, C9
- **Q7. Passives height.**
  - **Answer:** nothing there is taller than the connectors; use the 1.00 mm block already in the CAD. → G5, G6
- **Q8. Real XIAO against its CAD.**
  - **Answer:** measured, the CAD is accurate; no headers or connectors added. → G7, G8, A2
- **Q9. What the clamp may touch.**
  - **Answer:** a raised pocket in the XIAO's shape, with the board pressed between the display module and the clamp. → C8
- **Q10. What takes the USB push and pull.**
  - **Answer:** the pocket, with hot glue or tape. Letting the walls rather than the glue take the load is a suggestion added here. → C8, C10
- **Q16. Standoffs only.**
  - **Answer:** glue or tape is fine for the XIAO. The keychain loop moved to Q18. → D-4

### Questions (answered 2026-12-13)
- **Q6. Screws.**
  - **Answer:** M2.5 on both ends of the standoffs, button head. → G19, C20
- **Q11. Antenna.**
  - **Answer:** no range test beyond "the system works": it is used hand to hand, in a plastic case. The ceramic antenna stays. → AC-11 (the keychain still updates)
- **Q12. Access.**
  - **Answer:** BOOT, RESET and the LED need not be reachable or visible when closed. → C22
- **Q13. Size limit.**
  - **Answer:** about 40 × 65 × 18 mm is acceptable; start with 3 mm walls. → C9
- **Q14. Pass or fail.**
  - **Answer:** the proposed thresholds are accepted. → AC-1, AC-2, AC-10, AC-11
- **Q15. How it is printed.**
  - **Answer:** FDM, 0.4 mm nozzle, ABS (some shrinkage expected; PETG otherwise). Never opened; no heat-set inserts; screws go straight into the print where needed. → C22, C23, D-10
- **Q17. Bend gap, outside or inside.**
  - **Answer:** outside, including the thickness of the wires bent together. → G15, A3
- **Q18. Area above the picture.**
  - **Answer:** blank for now; a keychain loop comes later. → D-7
- **Q19. How it opens.**
  - **Answer:** two parts to start with. Screws may show on the front or the back. → C22
- **Q20. Front.**
  - **Answer:** show the whole glass, as close to one surface with the case as possible; no glass under the print, no stacked bezel. → C18, C19
- **Q21. What counts as a wall.**
  - **Answer:** 3 mm is for structural items only; smaller features may be thinner. → C9, C21
- **Q22. Wire routing.**
  - **Answer:** accepted as suggested: USB at −X, the four-wire row crossing over the shield. → C6, C7
- **Q23. USB plug body.**
  - **Answer:** any cable must fit, with no cable "too big". → C24, G20, AC-5
- **Q24. Decision and place in the plan.**
  - **Answer:** case v1. Rejected if it doesn't fit, the USB can't be reached, it breaks easily when dropped, or it doesn't look seamless enough. → Decision line, AC-6, AC-10, AC-11
- **Q25. Front glass.**
  - **Answer:** on a printed lip. The glass meets the case flush. Shown two layouts on 2026-12-13, Tirta chose "flush, with a rim" (rim about 2 mm) over "glass to the case edge". → C19, G18

### Open questions

None blocking. The glass size (A5) has to be measured before anything is printed, not before the design build.

### Assumptions (treat as true until changed)
- **A1.** ✅ *Confirmed (2026-12-13).* The XIAO's flat side needs electrical insulation from the display board's parts, and the tape of C8 does this job.
- **A2.** ✅ *Confirmed (Q8).* The STEP file matches the XIAO ESP32C6 on the bench.
- **A3.** The wires leave the 9-pin connector at half its height. The outside measurement of G15 is confirmed (Q17). ⚠ *Unconfirmed: the exit height; a photo of the seated plug settles it; affects AC-3.*
- **A4.** ✅ *Confirmed (2026-12-13).* The 6 mm standoffs stay.
- **A5.** The Apple Watch Ultra protector measures about 35.3 × 42.7 mm, is flat, and is clear to the edge. ⚠ *Unconfirmed: Tirta buys one and measures it before the build; affects G17, G18, C17, AC-9, D-10. Not needed for the design build: G17 is one cell of the C16 spreadsheet.*

## 7. Builder Instructions

Build only while the Status says Ready.

1. Read the whole spec. Ask only what it does not answer, then wait for "go".
2. Produce only the FreeCAD assembly and its enclosure. If what you are asked for doesn't fit, stop and say so.
3. First build: finish and check every [must] before starting any [should]. Run the automated ACs and report them.
4. Use only the Givens and the [mandated] items. Replace a [suggested] item only with a stated reason. List any other number at the top of the build report.
5. Stay inside the Non-Goals.
6. Then iterate with Tirta in this same session, within C12 to C16. For each change: make it, re-check the ACs it can affect, show the result, add the log line (AC-7). Don't redesign parts nobody asked about.
7. Stop and report instead of improvising when: a Given is missing or contradicted; a structural wall has to go below 3 mm to fit (C9); the cable space of AC-3 doesn't fit; an AC of the first build still fails after 3 attempts (one attempt = one change + all automated ACs re-run); a request would move the boards relative to each other or change how the case opens, because that is a layout change and may belong in the spec.
8. When Tirta says the design is settled: run AC-8, save, and hand over. Don't write the final spec and don't export for printing.
9. Output: the model files (C11), the change log, and a build report ending with a table: AC → pass/fail → evidence.

## Appendix A: Findings so far

- **The cable bend sets the thickness, not the XIAO** (2026-12-12). The wires are assumed to leave at half the connector's height (top of wire at Z −3.55). Passives (1.00) and XIAO (4.46) take 5.46 of the depth behind the board.

  | Bend gap | Back cover inner face | Past the standoff tips | Depth behind the board | Left after passives and XIAO | Total, 3 mm walls | Total, 5 mm walls |
  |---|---|---|---|---|---|---|
  | 8, outside | Z −11.55 | 2.80 | 8.80 | 3.34 | 17.55 | 21.55 |
  | 10, outside | Z −13.55 | 4.80 | 10.80 | 5.34 | 19.55 | 23.55 |
  | 8, inside | Z −15.55 | 6.80 | 12.80 | 7.34 | 21.55 | 25.55 |
  | 10, inside | Z −17.55 | 8.80 | 14.80 | 9.34 | 23.55 | 27.55 |

- **Outline** (0.5 mm clearance per side, 1 mm at the FPC fold, 10 mm at the cable end; the clearances are assumed): 40.0 × 65.0 with 3 mm walls, 44.0 × 69.0 with 5 mm walls.
- **Nine wires side by side** are 18.0 mm wide at 2 mm each, wider than the 16.50 connector, so they fan out or stack. They still pass between the standoffs (22.23).
- **Forcing the XIAO into the 6 mm gap** leaves 0.54 mm (6.00 − 1.00 − 4.46): rejected in Q1.
- **Screw heads under the glass** (2026-12-13). With the glass centred on the picture (Y ±21.35), the two standoffs at Y +18.74 are under it: their button heads (G19, Ø4.70 at X ±14.00, so X 11.65 to 16.35) sit inside the glass (X up to 17.65). The heads are 1.50 tall against 1.15 for the panel glass, so they set the glass height (C20), and they will be visible through clear glass. A protector with a black printed border would hide them and the panel's own border; the plain clear one does not.
- **Front glass candidates** (2026-12-12). The panel glass is 31.80 × 37.32, the picture 27.00 × 27.00, the case front about 40 × 65. Sizes come from shop listings, not from measurement.

  | Protector for | Listed size | Covers the picture | Covers the panel glass |
  |---|---|---|---|
  | Apple Watch Ultra 49 mm | about 35.3 × 42.7 | yes, 4.2 and 7.8 to spare per side | yes, 1.8 and 2.7 to spare per side |
  | GoPro HERO13 front screen | 30 × 40, used upright | yes, 1.5 to spare at the sides | no, 0.9 short per side in X |
  | Apple Watch 40 mm | about 30.2 × 35.8 | yes, 1.6 to spare at the sides | no; Apple's smaller watches also have a curved front |
  | GoPro HERO9 to 12 front screen | 30 × 30 | yes, 1.5 all round | no |

  The Ultra display itself is 31.9 × 39.1 (410 × 502 pixels at 326 per inch, Apple's specifications), close to this panel. Universal watch glasses were only found in round shapes.
