# Spec: Display Module CAD (Waveshare 1.54" e-Paper Module (E), FreeCAD reference model)

Spec version: 0.8 (2026-12-16) · Level: **Full** · Deliverable: **code** · Status: **Ready for a v1 build**

> Process note (Spec-Driven Prototyping): this spec is the only artifact we keep. Fix problems by editing this
> spec, then rebuild from scratch in a fresh session. Do not patch the output.

### Changelog
- **0.8 (2026-12-16):** Tirta confirmed that the ribbon's contact pads are on the same face as the screen (Q23). Earlier versions put them toward the PCB and the stiffener away from it, so the model needs a rebuild.
  - G19, G39, G40, C12, AC-5 and AC-6: after the fold the contacts face away from the PCB and the stiffener faces it, resting on the PCB back.
  - So the tail sits 0.20 further from the PCB (base Z −3.05 to −2.95), the bend's centreline radius is 1.05, the tail ends at Y −18.90 (was −18.78) and the insertion depth is 4.16 (was 4.28).
  - G17 (pin 1 at −X) and both connector blocks are unchanged. C15 and Appendix A carry the new path numbers.
- **0.7 (2026-12-07):** Tirta added a placeholder block for the passive components on the board back: `KeepOut_Passives`, 20 (X) × 26 (Y) × 1 mm, centred between the two connector blocks (G41, Q22). Everything else is unchanged and confirmed accurate. The v0.5 model lacks the block, so it needs a rebuild.
  - C5 and C8 add the object; AC-8 checks it; AC-11 exempts it inside `KeepOut_Back`. It clears both connector blocks by 4.55 mm, the spacers by 1.11 mm in X, and the FPC tail by 4.87 mm in Y.
  - Q21 is skipped here because `module-cad-openscad-SPEC.md` (forked from 0.6) already uses it.
- **0.6 (2026-12-06):** The decisions the v0.5 build had to make (E1 to E4 in `cad/BUILD-REPORT.md`) are in the spec now. Tirta accepted them as defaults before that build. No v0.5 dimension changed, so the v0.5 model stays valid.
  - FPC X placement, the stiffener and the contact build-up are Givens (G38 to G40, Q18, Q19); AC-5 and AC-6 check them.
  - AC-11 names its exemptions in full (Q20): the spacers, the FPC bend and the FPC tail sit inside `KeepOut_Back`, and the whole FPC tail sits in `Conn_FPC24`.
  - `cad/CONTEXT.md` lists AC-12 and AC-13 among the automated ACs (E5).
- **0.5 (2026-12-06):** Tirta corrected the 9-pin footprint to 16.50 (X) × 4.60 (Y); `Conn_FPC24` follows (G30, G31, Q16). The blocks still clear the spacers, now by 2.86 mm in X.
  - With the 4.60 depth, the FPC tail ends 0.32 mm inside `Conn_FPC24`'s inner face, so the 0.4 overshoot is gone and A8 is withdrawn (AC-5, §7).
- **0.4 (2026-12-06):** Q16 answered: the 9-pin block is about 15 (X) × 4 (Y) mm, and `Conn_FPC24` takes the same footprint (G30, G31). Both clear the corner spacers by 3.6 mm in X.
  - Path check with the 4 mm depth: the FPC tail (4.28 mm insertion) ends 0.28 mm past `Conn_FPC24`'s inner face. Accepted as modelled, not a contradiction (A8, AC-5, §7 step 7).
  - Status set to Ready for a v1 build.
- **0.3 (2026-12-06):** Tirta's confirmations.
  - A6 confirmed: the fold is designed flush with the board edge; the real part bulges up to about 1 mm past it, unmeasured, and Tirta will bend it back for the case (G34). Not modelled.
  - Both connector blocks take the 9-pin block's footprint, as a keep-out (G30); the 9-pin block's outer face is flush with the +Y edge (G31). Its footprint numbers are still open (Q16, narrowed).
  - PCB thickness measured at 1.60 (G37, Q17), so A7 is confirmed: tape gap 0.30, blocks stand 3.60 off the PCB back.
  - Spacers are hex, 5.00 across flats (G36, A4, AC-13). A3 and A5 confirmed.
