# BUILD-REPORT: display module CAD

Spec: `specs/module-cad-SPEC.md` v0.5 (2026-12-06), status "Ready for a v1 build". Built from scratch on 2026-12-06 (no earlier `module.FCStd` existed).

**FreeCAD version (C2):** 1.1.4, build 20260928 (Git shallow), Python 3.11.14, bridge mode `socket`, GUI available.

Outputs: `cad/module.FCStd`, `cad/module.step` (AP214: `FILE_SCHEMA(('AUTOMOTIVE_DESIGN { 1 0 10303 214 1 1 1 1 }'))`), `cad/BUILD-REPORT.md`, `cad/check.md`.

## 1. Extra numbers (not Givens, not A1-A7; §7 step 5)

Items 1 to 4 were put to Tirta before the build and the defaults were accepted ("go. Defaults accepted").

| # | Number | Value | Why |
|---|---|---|---|
| E1 | FPC X range | X -6.19 to +6.31 for the whole FPC (glass, fold, tail); contacts centred on its width: pin 1 centre X -5.69, pin 24 centre X +5.81 | G12 and G11 give the range; G34 says "centred", which is 0.06 off. G12 used (question 1). |
| E2 | Stiffener | 12.50 wide (= G21), 0.20 thick (= G18 - G20), on the face away from the PCB, Y -24.78451 to -18.78451, Z -3.05 to -2.85 | G19 gives only length, material and "side opposite the contacts". With the tail's PCB-facing face on Z -2.75 (C12) and AC-11, it cannot be on the PCB side (question 2). |
| E3 | Contact thickness | 0.035, on the PCB-facing face, recessed into the 0.10 base (24 pockets cut from `FPC`), Z -2.785 to -2.75 | Not given anywhere. Cannot stack on the PCB-facing face (it would enter the PCB), so recessed (question 2). |
| E4 | AC-11 exemptions | `KeepOut_Back` vs `Conn_FPC24`, `Conn_9pin`, `Spacer_*`, `FPC`, `FPC_Stiffener`, `FPC_Contacts`; and `FPC`, `FPC_Stiffener`, `FPC_Contacts` vs `Conn_FPC24` | The literal wording leaves the spacers and the FPC bend un-exempted although they cannot sit inside the keep-out (question 3). |
| E5 | ACs run | AC-1 to AC-9, AC-11, AC-12, AC-13 (AC-10 `needs-bench`) | `cad/CONTEXT.md` lists only AC-1 to AC-9 and AC-11; the spec also has AC-12 and AC-13 (question 4). |
| E6 | FPC bend | centreline radius 0.95, inner 0.90, outer 1.00, centre Y -25.76 / Z -1.85 | Derived from C12's Z levels (leave at Z -0.90, return at Z -2.80) and G34 (outside of fold Y -26.76). |
| E7 | FPC straights | leaving strip 4.34 long (Y -21.42 to -25.76); return strip 6.97548698 long (Y -25.76 to -18.78451302) | 14.30 (G10) - 4.34 - pi x 0.95. |
| E8 | AA thickness | 0.05 | C11 (suggested). |
| E9 | Spacer hex circumradius | 2.886751346 (= 5.00 / sqrt 3) | G36 across flats 5.00; flats parallel to X (A4). |

Datasheet PDF page 7 was not opened: no Given needed an edge resolved, so there are no Given/drawing disagreements to report (C3).

## 2. Parts in the document

14 named parts (C5) + the `Params` spreadsheet + 47 hidden helper objects (`src_*`: source boxes, cylinders, fillets, cut tools, the 24 contact boxes). `validate_document`: 62 of 62 objects valid. `FPC_Contacts` is one compound object holding 24 solids. `Spacer_TR`, `Spacer_BL`, `Spacer_BR` are static copies of `Spacer_TL` moved by an offset.

Z levels used: panel front 0, panel back -0.85, PCB front -1.15, PCB back -2.75, connector/keep-out back face -6.35, spacer end -8.75.

## 3. AC table

