pass

Spec v0.5, FreeCAD 1.1.4, built 2026-12-06. Full evidence per AC is in `BUILD-REPORT.md`.

| AC | Result | Measured |
|---|---|---|
| AC-1 | pass | union 31.800 x 37.320 x 0.850 |
| AC-2 | pass | X ±15.90, Y +15.90 / -21.42, front face Z 0 |
| AC-3 | pass | AA 27.00 x 27.00, centred (0, 0), front face Z 0 |
| AC-4 | pass | ledge 31.80 x 3.54, Y -21.42 to -17.88 |
| AC-5 | pass | length 14.3000; fold outside Y -26.76; tail end Y -18.78451; insertion 4.2755 (>= 3.20), 0.3245 inside the connector |
| AC-6 | pass | 24 solids, pitch 0.500, pin 1 to pin 24 11.50, each 0.300 x 3.200, pin 1 at -X |
| AC-7 | pass | PCB 33.00 x 48.00 x 1.60, back face Z -2.75, R2.50 corners, 4 x Ø2.50 holes at G29, notch 16.5 x 2.0, glass centred |
| AC-8 | pass | both blocks 16.50 x 4.60, back faces 5.20 from the PCB front, keep-out per C14 |
| AC-9 | pass | 37 solids in, 37 out; largest bbox difference 8.1e-12 mm |
| AC-10 | needs-bench | Tirta, recorded in `bench/` with the date |
| AC-11 | pass | summed volume equals fused volume in all three sets (< 1e-11 mm3); 62 of 62 objects valid |
| AC-12 | pass | 54 aliases in `Params`, present in the saved file; G9, G22, G24, G32 left out |
| AC-13 | pass | 4 spacers, hex 5.00 across flats, Ø2.50 bore, 6.00 long, Z -8.75 to -2.75, on the G29 centres |
