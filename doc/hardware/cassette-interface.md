# AIM-65 Audio Cassette Recorder Interface (reference transcription)

Source: *Rockwell AIM 65 User's Guide*, section **7.2.10 Audio Cassette Recorder Interface**, pages 7-32 to 7-34 (Revised 3/79). Figure 7-12 "Audio Cassette Recorder Interface Schematic".

This file is a transcription of the manufacturer's documentation, kept as the authority for the cassette (audio tape) emulation, which is currently a stub in `src/iocomponents/audiotape.cpp`. Analysis of how EMU65 deviates from it belongs in `doc/qt6-porting-analysis.md`, not here. Overbars in the original (active-low signals) are written here as a trailing `/`.

The interface uses a portion of the **AIM 65 Monitor R6522 VIA (Z32)** plus discrete circuitry. Z32 is the same VIA used by the printer ([`printer-interface.md`](printer-interface.md)) and the TTY/serial interface ([`tty-serial-interface.md`](tty-serial-interface.md)); the three share its ports. The register address of Z32 is defined elsewhere in the User's Guide (memory map, Table 7-1) and is not reproduced in this section.

## 7.2.10 Audio Cassette Recorder Interface (verbatim)

> The AIM 65 audio cassette recorder interface provides audio data routing control and waveform shaping as well as recorder remote control circuitry. (See Figure 7-12.)
>
> CA2 operates as a discrete output to control the audio data direction. When CA2 output is set high (logic 1), the audio input data from J1-L (AUDIO IN) is enabled through gate Z5-11 to PB-7, which is configured as an input. Z8 and associated circuitry provides AC coupling and input data compensation and shaping. Note that the audio input data output from Z5-11 is routed back through Z5-8 to J1-P (AUDIO OUT HI) and J1-M (AUDIO OUT LOW).
>
> To output audio data from AIM 65, CA2 output is reset low by logic 0 to gate Z5-11 to inhibit any audio input data or noise from mixing with the audio output data. PB-7 is configured to operate as an output. Audio output data from PB-7 is routed to J1-P (AUDIO OUT HI) and J1-M (AUDIO OUT LO). AC coupling and waveform shaping is performed.
>
> The audio data circuitry supports both AIM 65 and KIM-1 recording formats. The AIM 65 format is described in Appendix F, the KIM-1 format is described in Appendix G.

### Recorder remote control (verbatim)

> PB4 and PB5 are outputs that drive the audio cassette recorder remote control circuits. A logic 0 (PB4/PB5 low) turns Q6/Q7 off causing an open circuit in the recorder remote line thereby stopping motor. A logic 1 (PB4/PB5 high) turns Q6/Q7 on causing a closed circuit in the recorder remote line thereby allowing the motor to operate.
>
> Four types of recorder motor remote control circuits are supported. Refer to Section 9.1.1 for a description of the recorder remote control wiring and recorder installation.
>
> In the recorder remote control type PRC and PRS circuits, PB4 opens and closes the recorder No. 1 remote circuit from J1-W (motor low) to GND through Z21-12, while PB5 control recorder No. 2 power circuit from J1-V to GND through Z21-13. The AIM 65 GND must be connected to the record GND through J1-I.
>
> In the type PVC and PVS circuits, PB4 opens and closes the recorder No. 1 remote circuit from J1-F (motor positive voltage supply) to J1-E (motor high) through Q6. PB5 controls the recorder No. 2 remote circuit from J1-J to J1-H through Q7.

## Figure 7-12 — Z32 VIA to cassette wiring

Driver chip Z32 is an **R6522 VIA**.

VIA lines used by the cassette interface:

| VIA line | VIA pin | Role |
|---|---|---|
| CA2 | 39 | Audio data direction. 1 = audio input enabled to PB7; 0 = audio output from PB7 (input path inhibited) |
| PB7 | 17 | Audio in/out data. Input when CA2 = 1, output when CA2 = 0 |
| PB4 | 14 | Recorder No. 1 remote drive (Q6). 1 = motor on (closed), 0 = motor off (open) |
| PB5 | 15 | Recorder No. 2 remote drive (Q7). 1 = motor on (closed), 0 = motor off (open) |

Remote drives: PB5 → Z31-15 (4.7K pull-up) → Z21 ULN-2003 → R42 (470) → **Q7 (2N2907)**; PB4 → Z31-1 (4.7K) → Z21 ULN-2003 → R40 (470) → **Q6 (2N2907)**.

Audio path: CA2 and PB7 meet at gate **Z5 (74LS38)**; **Z8 (LM311)** comparator plus AC coupling (C11 .22UF, R10 5.1K, R15 4.3K, VR1 5K trim, CR1/CR2 1N914B) shape the input; Z5-8 feeds the output network (C5 1UF, R12 3.3K, R13 2.2K, C3 .022UF, R14 47).

Connector **J1 APPLICATION** pins used:

| J1 pin | Signal |
|---|---|
| V | TAPE 2A |
| J | TAPE 2B |
| H | TAPE 2B RETURN |
| W | TAPE 1A |
| F | TAPE 1B |
| E | TAPE 1B RETURN |
| I | GND |
| L | AUDIO IN |
| P | AUDIO OUT HI |
| M | AUDIO OUT LO |
