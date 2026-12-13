pass

# Check: display module CAD, OpenSCAD build (spec module-cad-openscad v0.1)

Written by `check.py` from the STL meshes in `stl/`. Lengths in mm, threshold 0.01.

| AC | Result | Measured |
|---|---|---|
| AC-1 | pass | panel union X 31.8, Y 37.32, Z 0.85 |
| AC-2 | pass | X -15.9..15.9, Y -21.42..15.9, front face Z 0 |
| AC-3 | pass | 27 x 27, centre (0, 0), Z -0.05..0 |
| AC-4 | pass | 31.8 x 3.54, Y -21.42..-17.88, Z -0.85..0 |
| AC-5 | pass | centreline 4.34 + pi x 0.95 + 6.9755 = 14.3 (faceted 14.2997); fold outside Y -26.76; bend vertices within 0.00005 of R1/R0.9; tail Y -18.7845; insertion 4.2755; 0.3245 short of the inner face; stiffener 12.5 x 6 x 0.2, Z -3.05..-2.85 |
| AC-6 | pass | 24 shells, 0.3 x 3.2 x 0.035, Z -2.785..-2.75; pitch 0.5..0.5; pin 1 X -5.69, pin 24 X 5.81, span 11.5; FPC volume 17.0665 mm3 (pocketed polygon 17.0671) |
| AC-7 | pass | 33 x 48 x 1.6, Y -26.76..21.24, back face Z -2.75; corners R2.5 within 0.00006; holes D2.5 within 0.00007 at (-14, 18.74), (14, 18.74), (-14, -24.26), (14, -24.26); notch 16.5 x 2, bottom Y -24.76; volume 2441.5998 mm3 (polygon 2441.6); glass margins 0.6, 0.6, 5.34, 5.34 |
| AC-8 | pass | Conn_FPC24: X -8.25..8.25, Y -23.06..-18.46, Z -6.35..-2.75, back face 5.2 from PCB front; Conn_9pin: X -8.25..8.25, Y 16.64..21.24, Z -6.35..-2.75, back face 5.2 from PCB front; KeepOut_Back: Z -6.35..-2.75, same 136-vertex outline as the PCB (max gap 0.00000), volume 5564.2574 mm3 (polygon 5564.2575) |
| AC-9 | pass | 14 files, all closed with positive volume, 37 shells (FPC_Contacts 24, others 1) |
| AC-10 | needs-bench | Tirta: screenshots beside photos and a caliper re-check of 3 dimensions, recorded in `bench/` |
| AC-11 | pass | 91 pairs: 12 exempt, 75 apart or only touching by bounding box, 4 rendered (Panel_Glass x Panel_AA = 0; Panel_Ledge x FPC = 0; FPC x FPC_Contacts = 0; FPC x PCB = 0 mm3); control FPC x KeepOut_Back = 6.6622 mm3 (expected 6.663) |
| AC-12 | pass | 65 variables covering 35 G-ids, all equal to the Givens; module.scad uses 65 of them; left out: G9, G22, G24, G32, G33 |
| AC-13 | pass | Spacer_TL: axis (-14, 18.74), 5 across flats, 5.7734 across corners, bore D2.5, Z -8.75..-2.75; Spacer_TR: axis (14, 18.74), 5 across flats, 5.7734 across corners, bore D2.5, Z -8.75..-2.75; Spacer_BL: axis (-14, -24.26), 5 across flats, 5.7734 across corners, bore D2.5, Z -8.75..-2.75; Spacer_BR: axis (14, -24.26), 5 across flats, 5.7734 across corners, bore D2.5, Z -8.75..-2.75 |
| AC-14 | pass | `BUILD-REPORT.md` "Comparison notes": start and end time, render count, no failed attempts, OpenSCAD limits, values beside the FreeCAD build with no length difference above 0.01 |

Also checked (not an AC): the assembly in `module.scad` renders cleanly.