Method: `inspect_object` reports no bounding box, so boxes and volumes were read with FreeCAD expressions (`Obj.Shape.BoundBox.*`, `Obj.Shape.Volume`) in a scratch spreadsheet imported from CSV; that sheet was deleted before saving. Values below are measured, threshold ±0.01.

| AC | Result | Evidence (measured) |
|---|---|---|
| AC-1 | pass | Glass + Ledge + AA union: X -15.90 to +15.90 = 31.800; Y -21.42 to +15.90 = 37.320; Z -0.85 to 0 = 0.850. |
| AC-2 | pass | X edges ±15.90; Y edges +15.90 (`Panel_Glass`) and -21.42 (`Panel_Ledge`); ZMax = 0 for Glass, Ledge and AA. |
| AC-3 | pass | `Panel_AA` X -13.5 to 13.5, Y -13.5 to 13.5 (27.00 x 27.00), centre (0, 0), front face Z 0, 0.05 thick. |
| AC-4 | pass | `Panel_Ledge` X -15.9 to 15.9 = 31.80; Y -21.42 to -17.88 = 3.54. |
| AC-5 | pass | Centreline length of the FPC solid before the contact pockets: volume 17.875000 / (12.5 x 0.10) = **14.3000**. Outside of fold: exact boxes beyond Y -26.7601 hold 0 volume, beyond -26.7599 hold 2.36e-5 mm3, so the outside is at **-26.76**; the outer bend cylinder's own extreme is Y -26.76. Tail end **Y -18.78451** (|diff| to -18.78 = 0.0045). `Conn_FPC24` Y -23.06 to -18.46, so insertion depth **4.2755** (>= 3.20) and the tail ends **0.3245** inside the connector's inner face (0.32). |
| AC-6 | pass | 24 solids (also 24 after the STEP re-import). Pitch 0.500 for all 23 steps; pin 1 centre X -5.69, pin 24 centre X +5.81, span **11.50**; each contact X-width 0.300, Y-length 3.200 (Y -21.98451 to -18.78451); pin 1 at -X (G17). Thickness 0.035 (E3). |
| AC-7 | pass | `PCB` X -16.5 to 16.5 = 33.00; Y -26.76 to 21.24 = 48.00; Z -2.75 to -1.15 = 1.60, back face Z -2.75. Four R2.50 corners: volume of the filleted base 2525.8159 = (33 x 48 - (4 - pi) x 2.5^2) x 1.6. Four Ø2.50 holes: cylinder extents X ±(12.75 to 15.25) and Y 17.49 to 19.99 / -25.51 to -23.01, centres (±14.00, +18.74 / -24.26); volume removed 31.4159 = 4 x pi x 1.25^2 x 1.6. Notch 16.5 x 2.00 at -Y: filleted base 2525.8159 - PCB 2441.6000 = 84.2159 = 52.800 (notch) + 31.416 (holes); 18 faces. Glass centred: margins 0.60 (X) and 5.34 (Y) each side. |
| AC-8 | pass | `Conn_FPC24` X ±8.25, Y -23.06 to -18.46 (16.50 x 4.60), Z -6.35 to -2.75. `Conn_9pin` X ±8.25, Y 16.64 to 21.24, Z -6.35 to -2.75. Back faces Z -6.35 = 5.20 from the PCB front face (Z -1.15). `KeepOut_Back` (C14): PCB back outline with fillets and notch, Z -2.75 to -6.35, volume 5564.2858 = (33 x 48 - (4 - pi) x 2.5^2 - 33.0) x 3.6. |
| AC-9 | pass | `module.step` re-imported into a new document: **37 solids** (source: 13 single-solid parts + 24 contacts = 37). Largest bounding-box difference over the 13 single-solid parts 8.1e-12 mm; the 24 contacts match their ideal X positions to 2.2e-16; largest volume difference 1.0e-10 mm3. |
| AC-10 | needs-bench | Tirta: front, back and side screenshots against the real module, caliper re-check of 3 dimensions. Not run. |
| AC-11 | pass | Sum of part volumes against the volume of their fusion, in three sets that together cover every non-exempt pair (E4): A = Glass, Ledge, AA, FPC, Stiffener, Contacts, PCB, Conn_9pin, 4 spacers: 4158.280118 vs 4158.280118; B = Conn_FPC24, Glass, Ledge, AA, PCB, Conn_9pin, 4 spacers: 4398.645118 vs 4398.645118; C = KeepOut_Back, Glass, Ledge, AA, PCB: 9014.645435 vs 9014.645435. Differences are below 1e-11 mm3 (limit 0.001). `validate_document`: no invalid shapes (62 of 62). |
| AC-12 | pass | 54 aliases in `Params`, all present in the saved `module.FCStd` (read back from its Document.xml) and equal to the Givens (read back from the sheet). G-ids left out: **G9** (tolerance; recorded, not applied, C7), **G22**, **G24**, **G32** (dropped features, nothing modelled). G17 and G33 are text values. |
| AC-13 | pass | Four spacers: Y extent 5.00 (flats parallel to X), X extent 5.7735 (across corners), Z -8.75 to -2.75 = 6.00; bbox centres (±14.00, +18.74 / -24.26); volume 100.4514 each = (21.6506 hex - 4.9087 bore) x 6, i.e. Ø2.50 bore; bore cylinder extents match the PCB holes. |

