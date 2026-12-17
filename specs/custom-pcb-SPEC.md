# Spec: Custom PCB (raw Spectra 6 panel + Espressif module on one board, USB-C powered)

Spec version: 0.10 (2026-12-17) · Level: **Full** · Deliverable: **code** · Status: **Ready for a v1 build — the v0.9 build has Ø2.50 holes, so it is rebuilt before the first order; no open questions; A5 and A6 to be confirmed before the first order**

> Process note (Spec-Driven Prototyping): this spec is the only artifact we keep. Fix problems by editing this
> spec, then rebuild from scratch in a fresh session. Do not patch the output.

### Changelog
- **0.10 (2026-12-17):** Mounting holes Ø2.50 → Ø2.70, non-plated, same centres (C21, G20, AC-13), Tirta's answer to case v2 spec Q2. A Ø2.50 hole is the M2.5 screw's nominal size: a real thread measures about 2.37 to 2.48 mm and the fab's drill tolerance is a few hundredths either way, so some screws could bind. 1.15 mm stays between each hole and the board edge. The v0.9 build in `pcb/` still has Ø2.50.
- **0.9 (2026-12-16):** Build feedback from the first build session, before any building. G6 had left out the boost circuit's input capacitor, datasheet C3: 1 µF/25 V from the inductor's 3.3 V end to ground. It is in the §7 reference circuit and the Waveshare schematic; it was dropped by mistake when G6 was written in 0.1. Added to G6, with the total count of 1 µF capacitors.
- **0.8 (2026-12-16):** Status set to Ready for a v1 build: Tirta asked for the kickoff prompt. No content change.
- **0.7 (2026-12-16):** Tirta's answer to Q6: keep the panel power switch on D5, the pad v1's PWR wire uses (C24). It copies the v1 switch (SI2301 P-MOSFET, BSS138 driver), without the v1 regulator that PWR also enabled. Note for the firmware spec bump: keep the panel's signal lines low while the switch is off. Q15 (raw panel supply) becomes A6: it gates the first order, not the build.
- **0.6 (2026-12-16):** Tirta's answers to Q7, Q11, Q12 and Q16.
  - Fab: JLCPCB (C22).
  - No extra button (NG-8).
  - No hold-up circuit for an unplug mid-refresh: recovery is the firmware's job, for the firmware spec bump (NG-9).
  - The panel plugs into an FPC connector and is never soldered, so panels and boards can ship separately and a bad panel can be swapped (C23). The builder proposes the connector and falls back to the v1 board's type.
  - Q6 stays open: Tirta asked what the panel power switch is; it is explained in Q6.
- **0.5 (2026-12-16):** Tirta's answers to Q13 and Q14, then a readiness check.
  - Route and chip: a XIAO ESP32-C6 soldered on the board back. D-1, D-2, D-5 and D-8 are rewritten for it (same IDs): our board has no USB, regulator or boot circuit of its own.
  - The four Ø2.50 corner holes stay at the v1 positions, for M2.5 screws and the case (C21, G20, AC-13).
  - ACs added for the deliverables that had none: AC-10 (BOM), AC-11 (pin map), AC-12 (test points), AC-14 (XIAO footprint).
  - The readiness check found the fab was never named, although AC-3 and the BOM depend on it: new blocking Q16. Q6, Q7 and Q12 also shape the schematic, so they now block too. Q7 is narrowed, since the XIAO has its own BOOT and RESET buttons. Q10 becomes A5, checked on the bench before the first order.
- **0.4 (2026-12-16):** Price and availability research (Appendix B), done by a separate research session on 2026-12-16.
  - Applying Tirta's own rules to it gives the XIAO ESP32-C6: the C3 is only 5.8 % cheaper as a XIAO, well short of C12's 40 %, and 30 XIAOs are easy to buy. Proposed as the Q13 answer; Tirta confirms.
  - The raw panel saves about $5 per unit at Waveshare's 10 to 49 price, not the $10 first estimated (G1). It is also the supply risk: only Waveshare and AliExpress sellers list it (new Q15).
  - The XIAO C3 and C6 share one footprint, so D-8 is cheap on the XIAO route. Two [suggested] layout rules added: keep the v1 pin wiring (C19) and keep copper out from under the XIAO (C20).
