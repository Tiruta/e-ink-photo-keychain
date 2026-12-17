# Custom PCB: what a JLCPCB order costs, delivered to Indonesia

Estimate dated 2026-12-16, for board spec v0.9 as built (`fab/BOM-jlcpcb.csv`). **Not a quote**: computed from published prices; no Gerbers or BOM were uploaded, nothing was signed into, put in a cart or ordered. The Seeed XIAO ESP32-C6 and the e-paper panel are **not** included.

Exchange rate: **1 USD = Rp 18,420** (market mid rate, 2026-12-15). Customs uses its own weekly tax rate, so the rupiah figures will move a little.

## Summary

| Order | JLCPCB goods total | Goods per board | Landed, low (E-POST) | Per board, low | Landed, high (DHL) | Per board, high |
| --- | --- | --- | --- | --- | --- | --- |
| **1 board** (pays 5 bare, 2 assembled) | $31.39 (Rp 578,204) | $31.39 | $40.38 (Rp 743,834) | $40.38 (Rp 743,834) | $74.75 (Rp 1,376,864) | $74.75 (Rp 1,376,864) |
| **10 boards** | $39.76 (Rp 732,379) | $3.98 | $50.38 (Rp 928,009) | $5.04 (Rp 92,801) | $84.69 (Rp 1,560,039) | $8.47 (Rp 156,004) |
| **20 boards** | $50.98 (Rp 939,052) | $2.55 | $63.77 (Rp 1,174,682) | $3.19 (Rp 58,734) | $98.14 (Rp 1,807,712) | $4.91 (Rp 90,386) |
| **30 boards** | $61.67 (Rp 1,135,961) | $2.06 | $76.53 (Rp 1,409,591) | $2.55 (Rp 46,986) | $110.84 (Rp 2,041,621) | $3.69 (Rp 68,054) |

**The one-off:** JLCPCB will not make fewer than 5 bare boards or assemble fewer than 2. One usable board therefore costs the whole order: $40.38 to $74.75 landed. You receive a second assembled board and 3 bare ones (per assembled board: $20.19 to $37.37).

## Courier choice (landed total, all taxes and courier fees)

| Order | E-POST (10-14 business days) | UPS Express Saver (4-5) | FedEx (3-5) | DHL (2-4) | E-POST at list price |
| --- | --- | --- | --- | --- | --- |
| 1 board | $40.38 (Rp 743,834) | $59.78 (Rp 1,101,168) | $65.25 (Rp 1,201,814) | $74.75 (Rp 1,376,864) | $46.21 (Rp 851,171) |
| 10 boards | $50.38 (Rp 928,009) | $69.73 (Rp 1,284,343) | $75.24 (Rp 1,385,989) | $84.69 (Rp 1,560,039) | $56.32 (Rp 1,037,478) |
| 20 boards | $63.77 (Rp 1,174,682) | $83.17 (Rp 1,532,016) | $88.58 (Rp 1,631,662) | $98.14 (Rp 1,807,712) | $70.06 (Rp 1,290,492) |
| 30 boards | $76.53 (Rp 1,409,591) | $95.87 (Rp 1,765,926) | $101.39 (Rp 1,867,571) | $110.84 (Rp 2,041,621) | $83.21 (Rp 1,532,743) |

- **E-POST** is cheapest by far. Its $1.50 is a marked-down price; the struck-through list price ($6.35 to $7.10) is in the last column. It is limited to 1.5 kg and a $150 order value, which every size here meets.
- **UPS** is the cheapest express option, about $5.50 under FedEx: cheaper shipping, bigger import fee.
- **DHL** is the estimator's preselected method and the most expensive. Change it at checkout.
- No courier offers duties-paid (DDP) delivery to Indonesia in JLCPCB's estimator, so you pay duty, VAT and the courier's fee on delivery.

## Line by line: JLCPCB goods (USD)

