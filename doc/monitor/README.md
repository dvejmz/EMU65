# AIM-65 Monitor ROM — source, listing and map

Reference copy of the firmware that `res/rom/AIMMON11.BIN` contains. EMU65 does not build these files; they are here to be read.

## Provenance

Rockwell R6500 Microcomputer System, **AIM 65 Monitor, Program Listing, Revision A, August 27 1978**, document PL-PA00-J001A. The original listing has been retyped as ca65 source, keeping the original labels and comments. The code and its comments are Rockwell's.

## Files

| File | What it is |
|---|---|
| `aim65monitor.s` | ca65 source |
| `aim65monitor.lst` | assembler listing: source plus the bytes emitted at each address |
| `aim65monitor.map` | ld65 map: segment layout and exported symbols with their addresses |
| `aim65monitor.cfg` | ld65 configuration: memory areas and segment placement |

`aim65monitor.lst` and `aim65monitor.map` are generated from `aim65monitor.s`. They are committed because the listing, with the addresses next to the original comments, is the form actually used as a reference.

Rebuilding needs the cc65 toolchain. It is not a dependency of EMU65, and nothing in this repository invokes it:

```sh
ca65 -l aim65monitor.lst aim65monitor.s
ld65 -C aim65monitor.cfg -m aim65monitor.map -o aim65monitor.bin aim65monitor.o
```

`aim65monitor.cfg` places `ZEROPAGE` at `$0000`, `STACK` at `$0100`, `IO` at `$A000`, `CODE` at `$E000` and `VECTORS` at `$FFFA`, which is the layout `aim65monitor.map` reports. Only the `ROM` area is written to the output file, and it is declared `start = $E000, size = $2000, fill = yes`, so the result is always an 8192-byte image.

Those two commands were run, and the image they produce is **byte-identical** to the ROM this emulator loads:

```
ba6f2dc09ef3015532d6fe4d367393ccc03f7206a63f84e418ad46dc28529f03  aim65monitor.bin
ba6f2dc09ef3015532d6fe4d367393ccc03f7206a63f84e418ad46dc28529f03  res/rom/AIMMON11.BIN
```

## Correspondence with the shipped ROM

Beyond the rebuild above, the byte column of `aim65monitor.lst` was compared against `res/rom/AIMMON11.BIN` directly:

- 8169 of the 8192 bytes of `$E000-$FFFF` appear in the listing;
- **0 mismatches**;
- the 23 addresses with no byte printed (`E014-E01B`, `E047`, `E1D0-E1D3`, `E1E0-E1E4`, `FF94-FF98`) are the tails of long `.BYT`/`.WORD` directives, for which ca65 prints only the first three lines. They are a listing-format artefact, not a difference.

So the listing, too, describes exactly the ROM the emulator loads.

## How this is used

This listing is the authority on how the AIM-65 hardware is actually driven, above any comment in `src/`: several of those have been shown to be wrong. The hardware side is transcribed from the User's Guide in `doc/hardware/`, and the two agree.

Entry points worth knowing, with the segment of hardware they drive:

| Symbol | Address | Role |
|---|---|---|
| `RSET` | `$E0BF` | power-up and reset entry; initialises the 6522, 6532 and the display 6520 |
| `OUTDIS` | `$EF05` | output one character to the display buffer, with scrolling |
| `OUTDD1` | `$EF7B` | drive one character onto the display hardware — the display protocol in 25 instructions |
| `GETKEY` | `$EC40` | scan the keyboard matrix through the 6532 |
| `OUTPRI` | `$F000` | output to the printer buffer and print a line |
| `PRDOT0` | `$F08C` | printer dot-column loop, the address EMU65 traps in `IOBus` |
| `TOBYTE` | `$F18B` | write a byte to the cassette buffer |
| `GETTAP` | `$EE29` | read a byte from cassette |
| `VECTS` | `$FFFA` | NMI, RESET and IRQ vectors |

`aim65monitor.map` lists every exported symbol, by name and by address.