- **0.3 (2026-12-16):** Tirta's answers to Q5, Q8 and Q9.
  - Outline: the bare Waveshare driver board's outline, as measured for the module CAD: 33.00 × 48.00 mm, R2.50 corners, the FPC notch, the panel centred on it (G17, AC-4). Whether to keep its four mounting holes is new Q14.
  - Thickness: a standard 1.6 mm board (C17). Target: the v1 display module's panel front to board back (2.75 mm) plus a XIAO soldered flat on the back (4.46 mm) = 7.21 mm (G18, G19, AC-4).
  - Deliverable settled as `code`: a KiCad project built through the Konnect KiCad MCP (C16). Repository layout set (C15).
- **0.2 (2026-12-16):** Promoted to a build spec at Tirta's request (Level Full, section 7 added as a draft); the deliverable `code` is proposed, not settled (Q8). Tirta's answers to Q1 to Q4:
  - Goals and run size: thinner and smaller first, cheaper second, mainly through the raw panel; 10 to 30 units per order (C11, G1).
  - Route: the XIAO soldered on is preferred; a bare castellated module is the fallback if XIAOs cannot be bought in that quantity. The final pick waits for the price and availability research (Q13, Appendix B).
  - Chip: the C3 only if it is at least 40 % cheaper than the C6 on the same route, otherwise the C6; availability can override price; one board for both chips if the pads allow (C12, D-8).
  - Assembly: the fab assembles everything except the ESP32 module, which is hand-soldered (C13, C14). That rules out modules with pads only underneath (C3-MINI-1, C6-MINI-1).
- **0.1 (2026-12-15):** Initial draft from Tirta's brief in chat (raw panel, all panel passives on our own board, a cheaper Espressif module soldered on, USB-C for power and programming), the panel datasheet (§3, §5, §6, §7), the Waveshare module schematic, the module CAD and assembly specs, and the 2026-12-14 first-flash log. The MCU comparison in Appendix A is the spec author's, for Tirta to accept or reject.

---

## 1. Problem Statement

The v1 keychain stacks two bought boards: the Waveshare driver board (33 × 48 mm, with a level shifter, a regulator, a 9-pin header and four standoffs) and a XIAO ESP32-C6, joined by nine loose wires bent 180°, which makes the printed case 16.9 mm thick. Most of the driver board exists to serve 5 V hosts and loose wiring that this product does not need. We want **one custom PCB that carries the raw panel's FPC connector, the panel's boost circuit, an off-the-shelf Espressif module, USB-C and the 3.3 V supply**, so a case v2 can be much thinner and smaller, in runs of 10 to 30 units.

**Decision:** Before the build, Tirta picks the module route and chip from the price and availability research (Q13, Appendix B); the build then gives Tirta a board to order from a fab. The XIAO route is the default and is dropped for a bare castellated module only if XIAOs cannot be bought 30 at a time; the C3 replaces the C6 only if it is at least 40 % cheaper on the same route (C12).

## 2. Constraints

