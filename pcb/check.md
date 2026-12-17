# Custom PCB: build report and checks

Spec v0.9 · built 2026-12-16 · KiCad 10.0.8 through Konnect 0.25.0 · project in `CustomPCB/` · **2 copper layers** (C17) · 26 fab-fitted parts, all on the back, plus the hand-soldered XIAO.

## Read before ordering

1. **Ribbon contact side (settled by Tirta, 2026-12-16):** the ribbon's pads are on the same face as the screen, as on the v1 module's connector, and as the datasheet drawing (§4) shows. After the fold they face away from the board. J1 (XUNPU FPC-05FB-24PH20) contacts both faces, so it takes them; pin order is unaffected. The module CAD spec is corrected in its v0.8; the module model has not been rebuilt to match.
2. **Ribbon length in the fold is unverified.** J1 is placed assuming the ribbon end stops 4.3 mm inside the connector mouth. No drawing of the insertion depth was opened. Plug a real panel into one of the first boards and check the fold before ordering 30 (A1).
3. **Panel current (A5)** and **panel supply (A6)** are still open, as the spec says.
4. **JLCPCB part rotations.** In their assembly preview, check J1 (mouth toward the bottom edge), Q1 to Q3 and D1 to D3. Their rotation convention often differs from KiCad's.
5. **XIAO ESP32-C3 (D-8):** D8 is its boot strapping pin (C19). With panel power off, the unpowered panel's clock input could pull D8 low through its protection diode and block download mode. The C6 is not affected. Check on the bench (AC-9).

## Part values and numbers introduced (§7.4)

| Item | Value | Source |
|---|---|---|
| C1 to C13 | 1 µF, **50 V** X5R 0603 (CL10A105KB8NNNC). The circuit says 25 V; the higher rating loses less capacitance at about 20 V and is a JLCPCB basic part | JLCPCB part page |
| L1 | 47 µH, 720 mA rated, 950 mA saturation, 579 mΩ (SWPA4030S470MT) | JLCPCB part page |
| R1 | 2.2 Ω 1 % 0603, 100 mW | G6 value; JLCPCB part page |
| R2 / R3 / R4, R5 | 1 MΩ / 10 kΩ / 100 kΩ, 0603 | G6, C25 |
| Q1 / Q2 / Q3 | AO3400A / SI2301CDS-T1-GE3 / BSS138LT1G | G6, C25 |
| D1 to D3 | onsemi MBR0530T1G, SOD-123 | G6 |
| J1 | XUNPU FPC-05FB-24PH20, 24P 0.5 mm, both-face contacts, 2.0 mm tall. Land pattern from the LCSC footprint on JLCPCB's part page. Its 3D model is a plain 15.5 × 5.4 × 2.0 box | JLCPCB |
| U1 footprint | 14 pads 3.6 × 1.8 mm centred on the STEP's pad centres, no solder paste | `cad/` XIAO STEP |
| Copper | tracks 0.2 to 0.4 mm, vias 0.6 / 0.3 mm, pour clearance 0.2 mm | builder |
| Test points | 12 pads of 1.5 mm: 5 V, 3V3, switched 3V3, GND, VGH, VGL, BUSY, DIN, CLK, CS, DC, RST | D-7; GND, DC, RST and switched 3V3 added |
| Antenna keep-out | no copper on either layer under the XIAO, or for 3 mm beyond its antenna end | C20, D-3; 3 mm is the builder's choice |

## Assumptions made

- USB-C faces the top edge (+Y). XIAO centre at X 0, Y 9.2; the USB shell ends 0.05 mm inside the outline.
- The v1 switch's extra 100 nF on its input is not copied: C25 does not list it.
- The design went into the blank `CustomPCB` project that was already open.
- Inputs used beyond the contract, as approved: the XIAO STEP, Seeed's wiki, JLCPCB's rules and part pages (including their footprint viewer).

## Known cosmetic issues

