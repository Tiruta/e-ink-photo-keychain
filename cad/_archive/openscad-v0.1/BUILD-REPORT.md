# Build report: display module CAD, OpenSCAD

- **OpenSCAD:** version 2021.01 (`openscad.com --version`)
- **Spec:** `specs/module-cad-openscad-SPEC.md` v0.1
- **Built:** 2026-12-07
- **Result:** AC-1 to AC-9 and AC-11 to AC-13 pass; AC-10 needs the bench.

## Numbers that are not Givens

| Number | Used for | Why |
|---|---|---|
| 0.05 mm | depth of `Panel_AA` and the pocket under it | C11 |
| 0.1 mm | cutter overrun | C19 |
| `$fn` 128, 6 | curves; spacer hex | C19 |
| colours | `color()` in `module.scad` | C13. **The PCB's dark green is a placeholder**: the spec does not say what the real board colour is |
| 0.0001 mm | `assert()` that redundant Givens agree | stops a render if a Given contradicts another (§7 step 7) |
| 0.0001 mm | `check.py`: two STL coordinates count as the same | the STL has 6 significant digits |
| 0.005, 0.01, 0.05 mm³ | `check.py`: thresholds for the extra volume checks | volume checks catch missing or extra features; the spec only sets length thresholds |

## Files

`params.scad` (the Givens) and `module.scad` (the model) are the source. `python -I build.py` exports `stl/`, then
`python -I check.py` writes `check.md`. Opening `module.scad` in OpenSCAD and pressing F5 shows the assembly in colour.

## Acceptance criteria

| AC | Result | Evidence (measured on the STL, mm) |
|---|---|---|
| AC-1 | pass | panel envelope 31.80 × 37.32 × 0.85 |
| AC-2 | pass | X ±15.90; Y +15.90 / −21.42; front face Z 0 |
| AC-3 | pass | `Panel_AA` 27 × 27, centre (0, 0), front face Z 0 |
| AC-4 | pass | `Panel_Ledge` 31.80 × 3.54, Y −21.42 to −17.88 |
| AC-5 | pass | centreline 4.34 + π × 0.95 + 6.9755 = **14.30**; fold outside Y −26.76; **insertion 4.2755** (≥ 3.20); tail Y −18.7845, 0.3245 short of the inner face; stiffener 12.50 × 6.00 × 0.20, Z −3.05 to −2.85 |
| AC-6 | pass | 24 shells, each 0.30 × 3.20 × 0.035, pitch 0.50, pin 1 X −5.69, pin 24 X +5.81, Z −2.785 to −2.75 |
| AC-7 | pass | 33 × 48 × 1.60, back face Z −2.75; four R2.50 corners; four Ø2.50 holes at (±14, 18.74) and (±14, −24.26); notch 16.50 × 2.00; glass margins 0.60 and 5.34 |
| AC-8 | pass | both blocks X ±8.25, Z −6.35 to −2.75; `Conn_FPC24` Y −23.06 to −18.46; `Conn_9pin` Y 16.64 to 21.24; keep-out has the PCB's outline, Z −6.35 to −2.75 |
| AC-9 | pass | 14 files, all closed with positive volume, 37 shells |
| AC-10 | needs-bench | not run |
| AC-11 | pass | 91 pairs: 12 exempt, 75 apart or touching, 4 rendered, all 0 mm³ |
| AC-12 | pass | 65 variables for 35 G-ids, all equal to the Givens |
| AC-13 | pass | 5.00 across flats (5.7734 across corners), bore Ø2.50, 6.00 long, Z −8.75 to −2.75, on the hole centres |

