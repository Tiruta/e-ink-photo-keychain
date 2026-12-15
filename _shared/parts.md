# Parts - the physical items in the keychain unit

What goes into the assembled unit and how sure we are of each item. Sizes are not repeated here: the last column says where they live. Add a row when an item is added, proposed or dropped.

Status: **in hand** (Tirta has it) · **chosen** (decided, not bought or not confirmed in hand) · **candidate** (proposed, not decided) · **open** (needed, not picked)

| Item | Status | Notes | Sizes and rules |
|---|---|---|---|
| Waveshare 1.54" e-Paper Module (E), with its driver board | in hand | 9-pin connector on the edge above the picture, FPC fold below it | [module CAD spec](../specs/module-cad-SPEC.md), Givens |
| Seeed XIAO ESP32C6 | in hand | no mounting holes, no headers fitted; its CAD was checked against the real board | [assembly spec](../specs/module-assembly-SPEC.md), G7 to G11 |
| Standoffs, 4, hex, female-female | in hand | the display module's own; M2.5 thread | assembly spec, G3, Q6 |
| Cable: 9 loose wires with a stiff sheath and a 9-pin plug | in hand | soldered flat to the XIAO, bent 180° above the picture | assembly spec, C4, C7, G12 to G16 |
| Printed enclosure, with a pocket for the XIAO | open | two or three printed parts | assembly spec, C8, C9, Q19 |
| Hot glue or tape for the XIAO | candidate | fixes it in its pocket; the tape may also insulate it | assembly spec, C8, A1 |
| Screws for the standoffs | chosen | M2.5 button head; four on the display side, four from the back; lengths not picked | assembly spec, Q6, Q19 |
| Front glass: tempered protector for the Apple Watch Ultra 49 mm | candidate | buy one and measure it before the build. Found 2026-12-12: [Supershieldz 2-pack](https://www.supershieldz.com/bc-tg-a-watch-ultra-2p), $10.99. Avoid black borders, metal frames and curved edges | assembly spec, C17, G17, A5, Q25; other sizes compared in its Appendix A |
| USB-C cable for uploads | open | its plug body sets the opening in the case | assembly spec, Q23 |

Dropped: cut acrylic for the front (scratches easily, 2026-12-12); a board-to-board connector instead of wires (not for this version, assembly spec NG-1).
