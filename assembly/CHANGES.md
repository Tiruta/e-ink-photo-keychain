# Assembly change log (spec D-8, AC-7)

For the final spec: this log plus `module-assembly-SPEC.md` v0.7 should be enough, without opening the model.

## Decisions taken before the first build

| Date | What was open | Tirta's answer |
|---|---|---|
| 2026-12-14 | The spec does not say what holds the front frame on: every screw goes into a standoff, and the glass covers the two top ones. | **Option A.** All four front screws clamp the frame through a 0.80 mm printed web under each head. The glass is stuck on last and covers the top two; the bottom two stay visible below the glass. That web is not a "wall that carries screws" under C9. |

## Decisions after the first build (no model change)

| Date | What was open | Tirta's answer |
|---|---|---|
| 2026-12-15 | Front plate: keep the 3.00 mm outer-shell rule (case 16.9 mm thick) or treat it as non-structural and thin it to 0.8 mm (16.2 mm). | **Keep 3 mm.** `front_wall` stays 3.0, `face_z` 2.35, case 40.20 × 65.00 × 16.90. |

## Iterations after the first build

One line per accepted change. Values in mm. "Part and dimension" names the `Params` cell in `assembly.FCStd`.

| # | What Tirta asked | Part and dimension | Old → new | AC or constraint relaxed |
|---|---|---|---|---|
| – | none yet | | | |