- **0.2 (2026-12-06):** Tirta's caliper measurements and decisions (Q5 to Q15).
  - Board filled in: 33 × 48 PCB, centred under the panel (G25, G27); 2.75 mm panel front to PCB back (G28); R2.5 corners with Ø2.5 holes concentric (G29); 2 mm × 16.5 mm FPC notch (G35); four 6 mm spacers as separate bodies (G36, US-8).
  - FPC folds round the notched short edge, flush with the board outline (G34). Both connectors are on the back as blocks reaching 5.2 mm from the PCB front (G30, G31); the 9-pin is the tallest part (G33).
  - Ledge = 3.54 mm (G23). FPC is 12.5 mm wide all the way (G21).
  - Dropped, not visible on the assembled module: the driver IC (G22, `Panel_IC`), the back square (G24). The BS switch was not measured; it falls inside `KeepOut_Back` (`Switch_BS` dropped).
  - Deliverable stays `code` (Q14). Case v1 keeps the panel on the Waveshare board (Q15). A1 frame and the 0.3 mm flip criterion approved.
  - New: A4 to A7, Q16 (block footprints, blocking), Q17 (PCB thickness).
- **0.1 (2026-12-06):** Initial draft from the datasheet (`waveshare-1in54e/1.54inch_e-Paper_(E).pdf`, mechanical drawing on PDF page 7), the module schematic, the Waveshare product page (module outline only) and the 2026-12-06 scoping chat (Q1 to Q4).

---

## 1. Problem Statement

Case v1 and, later, the custom PCB are designed around the display, but the only geometry we have is a 2D datasheet drawing of the raw panel, with no numbers at all for the Waveshare driver board it is mounted on. A wrong guess here becomes a case that doesn't close or an FPC connector in the wrong place. We are producing **a dimensioned FreeCAD model of the 1.54" e-Paper Module (E) as it sits on the bench: raw panel, FPC folded behind it, the driver board and its spacers, exported as STEP**.

**Decision:** This model lets Tirta design case v1 (window, pocket depth, board and spacer clearance; an ESP32 board joins it in the case later) and place the phase-6 FPC connector without re-measuring the part. It is wrong, and gets rebuilt, if any AC-10 comparison with the real module is off by more than 0.3 mm (approved 2026-12-06).

## 2. Constraints

**Language & libraries**
- C1. [mandated: the tool available to the builder] Build only through the FreeCAD MCP tools (`mcp__freecad__*`) against a running FreeCAD. No hand-written `.FCStd` XML, no other CAD tool.
- C2. Record the FreeCAD version (`get_freecad_version`) at the top of the build report.

**Input**
- C3. Every dimension comes from the Givens table below. The datasheet drawing (PDF page 7) may be opened only to resolve which edge a Given refers to; when a Given and the drawing disagree, the Given wins and the disagreement goes in the build report.

**Output**
- C4. Files: `cad/module.FCStd` and `cad/module.step` (STEP AP214), plus `cad/BUILD-REPORT.md` and `cad/check.md`. Nothing else is written (Q4).
- C5. One FreeCAD document, one solid object per part, named exactly: `Panel_Glass`, `Panel_Ledge`, `Panel_AA`, `FPC`, `FPC_Stiffener`, `FPC_Contacts`, `PCB`, `Conn_FPC24`, `Conn_9pin`, `KeepOut_Back`, `KeepOut_Passives`, `Spacer_TL`, `Spacer_TR`, `Spacer_BL`, `Spacer_BR` (T/B = +Y/−Y, L/R = −X/+X). Mounting holes and the notch are cut from `PCB`, not separate objects.
- C6. Units mm. Coordinate frame per A1.

**Behaviour**
- C7. Model nominal values only. Tolerances in the Givens are recorded, not applied.
- C8. Components are the C5 boxes. `KeepOut_Passives` (G41) marks where the passive components sit; everything on the board back is covered by `KeepOut_Back` (G33).

**Repository layout**
- C9. Outputs live in `cad/` (stage contract `cad/CONTEXT.md`). The build writes no other folder. Nothing in `cad/` is git-ignored; the `.FCStd` is rebuilt from scratch for each spec version, never edited in place.

**Givens**

Frame: A1. "Front" = the viewing side. "Bottom edge" = the glass edge the FPC leaves from (−Y). "Back" of the PCB = the side away from the panel. Tirta's measurements were taken with calipers on 2026-12-06.

