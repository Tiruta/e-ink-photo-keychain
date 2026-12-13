# Parts - the physical items in the keychain unit

What goes into the assembled unit and how sure we are of each item. Sizes are not repeated here: the last column says where they live. Add a row when an item is added, proposed or dropped.

Status: **in hand** (Tirta has it) · **chosen** (decided, not bought or not confirmed in hand) · **candidate** (proposed, not decided) · **open** (needed, not picked)

| Item | Status | Notes | Sizes and rules |
|---|---|---|---|
| Waveshare 1.54" e-Paper Module (E), with its driver board | in hand | 9-pin connector on the edge above the picture, FPC fold below it | [module CAD spec](../specs/module-cad-SPEC.md), Givens |
| Seeed XIAO ESP32C6 | in hand | no mounting holes, no headers fitted; its CAD was checked against the real board | [assembly spec](../specs/module-assembly-SPEC.md), G7 to G11 |
| Standoffs, 4, hex, female-female | in hand | the display module's own; M2.5 at both ends | assembly spec, G3, G19 |
| Cable: 9 loose wires with a stiff sheath and a 9-pin plug | in hand | soldered flat to the XIAO, bent 180° above the picture | assembly spec, C4, C7, G12 to G16 |
| Printed enclosure, with a pocket for the XIAO | chosen | two printed parts (front frame, back cover), FDM 0.4 mm nozzle, ABS (PETG fallback); never opened | assembly spec, C8, C9, C22, C23 |
| Hot glue or tape for the XIAO | chosen | fixes it in its pocket; the tape also insulates it (confirmed 2026-12-13) | assembly spec, C8, A1 |
| Screws for the standoffs | chosen | M2.5 button head (ISO 7380) at both ends; lengths set by the build. Extra screws, if any, tap straight into the print: no heat-set inserts | assembly spec, G19, C22 |
| Front glass: tempered protector for the Apple Watch Ultra 49 mm | candidate | buy one and measure it before the build. Found 2026-12-12: [Supershieldz 2-pack](https://www.supershieldz.com/bc-tg-a-watch-ultra-2p), $10.99. Avoid metal frames and curved edges. A black printed border would hide the two top screw heads and the panel's own border (spec Appendix A); a clear one shows them: Tirta's call | assembly spec, C17, G17, A5, Q25; other sizes compared in its Appendix A |
| USB-C cable for uploads | chosen | any standard cable: the case recess clears the USB-C overmold limit | assembly spec, C24, G20 |

Dropped: cut acrylic for the front (scratches easily, 2026-12-12); a board-to-board connector instead of wires (not for this version, assembly spec NG-1).
