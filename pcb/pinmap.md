# Pin map for the firmware spec bump (D-5, C19)

Source: the schematic netlist (nets and XIAO pads); Seeed's wiki for XIAO ESP32C6 and ESP32C3 (GPIO numbers), read 2026-12-16.

| Signal | Panel FPC pin | XIAO pad | ESP32-C6 GPIO | ESP32-C3 GPIO | Test point |
|---|---|---|---|---|---|
| DIN | 14 | D10 | 18 | 10 | TP8 |
| CLK | 13 | D8 | 19 | 8 | TP9 |
| CS | 12 | D1 | 1 | 3 | TP10 |
| DC | 11 | D2 | 2 | 4 | TP11 |
| RST | 10 | D3 | 21 | 5 | TP12 |
| BUSY (low = busy) | 9 | D4 | 22 | 6 | TP7 |
| Panel power (high = on) | - (switch Q2/Q3) | D5 | 23 | 7 | - (TP3 = switched 3.3 V) |

Unused XIAO pads: D0, D6, D7, D9.

Notes for the firmware:
- Same XIAO pads as v1, so the C6 pin settings do not change.
- v2 has no level shifter. While panel power is off, hold DIN, CLK, CS, DC and RST low (spec 0.7), or the unpowered panel is back-fed through its input pins.
