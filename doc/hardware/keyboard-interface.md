# AIM-65 Keyboard Interface (reference transcription)

Source: *Rockwell AIM 65 User's Guide*, section **7.2.8 Keyboard Interface**, pages 7-28 to 7-29 (Revised 3/79). Figure 7-10 "Keyboard Interface Schematic".

This file is a transcription of the manufacturer's documentation, kept as the authority for the keyboard emulation (`src/iocomponents/keyboard.cpp`). Analysis of how EMU65 deviates from it belongs in `doc/qt6-porting-analysis.md`, not here. Overbars in the original (active-low signals) are written here as a trailing `/`.

The keyboard is interfaced through the **R6532 RIOT (Z33)** — note this is the RIOT, *not* an R6522 VIA. `KI` are the scan (input) lines driven by Port A; `KO` are the sense (output) lines read on Port B. The names follow the keyboard-matrix convention, which is the opposite of the R6532 data-direction (PA drives, PB senses).

## 7.2.8 Keyboard Interface (verbatim)

> The interface to the AIM 65 keyboard is through the R6532 RIOT (see Figure 7-10). Z33 R6532 peripheral I/O lines PA0 through PA7 are assigned to keyboard input lines KI1 through KI8, respectively. R6532 lines PB0 through PB7 are wired to the keyboard output lines KO1 through KO8, respectively.
>
> When scanning for key depression, a logic 0 is placed in the R6532 Output Register A (ORA) in one bit position at a time corresponding to one KI line. The logic 0 provides a low output to the KI line key switches. Each key depressed of the switches connected to selected KI line will present a closed circuit output from KO1-KO8 causing a logic 0 to be present in the respective bit position of R6532 Output Register B (ORB). Each unpressed key presents an open input circuit to PB0-PB7 causing a logic 1 to be present in the respective R6532 ORB bit position.

(OCR note: the User's Guide prints "Kll through K18" and "KOl through KO8"; these are KI1-KI8 and KO1-KO8.)

## Scan protocol summary

1. Drive exactly one **KI** line low at a time by writing a single 0 bit into **ORA** (Port A / PA0-PA7).
2. Read **ORB** (Port B / PB0-PB7). A key on the selected KI column that is pressed pulls its **KO** line low → a 0 in the corresponding ORB bit. Unpressed keys leave their KO line high (pull-ups Z36, 4.7K) → a 1.
3. The (KI column, KO row) coordinate of the 0 bit identifies the pressed key.

So a pressed key reads as a **0** in ORB on the row whose KI line is currently being driven low; everything else reads **1**.

## Figure 7-10 — R6532 to keyboard matrix wiring

Interface chip Z33 is an **R6532 RIOT**. Chip-select: CS2/ ← CSA4/ (from decoder Z19); CS1 = +5V. Pull-up pack Z36 (4.7K) holds the KO lines high.

Scan lines (Port A, outputs during scan):

| RIOT line | RIOT pin | Keyboard line |
|---|---|---|
| PA0 | 8  | KI1 |
| PA1 | 9  | KI2 |
| PA2 | 10 | KI3 |
| PA3 | 11 | KI4 |
| PA4 | 12 | KI5 |
| PA5 | 13 | KI6 |
| PA6 | 14 | KI7 |
| PA7 | 15 | KI8 |

Sense lines (Port B, inputs):

| RIOT line | RIOT pin | Keyboard line |
|---|---|---|
| PB0 | 24 | KO1 |
| PB1 | 23 | KO2 |
| PB2 | 22 | KO3 |
| PB3 | 21 | KO4 |
| PB4 | 19 | KO5 |
| PB5 | 18 | KO6 |
| PB6 | 17 | KO7 |
| PB7 | 16 | KO8 |

## Key legend

Figure 7-10 draws the full 8×8 switch matrix (KI1-KI8 columns × KO1-KO8 rows). Keys shown on the keyboard module include the alphanumerics plus the following special keys; nomenclature in parentheses does **not** appear on the key cap:

`ESC`, `(SPACE)`, `(LF)`, `PRINT`, `RETURN`, `CTRL`, `(LEFT SHIFT)`, `(RIGHT SHIFT)`, `DEL`, and the three function keys `F1`, `F2`, `F3`.

> **Caveat:** the exact (KI × KO) coordinate of each individual key, as drawn in the Figure 7-10 matrix, is not reliably recoverable from the available scan and is therefore not reproduced here. When the keyboard decode is implemented, the per-key matrix coordinates should be taken from a clean copy of Figure 7-10 or cross-checked against the AIM 65 Monitor keyboard-decode table rather than guessed. The line assignments and scan protocol above are the parts stated unambiguously in the text and schematic.