## 4. Things Tirta should know

1. **`module.step` carries no part names or colours.** The export tool writes anonymous solids (`Open CASCADE STEP translator`). The 37 solids come in this order: `Panel_Glass`, `Panel_Ledge`, `Panel_AA`, `FPC`, `FPC_Stiffener`, 24 contacts (pin 1 first), `PCB`, `Conn_FPC24`, `Conn_9pin`, `KeepOut_Back`, `Spacer_TL`, `Spacer_TR`, `Spacer_BL`, `Spacer_BR`. AC-9 as written (solid count, bounding boxes) passes; names would need another export path.
2. **Spacer hex corners overhang the PCB sides.** With flats parallel to X (A4), the hex corners reach X ±16.887, 0.387 mm past the PCB outline at X ±16.50. The case must clear that, as A4 warns for the across-corners circle.
3. **FreeCAD's `BoundBox` of curved faces is tessellation-based.** The `FPC` reads Y min -26.7527 although the fold's outside is at -26.76 (checked with the probe boxes in AC-5). Do not read the fold position from the bounding box.
4. **`Params` is a reference table, not a driver.** The geometry was built from primitives with literal numbers taken from the Givens; no expression links the sheet to the shapes. C10 is `[suggested]` and §7 step 4 puts US-7 after the musts. A reader can match every number to its G-id through the aliases, but changing a cell does not move a part.
5. **Colours (C13).** PCB colour is a guess (dark green): the real board colour is not in the spec. `KeepOut_Back` is red but not transparent (no tool for transparency) and is hidden in the saved file.
6. **FreeCAD MCP quirks met during the build** (nothing in the outputs depends on them):
   - `create_object` with a Placement dict errored and left a stray box named `src_Glass`; it was deleted before use.
   - `import_step` without `doc_name` imports into the active document. The first re-import therefore landed in the open source document; that document was closed without saving. `module.FCStd` had been saved before the import, was not touched afterwards (timestamps checked) and reloads cleanly with 62 objects. AC-9 was then redone in a new document.
   - `spreadsheet_get_aliases` and `spreadsheet_get_cell` report no aliases although the aliases exist (a formula `=G1_glass_x` resolved, and the saved file holds 54).
   - Expression paths `Obj.Placement.Base.x` and `Obj.Radius` made the spreadsheet tools error; shape-based expressions were used instead.
7. **No spec change is needed to pass**, but E1 to E4 are decisions the spec text does not record: a spec bump could write them into the Givens (contact thickness, stiffener width/side, FPC X placement) and fix the AC-11 exemption wording and the AC list in `cad/CONTEXT.md`.
