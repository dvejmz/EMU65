# AIM-65 Display Interface (reference transcription)

Source: *Rockwell AIM 65 User's Guide*, section **7.2.7 Display Interface**, pages 7-24 to 7-27 (Revised 3/79). Figure 7-9 "Display Interface Schematic", Table 7-5 "Display Decode Logic", Table 7-6 "Display Figure Set", Table 7-7 "Display Data/Cursor Loading".

This file is a transcription of the manufacturer's documentation, kept as the authority for the display emulation. Analysis of how EMU65 deviates from it belongs in `doc/qt6-porting-analysis.md`, not here. Overbars in the original (active-low signals) are written here as a trailing `/`: `W/`, `CU/`, `CE/`.

## 7.2.7 Display Interface (verbatim)

> The AIM 65 display consists of five four-digit 16 segment alphanumeric displays. Each display (DS1 - DS5) contains internal memory, decoder and driver circuitry. The displays interface with the AIM 65 address, data and control bus lines through the R6520 PIA (U1) mounted on the display module (see Figure 7-9). Each display is controlled by seven data lines (D0 - D6), two address lines (A0 and A1), two control lines (W/ and CU/) and a chip select (CE/).
>
> There are five separate chip select lines (CE1/ - CE5/), one to drive each display.
>
> Table 7-5 shows the display decode logic. To load data, CE/ is held low to the desired display. The desired data code (see Table 7-6) is placed on D0-D6 and the selected digit address (0-3) is placed on A0 and A1. The cursor line (CU/) is held in the high state. The write (W/) line is driven low to store and display the data. After W is returned to high, the data will continue to be displayed until replaced with new data or the cursor is displayed. Data entry may be asynchronous and random.
>
> A display hardware cursor function may be displayed instead of an ASCII character. The cursor function causes all 16 segments of a character to turn on. The cursor is not a character, however, and upon removal the last stored displayed character is restored. The cursor is displayed when CU/ is low while W/ is low and any of the D0-D3 lines are high. The cursor will be displayed in digits 0-3 for each D0-D3 line that is high, respectively.

The two control lines are printed as "W and CW" on page 7-24; the schematic and the rest of the section show the second one is the cursor line **CU/** (PB7). The OCR of the scan renders `CU` as `CW`.

## Figure 7-9 — PIA to display wiring

Display module: five **DL-1416A** devices, DS1 to DS5, driven by the **R6520 PIA (U1)**. The PIA occupies `$AC00-$AC03` (RA, CRA, RB, CRB).

Port A — address and control:

| PIA line | Pin | Display signal | Meaning |
|---|---|---|---|
| PA0 | 2 | A0 | Digit address bit 0 |
| PA1 | 3 | A1 | Digit address bit 1 |
| PA2 | 4 | CE1/ | Chip select, DS1 (active low) |
| PA3 | 5 | CE2/ | Chip select, DS2 (active low) |
| PA4 | 6 | CE3/ | Chip select, DS3 (active low) |
| PA5 | 7 | CE4/ | Chip select, DS4 (active low) |
| PA6 | 8 | CE5/ | Chip select, DS5 (active low) |
| PA7 | 9 | W/ | Write strobe (active low) |

Port B — data and cursor:

| PIA line | Pin | Display signal | Meaning |
|---|---|---|---|
| PB0 | 10 | D0 | Data bit 0 |
| PB1 | 11 | D1 | Data bit 1 |
| PB2 | 12 | D2 | Data bit 2 |
| PB3 | 13 | D3 | Data bit 3 |
| PB4 | 14 | D4 | Data bit 4 |
| PB5 | 15 | D5 | Data bit 5 |
| PB6 | 16 | D6 | Data bit 6 |
| PB7 | 17 | CU/ | Cursor select (active low) |

Pin numbers are the ones drawn on the display-module side of connector J5 in Figure 7-9.

Character positions per device, as labelled next to each device in the schematic:

| Device | Characters |
|---|---|
| DS1 | 1-4 |
| DS2 | 5-8 |
| DS3 | 9-12 |
| DS4 | 13-16 |
| DS5 | 17-20 |

## Digit numbering

Table 7-7 lists the four digits of a device in the column order **DIGIT 3, DIGIT 2, DIGIT 1, DIGIT 0**, and its worked example loads A at address `A1A0 = 00`, B at `01`, C at `10`, D at `11`, after which the device reads `D C B A`. So within a device:

- `A1A0 = 00` addresses the **rightmost** digit (digit 0);
- `A1A0 = 11` addresses the **leftmost** digit (digit 3).

This matches the DL-1416 convention and the `EOR #$FF` complement applied by the monitor's `OUTDD1` routine at `$EF7B`.

## Loading data (Table 7-7, "LOADING DATA")

Inputs: `CE/`, `CU/`, `W/`, address `A1 A0`, data `D6..D0`.

- `CE/` high → no change in any digit, whatever the other lines do.
- `CE/` low, `CU/` high, `W/` low → the code on `D6..D0` is stored and displayed in the digit selected by `A1 A0`; the other three digits are unchanged.
- Returning `W/` high keeps the data displayed.

## Loading the cursor (Table 7-7, "LOADING CURSOR")

Inputs as above, but `CU/` **low**:

- the address lines `A1 A0` are **DON'T CARE**;
- `D6 D5 D4` are **DON'T CARE**;
- each of `D3 D2 D1 D0` that is **high** turns the cursor on in digit 3, 2, 1, 0 respectively; each one low turns it off there.

The cursor lights all 16 segments of the digit. It is an **overlay, not a character**: removing it restores the character previously stored in that digit.

## Table 7-5 — Display Decode Logic

The scan is too coarse to transcribe the body of this table reliably; it is the exhaustive truth table of the behaviour described in prose above. Its footnote is legible:

> *Note) If CU is low and W is low the cursor symbol (\*) will be displayed in the digit rather than the character set symbol shown in Table 7-6.*

`(*)` is the manual's own typographic stand-in for the all-segments-on cursor.

## Table 7-6 — Display Figure Set

A figure, not text: it draws the 16-segment pattern of each displayable code. It is indexed by `D6 D5 D4 D3` down the rows and `D2 D1 D0` across the columns, with rows running `0100` through `1011`. The displayable range is therefore `$20` to `$5F` — 64 characters, space through underscore, upper case only. Codes outside that range have no representation in the device.

## See also

- `src/iocomponents/leddisplay.cpp` — the EMU65 component for `$AC00-$AC43`.
- Monitor routine `OUTDD1` at `$EF7B` (and `OUTDIS` at `$EF05`) in the official AIM-65 monitor listing, which drives exactly this interface.
- `doc/qt6-porting-analysis.md` §4.3 — where EMU65 departs from this specification.
