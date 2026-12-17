# Custom PCB: part and usage review

Reviewed 2026-12-16 against spec v0.9 and the built board in `CustomPCB/` (KiCad 10.0.8). Review only: nothing in `specs/`, `pcb/CustomPCB/`, `pcb/fab/`, the BOM or `check.md` was changed. The project was read from a scratchpad copy with `kicad-cli` (netlist) and KiCad's Python (`pcbnew`, read-only); the board was never opened or saved in KiCad.

**Result: 34 checks. 23 ok, 6 risk, 0 wrong, 5 could not verify.** Nothing I found would stop the board from working electrically. What can still sink a first order is how the parts are placed by the fab (CPL rotation), whether the real ribbon seats in J1, and a few numbers nobody has measured yet (all in section 3).

Source tags used below: **[WS-DS]** `waveshare-1in54e/1.54inch_e-Paper_(E).pdf` (page numbers are the printed ones); **[WS-SCH]** `waveshare-1in54e/repo/hardware/schematics/1.54inch e-Paper Module (E)__schematics.pdf`; **[WS-DEMO]** `waveshare-1in54e/repo/example/ESP32/`; **[J1-DS]** XUNPU FPC-05FB-NPH20 series drawing, linked from LCSC C2856831 (`datasheet.lcsc.com/datasheet/pdf/e480b0871d0881a4ae70dd94a2979182.pdf`); **[LCSC]** / **[JLC]** the part's public LCSC detail record and JLCPCB's public part-search record, read anonymously on 2026-12-16 (no sign-in, nothing uploaded); **[netlist]**, **[pcb]** the built project.

---

## 1. What the Waveshare design says the panel needs

**FPC (24 contacts, 0.5 mm pitch)** [WS-DS §4, §5; module CAD Givens G10 to G21]: ribbon 12.50 wide, 0.30 ±0.03 thick over a 6.0 ±0.3 PI stiffener on the face opposite the contacts, contacts 0.30 ±0.03 wide and 3.2 ±0.2 long from the tail end, 14.3 from glass edge to tail end. Front view shows pin 1 on the left, pin 24 on the right, contacts on the screen face.

| FPC pin | Signal | What it needs [WS-DS §5, §7; WS-SCH] |
|---|---|---|
| 1, 6, 7 | NC | keep open |
| 2 | GDR | gate of boost N-MOSFET Q1 (AO3400); 1 MΩ (R2) from gate to GND |
| 3 | RESE | source of Q1; 2.2 Ω (R1) to GND is the current sense |
| 4 | VDDL | 1 µF/25 V to GND (C1) |
| 5, 16 | VSPL1, VSPL2 | 1 µF/25 V each to GND (C2, C6) |
| 8 | BS0 | GND = 4-line SPI (Waveshare: jumper, J1 on the module sheet) |
| 9 | BUSY | output; **low = busy on this panel** (datasheet text says the reverse; G8, Pi bench) |
| 10 to 14 | RST, DC, CS, SCL, SDA | inputs, VIH = 0.7·VDDIO |
| 15 | VDDIO | 3.3 V (2.4 to 3.6 V) + 1 µF/25 V (C4) |
| 17 | VSS | GND |
| 18, 19, 20, 22 | VSNL1, VSNL2, VSPH, VSNH | 1 µF/25 V each to GND (C7, C8, C9, C11) |
| 21 | VGP (VGH) | boost output, +; 1 µF/25 V (C10) |
| 23 | VGN (VGL) | boost output, −; 1 µF/25 V (C12) |
| 24 | VCOM | 1 µF/25 V (C13) |

