# AIM-65 TTY and Serial Interface (reference transcription)

Source: *Rockwell AIM 65 User's Guide*, section **7.2.11 TTY and Serial Interface**, pages 7-35 to 7-36 (Revised 3/79). Figure 7-13 "TTY and Serial Interface Schematic".

This file is a transcription of the manufacturer's documentation. Analysis of how EMU65 deviates from it belongs in `doc/qt6-porting-analysis.md`, not here. Overbars in the original (active-low signals) are written here as a trailing `/`.

The interface uses a portion of the **AIM 65 Monitor R6522 VIA (Z32)** plus discrete circuitry. Z32 is the same VIA used by the printer ([`printer-interface.md`](printer-interface.md)) and the cassette interface ([`cassette-interface.md`](cassette-interface.md)); the three share its ports. The register address of Z32 is defined elsewhere in the User's Guide (memory map, Table 7-1) and is not reproduced in this section.

## 7.2.11 TTY and Serial Interface (verbatim)

> AIM 65 provides a 20 MA current loop, full duplex interface with a teleprinter or teletype (TTY). A serial input capability is also included (see Figure 7-13). Refer to Section 9.2 for the TTY installation instructions.
>
> The current source for the TTY printer is provided at J1-S (TTY PTR RTN (+)) from the AIM 65 +5V power supply as limited by R1. The output to the TTY printer originates from PB2, which is configured as an output. The output signal is inverted by permanently enabled gate Z5-3. CR7 clamps the output to GND so only a positive pulse stream is presented to the TTY printer on J1-U (TTY PTR).
>
> The current source for the TTY keyboard is provided at J1-R, TTY KYBD RTN (+), from the AIM 65 +24V power supply as limited by R25. The TTY keyboard input received on J1-T (TTY KYBD) is shaped by Q2 and associated components. The signal is then inverted through permanently enabled gate Z5-6 to the R6522 I/O pin PB6, which is configured as an input.
>
> The ability to input a serial bit stream on J1-Y may be used instead of the TTY keyboard input. The bit transmission rate may be as high as 9600 baud.

## Figure 7-13 — Z32 VIA to TTY/serial wiring

Driver chip Z32 is an **R6522 VIA**. Gate chip Z5 is a 74LS138 used here as permanently enabled inverters.

VIA lines used by the TTY/serial interface:

| VIA line | VIA pin | Direction | Role |
|---|---|---|---|
| PB2 | 12 | Output | TTY printer serial output (inverted by Z5-3, clamped by CR7) |
| PB6 | 16 | Input | TTY keyboard / serial input (shaped by Q2, inverted by Z5-6) |

Connector **J1 APPLICATION** pins used:

| J1 pin | Signal | Notes |
|---|---|---|
| S | TTY PTR RTN (+) | +5V current source, limited by R1 (150) |
| U | TTY PTR | Printer output, positive pulse stream (CR7 1N4001 clamp) |
| R | TTY KYBD RTN (+) | +24V current source, limited by R25 (820) |
| T | TTY KYBD | Keyboard input, shaped by Q2 (2N2222) |
| Y | SERIAL IN | Alternative serial input, up to 9600 baud |

Discrete parts named in the schematic: Q2 (2N2222) input shaper; CR8/CR9 (1N914B), CR5 (1N4001), CR7 (1N4001) clamps; R23 (3K), R22 (3.9K), R8 (220), R24 (1K); C7 (.33UF), C21 (1UF).