| ID | Quantity | Value | Unit | Source | Status |
|---|---|---|---|---|---|
| G1 | Glass outline, X (width) | 31.80 ±0.1 | mm | datasheet §3 + drawing "TFT OD" | stated |
| G2 | Glass outline, Y (height, FPC side at bottom) | 37.32 ±0.1 | mm | datasheet §3 + drawing | stated |
| G3 | Panel total thickness, without protective film | 0.85 ±0.15 | mm | drawing side view; §3 table says 0.85 | stated |
| G4 | Active area | 27.00 × 27.00 | mm | datasheet §3; = 240 px × 0.1125 mm | stated |
| G5 | AA top edge to glass top edge | 2.40 | mm | drawing | stated |
| G6 | AA left/right edge to glass left/right edge | 2.40 each | mm | drawing gives the right one; (31.8 − 27.0)/2 = 2.40 | stated |
| G7 | AA bottom edge to glass bottom edge | 7.92 | mm | derived: G2 − G5 − G4 | stated |
| G8 | Glass edges in frame A1 | X ±15.90; Y +15.90 / −21.42 | mm | derived from G1, G4–G7 | stated |
| G9 | Unspecified tolerance on the drawing | ±0.20 | mm | drawing note 5 | stated |
| G10 | FPC length, glass bottom edge to tail end, laid flat | 14.30 ±0.3 | mm | drawing | stated |
| G11 | FPC width at the contacts | 12.50 ±0.1 | mm | drawing | stated |
| G12 | FPC right edge to glass right edge (front view) | 9.59 ±0.3 | mm | drawing; puts the FPC at X −6.19 to +6.31 (centre +0.06) | stated |
| G13 | Contacts: count, pitch | 24, 0.50 | –, mm | drawing + pin table | stated |
| G14 | Contact span, centre of pin 1 to centre of pin 24 | 11.50 ±0.1 | mm | drawing; = 23 × 0.5 | stated |
| G15 | Contact width | 0.30 ±0.03 | mm | drawing | stated |
| G16 | Contact length from tail end | 3.20 ±0.2 | mm | drawing (bottom view gives (3.1) as reference) | stated |
| G17 | Pin 1 position | −X; the fold is about an X-parallel line, so it stays at −X after folding | – | drawing labels "1" and "24" | stated |
| G18 | FPC thickness over the stiffener | 0.30 ±0.03 | mm | drawing side view | stated |
| G19 | Stiffener: material, length from tail end, side; contact face | PI, 6.0 ±0.3, the side opposite the contacts. Laid flat as drawn, the contacts are on the screen face and the stiffener on the back face | mm | drawing: contacts in the front view, stiffener in the bottom view; face confirmed by Tirta (Q23) | stated |
| G20 | FPC base thickness (no stiffener) | 0.10 | mm | not in drawing; Tirta accepted (A3) | stated |
| G21 | FPC width along its whole length | 12.50 (no taper at the glass) | mm | Tirta, measured (Q12) | measured |
| G22 | Driver IC on the ledge | dropped: not visible on the module | – | Q12 | — |
| G23 | Ledge: glass bottom edge to the edge of the display film | 3.54 | mm | Tirta, measured (Q11); modelled at full panel thickness (A5) | measured |
| G24 | Square feature on the panel back | dropped: hidden by the PCB | – | Q13 | — |
| G25 | PCB outline | 33.00 (X) × 48.00 (Y) ±0.3, the 33 mm edges are the short edges at ±Y | mm | Waveshare product page; Tirta (Q6); ±0.3 because the edges are panel break-offs | measured |
| G26 | PCB corners | R2.50 (Ø5 fillet) on all four | mm | Tirta (Q8) | measured |
| G27 | Panel position on the PCB | centred in X and Y: margins 0.60 (X) and 5.34 (Y) each side; PCB Y +21.24 / −26.76 | mm | Tirta (Q7); derived from G1, G2, G25 | measured |
| G28 | Panel front to PCB back; tape gap | 2.75; 0.30 | mm | Tirta (Q7); gap derived: 2.75 − 0.85 − 1.60 | measured |
| G29 | Mounting holes | 4, Ø2.50, each concentric with its corner fillet: centres 2.50 in from both edges, X ±14.00, Y +18.74 / −24.26 | mm | Tirta (Q8); positions derived from G25, G26 | measured |
| G30 | FPC connector block (`Conn_FPC24`) | on the PCB back at the −Y edge, centred in X, its outer face 3.70 in from the PCB outline edge (A6), back face 5.20 from the PCB front face (3.60 off the PCB back); same footprint as `Conn_9pin` (16.50 × 4.60), as a keep-out (the real connector is smaller): X −8.25 to +8.25, Y −23.06 to −18.46 | mm | Tirta (Q9, Q16) | measured |
| G31 | 9-pin interface block (`Conn_9pin`) | on the PCB back at the +Y edge, centred in X, outer face flush with the PCB edge (Y +21.24), back face 5.20 from the PCB front face (3.60 off the PCB back); footprint 16.50 (X) × 4.60 (Y): X −8.25 to +8.25, Y +16.64 to +21.24 | mm | Tirta (Q9, Q16, corrected in 0.5) | measured |
| G32 | BS switch | dropped: not measured; inside `KeepOut_Back` | – | Q9 | — |
| G33 | Tallest part on the PCB back | the 9-pin block (G31) | – | Tirta (Q10) | measured |
| G34 | FPC fold | round the −Y short edge, centred, through the notch (G35); outside of the fold 2.0 past the notch bottom, flush with the PCB outline at Y −26.76. The real fold bulges up to about 1 mm further (Tirta's estimate, not measured); it is not modelled, and Tirta bends it back for the case | mm | Tirta (Q5, A6) | measured |
| G35 | PCB notch at the −Y edge | centred in X, 16.50 wide, 2.00 deep (notch bottom at Y −24.76) | mm | Tirta (Q9) | measured |
| G36 | Spacers | 4, female-female, hex 5.00 across flats (5.77 across corners), Ø2.50 bore, 6.00 long, on the PCB back, coaxial with the G29 holes; two flats parallel to X (A4) | mm | Tirta (Q8, A4) | measured |
| G37 | PCB thickness | 1.60 | mm | Tirta (Q17) | measured |
| G38 | FPC X range; contact placement | The whole FPC (glass, fold, tail) spans X −6.19 to +6.31 (G11, G12; centre +0.06). The 24 contacts are centred on that width: pin 1 centre X −5.69, pin 24 centre X +5.81. G34's "centred" is read to within this 0.06 | mm | Tirta (Q18); derived from G11, G12, G14 | decided |
| G39 | Stiffener (completes G19) | 12.50 wide (= G21), 0.20 thick (= G18 − G20), 6.00 long from the tail end (Y −24.90 to −18.90), on the PCB-facing face of the tail, resting on the PCB back: Z −2.95 to −2.75 | mm | Tirta (Q19, Q23); derived from G10, G18 to G21, G28 | decided |
| G40 | Contact thickness | 0.035, on the face of the tail away from the PCB (G19), recessed into the 0.10 base (24 pockets in `FPC`) so the thickness over the stiffener stays G18: Z −3.05 to −3.015 | mm | Builder's choice (the drawing gives none), accepted by Tirta (Q19); face per Q23 | decided |
| G41 | Passive-component block (`KeepOut_Passives`) | 20.00 (X) × 26.00 (Y) × 1.00 (Z), a placeholder keep-out for the passives. Its short edge is parallel to the board's short (33 mm) edge. Centred in X, and in Y between the two connector blocks: X −10.00 to +10.00, Y −13.91 to +12.09 (centre −0.91), Z −2.75 to −3.75 (on the PCB back) | mm | Tirta (Q22); position derived from G30, G31 | measured |

**Method**
- C10. [suggested] Put every Given in one FreeCAD spreadsheet (`Params`, one alias per G-id, e.g. `G1_glass_x`) and drive sketches from it, so the AC script and a reader can see every number in one place.
- C11. [suggested] `Panel_AA` is a 27.00 × 27.00 body occupying the top 0.05 mm of the stack, with `Panel_Glass` pocketed under it; `Panel_Ledge` is the 31.80 × 3.54 strip at the bottom edge, full panel thickness (A5). Together they make the 31.80 × 37.32 × 0.85 envelope, and the AA and film outlines survive STEP export.
- C12. [suggested] FPC path (A6): leave the glass bottom edge with the FPC's contact face (the screen face, G19) flush with the glass back face (Z −0.85), run straight in −Y, bend 180° so the outside of the fold reaches Y −26.76, and run back in +Y with the contact face now away from the PCB and the stiffener resting on the PCB back plane (Z −2.75), so the tail's base is at Z −3.05 to −2.95 and the bend's centreline radius is 1.05. Enter `Conn_FPC24` through its outer face. The unfolded centreline length is G10; what is left after the outer face is the insertion depth (about 4.2 mm with G20, G37).
- C13. [suggested] Give each object a distinct colour (glass grey, AA white, FPC amber, PCB the real board colour, spacers brass, keep-outs transparent red) so screenshots can be read at a glance.
- C14. [suggested] `KeepOut_Back`: the PCB back outline (fillets and notch included) extruded from the PCB back to the 9-pin block's back face.

**Rejected approaches (do not retry)**
- C15. Fold reaching 2.0 past the PCB outline (Y −28.76): leaves only 0.16 mm of FPC to go into the connector, less than the 3.20 contact length (G16), so it can't be how the part sits (path check of 2026-12-06, redone 2026-12-16, Appendix A).

## 3. User Stories

- **US-1** [must] As the case designer, I get the raw panel (glass, AA, front ledge) at its datasheet position, so the case window and pocket can be drawn against it.
- **US-2** [must] As the case designer, I get the FPC folded behind the panel the way it sits on the module, with its stiffener, so the case leaves room for the fold.
- **US-3** [must] As the case designer, I get the driver PCB with its outline, corner fillets, notch, thickness, holes and the panel's position on it.
- **US-4** [must] As the case and PCB designer, I get the FPC connector and the 9-pin interface as blocks, a block marking the passive components and a back-side keep-out, at their measured places.
- **US-5** [must] As the PCB designer (phase 6), I get the 24 FPC contacts at true pitch and pin-1 position, so a board connector can be placed against them.
- **US-6** [must] As anyone, I can open `cad/module.step` in another CAD tool and get the same parts.
- **US-8** [must] As the case designer, I get the four 6 mm spacers as separate bodies, so the case's screw bosses can be drawn against them.
- **US-7** [should] As a reader, I can trace every dimension in the model back to a G-id (C10).

## 4. Acceptance Criteria

All automated ACs are measured on the built model with the MCP tools (bounding boxes, `inspect_object`), threshold ±0.01 mm against the Given: this checks the modelling, not the part.

- **AC-1** (US-1) `Panel_Glass` + `Panel_Ledge` + `Panel_AA` bounding box: X 31.80, Y 37.32, Z 0.85.
- **AC-2** (US-1, C6) Glass edges at X = ±15.90, Y = +15.90 and −21.42; front face at Z = 0 (G8).
- **AC-3** (US-1) `Panel_AA`: 27.00 × 27.00, centred on X = 0, Y = 0, front face at Z = 0.
- **AC-4** (US-1) `Panel_Ledge`: 31.80 × 3.54, from Y −21.42 to −17.88 (G23).
- **AC-5** (US-2) FPC unfolded centreline length from the glass bottom edge to the tail end = 14.30 (G10), computed and shown in the build report; outside of the fold at Y −26.76 (G34); insertion depth into `Conn_FPC24` stated and ≥ 3.20 (G16); tail end at Y −18.90 ±0.01, inside `Conn_FPC24` (0.44 short of its inner face at Y −18.46); `FPC_Stiffener` 12.50 × 6.00 × 0.20 at the tail end, on the PCB-facing face, Z −2.95 to −2.75 (G39).
- **AC-6** (US-5) `FPC_Contacts`: 24 solids, centre-to-centre pitch 0.50, pin 1 to pin 24 = 11.50, each 0.30 × 3.20, pin 1 at −X (G17), pin 1 centre at X −5.69 and pin 24 centre at X +5.81 (G38), each 0.035 thick from Z −3.05 to −3.015, on the face away from the PCB (G40).
- **AC-7** (US-3) `PCB`: bounding box X 33.00, Y 48.00, Z = G37, back face at Z −2.75 (G28); four R2.50 corners; four Ø2.50 holes at G29; notch per G35; glass centred on the PCB (G27).
- **AC-8** (US-4) `Conn_FPC24`, `Conn_9pin`: centred in X, back faces at 5.20 from the PCB front face, positions and footprints per G30, G31, Q16; `KeepOut_Passives` 20.00 × 26.00 × 1.00 at X −10.00 to +10.00, Y −13.91 to +12.09, Z −2.75 to −3.75 (G41); `KeepOut_Back` per C14.
- **AC-9** (US-6) `cad/module.step` re-imported into a new document: same solid count and every bounding box within 0.01 of the source.
- **AC-10** (US-1/2/3/4/8) Bench gate, Tirta: front, back and side screenshots of the model next to photos of the real module; any feature visibly off, or off by more than 0.3 mm on a caliper re-check of 3 dimensions Tirta picks, fails it.
- **AC-11** (US-1/2/3/4/8) No two solids overlap (pairwise common volume < 0.001 mm³), except these pairs: `KeepOut_Back` with `Conn_FPC24`, `Conn_9pin`, `KeepOut_Passives`, `Spacer_TL`, `Spacer_TR`, `Spacer_BL`, `Spacer_BR`, `FPC`, `FPC_Stiffener` and `FPC_Contacts` (it encloses them, or the FPC bend and tail pass through it); and `FPC`, `FPC_Stiffener` and `FPC_Contacts` with `Conn_FPC24` (the tail inside the connector). `validate_document` reports no invalid shapes.
- **AC-12** (US-7) Every G-id the model uses has an alias in the `Params` spreadsheet with the Given's value; the build report lists any G-id left out and why.
- **AC-13** (US-8) Four spacers: hex 5.00 across flats, Ø2.50 bore, 6.00 long, axes on the G29 hole centres, from Z −2.75 to −8.75.

## 5. Non-Goals

- NG-1. **No case, bezel, lens or clearance offsets.** Those belong to the case v1 spec.
- NG-2. **No flat-FPC variant.** Only the folded pose (Q3).
- NG-3. **No detailed component models** (resistors, capacitors, ICs, header pins, BS switch): the C5 blocks plus the keep-out.
- NG-4. **No STL, TechDraw drawings or renders** (Q4).
- NG-5. **No tolerance or worst-case variants.** Nominal only (C7).
- NG-6. **No XIAO ESP32-C6, screws or cable model.** The case spec brings the ESP32 board in (Q15).

## 6. Open Questions / Assumptions

### Questions (answered 2026-12-06)
- **Q1. Scope.** Raw panel only, or panel + driver board?
  - **Answer:** panel + driver board, as separate bodies. → US-3, US-4, G25
- **Q2. Use.** What the model is for.
  - **Answer:** case v1 fit and the phase-6 custom PCB keep-out (not renders). → US-1, US-5, NG-4
- **Q3. FPC pose.** Flat as drawn, or folded?
  - **Answer:** folded behind the panel, as on the module. → US-2, NG-2, G34
- **Q4. Output.** Folder and formats.
  - **Answer:** `cad/`, FCStd + STEP. → C4, C9
- **Q5. FPC fold.**
  - **Answer:** folds round the short edge, in the middle, and sticks out 2 mm. → G34, A6, C12
- **Q6. PCB outline.**
  - **Answer:** 48 × 33 ±0.3 (panelised edges). → G25
- **Q7. Panel on PCB.**
  - **Answer:** centred; panel front to PCB back 2.75 mm. → G27, G28, A2
- **Q8. Holes.**
  - **Answer:** four Ø2.5 holes, one per corner, concentric with Ø5 corner fillets; the spacer edge is flush with the fillet; 6 mm female-female spacers, modelled as separate bodies. → G26, G29, G36, US-8
- **Q9. Connectors.**
  - **Answer:** FPC connector and 9-pin interface on the back, one per short edge, centred; both modelled as blocks reaching 5.2 mm from the PCB front; the FPC one 3.7 mm in from the edge; a centred 16.5 × 2 mm notch on that edge for the FPC. BS switch not given. → G30, G31, G32, G35
- **Q10. Keep-out.**
  - **Answer:** the 9-pin interface is the tallest part. → G33, C14
- **Q11. Ledge.**
  - **Answer:** 3.54 mm from the glass bottom edge. → G23
- **Q12. FPC neck and IC.**
  - **Answer:** FPC 12.5 wide; IC not visible. → G21, G22
- **Q13. Back square.**
  - **Answer:** not visible. → G24
- **Q14. Deliverable type.**
  - **Answer:** `code` for now (Tirta will adapt the spec skill for CAD later). → header
- **Q15. Keep the panel on the board?**
  - **Answer:** yes; the case will later also hold an ESP32 board. → US-2, US-3, NG-6

- **Q16. Connector block footprint.**
  - **Answer:** both blocks take the 9-pin's footprint, 16.50 mm along the short edge (X) × 4.60 mm into the board (Y), corrected by Tirta from a first estimate of about 15 × 4; the 9-pin's outer face is flush with its edge. → G30, G31, AC-8, A8
- **Q17. PCB thickness.**
  - **Answer:** 1.60 mm. → G37, G28, A7
- **Q18. FPC X placement.**
  - **Answer:** G12's range for the whole FPC (X −6.19 to +6.31), contacts centred on its width; G34's "centred" is read to within 0.06 mm. → G38, AC-6
- **Q19. Stiffener and contact build-up.**
  - **Answer:** stiffener 12.50 wide (= the FPC) × 0.20 thick on the face away from the PCB; contacts 0.035 thick on the PCB-facing face, recessed into the base so nothing enters the PCB. → G39, G40, AC-5, AC-6
- **Q20. AC-11 exemptions.**
  - **Answer:** the v0.5 wording left the spacers and the FPC bend un-exempted although they cannot sit outside `KeepOut_Back`; it now lists every exempt pair. → AC-11

- **Q22. Passive components.** (answered 2026-12-07)
  - **Answer:** a 26 × 20 × 1 mm placeholder block on the board back, centred between the FPC connector and the 9-pin interface, its short edge parallel to the board's short edge. Everything else stays as is. → G41, C5, C8, US-4, AC-8, AC-11

- **Q23. FPC contact face.** (answered 2026-12-16)
  - **Answer:** the contact pads are on the same face as the screen, as the v1 module's connector takes them and as the drawing (§4) shows. After the fold they face away from the PCB and the stiffener faces it. → G19, G39, G40, C12, AC-5, AC-6

### Open questions
None.

### Assumptions (treat as true until changed)
- **A1.** ✅ *Confirmed (Tirta, 2026-12-06).* Frame: origin at the centre of the active area on the panel front surface; +X right and +Y up in the front view (FPC at the bottom, −Y); +Z toward the viewer, so the board sits at −Z.
- **A2.** ✅ *Confirmed (Q7).* The panel is flat on the PCB, parallel to it, centred.
- **A3.** ✅ *Confirmed (Tirta, 2026-12-06).* FPC base thickness 0.10 mm (too thin to measure with calipers; typical for 0.5 mm-pitch FPCs).
- **A4.** ✅ *Confirmed (Tirta, 2026-12-06), hex not round.* Spacers are hex, 5.00 across flats so the flats sit on the Ø5 corner fillet, with a Ø2.50 bore. They can turn when screwed, so the flats-parallel-to-X orientation is a modelling choice: the case must clear the 5.77 across-corners circle.
- **A5.** ✅ *Confirmed (Tirta, 2026-12-06).* The ledge has no step: `Panel_Ledge` is full panel thickness, the cautious choice for a case pocket.
- **A6.** ✅ *Confirmed (Tirta, 2026-12-06).* "Sticks out 2 mm" is measured from the notch bottom, so the fold is designed flush with the PCB outline; "3.7 mm in" is measured from the PCB outline edge. It is the only reading that leaves enough FPC to reach into the connector (C15, Appendix A). The real fold bulges up to about 1 mm past the edge; not modelled (G34).
- **A7.** ✅ *Confirmed (Q17).* PCB thickness 1.60 mm, so the tape gap is 0.30 and each block stands 3.60 off the PCB back.
- **A8.** ✅ *Withdrawn (0.5).* With the 0.4 footprint (4.00 deep) the FPC tail ended 0.28 mm past `Conn_FPC24`'s inner face. With the corrected 4.60 depth it ends inside the block, so nothing needs accepting.

## 7. Builder Instructions

1. Read the whole spec and `cad/CONTEXT.md`. Ask only what they do not answer, then wait for "go".
2. Produce only the files in C4. If the job doesn't fit this, stop and say so.
3. Run `get_connection_status` first; if FreeCAD is not connected, stop and report. Do not install or start anything.
4. Build and check every [must] before US-7.
5. Use only the Givens and A1–A7. Any other number goes at the top of `BUILD-REPORT.md` with why.
6. Stay inside the Non-Goals. Do not add clearances, variants or detail.
7. Stop and report instead of improvising when: a Given is missing or contradicts another; the FPC path leaves less than 3.20 mm of insertion (AC-5); an AC still fails after 3 attempts (one attempt = one change + all automated ACs re-run); a feature can't be made with the MCP tools.
8. Output: the C4 files. `BUILD-REPORT.md` holds the FreeCAD version, any extra numbers, and the table AC → pass/fail → evidence (measured value). `check.md` first line `pass` or `fail: <AC ids>`; AC-10 is marked `needs-bench`.

## Appendix A: Findings so far

- Datasheet drawing (PDF page 7) labels overlap: "0.5±0.10.3", "5±0.030.5±", "0.031 1.5±0.", "0512.5±0.1" read as pitch 0.5 ±0.1, contact width 0.3 ±0.03, span 11.5 ±0.1 and FPC width 12.5 ±0.1. Each reading checks out arithmetically (23 × 0.5 = 11.5; 11.5 + 0.3 + 2 × 0.35 = 12.5).
- The active-area figures close exactly: 240 × 0.1125 = 27.00 and 31.8 − 2 × 2.4 = 27.0, so the drawn inner rectangle is the active area, not a larger viewing area.
- The AA diagonal is 1.50", not 1.54"; the "1.54 inch" name is nominal and plays no part in the model.
- Waveshare publishes no board drawing, STEP or DXF for SKU 35486 (product and resources pages checked 2026-12-06); only "Module: 48.00 × 33.00 mm".
- Schematic part list for the board: J3 24-pin FPC connector, P1 9-pin interface, J1 BS selector, U2 TXB0108PWR (TSSOP-20), U3 ME6217C33M5G (SOT-23-5), Q1 AO3400, Q2 SI2301CDS, Q3 BSS138, L1 47 µH, D1–D3 MBR0530.
- FPC path check (2026-12-06, PCB 1.60, FPC 0.10, bend centreline radius 0.95 from C12's Z levels), FPC left for insertion after reaching the connector's outer face:

  | Fold outside at | 3.7 measured from | Left for insertion |
  |---|---|---|
  | 2.0 past PCB outline (Y −28.76) | PCB outline | 0.28 mm: too short (C15) |
  | 2.0 past PCB outline | notch bottom | −1.72 mm: impossible |
  | 2.0 past notch bottom = flush with outline (Y −26.76) | PCB outline | **4.28 mm (A6)** |
  | 2.0 past notch bottom | notch bottom | 2.28 mm: shorter than the 3.20 contacts |
- Block clearance check (2026-12-06, Q16, 0.5 footprint): spacer hexes reach X ±11.11 at most (5.77 across corners, any rotation); both blocks end at X ±8.25, so 2.86 mm clear. `Conn_9pin` Y +16.64..+21.24 and `Conn_FPC24` Y −23.06..−18.46 sit inside the board, `Conn_FPC24` 1.70 in from the notch bottom. The FPC tail (Y −18.90) ends 0.44 inside `Conn_FPC24`.
- Contact face check (2026-12-16, Q23, drawing rendered at 900 dpi): the front view shows the contacts, labelled "1" at the left (−X) and "24" at the right; the bottom view shows the stiffener hatched.
- FPC path check redone for Q23 (2026-12-16, bend centreline radius 1.05): straight 4.24 + bend 3.30 + straight 6.76 = 14.30, tail end Y −18.899, 4.16 mm past `Conn_FPC24`'s outer face. The 2026-12-06 table's other three readings become 0.16, −1.84 and 2.16 mm, so each still fails.
- Passives block check (2026-12-07, Q22): the gap between the connector blocks' inner faces is Y −18.46 to +16.64 (35.10), centre −0.91; the midpoint of their outer faces is also −0.91, so "centred between" has one reading. `KeepOut_Passives` (Y −13.91 to +12.09) leaves 4.55 to each block. Spacers reach X ±11.11 at most, 1.11 clear of the block's X ±10.00; the FPC tail ends at Y −18.90, 4.99 short of it.
