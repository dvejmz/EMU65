# AIM-65 User R6522 Interface (reference transcription)

Source: *Rockwell AIM 65 User's Guide*, section **7.2.9 User R6522 Interface**, pages 7-30 to 7-31 (Revised 3/79). Figure 7-11 "User R6522 Interface Schematic".

This file is a transcription of the manufacturer's documentation. Analysis of how EMU65 deviates from it belongs in `doc/qt6-porting-analysis.md`, not here. Overbars in the original (active-low signals) are written here as a trailing `/`.

This is the **user** VIA **Z1**, a separate R6522 from the Monitor VIA Z32 (printer/cassette/TTY). It is fully available for user-defined applications.

## 7.2.9 User R6522 Interface (verbatim)

> The User R6522 VIA (Z1) interface with the J1 Application Connector is shown in Figure 7-11. The total resources of the R6522 are available for user defined applications. Refer to the R6500 Hardware Manual for a full discussion of R6522 capabilities and application instructions.
>
> The R6522 internal registers are accessible when CS1 is high and CS2/ is low. Since CS1 is wired high to +5V and CS2/ is connected to the chip-select output CSA0/, Z1 is enabled whenever the address is between A000 to A3FF (see Table 7-1). Also, because the Z1 RS0 to RS3 lines are connected to address lines A0 to A3, Z1 will respond to all addresses in the A000-A3FF range. The primary memory map for Z1 is A000-A00F (see Tables 7-9 and 7-10) so these addresses should be used and the addresses between A010 and A3FF avoided.
>
> The Z1 IRQ/ output lines is connected to the Z9 R6502 CPU IRQ/ input for user definition and application. See Section 7.8 for a description of the AIM 65 Monitor IRQ interrupt linkage and handling.

## Address decoding

| Property | Value |
|---|---|
| Chip | Z1, R6522 VIA |
| Chip select | CS1 = +5V (always high); CS2/ = CSA0/ from decoder Z19 |
| Enabled range | `$A000-$A3FF` (RS0-RS3 ← A0-A3; registers alias every 16 bytes) |
| Primary register map | `$A000-$A00F` (use these; avoid `$A010-$A3FF`) |
| Interrupt | Z1 IRQ/ → Z9 (R6502 CPU) IRQ/ |

## Figure 7-11 — Z1 VIA to J1 Application Connector wiring

Port A and Port B of Z1 are brought straight out to connector **J1 APPLICATION**:

| VIA line | VIA pin | J1 pin |
|---|---|---|
| PA0 | 2  | 14 |
| PA1 | 3  | 4  |
| PA2 | 4  | 3  |
| PA3 | 5  | 2  |
| PA4 | 6  | 5  |
| PA5 | 7  | 6  |
| PA6 | 8  | 7  |
| PA7 | 9  | 8  |
| PB0 | 10 | 9  |
| PB1 | 11 | 10 |
| PB2 | 12 | 11 |
| PB3 | 13 | 12 |
| PB4 | 14 | 13 |
| PB5 | 15 | 16 |
| PB6 | 16 | 17 |
| PB7 | 17 | 15 |

Control lines:

| VIA line | VIA pin | J1 pin |
|---|---|---|
| CB1 | 18 | 18 |
| CB2 | 19 | 19 |
| CA1 | 40 | 20 |
| CA2 | 39 | 21 |

Bus lines (from the Z9 R6502 CPU side): A0-A3 → RS0-RS3 (pins 38-35), D0-D7 → D0-D7 (pins 33-26), R/W (pin 22), ϕ2 (pin 25), RES/ (pin 34), IRQ/ (pin 21), VCC +5V (pin 20), CS1 (pin 24), CS2/ (pin 23).