**Boost circuit** (drawn the same in [WS-DS §7] and [WS-SCH]): L1 47 µH from 3.3 V to the Q1 drain; C3 1 µF/25 V from the 3.3 V end of L1 to GND; Q1 AO3400, gate GDR, source RESE; R1 2.2 Ω RESE to GND; R2 1 MΩ gate to GND; D3 MBR0530 anode at the Q1 drain (SW), cathode VGH; C5 1 µF/25 V from SW to a pump node; D1 MBR0530 anode at the pump node, cathode GND; D2 MBR0530 anode VGL, cathode the pump node. I zoomed the schematic to confirm the diode directions: D1 and D3 point down, D2 points up. That is a positive rectifier (D3) and a negative charge pump (D1 clamps, D2 delivers). Thirteen 1 µF/25 V capacitors in all (C1 to C13).

**Parts on the Waveshare driver board that exist only for the module** [WS-SCH]: TXB0108PWR level shifter (+ C16, C17 1 µF/50 V), ME6217C33M5G 3.3 V LDO (+ C18 100 nF, C19 1 µF/50 V, C20 NC), power switch SI2301CDS-T1-E3 (Q2, source on VCC_INT) with R6 100 kΩ gate pull-up, BSS138LT1G (Q3) with R13 10 kΩ and R14 100 kΩ, R12 NC/47 k (EPD_PWR), C15 100 nF/50 V on the switch input, 9-pin header P1, BS jumper.

**Electrical numbers** [WS-DS §6]: VDD 2.4 / 3.0 / 3.6 V; absolute max 6.0 V; VIH ≥ 0.7·VIO; VOH ≥ VIO − 0.4 V. Update current and sleep current are "TBD". Waveshare's product page gives refresh power under 40 mW (about 12 mA average at 3.3 V; a peak is not given). **The datasheet does not state VGH or VGL.** The demo code sends only reset and command 0xE9 (waveforms are in OTP) and gives no voltage settings [WS-DEMO `EPD_1in54e.cpp`]. So rail voltages are unknown to me; the only evidence they stay under 25 V is that Waveshare fits 25 V capacitors.

---

## 2. Component-by-component check

Verdicts: **ok** / **risk** / **wrong** / **could not verify** (cnv).