- Stray "REF**" silkscreen texts remain on J1 and U1: Konnect's footprint tool adds them. Delete them in KiCad if they bother you, then re-export the Gerbers.
- Some silkscreen texts overlap each other or pads; the fab clips silkscreen off pads.
- DRC warnings (47): 35 silkscreen (27 overlaps, 8 over copper), 12 "differs from library". Schematic parity adds 61 notes (part-number fields not copied onto footprints, BOM flags). None is a net mismatch.

## Ground and stock notes

- Konnect cannot edit a copper pour, so four pads have a small solid patch pour on top of the ground pour (XIAO GND, Q3, C3, C12).
- JLCPCB showed **0 stock for the XIAO** (C27675191). It is hand-soldered, so buy it elsewhere; DigiKey SG listed 2,956 (Appendix B).
- Extended (fee-charging) JLCPCB parts: J1, L1, Q3, D1 to D3 (4 part types; the Appendix B estimate assumed 2).

## Board limits against JLCPCB's published rules (AC-3)

`CustomPCB/CustomPCB.kicad_dru` (written by hand: Konnect can only write clearance and track-width rules) adds the JLCPCB limits that are stricter than the project's settings: plated-pad ring 0.18 mm, non-plated hole 0.5 mm, pad hole spacing 0.45 mm, legend text 1.0 mm tall and 0.15 mm thick. On a test copy with planted violations, DRC without the file passed all of them; with it, all were reported. KiCad reports hole spacing and legend text as **warnings**, so read those too.

The real board under these rules (saved 2026-12-16 08:45, after Tirta's silkscreen edit): **0 errors**, 0 unconnected, no legend-text warnings. All visible silkscreen texts are 1.0 mm tall and 0.15 mm thick, and all 93 footprint silkscreen lines are 0.15 mm. Gerbers in `fab/` were re-exported from this save.

The board's minimums against the looser limits (2 layers, 1 oz):

| Item | Board | JLCPCB minimum |
|---|---|---|
| Track width / clearance | 0.20 / 0.20 mm | 0.10 / 0.10 mm |
| Via hole / diameter | 0.30 / 0.60 mm | 0.15 / 0.25 mm |
| Via hole-to-hole | 0.45 mm | 0.20 mm |
| Copper to board edge | at least 0.5 mm (DRC default) | 0.2 mm |
| Non-plated hole | 2.5 mm | 0.5 mm |

## Acceptance criteria

| AC | Result | Evidence |
|---|---|---|
| AC-1 | pass | 24 of 24 J1 pads carry the net the datasheet §5 table and §7 circuit give; 1, 6, 7 open |
| AC-2 | pass | ERC: 0 errors, 0 warnings |
| AC-3 | pass | DRC: 0 errors, 0 unconnected; limits table above |
| AC-4 | pass | STEP: 33.00 × 48.00 mm, nothing outside. Board front to top of USB 6.055 mm, plus 1.15 mm tape and panel = **7.205 mm** (limit 7.21). Solder thickness and the ±10 % board tolerance are not in this figure |
| AC-5 | bench | |
| AC-6 | bench | |
| AC-7 | bench | |
| AC-8 | bench | |
| AC-9 | bench | see "Read before ordering" 5 |
| AC-10 | **not met as written** | All 12 lines have an MPN and a JLCPCB number; the 11 fab-fitted lines had over 10,000 in stock on 2026-12-16. The XIAO line showed 0 (hand-soldered, exempt under §7.5) |
| AC-11 | pass | `pinmap.md` against the netlist: 7 of 7 |
| AC-12 | pass | 12 test points on the back, labelled, none under the XIAO |
| AC-13 | pass | 4 non-plated Ø2.50 holes at X ±14.00, Y +18.74 / −24.26 |
| AC-14 | pass | 14 XIAO pads within 0.001 mm of the STEP's pads |

## Outputs

`CustomPCB/` (KiCad project and libraries), `CustomPCB-schematic.pdf`, `BOM.csv`, `pinmap.md`, `CustomPCB.step`, and in `fab/` (not committed): Gerbers zip, JLCPCB BOM and placement files.