**Hardware (Tirta's brief, 2026-12-15)**
- C1. The MCU is an Espressif part, so firmware can stay on both Arduino and ESP-IDF. Nordic and other families were considered and are out (NG-7).
- C2. The panel is the raw Waveshare 1.54" e-Paper (E), SKU 35201: the same Spectra 6 panel as v1, bought without its driver board (G1).
- C3. The MCU comes as a pre-made Espressif-compatible module with its own antenna, soldered flat onto our board. No chip-down ESP design: no crystal, flash or RF matching of our own (NG-2).
- C4. Power comes only from USB-C, during an update. No battery (locked decision, `_shared/prototype-plan.md`).
- C5. The same USB-C port programs the MCU, from a PC, without an external adapter.
- C6. Everything the panel needs to run lives on our board: its boost circuit, its decoupling capacitors and its FPC connector (G5 to G8).

**Production (Tirta, 2026-12-16)**
- C11. Each order is 10 to 30 units, built with a PCB fab's assembly service. Goals in order: thinner and smaller than v1 (G13); then a lower cost per unit, mainly from buying the raw panel instead of the module (Tirta: about $10 saved per unit) (Q1).
- C12. Chip rule: the ESP32-C3 is used only if it is at least 40 % cheaper than the ESP32-C6 on the same route; otherwise the C6. If one is hard to buy in the C11 quantity, availability decides (Q3).
- C13. The fab assembles every part on our board except the ESP32 module: the FPC connector, the panel circuit (G6, G7) and, on the bare-module route, the USB-C, regulator and ESD parts (Q4).
- C14. The ESP32 module is hand-soldered with an iron, so its pads must be reachable at its edges: a XIAO, or a castellated module. Modules with pads only underneath (C3-MINI-1, C6-MINI-1, G15) are out (Q4).

**Compatibility with earlier stages**
- C7. The upload page and its 28,800-byte frame contract do not change (G10). The firmware is re-targeted by a firmware spec bump (new pin map, maybe a new chip), not rewritten here.
- C8. The firmware spec builds with both ESP-IDF and Arduino (fC1, fC2). The chosen MCU must have first-class support in both, or Tirta drops one of the two builds on purpose (Q3).

**Repository layout**
- C15. All build outputs go in `pcb/`. Committed: the KiCad project files (`.kicad_pro`, `.kicad_sch`, `.kicad_pcb`, project symbol and footprint libraries), the BOM, the pin map, the STEP and `check.md`. Git-ignored: fab outputs regenerated from the project (Gerbers, drill and placement files, their zip), KiCad backups and caches (`*-backups/`, `fp-info-cache`, `*.lck`). The builder adds these patterns to `.gitignore`.

**Tooling**
- C16. [mandated: Tirta's toolchain, 2026-12-16] The board is built in KiCad through the Konnect KiCad MCP (`mcp__konnect__*`). If Konnect does not answer, the build stops; no hand-written KiCad files instead (Q8).

**Board (Tirta, 2026-12-16)**
- C22. The fab is JLCPCB: its published design rules, its assembly service and its parts library (LCSC part numbers) (Q16).
- C24. A panel power switch cuts the 3.3 V from the XIAO's 3V3 pad to the whole panel circuit (the panel's VDDIO, pin 15, and the boost inductor, as on v1), driven from D5: the pad v1 wires to the module's PWR pin. High = panel on, as on v1, so the firmware's power cycle (fC9) is unchanged (Q6).
- C23. The panel plugs into a 24-pin 0.5 mm FPC connector on our board and is never soldered: panels and boards ship to Indonesia separately, and a bad panel must be swappable. The builder proposes the connector; with no better candidate, it uses the same type as the v1 driver board's connector. It must match the panel's contact side after the fold (mG17, mG40), be stocked at JLCPCB, and stay inside the G19 height (Q11).
- C21. Keep the v1 board's four corner holes at the same positions (G20), for M2.5 screws: the case needs them (Q14). They are Ø2.70 non-plated, so an M2.5 screw passes freely (case v2 spec Q2).
- C17. Standard 1.6 mm FR-4 (Q9). The layer count is the builder's choice, stated in the build report.
- C18. The board outline and the panel's position on it are those of the v1 bare driver board (G17), so the module CAD and the case work carry over (Q5).

**Givens**  (IDs from other specs carry a prefix, as in the assembly spec: `m` module CAD, `a` assembly, `f` firmware, `p` upload page; for example mG10 is module CAD spec G10.)

| ID | Quantity | Value | Unit | Source | Status |
|---|---|---|---|---|---|
| G1 | Raw panel | Waveshare SKU 35201 (module with driver board: 35486). Raw panel $7.49 each, $6.89 at 10 to 49; module $12.49, $11.89 at 10 to 49; saving about $5.00 per unit. No stock count shown | USD | `waveshare-1in54e/RESOURCES.md`; Waveshare store, read 2026-12-16 (Appendix B) | stated (seen) |
| G2 | Panel glass outline | 31.80 × 37.32 × 0.85 | mm | datasheet §3 | stated |
| G3 | Panel FPC | 24 contacts at 0.50 pitch, 12.50 wide, 14.30 from glass edge to tail end, 0.30 thick over a 6.0 mm PI stiffener | mm | mG10 to mG21 | stated |
| G4 | Panel supply | VDD 2.4 to 3.6 V, 3.0 typical; logic inputs referenced to VDDIO | V | datasheet §6.2 | stated |
| G5 | Panel current during a refresh, and in deep sleep | not published (left blank as "TBD" in the datasheet) | mA, µA | datasheet §6.2, §6.3 | open: measured on the bench (A5) |
| G6 | Panel boost circuit (reference) | 47 µH inductor from 3.3 V, with one 1 µF/25 V input capacitor from its 3.3 V end to ground (datasheet C3); AO3400 N-MOSFET, gate on GDR with 1 MΩ to ground; 2.2 Ω current-sense resistor on RESE; three MBR0530 Schottky diodes; one 1 µF/25 V charge-pump capacitor (datasheet C5). With G7 that makes 13 capacitors of 1 µF/25 V in all | – | datasheet §7 application circuit; identical on the Waveshare module schematic | stated |
| G7 | Panel decoupling (reference) | one 1 µF/25 V capacitor to ground on each of pins 4, 5, 15, 16 and 18 to 24; VGH on pin 21, VGL on pin 23 | – | datasheet §7 | stated |
| G8 | Panel pins needing care | pins 1, 6, 7 NC, keep open; pin 8 BS0 low = 4-line SPI; pin 9 BUSY low = busy on this panel (the datasheet text says the reverse) | – | datasheet §5; Pi bench 2026-12-01 (fG14) | stated; BUSY measured |
| G9 | Driver-board parts v1 needs and v2 may drop | TXB0108 level shifter (for 5 V hosts), ME6217C33 3.3 V LDO with enable on PWR, SI2301 + BSS138 power switch, BS switch, 9-pin header | – | Waveshare module schematic | stated |
| G10 | Frame size | 28,800 | byte | pG4; fG1 | stated |
| G11 | Firmware image size, display-test mode, ESP-IDF, C6 | 259,200 B (16.9 % of a 1,536,000 B partition) | byte | `bench/2026-12-14-xiao-c6-first-flash/display-test.log` | measured |
| G12 | Full refresh time | 27 | s | datasheet; Pi bench: 4 refreshes in 125 s | stated |
| G13 | v1 case thickness; width | 16.9; 40.0 | mm | assembly first build, commit f06d908; aG18 | measured |
| G14 | XIAO ESP32-C6 | 20.95 × 17.78 × 1.25 board; 4.46 tall to the top of its USB-C | mm | aG7, aG8 | measured |
| G15 | Espressif module sizes (candidates) | ESP32-C3-MINI-1 and ESP32-C6-MINI-1: 13.2 × 16.6, pads on the underside. ESP32-C3-WROOM-02: 18.0 × 20.3 × 3.2, larger edge pads | mm | Espressif datasheets and KiCad library | stated; heights of the MINI modules to be read from the datasheets |
| G16 | USB-C plug overmold limit | 12.35 × 6.50 | mm | aG20 | stated |
| G17 | Board outline (v1 bare driver board) | 33.00 (X) × 48.00 (Y), R2.50 corners; FPC notch centred on the −Y edge, 16.50 wide × 2.00 deep; the panel centred on the board (margins 0.60 in X, 5.34 in Y) | mm | mG25, mG26, mG27, mG35 | measured |
| G18 | v1 stack, panel front to board back | 2.75 = 0.85 panel + 0.30 tape gap + 1.60 board | mm | mG28, mG37 | measured |
| G20 | Mounting holes | 4, Ø2.70 non-plated (Ø2.50 on the v1 board), for M2.5 screws, each concentric with its R2.50 corner: centres 2.50 in from both edges, X ±14.00, Y +18.74 / −24.26 (same frame as G17) | mm | mG29; Ø2.70 from case v2 spec Q2 | measured; Ø2.70 decided |
| G19 | Thickness target, panel front to the highest point on the board back | 7.21 = 2.75 (G18) + 4.46 (XIAO, flat side to the top of its USB-C, G14) | mm | Tirta, 2026-12-16; arithmetic | stated |

**Method**
- C25. [suggested] Copy the v1 switch: SI2301 P-MOSFET with a 100 kΩ gate pull-up to 3.3 V, switched by a BSS138 whose gate takes D5 through 10 kΩ and has 100 kΩ to ground, so the panel stays off while D5 floats at boot (Waveshare module schematic). v1's ME6217 regulator, which PWR also enabled, is not needed (G9).
- C19. [suggested] Wire the panel signals to the same XIAO pads as on v1 (D10 DIN, D8 CLK, D1 CS, D2 DC, D3 RST, D4 BUSY, D5 panel power; `_shared/prototype-plan.md`), so the C6 firmware's pin settings stay the same. On a C3, D8 is a boot strapping pin (GPIO8): nothing on the panel side may hold it low at reset (Appendix B).
- C20. [suggested] No copper on our board under the XIAO except its edge pads: the C3 and C6 have test and battery pads underneath, not necessarily in the same places (Appendix B).
- C9. [suggested] Copy the panel circuit from the datasheet §7 reference (G6, G7) value for value. The vendor guarantees the panel's behaviour only with its own controller and waveform; changing the boost parts is a risk with no gain at this size.
- C10. [suggested] Run the panel straight from the MCU's 3.3 V: no level shifter (G9). Panel and MCU share one logic voltage (G4).

## 3. Deliverables

- **D-1** [must] The board is built for a Seeed XIAO ESP32-C6, soldered flat on the board back by its castellated edge pads (Q13). USB-C, the 3.3 V regulator and the BOOT and RESET buttons come with the XIAO; our board has none of its own.
- **D-2** [must] A schematic covering: the FPC connector and the G6/G7 panel circuit; the XIAO's edge pads (5V, GND, 3V3, D0 to D10); the panel's 3.3 V taken from the XIAO's 3V3 pad, through the panel power switch (C24, A5).
- **D-3** [must] A PCB layout that sits behind the panel inside the G17 outline and the G19 height (C18), with the module's antenna keep-out honoured and the FPC fold matching G3.
- **D-4** [must] A bill of materials for the fab's assembly service (C13, C22), every part with a manufacturer part number and the fab's own part number. The XIAO is listed as hand-soldered, not fab-assembled.
- **D-5** [should] A pin map for the firmware spec bump (C7): for DIN, CLK, CS, DC, RST, BUSY and the panel power switch (C24), the XIAO pad, the C6 GPIO and the C3 GPIO.
- **D-6** [should] A STEP model of the assembled board, for the case v2 in `assembly/`.
- **D-7** [should] Test points for the bench: 5 V, 3.3 V, VGH, VGL, BUSY, and the SPI lines.
- **D-8** [should] The same board also takes a XIAO ESP32-C3 with no change (Appendix B: same pads), so a C3 can stand in if C6 stock runs out (C12, C19, C20).

## 4. Acceptance Criteria

*Thresholds marked (Qn) are not set yet.*

- **AC-1** (D-2, C6) Every FPC pin is connected as in the datasheet §5 pin table and the §7 circuit, and pins 1, 6 and 7 are open (G8). Checked line by line against the datasheet: 24 of 24 correct passes.
- **AC-2** (D-2) The schematic's electrical rule check reports 0 errors.
- **AC-3** (D-3) The layout's design rule check against JLCPCB's published rules (C22) reports 0 errors.
- **AC-4** (D-3, D-6, C18) In the build's STEP, fully fitted: no part of the board falls outside the G17 outline, and from the panel front to the highest point on the board back measures 7.21 mm or less (G19). Both read from the STEP and reported with the measured values.
- **AC-5** (C4) Needs device: a USB-C to USB-C cable from a phone charger powers the board, and so does a USB-A to USB-C cable. A board without CC resistors fails the first case.
- **AC-6** (C5) Needs device: a PC flashes the firmware over the board's USB-C with no adapter, and recovers a board whose firmware is broken, using only what is on the board.
- **AC-7** (C6, C7) Needs device: the firmware's display test shows the factory frame and `out/face.bin` exactly as on v1 (fAC-6), five refreshes in a row with no failure.
- **AC-8** (C7) Needs device: a phone joins the keychain's network and uploads a frame from 1 m away with the board inside the case v2 (A3).
- **AC-9** (D-8) Needs device: two boards from the same order, one fitted with a XIAO C6 and one with a XIAO C3, each pass AC-6 and AC-7 with their own firmware build.
- **AC-10** (D-4, C13) Every BOM line has a manufacturer part number and the fab's part number, and the fab showed stock for at least 30 boards on the build date; the report gives the date and lists the extended (fee-charging) parts.
- **AC-11** (D-5, C19) Every pin-map line matches the schematic's net for that signal, checked from the netlist: 7 of 7 correct passes.
- **AC-12** (D-7, C20) Every test point named in D-7 is on the board, labelled on the silkscreen, and not under the XIAO.
- **AC-13** (C21) The four holes in the layout are Ø2.70 non-plated at the G20 centres, each within 0.05 mm, read from the board file.
- **AC-14** (D-1) The XIAO footprint lines up with the vendor STEP (`cad/` file "Seeed Studio XIAO ESP32-C6.step"): all 14 edge pads within 0.10 mm in the build's 3D model.

## 5. Non-Goals

- NG-1. **No battery, no charging, no power path.** Locked decision (C4).
- NG-2. **No chip-down ESP design.** The module carries the crystal, flash and antenna (C3).
- NG-3. **No radio certification work** beyond what the module already carries (A4).
- NG-4. **No change to the upload page** or its frame format (C7).
- NG-5. **No firmware in this stage.** The firmware spec is bumped for the new board after this one is built (C7, D-5).
- NG-6. **No case design here.** The case v2 is an assembly-stage spec that reads this board's STEP (D-6).
- NG-7. **No non-Espressif MCU** (nRF, RP2040, STM32) (C1).
- NG-8. **No buttons of our own.** The XIAO's BOOT and RESET are enough (Q7).
- NG-9. **No hold-up circuit for an unplug mid-refresh.** Recovering after one is the firmware's job, for the firmware spec bump (C7, Q12).

## 6. Open Questions / Assumptions

### Questions (answered 2026-12-16)
- **Q1. Why v2, and how many.**
  - **Answer:** thinner and smaller first; cheaper second, mainly by buying the raw panel (about $10 saved per unit against the module; Waveshare lists the raw panel at about $9). Runs of 10 to 30 units, enough for a fab's assembly service. → C11, G1, §1 Decision
- **Q2. Bare module or XIAO carrier.**
  - **Answer:** the XIAO soldered on is preferred; it may be hard to buy in bulk, so a bare module is the fallback. Final pick after the pricing research. → §1 Decision, Q13
- **Q3. Which chip.**
  - **Answer:** either works. The C3 only if at least 40 % cheaper than the C6; otherwise the C6, or whichever is easier to buy. Make the board take both if possible. → C12, D-8, AC-9, Q13
- **Q4. Who assembles it.**
  - **Answer:** the fab assembles the panel's support parts; the ESP32 module is soldered by hand, not by the fab. → C13, C14

- **Q5. Outline.**
  - **Answer:** the outline of the v1 bare driver board, as measured for the module CAD. → G17, C18, AC-4
- **Q8. Deliverable and tool.**
  - **Answer:** `code`: a KiCad project built through the Konnect KiCad MCP. → header, C15, C16
- **Q9. Thickness.**
  - **Answer:** a standard 1.6 mm board. Target thickness: the v1 module's panel front to board back, plus a XIAO soldered on the back: 2.75 + 4.46 = 7.21 mm. → C17, G18, G19, AC-4
- **Q13. Route and chip pick.**
  - **Answer:** XIAO ESP32-C6, as proposed from the research (Appendix B). → D-1, D-2, D-5, D-8, §1 Decision
- **Q14. Mounting holes.**
  - **Answer:** keep the four Ø2.50 holes for M2.5 screws at the v1 positions; the case needs them, and the outline stays anyway. → C21, G20, AC-13
- **Q7. User button.**
  - **Answer:** none for now; no extra buttons are needed. → NG-8
- **Q11. FPC connector.**
  - **Answer:** the builder proposes one; with no better candidate, the same type as the v1 board's. The panel must plug in, not be soldered: panels and boards ship separately, and a bad panel can be swapped. The connector's height is not a concern next to the XIAO's. → C23
- **Q12. Unplugging mid-refresh.**
  - **Answer:** not the board's job. The firmware must recover after one. → NG-9
- **Q16. Which fab.**
  - **Answer:** JLCPCB. → C22, AC-3, D-4
- **Q6. Panel power switch.**
  - **Answer:** keep it, on D5, the pad v1's PWR wire uses. → C24, C25, D-2, D-5

### Open questions
None.

### Assumptions (treat as true until changed)
- **A1.** The raw panel SKU 35201 has the same glass, FPC and pinout as the panel on the v1 module, so the module CAD Givens (G2, G3) apply. ⚠ *Unconfirmed: measure the first raw panel against them; affects G2, G3, D-3.*
- **A2.** The board needs no 5 V logic anywhere: USB 5 V feeds only the regulator. ⚠ *Unconfirmed: Tirta confirms; affects C10.*
- **A3.** The radio only needs to reach a phone held about 1 m away, so an antenna partly shadowed by the panel or a hand is acceptable. ⚠ *Unconfirmed: Tirta confirms the distance; affects AC-8, Q5.*
- **A5.** The XIAO C6's 3V3 pad can supply the panel's refresh current on top of the chip's own load. ⚠ *Unconfirmed: the datasheet gives no panel current (G5). Measure the v1 module's 3.3 V current during a full refresh, peak and average, and compare it with the XIAO's regulator rating before the first order; affects D-2, AC-7.*
- **A6.** Waveshare can supply 30 raw panels (SKU 35201) per order. Only Waveshare (no stock count shown) and AliExpress sellers list it (Appendix B). ⚠ *Unconfirmed: Tirta asks Waveshare before the first order; affects the order only, not the build.*
- **A4.** These are personal units, not sold, so no FCC/CE testing is planned. ⚠ *Unconfirmed: Tirta confirms; affects NG-3.*

## 7. Builder Instructions

1. Read the whole spec. Ask only what it does not answer, then wait for "go".
2. Produce only a KiCad project through Konnect (C16), in `pcb/` (C15). First check that Konnect answers (`mcp__konnect__get_installation_info`); if not, stop. No firmware, no case, no chip-down RF (NG-2, NG-5, NG-6).
3. Finish and check every [must] before starting any [should].
4. Copy the panel circuit from G6 and G7 value for value (C9). List every other part value or number you introduce at the top of the build report, with its source.
5. Pick only parts the fab can assemble in the C11 quantity, except the hand-soldered module (C13, C14).
6. Stop and report instead of improvising when: a Given disagrees with a datasheet you open; a part has no stock for 30 units; the board cannot fit the outline or the height (AC-4); AC-2 or AC-3 still fails after 3 attempts (one attempt = one change plus a full ERC or DRC re-run).
7. Output: the design files, the BOM (D-4), the pin map (D-5), the STEP (D-6), and `pcb/check.md` ending with a table: AC → pass/fail → evidence. Needs-device ACs are marked "bench" and left for `bench/`.

## Appendix A: Findings so far

**MCU options (spec author's comparison, 2026-12-15; prices not checked, confirm on the supplier before choosing).**

| Option | Native USB | Arduino | ESP-IDF | Form | Main cost | Verdict so far |
|---|---|---|---|---|---|---|
| ESP8266 (ESP-12F etc.) | no: needs a USB-serial bridge (CH340 class) and an auto-reset circuit | yes (ESP8266 core) | no: ESP8266 has its own, older SDK | castellated, 16 × 24 mm, larger than the MINI modules | bridge chip and parts cancel the chip saving; a 12-year-old part | against: breaks C8 and adds parts |
| ESP32-C2 (ESP8684) | no: needs a bridge | not first-class: Arduino as an IDF component or a rebuilt core | yes | MINI-style modules | same bridge problem | against: breaks the easy Arduino build |
| ESP32-C3 (C3-MINI-1, C3-WROOM-02) | yes (USB Serial/JTAG) | yes | yes | MINI 13.2 × 16.6, pads under (out by C14); WROOM-02 18 × 20.3, edge pads | cheapest with native USB | lowest sensible chip |
| ESP32-C6 (C6-MINI-1, C6-WROOM-1) | yes | yes | yes | MINI 13.2 × 16.6 (out by C14); WROOM-1 larger, edge pads | slightly above C3 | the firmware already runs on it (G11); Wi-Fi 6 and Thread are unused |
| XIAO ESP32-C6 as a module | yes, plus its own USB-C, regulator and buttons | yes | yes | castellated, 20.95 × 17.78, 4.46 tall | a few dollars more per unit | least design risk; v1 firmware unchanged except pins |

Why "downgrade" saves little here: the radio, not the CPU, sets the floor. Any part that does Wi-Fi SoftAP needs about the same module, antenna and 3.3 V supply. The real costs on the board are the bridge chip you add without native USB, and the time to design USB, power and boot circuitry you would otherwise get with the XIAO.

**Things the brief did not mention that the board needs anyway:** 5.1 kΩ pull-downs on both USB-C CC pins (without them a C-to-C charger gives no power, AC-5); ESD protection on the USB lines; a regulator sized for Wi-Fi transmit bursts plus a refresh, with bulk capacitance; access to the boot strap pin for recovery (AC-6); the antenna keep-out (no copper under it, at a board edge, away from the panel).

**Sources:** panel datasheet `waveshare-1in54e/1.54inch_e-Paper_(E).pdf`; module schematic `waveshare-1in54e/repo/hardware/schematics/`; arduino-esp32 README on C2 support; Espressif module datasheets and KiCad footprint library (sizes in G15).

## Appendix B: Price and availability research (2026-12-16)

Done by a separate research session on 2026-12-16. Labels: **seen** = read on the live page that day; **snippet** = from a search-engine copy, page date unknown; **est.** = an estimate, never a quote. USD; shipping not included. Not readable that day: AliExpress (login wall), Tokopedia (no answer), LCSC and JLCPCB product pages (prices load by script).

| Item | Source | Qty 1 | 10+ tier | Stock | Label |
|---|---|---|---|---|---|
| Raw panel 35201 | Waveshare | $7.49 | $6.89 (10 to 49) | not shown | seen |
| Module 35486 | Waveshare | $12.49 | $11.89 (10 to 49) | not shown | seen |
| XIAO ESP32-C3 | Seeed | $4.90 | bulk quote form only | not shown | seen |
| XIAO ESP32-C6 | Seeed | $5.20 | bulk quote form only; $4.99 at 10+ on Hackster (snippet) | not shown | seen |
| XIAO C3 / C6 | DigiKey SG | $5.63 / $5.68 | – | 20,022 / 2,956 | seen |
| XIAO C3 / C6 | Tokopedia | about $9.38 / $9.52 | – | C6 is a 30-day pre-order | snippet |
| C3-WROOM-02-N4 | DigiKey SG | – | $3.13 (10), $2.96 (25) | 4,460 | seen |
| C6-WROOM-1-N4 | DigiKey SG | – | $4.73 (10), $4.48 (25) | 2,933; only 52 at LCSC | seen |
| C3-MINI-1-N4 / C6-MINI-1-N4 | DigiKey SG | – | $3.02 / $4.21 (10) | 3,736 / 588 | seen; out by C14; C3-MINI-1-N4 is Not For New Designs |

**Per-unit estimate at 20 units** = raw panel $6.89 + ESP32 part + our assembled board about $1.65 (est. from JLCPCB's published assembly fees, updated 2026-10-22: $8.18 setup, $1.53 stencil, $3.07 per extended part, $0.0016 per joint. Assumed: 2 extended parts, about 80 joints, about $0.45 of parts and about $5 for 20 bare boards. Gives about $2.51 / $1.65 / $1.36 per unit at 10 / 20 / 30). Shipping about $15 to $25 per order (est.).

| Route | Per unit at 20 (est.) |
|---|---|
| (a) raw panel + XIAO C3 | $13.44 |
| (b) raw panel + XIAO C6 | $13.74 |
| (c) raw panel + C3-WROOM-02 + about $1.00 of USB, regulator and button parts | $12.67 |
| (d) raw panel + C6-WROOM-1 + the same parts | $14.27 |
| v1 for reference: module + XIAO C6, no custom board | $17.09 |

**C12 check (C3 at least 40 % cheaper?):** no, on every route. XIAO: (5.20 − 4.90) / 5.20 = 5.8 %. WROOM module alone: 33.8 %; with the added parts, 27.9 %.

**Availability for 30 from Indonesia:** XIAOs: easy (DigiKey SG holds thousands; Seeed states no limit). Bare WROOM modules: fine at DigiKey; thin at LCSC for the C6. **Raw panel: the risk** (A6). Indonesian marketplace XIAOs cost about 1.8 times Seeed's price.

**One board for both XIAOs (D-8):** the XIAO C3 and C6 are both 21 × 17.8 mm with the same 14 edge pads (5V, GND, 3V3, D0 to D10) in the same places; only the GPIO numbers behind the D pins differ, so each chip needs its own firmware build. On the C3, D8 (GPIO8) is a strapping pin (C19). The C6's strapping and RF-switch pins are not on the edge pads. The XIAO C3 has no antenna on the board; it ships with an external U.FL antenna. Espressif lists C3-MINI-1 and C6-MINI-1 as pin-compatible; not checked further, since C14 rules both out.

**Hand-soldering note for the fallback:** the WROOM modules have castellated edges, which an iron can reach, but also a centre ground pad. That pad needs a via from the back of our board or hot air.

**Indonesia import (not in the totals):** parcels up to USD 3 FOB pay no duty. From USD 3 to 1,500: 7.5 % duty plus about 11 % VAT (PMK 199/2019 and 96/2023, as summarised by PwC and DDTC). No 2026 change found.