**G-ids left out of `params.scad` (AC-12):** G9 (tolerance, not applied, C7); G22, G24, G32 (dropped by the spec);
G33 (a statement with no value: it is why `KeepOut_Back` ends at the 9-pin block's back face).

## Notes

- A9 to A11 were taken as written (accepted at "go"): STL only, outputs in `cad/openscad/`.
- `check.py` writes its overlap and assembly exports to the system temp folder and deletes them (accepted at "go").
- The datasheet drawing was not opened: no Given needed it (C3), so there is no disagreement to report.
- Beyond C5, `module.scad` takes `-D pair=["A","B"]` for AC-11, and an unknown `part` name is an error rather than
  silently rendering the assembly.
- Not asked for by the spec: six faults were planted one at a time in a scratch copy outside the project (contacts
  shifted 0.02, holes 0.05 oversize, spacer hex turned 30°, stiffener sunk into the FPC, keep-out without its notch,
  `Panel_AA` shifted 0.02). Each one failed the check. The copy was deleted.
- The session's `openscad` skill was loaded. Its preview-image and helper-script steps were not used (C4, NG-4).

## Comparison notes (AC-14)

### Effort

| | |
|---|---|
| Build start | 2026-12-07T07:25:34-05:00 |
| Build end | 2026-12-07T07:37:19-05:00 (about 12 minutes) |
| `openscad.com` renders | 20 for the delivered build (14 part exports; 4 overlap, 1 control and 1 assembly render in `check.py`). The planted-fault test added about 120. |
| Attempts on failed ACs | none: every automated AC passed on the first run |

**Not like for like.** The FreeCAD report was built against spec v0.5 and had to decide the FPC's X placement, the
stiffener, the contact thickness and the AC-11 exemptions itself. This spec already states them (G38 to G40, Q20), so
this build had fewer open points. The FreeCAD report records no build time, so times cannot be compared.

### Awkward or not possible in OpenSCAD

- **No STEP** (C17). The hand-over is triangle meshes: another CAD tool gets no true faces or radii to dimension
  against, and a part's name survives only as its file name.
- **The model cannot be queried.** There are no bounding box, volume or distance functions for a solid, so every
  measurement is `check.py` parsing STL.
- **No interference check.** Each pair needs its own render of `intersection()`, and "no overlap" arrives as exit code 1.
- **Curves are polygons.** Extents are exact only with `$fn` a multiple of 4, and volumes differ slightly from true circles.
- **2D coordinates get snapped.** Through `linear_extrude`, the FPC's faces land at Z −0.849991 and −2.84999 instead of
  −0.85 and −2.85 (0.00001 mm). That is why AC-11 had to render `Panel_Ledge` against `FPC`, which only touch.
- **No sweep along a path.** The folded FPC is a side profile written point by point, then extruded.

**What worked well:** the source is two short text files; `params.scad` really drives the geometry (the FreeCAD
report says its table does not); `assert()` re-checks the Givens against each other on every render; all 14 parts export
in about 4 s; and `color()` takes a transparency value for the keep-out (the preview itself was not viewed in this build).

### Values beside the FreeCAD build (`cad/BUILD-REPORT.md`)

**Length differences above 0.01 mm: none** (108 values compared by script). The largest is 0.0073 mm, against FreeCAD's
bounding-box reading of the fold, which its own report calls inaccurate. Nothing was changed to match. Lengths in mm.

| Value | FreeCAD | OpenSCAD | Difference |
|---|---|---|---|
| Panel envelope X; Y; Z | ±15.90 (31.800); −21.42 to 15.90 (37.320); −0.85 to 0 | same | 0 |
| Front face Z of glass, ledge, AA | 0 | 0 | 0 |
| `Panel_AA` X, Y; thickness; centre | ±13.5; 0.05; (0, 0) | same | 0 |
| `Panel_Ledge` X; Y | ±15.9; −21.42 to −17.88 (3.54) | same | 0 |
| FPC centreline length | 14.3000 (from volume) | 14.3000 (from the mesh; 14.2997 along the facets) | 0 |
| FPC volume before pockets, mm³ | 17.875000 | 17.8729 | −0.0021 mm³ |
| Fold outside Y | −26.76 (probe); −26.7527 (bounding box) | −26.7600 | 0; −0.0073 |
| Bend radius outer, inner, centre; centre Y, Z | 1.00, 0.90, 0.95; −25.76, −1.85 | same | 0 |
| FPC straights | 4.34; 6.97549 | 4.34; 6.9755 | 0 |
| Tail end Y | −18.78451 | −18.7845 | 0 |
| Insertion; short of inner face | 4.2755; 0.3245 | 4.2755; 0.3245 | 0 |
| Stiffener Y; Z; width | −24.78451 to −18.78451; −3.05 to −2.85; 12.50 | −24.7845 to −18.7845; same; same | 0 |
| Contacts: count; pitch; pin 1, pin 24 X; span | 24; 0.500; −5.69, 5.81; 11.50 | same | 0 |
| Contact width; Y; Z | 0.300; −21.98451 to −18.78451; −2.785 to −2.75 | 0.300; −21.9845 to −18.7845; same | 0 |
| PCB X; Y; Z | ±16.5; −26.76 to 21.24; −2.75 to −1.15 | same | 0 |
| Corner radius; hole Ø; hole centres | R2.50; 2.50; (±14.00, 18.74 / −24.26) | same | 0 |
| Hole extents X; Y | ±(12.75 to 15.25); 17.49 to 19.99, −25.51 to −23.01 | same | 0 |
| Notch | 16.5 × 2.00 | same | 0 |
| PCB volume, mm³ | 2441.6000 | 2441.5998 | −0.0002 mm³ |
| Filleted base; notch; holes, mm³ | 2525.8159; 52.800; 31.416 | no such intermediate bodies (as polygons: 2525.80; 52.80; 31.40) | facets only |
| Glass margins X; Y | 0.60; 5.34 | same | 0 |
| `Conn_FPC24` X; Y; Z | ±8.25; −23.06 to −18.46; −6.35 to −2.75 | same | 0 |
| `Conn_9pin` X; Y; Z | ±8.25; 16.64 to 21.24; −6.35 to −2.75 | same | 0 |
| Block back face from PCB front | 5.20 | 5.20 | 0 |
| Keep-out Z; volume mm³ | −6.35 to −2.75; 5564.2858 | same; 5564.2574 | 0; −0.028 mm³ |
| Z levels | 0, −0.85, −1.15, −2.75, −6.35, −8.75 | same | 0 |
| Spacer across flats; across corners; Z | 5.00; 5.7735; −8.75 to −2.75 | 5.00; 5.7734; same | 0; −0.0001; 0 |
| Spacer centres | (±14.00, 18.74 / −24.26) | same | 0 |
| Spacer volume each, mm³ | 100.4514 | 100.4626 | +0.011 mm³ |
| Spacer corner reach; overhang past PCB | ±16.887; 0.387 | 16.8867; 0.3867 | −0.0003 |
| Solids / shells | 37 | 37 | 0 |
| AC-11 volume sums A; B; C, mm³ | 4158.280; 4398.645; 9014.645 | 4158.322; 4398.689; 9014.616 | +0.042; +0.044; −0.029 mm³ |
| STEP re-import deviation | 8.1e-12 mm; 2.2e-16 mm; 1.0e-10 mm³ | no counterpart (no STEP) | – |
| Document structure | 18 PCB faces; 62 of 62 objects valid | no counterpart (meshes) | – |
| Parameters; G-ids left out | 54; G9, G22, G24, G32 | 65; G9, G22, G24, G32, G33 | spec gained G38 to G40 |

The AC-14 row in `check.md` was added by hand after the other rows (§7 step 9). Re-running `check.py` drops it.