| Line | 1 board | 10 boards | 20 boards | 30 boards |
| --- | --- | --- | --- | --- |
| Bare boards fabricated / assembled | 5 / 2 | 10 / 10 | 20 / 20 | 30 / 30 |
| **Bare PCB** (33 x 48 mm, 2 layers, 1.6 mm, green, lead-free HASL) | $5.10 | $6.20 | $8.30 | $9.90 |
| Setup | $8.24 | $8.24 | $8.24 | $8.24 |
| Stencil | $1.55 | $1.55 | $1.55 | $1.55 |
| Extended part loading, D1-D3 (C82046) | $3.09 | $3.09 | $3.09 | $3.09 |
| Extended part loading, J1 (C2856831) | $3.09 | $3.09 | $3.09 | $3.09 |
| Extended part loading, L1 (C54731) | $3.09 | $3.09 | $3.09 | $3.09 |
| Extended part loading, Q3 (C82045) | $3.09 | $3.09 | $3.09 | $3.09 |
| SMT joints | $0.40 | $1.47 | $2.82 | $4.16 |
| Nitrogen reflow | $0.86 | $0.99 | $1.16 | $1.32 |
| Confirm Parts Placement (optional) | $0.45 | $0.45 | $0.45 | $0.45 |
| C1-C13: CL10A105KB8NNNC 1 uF 50 V (C15849) | 26 x 0.0087 = $0.23 | 130 x 0.0087 = $1.13 | 260 x 0.0087 = $2.26 | 390 x 0.0087 = $3.39 |
| D1-D3: MBR0530T1G (C82046) | 8 x 0.0576 = $0.46 | 32 x 0.0576 = $1.84 | 62 x 0.0576 = $3.57 | 92 x 0.0576 = $5.30 |
| J1: FPC-05FB-24PH20 (24-pin FPC) (C2856831) | 4 x 0.2019 = $0.81 | 12 x 0.2019 = $2.42 | 22 x 0.2019 = $4.44 | 32 x 0.2019 = $6.46 |
| L1: SWPA4030S470MT 47 uH (C54731) | 6 x 0.0563 = $0.34 | 14 x 0.0563 = $0.79 | 24 x 0.0563 = $1.35 | 34 x 0.0563 = $1.91 |
| Q1: AO3400A (C20917) | 2 x 0.0781 = $0.16 | 10 x 0.0781 = $0.78 | 20 x 0.0781 = $1.56 | 30 x 0.0781 = $2.34 |
| Q2: SI2301CDS-T1-GE3 (C10487) | 2 x 0.0864 = $0.17 | 10 x 0.0864 = $0.86 | 20 x 0.0864 = $1.73 | 30 x 0.0864 = $2.59 |
| Q3: BSS138LT1G (C82045) | 6 x 0.0408 = $0.24 | 14 x 0.0408 = $0.57 | 24 x 0.0408 = $0.98 | 34 x 0.0408 = $1.39 |
| R1: 2.2 ohm 0603 (C22939) | 2 x 0.0029 = $0.01 | 10 x 0.0029 = $0.03 | 20 x 0.0029 = $0.06 | 30 x 0.0029 = $0.09 |
| R2: 1 M 0603 (C22935) | 2 x 0.0015 = $0.00 | 10 x 0.0015 = $0.02 | 20 x 0.0015 = $0.03 | 30 x 0.0015 = $0.05 |
| R3: 10 k 0603 (C25804) | 2 x 0.0017 = $0.00 | 10 x 0.0017 = $0.02 | 20 x 0.0017 = $0.03 | 30 x 0.0017 = $0.05 |
| R4, R5: 100 k 0603 (C25803) | 4 x 0.0020 = $0.01 | 20 x 0.0020 = $0.04 | 40 x 0.0020 = $0.08 | 60 x 0.0020 = $0.12 |
| **Components, all 11 lines** | $2.43 | $8.50 | $16.10 | $23.69 |
| **JLCPCB goods total** | **$31.39** | **$39.76** | **$50.98** | **$61.67** |
| of which fixed per order (setup, stencil, 4 loading fees) | $22.15 | $22.15 | $22.15 | $22.15 |
| SMT joints billed (79 per board, plus spare parts' joints) | 234 | 866 | 1656 | 2446 |

Bare PCB detail: 5 boards: special offer (engineering + boards) $4.00 + lead-free HASL $1.10; 10 boards: special offer (engineering + boards) $5.00 + lead-free HASL $1.20; 20 boards: engineering fee $4.00 + boards $3.10 + lead-free HASL $1.20; 30 boards: engineering fee $4.00 + boards $4.60 + lead-free HASL $1.30. The desktop-app price is $2.00 lower on each.

**Extended-part charges:** 4 part types x $3.09 = **$12.36 per order**, whatever the quantity: J1 (FPC connector), L1 (inductor), Q3 (BSS138), D1-D3 (MBR0530). Basic parts load free.

**Fees that do not apply:** hand-soldering labour and manual joints (no through-hole parts), packaging (free on Economic PCBA), fixtures, stencil storage, single-board surcharge and handling fee (Standard PCBA only; this board is under its 70 x 70 mm minimum), large-size fee, X-ray, panel fee, paid faster build ($7.60 for 24 h bare boards, not selected).

## Parts: price breaks, minimums and spares

All 11 lines are Economic PCBA parts, purchase minimum 1. "Spares" and "Min" are JLCPCB's own per-part numbers, read from each part page. Billed quantity used here: extended parts = the larger of (needed + spares) and Min; basic parts = exactly what is needed. That rule comes from a third-party model checked against real quotes, not from a JLCPCB page.

| Ref | LCSC | Type | Per board | Price per piece | Spares | Min | Billed at 2 / 10 / 20 / 30 assembled |
| --- | --- | --- | --- | --- | --- | --- | --- |
| C1-C13 | C15849 | basic | 13 | 1+ $0.0087, 500+ $0.0066, 1500+ $0.0057, 4000+ $0.0051 | 10 | 20 | 26 / 130 / 260 / 390 |
| D1-D3 | C82046 | extended | 3 | 1+ $0.0576, 100+ $0.0455, 300+ $0.0391 | 2 | 5 | 8 / 32 / 62 / 92 |
| J1 | C2856831 | extended | 1 | 1+ $0.2019, 50+ $0.1632, 150+ $0.1467 | 2 | 0 | 4 / 12 / 22 / 32 |
| L1 | C54731 | extended | 1 | 1+ $0.0563, 100+ $0.0460 | 4 | 5 | 6 / 14 / 24 / 34 |
| Q1 | C20917 | basic | 1 | 1+ $0.0781, 50+ $0.0618, 150+ $0.0533 | 4 | 5 | 2 / 10 / 20 / 30 |
| Q2 | C10487 | basic | 1 | 1+ $0.0864, 100+ $0.0681 | 4 | 5 | 2 / 10 / 20 / 30 |
| Q3 | C82045 | extended | 1 | 1+ $0.0408, 100+ $0.0326 | 4 | 5 | 6 / 14 / 24 / 34 |
| R1 | C22939 | basic | 1 | 1+ $0.0029, 1000+ $0.0022 | 10 | 20 | 2 / 10 / 20 / 30 |
| R2 | C22935 | basic | 1 | 1+ $0.0015, 1000+ $0.0012 | 10 | 20 | 2 / 10 / 20 / 30 |
| R3 | C25804 | basic | 1 | 1+ $0.0017, 1000+ $0.0013 | 10 | 20 | 2 / 10 / 20 / 30 |
| R4, R5 | C25803 | basic | 2 | 1+ $0.0020, 1000+ $0.0015 | 10 | 20 | 4 / 20 / 40 / 60 |

"Price per piece" lists the breaks these order sizes could reach.

## Shipping and import tax, per order

Rules for a personal courier or post parcel with FOB value over USD 3 and up to USD 1,500:

- Customs value = goods + freight + insurance (insurance taken as 0).
- **Import duty 7.5 %** flat, on the customs value.
- **VAT (PPN) 11 %** effective (12 % on 11/12 of the base), on customs value plus duty.
- **PPh 22 (import income tax): none** for this category. No anti-dumping or safeguard duty assumed.
- Duty and VAT are rounded up to the next Rp 1,000.

### E-POST (low)

| IDR | 1 board | 10 boards | 20 boards | 30 boards |
| --- | --- | --- | --- | --- |
| JLCPCB goods | Rp 578,204 | Rp 732,379 | Rp 939,052 | Rp 1,135,961 |
| Shipping | Rp 27,630 | Rp 27,630 | Rp 27,630 | Rp 27,630 |
| Customs value | Rp 605,834 | Rp 760,009 | Rp 966,682 | Rp 1,163,591 |
| Import duty 7.5 % | Rp 46,000 | Rp 58,000 | Rp 73,000 | Rp 88,000 |
| VAT 11 % | Rp 72,000 | Rp 90,000 | Rp 115,000 | Rp 138,000 |
| Courier / post fee | Rp 20,000 | Rp 20,000 | Rp 20,000 | Rp 20,000 |
| **Landed total** | Rp 743,834 | Rp 928,009 | Rp 1,174,682 | Rp 1,409,591 |
| **Landed total, USD** | $40.38 | $50.38 | $63.77 | $76.53 |

### DHL (high)

| IDR | 1 board | 10 boards | 20 boards | 30 boards |
| --- | --- | --- | --- | --- |
| JLCPCB goods | Rp 578,204 | Rp 732,379 | Rp 939,052 | Rp 1,135,961 |
| Shipping | Rp 423,660 | Rp 423,660 | Rp 423,660 | Rp 423,660 |
| Customs value | Rp 1,001,864 | Rp 1,156,039 | Rp 1,362,712 | Rp 1,559,621 |
| Import duty 7.5 % | Rp 76,000 | Rp 87,000 | Rp 103,000 | Rp 117,000 |
| VAT 11 % | Rp 119,000 | Rp 137,000 | Rp 162,000 | Rp 185,000 |
| Courier / post fee | Rp 180,000 | Rp 180,000 | Rp 180,000 | Rp 180,000 |
| **Landed total** | Rp 1,376,864 | Rp 1,560,039 | Rp 1,807,712 | Rp 2,041,621 |
| **Landed total, USD** | $74.75 | $84.69 | $98.14 | $110.84 |

### UPS (cheapest express)

| IDR | 1 board | 10 boards | 20 boards | 30 boards |
| --- | --- | --- | --- | --- |
| JLCPCB goods | Rp 578,204 | Rp 732,379 | Rp 939,052 | Rp 1,135,961 |
| Shipping | Rp 168,727 | Rp 168,727 | Rp 168,727 | Rp 168,727 |
| Customs value | Rp 746,931 | Rp 901,106 | Rp 1,107,779 | Rp 1,304,689 |
| Import duty 7.5 % | Rp 57,000 | Rp 68,000 | Rp 84,000 | Rp 98,000 |
| VAT 11 % | Rp 89,000 | Rp 107,000 | Rp 132,000 | Rp 155,000 |
| Courier / post fee | Rp 208,237 | Rp 208,237 | Rp 208,237 | Rp 208,237 |
| **Landed total** | Rp 1,101,168 | Rp 1,284,343 | Rp 1,532,016 | Rp 1,765,926 |
| **Landed total, USD** | $59.78 | $69.73 | $83.17 | $95.87 |

Courier fees used:

| Carrier | Fee on a parcel that owes duty | Source |
| --- | --- | --- |
| E-POST (assumed delivered by Pos Indonesia) | Rp 20,000 per item | Customs office FAQ, read on page |
| UPS | Rp 118,647 brokerage admin + 5.9 % of duty and VAT, at least Rp 89,590 | Rp 118,647 and 5.9 %: 2026 guide, search snippet; the minimum: 2024 guide, read in the PDF |
| FedEx | 2.5 % of duty and VAT, at least Rp 60,000 | FedEx surcharge PDF, effective 2026-07-20, read on page |
| DHL | 2.5 % of duty and VAT, at least Rp 180,000 | DHL Indonesia page, effective 2027-01-01, read on page (Rp 160,000 before that, snippet) |

## How exact this is

| Order | If basic parts also carry spares | If you skip Confirm Parts Placement |
| --- | --- | --- |
| 1 board | +$1.19 | -$0.45 |
| 10 boards | +$1.04 | -$0.45 |
| 20 boards | +$1.03 | -$0.45 |
| 30 boards | +$1.04 | -$0.45 |

Those are goods-value changes; taxes move by about 19 % of them. Beyond these:

- **Fee rates** are the ones measured on real JLCPCB quotes of 2026-12-08 to 11 by a third-party model. JLCPCB's help page (updated 2026-10-22) shows $8.18 setup, $1.53 stencil, $3.07 loading, $0.0016 per joint; JLCPCB says prices move with exchange rates. The difference is under $0.45 per order.
- **Nitrogen reflow** is not on the help page. It appears on a sample quote in JLCPCB's own blog (2026-10-13, $0.86 for 2 boards), and the third-party model says the quote page locks it on for Economic PCBA.
- A **"special components fee"** ($0.12 on that sample quote) may appear; what triggers it is unknown. Not included.
- **Pre-reflow soldering** ($0.016 per joint on the help page) is taken not to apply: the third-party model uses it for through-hole parts reflowed in paste, and this board has none.
- **Shipping** is the quote page's estimate for bare boards (0.15 to 0.28 kg). Assembled parts add about 1 g per board; the real parcel is only weighed at checkout.
- **Customs** may reassess the value or apply a different rate of exchange. A courier may add VAT on its own fee (about Rp 2,000 to 23,000).
- **Your card or PayPal** exchange markup is not included (often 1 to 3 %).
- JLCPCB **coupons** are not counted. They can only lower the total.
- Overall I would expect the goods total to land within about $3 of the table. An upload to the quote page would settle it; that needs your OK.

## Before you order

- Economic PCBA does not accept the quote page's default OSP finish. Pick **lead-free HASL** (priced here) or ENIG (from the third-party model; the capabilities page only says finishes are limited).
- Check part rotations in the placement preview (`check.md`, "Read before ordering" 4). Confirm Parts Placement ($0.45, included) lets you review the production file.
- Look in the preview for any tooling holes JLCPCB adds to the board. Reported by a third party, not checked.
- `check.md` asks for a real panel to be plugged into a first board before ordering 30. A first order of 1 costs the fixed fees twice.
- A saving that needs a spec change and has **not** been checked electrically: fewer extended part types saves $3.09 each per order (for example, whether Q1's AO3400A could also serve as Q3).

The earlier rough figure in spec Appendix B (about $1.65 per assembled board at 20) assumed 2 extended parts instead of 4 and left out nitrogen reflow, courier fees and the newer rates. Here the goods come to $2.55 per board at 20, before shipping and tax.

## Sources

Labels: **page** = read on the live page on 2026-12-16; **snippet** = from a search result, not opened; **third party** = a community tool fitted to real quotes, read on page 2026-12-16; **estimate** = mine.

| What | Source | Label |
| --- | --- | --- |
| Part prices, spares, minimums, basic/extended, stock | `https://jlcpcb.com/partdetail/<LCSC number>`, all 11 | page |
| Bare board prices, Indonesia shipping options and weight | [JLCPCB quote page](https://cart.jlcpcb.com/quote), 33 x 48 mm entered by hand, not signed in | page |
| Assembly fee table (updated 2026-10-22) | [PCBA price help page](https://jlcpcb.com/help/article/pcb-assembly-price) | page |
| Economic vs Standard limits (2 to 50 pieces, 70 mm minimum for Standard) | [PCBA capabilities](https://jlcpcb.com/capabilities/pcb-assembly-capabilities) | page |
| 5 bare / 2 assembled minimum, Confirm Parts Placement, sample quote | [JLCPCB blog, 2026-10-13](https://jlcpcb.com/blog/reduce-pcb-assembly-cost-prototype) | page |
| Current fee rates, nitrogen reflow, spare-part billing, allowed finishes | [jlc-quoter](https://github.com/RaemondBW/jlc-quoter) (README, params.toml, source) | third party |
| Duty 7.5 %, VAT 11 %, no PPh; Pos fee | [Bea Cukai Aceh FAQ on courier parcels](https://kanwilaceh.beacukai.go.id/mandatory/faq-barang-kiriman.html) (published 2025-09-04; PMK 96/2023 as amended by PMK 4/2025) | page |
| No 2026 change to those rates | searches on 2026-12-16 found none; not proof | snippet |
| DHL import fee | [DHL Indonesia customs services](https://www.dhl.com/id-en/home/express/products-and-solutions/products-and-services-overview/customs-services.html) | page |
| FedEx import fee | [FedEx clearance surcharges](https://www.fedex.com/content/dam/fedex/apac-asia-pacific/downloads/fedex-customs-clearance-surcharge-july2026.pdf) | page |
| UPS import fee | [UPS Indonesia guide 2024](https://www.ups.com/assets/resources/webcontent/en_GB/service_guide_id.pdf) (page); [2026 guide](https://assets.ups.com/adobe/assets/urn:aaid:aem:86f15301-ab72-4873-8e70-a245bade603b/original/as/preview-service-guide-id-gb-en.pdf) (would not load) | page / snippet |
| Exchange rate, about Rp 18,420 | Bloomberg and Xe quotes for 2026-12-15 | snippet |
| 79 solder joints per board | counted from `CustomPCB/CustomPCB.kicad_pcb` | file |

The arithmetic was generated and checked by a script.
