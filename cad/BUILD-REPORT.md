# Build report: display module CAD (FreeCAD)

- FreeCAD 1.1.4 (build 20260928), driven through the FreeCAD MCP tools
- Spec: `specs/module-cad-SPEC.md` v0.7, built 2026-12-07
- Outputs: `module.FCStd`, `module.step` (AP214), this report, [check.md](check.md)

## Extra numbers (§7 step 5)

| Number | Why |
|---|---|
| `Panel_AA` 0.05 thick | C11 |
| FPC bend centre Y −25.76, Z −1.85; radius 0.90 inner, 0.95 centreline, 1.00 outer | follows from G20, G34 and the C12 Z levels |
| FPC tail end Y −18.7845 | makes the centreline exactly G10 (14.30); the spec rounds it to −18.78. Stiffener and contacts are placed from it |
| Spacer hex circumradius 2.8868 | G36 5.00 across flats / √3 |
| Test boxes 0.24 and 0.241 deep | used once to locate the fold (AC-5), then deleted |
| Colours (RGB 0–1) | C13, not dimensions: glass 0.6 grey, ledge 0.4 grey, AA white, FPC (1, 0.6, 0), stiffener (0.6, 0.35, 0.05), contacts (1, 0.9, 0.35), PCB blue (0, 0.2, 0.7), `Conn_FPC24` (0.9, 0.87, 0.75), `Conn_9pin` 0.15, keep-outs red, spacers (0.75, 0.6, 0.25) |

## Limits and departures

1. **The STEP has no part names.** The MCP export writes one product holding 38 unnamed solids (14 parts plus 24 contacts). Geometry and positions match; the names exist only in `module.FCStd`.
2. **Keep-outs are wireframe, not transparent** (C13). The tools have no transparency setting; Tirta accepted wireframe on 2026-12-07. The 3D view was not inspected by eye, so the colours and line appearance are unconfirmed.
3. **`Params` records the Givens but does not drive the geometry** (C10, suggested). Dimensions were typed into each feature; the table below traces them.
4. The document also holds 18 hidden construction objects (blanks and cutters) behind the 15 parts.
5. `KeepOut_Back` follows the PCB outline with its fillets and notch, without the mounting holes (C14 says outline).
6. The datasheet drawing was not opened, so there is no Given/drawing disagreement to report (C3).

## How the checks were measured

`inspect_object` returns volume and face counts but no bounding box. Bounding boxes, face radii and axis points were read with spreadsheet expressions in a temporary sheet, deleted before saving. Bounding boxes of curved surfaces come from the display mesh (the FPC reads Y −26.7527), so the fold was located with test boxes instead. `spreadsheet_get_aliases` returns an empty list although the aliases exist, so AC-12 was checked by resolving each alias by name.

## Acceptance criteria

All lengths in mm.

| AC | Result | Evidence (measured) |
|---|---|---|
| AC-1 | pass | Glass + ledge + AA: X −15.90 to 15.90 (31.80), Y −21.42 to 15.90 (37.32), Z −0.85 to 0 (0.85) |
| AC-2 | pass | Glass edges X ±15.90, Y +15.90 / −21.42, front face Z 0 |
| AC-3 | pass | `Panel_AA` X ±13.50, Y ±13.50, Z −0.05 to 0 |
| AC-4 | pass | `Panel_Ledge` 31.80 × 3.54, Y −21.42 to −17.88 |
| AC-5 | pass | Centreline 4.340 + π × 0.95 (2.9845) + 6.9755 = **14.300**; FPC + contact volume / (12.5 × 0.10) = 14.300. Fold: 0 mm³ of FPC beyond Y −26.76, 0.00075 mm³ beyond −26.759. Tail end Y −18.7845. **Insertion 4.28** (≥ 3.20), 0.32 short of the inner face at −18.46. Stiffener 12.50 × 6.00 × 0.20, Z −3.05 to −2.85 |
| AC-6 | pass | 24 solids, each 0.30 × 3.20 × 0.035, Z −2.785 to −2.75; every pitch 0.50; pin 1 centre X −5.69, pin 24 centre X +5.81 (span 11.50) |
| AC-7 | pass | `PCB` 33.00 × 48.00 × 1.60, back face Z −2.75; four R2.50 corners and four r1.25 holes centred at X ±14.00, Y +18.74 / −24.26; notch X ±8.25, bottom Y −24.76; volume 2441.60 mm³; glass margins 0.60 (X) and 5.34 (Y) |
| AC-8 | pass | `Conn_FPC24` X ±8.25, Y −23.06 to −18.46; `Conn_9pin` X ±8.25, Y 16.64 to 21.24; both Z −6.35 to −2.75 (5.20 from the PCB front). `KeepOut_Passives` X ±10, Y −13.91 to 12.09, Z −3.75 to −2.75. `KeepOut_Back` Z −6.35 to −2.75, volume 5564.29 mm³ (outline area × 3.60) |
| AC-9 | pass | `module.step` (schema 214) re-imported into a new document: 38 solids, same as the source; every bounding box identical |
| AC-10 | needs-bench | Tirta: screenshots against photos, plus a caliper re-check of 3 dimensions |
| AC-11 | pass | `validate_document`: 34 of 34 valid. Of 105 pairs, 13 are exempt, 89 are apart or only touch by bounding box, and 3 were intersected: glass × AA, FPC × contacts, FPC × PCB, each 0 mm³ |
| AC-12 | pass | 58 aliases in `Params`, each resolving to its Given's value. Left out: G9 (tolerance only, C7), G22, G24, G32 (dropped by the spec) |
| AC-13 | pass | Four spacers: 5.00 across flats (5.77 across corners), 6.00 long, Z −8.75 to −2.75, r1.25 bores on the G29 centres |

## Where each dimension went (US-7)

| Part | Built as | G-ids |
|---|---|---|
| `Panel_Glass` | box with the AA pocket cut | G1–G4, G8, G23 |
| `Panel_Ledge` | box | G1, G3, G8, G23 |
| `Panel_AA` | box | G4–G7 |
| `FPC` | two flat runs and a half-round bend fused, 24 pockets cut | G10–G12, G20, G21, G34, G38, G40 |
| `FPC_Stiffener` | box | G18, G19, G21, G39 |
| `FPC_Contacts` | compound of 24 boxes | G13–G17, G38, G40 |
| `PCB` | box, vertical edges filleted, notch and holes cut | G25–G29, G35, G37 |
| `Conn_FPC24`, `Conn_9pin` | boxes | G30, G31 |
| `KeepOut_Back` | PCB outline extruded 3.60 | G25, G26, G31, G33, G35 |
| `KeepOut_Passives` | box | G41 |
| `Spacer_TL/TR/BL/BR` | hex prism with bore cut | G29, G36 |