| # | Part / group | Role | Check | Verdict | Evidence |
|---|---|---|---|---|---|
| 1 | J1 pitch, count, width | FPC socket | 0.5 mm pitch, 24 P, circuits 0.30 wide, (N+1)·0.5 = 12.5 mm ribbon width: all equal the panel ribbon (12.50, 0.30 ±0.03, 0.50 pitch) | ok | [J1-DS] "recommended FPC/FFC dimension"; [LCSC] C2856831 (24P, 0.5 mm, 500 mA, 50 V); G3, G11, G13, G15 |
| 2 | J1 ribbon thickness | | Connector takes a 0.30 ±0.02 ribbon (LCSC: "FFC thickness 0.3 mm"). The panel's is 0.30 ±0.03 over its stiffener, so the 0.33 end of the panel's range is 0.01 mm over what the drawing calls for. The stiffener is the part the connector grips, and 0.1 base + 0.2 stiffener = 0.30 nominal, so the nominal fit is right. The 6.0 mm length also matches the stiffener length in the connector drawing | risk (low) | [J1-DS] right side of the dimension drawing "0.30 ±0.02", "6.00"; G18 to G20 |
| 3 | J1 contact side | | Double-sided (top and bottom) contacts, so either ribbon face works. The ribbon's pads face away from the board after the fold; pin order is unaffected (the fold keeps X) | ok | [J1-DS] title "后翻双面接" (rear flip, double-sided); [LCSC] "Double-Sided Contacts, Top and Bottom Entry"; check.md note 1 |
| 4 | J1 lock, insertion direction | | Flip-top, rear-hinged lid, ribbon enters from the mouth. Mouth faces the −Y edge (MP pads at Y 120.75, mouth at about Y 123.0, notch bottom 124.76). The lid opens backward, over free board (nearest parts 7 mm away) | ok | [LCSC] "Locking: Flip-Top"; [pcb] pad coordinates; STEP envelope 0 to 5.5 mm deep |
| 5 | J1 land pattern | | 24 pads 0.30 × 1.20 at 0.5 pitch; two mounting pads 2.0 × 1.8 at ±7.3 mm, 3.25 mm from the pad row. All equal the datasheet's land pattern ((pin−1)·0.5 + 3.1 = 14.6 mm between mount pads, 3.25, 1.20, 0.30, 2.00, 1.80). Mouth is 3.76 mm from the outline; v1's was 3.70 (module CAD G30) | ok | [J1-DS] bottom-left drawing; [pcb] pads |
| 6 | J1 solder mask and paste | | Pads are 0.30 wide with 0.20 gaps. The project sets mask expansion 0.0 mm, so JLCPCB applies its own; with the usual 0.05 mm per side the mask web is about 0.1 mm, at the fab's limit. They may drop the web and leave a bridged-mask strip; a solder bridge is possible on a 24-pin 0.5 mm part | risk (low) | [pcb] design settings; JLCPCB's mask rules not re-read |
| 7 | J1 pin 1 and numbering direction | | Pad 1 is at X 94.25 (−X), pad 24 at X 105.75, in the front-view frame. The panel's pin 1 is on the left of the front view, and the fold about an X-parallel line keeps it at −X. Footprint pad 1 sits at the "A" end in the connector drawing. Nets match the datasheet pin table 24 of 24 (checked again from the netlist) | ok | [WS-DS §4 front view, §5]; G17, G38; [netlist]; [J1-DS] |
| 8 | J1 insertion depth, contact length | | Modelled ribbon end is 4.3 mm inside the mouth (check.md). The connector drawing I read gives no internal insertion depth. The panel's contact length is 3.20 ±0.2 and the connector wants 3.00 min exposed circuit, so the worst case has zero margin. The mouth position equals v1's, so the geometry is the same as the Waveshare module's, but I could not confirm that connector's depth | could not verify | [J1-DS]; G16; module CAD C12/C15; check.md "Read before ordering" 2 |
| 9 | Q1 AO3400A | boost switch | Pinout G1/S2/D3 matches the pads. 30 V, 5.7 A. Vth 0.65 to 1.45 V, 48 mΩ at 2.5 V. Same part family as Waveshare's AO3400. The SW node is clamped to VGH + Vf by D3, so 30 V holds as long as VGH stays below about 25 V (not published) | ok | AOS AO3400A datasheet (LCSC download), p.1 to 2; [netlist] |
| 10 | Q2 SI2301CDS | panel power switch | Pinout G1/S2/D3 (Vishay: "Pin 1 gate, pin 2 source, pin 3 drain"). Source on +3V3, drain on EPD_3V3: the body diode blocks the supply when off. −20 V, −3.1 A, Vgs ±8 V (gate swings 0 to 3.3 V), Vth −0.4 to −1.0 V, 142 mΩ at −2.5 V, so 3.3 V drive is fine | ok | Vishay Si2301CDS datasheet p.1, pin text in the layout section; [netlist] |
| 11 | Q3 BSS138LT1G | switch driver | Pinout G1/S2/D3 (onsemi: "PIN 1. GATE"). Vth 0.5 to 1.5 V; 5.6 Ω at 2.75 V, fine for pulling a 100 kΩ-pulled gate. 50 V, 200 mA | ok | onsemi BSS138L datasheet p.1, p.2, outline page; [netlist] |
| 12 | R3, R4, R5 and Q2/Q3 as a switch | | Same topology as Waveshare: R5 100 kΩ gate pull-up (R6), R3 10 kΩ in series with D5 (R13), R4 100 kΩ gate to GND (R14). D5 floating at reset gives off. High = on. D5 is GPIO23, not a strapping pin | ok | [WS-SCH] sheet C2; [netlist]; Espressif ESP32-C6 strapping pins (GPIO4/5/8/9/15), from memory, not re-read |
| 13 | D1 to D3 MBR0530T1G | rectifier, clamp, pump | Polarity matches Waveshare on all three (D3 A=SW K=VGH; D1 A=pump K=GND; D2 A=VGL K=pump). Reverse stress is about |VGH| or |VGL|, below the 30 V rating. SOD-123 pad 1 = cathode, 500 mA, 430 mV at 0.5 A | ok | onsemi MBR0530 datasheet p.1; [WS-SCH] zoom; [netlist]; [pcb] D1 pad 1 = GND |
| 14 | L1 SWPA4030S470MT | boost inductor | 47 µH as Waveshare. 4 × 4 mm, Isat 950 mA, Irms 720 mA, 579 mΩ. Series described as shielded | ok | [JLC] attributes for C54731; Evelta listing (shielded); [pcb] pads 1.1 × 3.7 at 3.0 mm pitch |
| 15 | L1 peak current and shielding | | The panel's peak switch current (set by RESE) is not published, so I cannot compare it with 950 mA. I could not open the Sunlord PDF (LCSC serves a web page instead), so "shielded" rests on the series description and a retailer listing | could not verify | LCSC datasheet link redirected to the shop front page |
| 16 | C1 to C13: values, count, nets | decoupling, boost | 13 × 1 µF, each on the rail Waveshare puts it on: C1 VDDL, C2 VSPL1, C3 at L1's 3.3 V end, C4 VDDIO, C5 SW-pump, C6 VSPL2, C7/C8 VSNL, C9 VSPH, C10 VGH, C11 VSNH, C12 VGL, C13 VCOM. Package 0603 is fine | ok | [WS-DS §7]; [netlist] |
| 17 | C1 to C13: voltage rating, DC bias | | Fitted: Samsung CL10A105KB8NNNC, 1 µF ±10 % **50 V** X5R. Waveshare uses 25 V. A 50 V part keeps much more capacitance at 15 to 20 V. Exact derating is not in the datasheet I could read (it is the catalog; the DC-bias curve is in Samsung's tool). A bigger rating can only help | ok | [LCSC] C15849; Samsung MLCC catalog, line "CL10A105KB8NNN 1 µF 50 V 10 %" |
| 18 | C1 to C13: labels | | Schematic value, BOM Comment and BOM-jlcpcb Comment all read "1uF/25V" but the part is 50 V. Harmless to the fab (the LCSC number rules), confusing for whoever reads the BOM | risk (low) | `pcb/BOM.csv`, `pcb/fab/BOM-jlcpcb.csv` |
| 19 | R1 2.2 Ω, R2 1 MΩ | sense, gate pull-down | Values as Waveshare. 1 %, 100 mW, 0603. R1 carries only the Q1 switching current; at any plausible peak (a few hundred mA, a few µs) the average power is far under 100 mW. Part code 0603WAF220**K**T5E = 220 × 10⁻² = 2.2 Ω (Uni-Royal's multiplier code K = 10⁻²) | ok | Uni-Royal data sheet §2.4; [LCSC] C22939 / C22935; sense threshold not published |
| 20 | XIAO connections, strapping and boot | | Pads map correctly (pad 2 D1 CS, 3 D2 DC, 4 D3 RST, 5 D4 BUSY, 6 D5 panel power, 9 D8 CLK, 11 D10 DIN, 12 3V3, 13 GND, 14 5V). GPIO numbers in `pinmap.md` match Seeed's XIAO ESP32-C6 pinout (D8 = GPIO19 and D10 = GPIO18 are the hardware SPI pins). None of D0 to D10 is a strapping pin on the C6; USB and boot buttons stay with the XIAO. D0, D6, D7, D9 are open (no pull needed). Only caveat: on a C3 D8 is a strapping pin (already noted in check.md) | ok | [netlist]; `pinmap.md`; Seeed wiki, from memory of the pinout, not re-fetched |
| 21 | XIAO footprint pads | | 14 pads, centres within 0.001 mm of the vendor STEP. Each pad is 3.6 × 1.8 mm: that reaches 2.8 mm inboard of the XIAO's edge and 0.8 mm outboard. If the XIAO's underside has exposed pads or test points within 2.8 mm of its edges, they would sit on our bare copper. I could not check the XIAO's underside layout | could not verify | [pcb] footprint; `XIAO_ESP32-C6_Flat_SMD.kicad_mod` |
| 22 | XIAO 3V3 pad as panel supply | | Seeed publishes no current rating for the C6's 3V3 pad, and sources disagree on whether it is an LDO or a buck output. The load is small (Waveshare: under 40 mW per refresh, about 12 mA average) but the boost draws spikes through 47 µH. This is open assumption A5 | could not verify | Waveshare 1.54" (E) product page; Seeed forum threads (no figure given); spec A5 |
| 23 | XIAO antenna placement | | The XIAO's ceramic antenna is, to my knowledge, at the end opposite the USB-C, which here is the end facing the panel's FPC and the boost circuit, behind the glass. The 3 mm copper keep-out follows the spec. I did not check the antenna position in the STEP | could not verify | check.md "Antenna keep-out"; spec A3 |
| 24 | Test points TP1 to TP12 | | 12 pads Ø1.5 on the back, none under the XIAO, each on its own net, labelled. VGH and VGL are exposed (±20 V class, harmless but touch-sensitive) | ok | [netlist]; `board-back.png` |
| 25 | Mounting holes H1 to H4 | | Ø2.5 at X 86/114, Y 81.26/124.26 (spec X ±14, Y +18.74/−24.26), non-plated | ok | [pcb] |
| 26 | Waveshare parts left out | | TXB0108, ME6217 LDO and its caps, 9-pin header, BS jumper, R12: none is needed (3.3 V logic, XIAO regulator, BS hard-wired to GND via J1 pin 8). The omission is deliberate (spec G9, C10) | ok | [WS-SCH]; spec G9 |
| 27 | C15 (100 nF at the switch input) left out | | Waveshare puts 100 nF on the switch's input. Here Q2's source goes straight to the XIAO pad, with no local capacitor on +3V3. The boost's current steps are decoupled only by C3 (after Q2) and the XIAO's own capacitors | risk (low) | [WS-SCH] sheet C2; spec C25 does not list it; check.md "Assumptions" |
| 28 | Panel inputs with the switch off | | Panel inputs (RST, DC, CS, SCL, SDA) and BUSY are not protected: with Q2 off but a MCU pin high, the pin back-feeds the unpowered panel through its input diodes, partly powers it and may leave the "off" state undefined. Noted in `pinmap.md` as a firmware duty; the hardware gives no help | risk | `pinmap.md`; [WS-DS §6.1] absolute max VDD 6.0 V (the input diodes are not documented) |
| 29 | LCSC numbers vs values and footprints | | All 11 fab parts match: C15849 1 µF 50 V 0603; C82046 MBR0530T1G SOD-123; C2856831 FPC-05FB-24PH20; C54731 SWPA4030S470MT; C20917 AO3400A SOT-23; C10487 SI2301CDS-T1-GE3; C82045 BSS138LT1G; C22939 2.2 Ω; C22935 1 MΩ; C25804 10 kΩ; C25803 100 kΩ (all 0603, 1 %, 100 mW). C27675191 is the XIAO C6 but sold as a **3-piece set** (JLCPCB title), not relevant to the fab because it is hand-soldered | ok | [LCSC] and [JLC] records |
| 30 | Stock and Basic/Extended flags | | JLCPCB records on 2026-12-16: all fab parts above 30,000 in stock; Basic/Extended flags in the BOM match ([JLC] "base" = Basic: C15849, C20917, C10487 and the four resistors; "expand" = Extended: C82046, C2856831, C54731, C82045). Notes: LCSC's own stock for C22939 (2.2 Ω) read **0** while JLCPCB showed 218,190; XIAO showed 350 at JLCPCB (check.md says 0) | ok | [JLC] `stockCount`, `componentLibraryType` |
| 31 | JLCPCB placement file (CPL) | | `CPL-jlcpcb.csv` holds KiCad's own orientation for every part, all on the Bottom layer (Q1 to Q3 and D1 to D3 at 0°, J1 at 180°). JLCPCB's convention is known to differ for SOT-23 (community tools add +180°) and bottom-side parts need care. If it is wrong the transistors and diodes are fitted turned around: a dead board with no visible fault. check.md already asks to check the preview; no source I found settles the right value | risk | `pcb/fab/CPL-jlcpcb.csv`; check.md "Read before ordering" 4; KiBot and KiKit documentation on JLC rotation fixes (searched) |
| 32 | Net names, floating pins, marks | | No unconnected pin except the intended ones (J1 1, 6, 7; XIAO D0, D6, D7, D9). Names are readable (+3V3 vs EPD_3V3, SW, PUMP). Silkscreen: XIAO pin-1 dot present; reference text overlaps and "REF**" on J1 and U1 (check.md known issues); a stray white line leaves TP1's label towards the board edge in `board-back.png` (I could not tell what it is) | ok | [netlist]; `board-back.png` |
| 33 | Copper on the power and switching nets | | EPD_3V3 0.2 to 0.4 mm, SW 0.4, PUMP 0.4, +3V3 0.25 to 0.4; the longest 0.2 mm run on EPD_3V3 is 6.5 mm and carries panel supply, not the boost current. No single track is below 0.2 mm. Fine for the few hundred mA involved | ok | [pcb] track widths per net |
| 34 | Logic levels | | XIAO 3.3 V outputs against panel VIH of 0.7·VIO = 2.3 V (VDDIO 3.3 V): ok. Panel VOH ≥ 2.9 V against the XIAO input threshold (0.75·VDD = 2.5 V): ok. 3.3 V is inside 2.4 to 3.6 V | ok | [WS-DS §6.2] |

**Counts: ok 23 · risk 6 (rows 2, 6, 18, 27, 28, 31) · wrong 0 · could not verify 5 (rows 8, 15, 21, 22, 23).**

---

## 3. Issues, ranked by how much they would break the board

Each fix is written as a change to put into `specs/custom-pcb-SPEC.md` in a version bump (by someone else).

1. **JLCPCB part rotation (row 31, risk).** A wrongly rotated SOT-23 or diode gives a board that fits and looks fine but never boots the panel, and it is paid for ×30.
   - Spec change: add a [must] to §7 and an AC: "The placement file's rotations are checked in JLCPCB's assembly preview before ordering; the report lists any part whose preview orientation differs and the correction applied. Pin 1 / cathode marks of Q1 to Q3, D1 to D3 and J1 (mouth toward the bottom edge) are compared with the datasheet drawings." Order a small prototype of 2 to 5 boards first.

2. **The raw panel must seat in J1 (rows 2, 6, 8).** Three independent doubts, none fatal on paper: the ribbon is 0.30 ±0.03 against a 0.30 ±0.02 connector; the contact length has zero margin at its worst case; the insertion depth is unknown.
   - Spec change: add a [must] AC "A first batch of 2 to 5 boards is ordered; a real panel is plugged in, the lid latched and the five-refresh test of AC-7 passes before the 10 to 30 unit order." Add to the Givens: "J1 insertion depth from the stop to the mouth: read from the XUNPU drawing (ask LCSC or XUNPU for the part-specific PDF `2109221030_XUNPU-FPC-05FB-24PH20_C2856831.pdf`, which I could not open) and compare with the 4.3 mm assumed in check.md." If it fits badly, the fallback is a connector with a ±0.05 ribbon tolerance.
   - Row 6: no change needed if the prototype shows no bridging on J1; otherwise add a J1 mask-expansion rule (0.03 mm per side) to the layout.

3. **Panel back-feed while off (row 28).** Real, but firmware-controlled.
   - Spec change: promote the note in `pinmap.md` to a requirement in the firmware spec bump ("DIN, CLK, CS, DC and RST are driven low, and BUSY stays an input, whenever D5 is low and before D5 goes high"), and add a bench AC: "With D5 low and the five signal lines driven high, EPD_3V3 reads under 0.3 V" (measure at TP3). If the measurement fails, add 10 kΩ series resistors in the five signal lines.

4. **XIAO 3V3 capacity (row 22, open assumption A5) and missing switch-input capacitor (row 27).**
   - Spec change: keep A5 as a first-order gate, and add "A 100 nF capacitor from the Q2 source (+3V3) to ground, as Waveshare's C15 (one more 0603 part; pick a Basic one at JLCPCB)" to C25. Measure the 3V3 sag at TP2 and TP3 during a refresh with the scope (AC-7 bench).

5. **L1 peak current (row 15).**
   - Spec change: add to the bench AC: "SW and RESE are probed (TP list: add RESE) during a refresh; the peak current is read as V(RESE)/2.2 Ω and must stay under 700 mA, 10 % under L1's Irms and well under its 950 mA Isat." Read Sunlord's PDF for the part before the order.

6. **XIAO footprint and antenna (rows 21, 23).**
   - Spec change: add to AC-14: "The XIAO's underside (vendor STEP) shows no exposed pad within 2.8 mm of the 14 edge pads, or the pad length is cut to 2.0 mm", and to AC-8 "range test with the panel fitted and the board in its case, checking the antenna end of the XIAO sits outside any copper pour".

7. **Labels (row 18).**
   - Spec change: G6/G7 stay as the panel's 1 µF/25 V reference; add a line "the fitted part is 1 µF/50 V; BOM and schematic value read 1uF/50V".

8. **Stock note (row 30).**
   - Spec change: AC-10's "fab showed stock" is already met for the fab-fitted parts; the XIAO line is exempt. Add that the XIAO at LCSC is a three-piece set and note a dated stock count when ordering.

## 4. What I could not do

- Open the Sunlord SWPA4030S470MT datasheet and XUNPU's part-specific PDF: LCSC returned a web page for both. For J1 I used the series drawing (which includes the 24 P row), repaired in a scratch copy because the file's cross-reference table loops; nothing was changed in the downloaded original.
- Read Samsung's DC-bias curve, the XIAO C6 schematic and underside, and JLCPCB's current placement and mask rules (their part and rule pages load by script).
- Test anything on hardware, or submit anything to JLCPCB (not allowed).
- Establish VGH, VGL, peak switch current or panel refresh current: none is in the files; they are the open items above.

## 5. Sources

Files read: `AGENTS.md`, `pcb/CONTEXT.md`, `specs/custom-pcb-SPEC.md`, `waveshare-1in54e/RESOURCES.md`, the Waveshare datasheet (pages 4 to 12 as printed), the Waveshare module schematic PDF, `waveshare-1in54e/repo/example/ESP32/EPD_1in54e.cpp`, `specs/module-cad-SPEC.md` G10 to G21 and G30 to G41, `pcb/BOM.csv`, `pcb/pinmap.md`, `pcb/check.md`, `pcb/fab/BOM-jlcpcb.csv`, `pcb/fab/CPL-jlcpcb.csv`, `pcb/board-back.png`, and a netlist, pad and track dump of `CustomPCB/` made with `kicad-cli` and `pcbnew` on a scratchpad copy.

Web: LCSC part records and datasheet downloads for C2856831, C15849, C82046, C20917, C10487, C82045, C22939/C22935/C25804/C25803, C27675191 (`wmsc.lcsc.com/ftps/wm/product/detail`, `datasheet.lcsc.com`); JLCPCB's public part search (`jlcpcb.com/api/overseas-pcb-order/v1/shoppingCart/smtGood/selectSmtComponentList`) for stock and Basic/Extended flags and for C54731's Isat/Irms/DCR; Waveshare's 1.54" (E) product pages for refresh power; Seeed forum and wiki results for the XIAO 3V3 pad; Evelta's SWPA4030S470MT listing; community notes on JLCPCB rotation from KiBot and KiKit documentation.
