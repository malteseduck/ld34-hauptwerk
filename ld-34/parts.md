# Parts list

## Order now (discovery + first manual)

| Qty | Part | Notes |
|---|---|---|
| 1 | Teensy 4.1 (no Ethernet needed), **with pins soldered** | PJRC. Native USB MIDI. Same board is used for the final build. |
| 1 | Micro-USB cable (data) | Teensy 4.1 uses micro-B. |
| 2 (buy 6) | [Adafruit 2104](https://www.adafruit.com/product/2104) IDC Breakout Helper 2x8 (16 pin), 2.54 mm | Plugs into the breadboard; the new cable's IDC socket plugs into it. 2 now, 6 for 3 manuals. |
| 8 | TE Micro-MaTch male-on-wire plug, 16 way, **8-215083-6** (red; 1-215083-6 is the same plug) | Keyboard end of the new cables: same plug as the original red one. 6 cables + 2 spare. |
| 4 | Pre-made 16-pin (2×8) 2.54 mm IDC ribbon cable, female socket both ends, about 1 m, 1.27 mm ribbon, 28 AWG preferred, grey with red stripe | Cut each in half: 2 keyboard cables per cable (3 for the build + 1 spare). The IDC end plugs onto the Adafruit 2104. Avoid 30 AWG if possible (may not crimp reliably in Micro-MaTch). |
| 1-2 | Solderless breadboard, 830 pt | Teensy and each breakout straddle the centre gap, so use two boards side by side. |
| 2 packs | [Adafruit 1957](https://www.adafruit.com/product/1957) male-male jumper wires, 20 x 6" | 32 wires from the breakouts to the Teensy pins (40 supplied). |
| 1 | Multimeter with continuity beep | Handy for checking piston and toe-stud wiring. |

The Fatar ribbon plugs are Micro-MaTch (zigzag 1.27 mm), which do not fit 2.54 mm headers. Make new cables instead of modifying the originals: cut a pre-made 2×8 IDC cable in half and crimp a Micro-MaTch plug on each cut end (cut square with sharp scissors), red stripe to pin 1 on both ends. Wire n = pin n on both connector types, so the discovery map is unchanged. Crimp with a bench vise between two wood blocks. Keep the original cables as spares.

## Order after discovery (full build; confirm counts first)

Matches the build guide (four full-size solderable breadboard PCBs): https://claude.ai/artifact/FnnrgRFZz116PMvS9NxHrP.

| Qty | Part | Notes |
|---|---|---|
| 4 | ElectroCookie full-size solderable breadboard PCB (one 3-pack plus one, 63 rows; layout a–e / f–j, two rails each edge). Adafruit Perma-Proto 1606 (60 rows) also fits boards A–C (rows 1–60 only); board D needs all 63. Not for discovery: that needs a solderless breadboard. | Board A (Teensy), B (manual sockets), C (74HC165s), D (pedal-end breakout). |
| 2 | Female header 1×24, 2.54 mm | Teensy socket on board A, columns c and g, rows 1–24. |
| 6 | Adafruit 2104 IDC breakout 2×8 | Keyboard ribbon sockets on board B. Reuse the keyboards' existing ribbons. |
| 6 (buy 7) | 74HC165 (DIP-16) | U1–U6, 48 inputs: 15 Swell + 16 Great pistons, 13 toe studs, 4 spare (stop tabs not wired). Power at 3.3 V. |
| 6 (buy 7) | DIP-16 socket | One per 74HC165. |
| 48 (buy 60) | 10 kΩ resistor, ¼ W | Pull-ups, one per 74HC165 input (replaces the SIP networks; fits the board strips). |
| 10 (buy 12) | 100 nF ceramic capacitor | 6 at the 74HC165s, 1 Teensy 3V3/GND, 3 on expression wipers. |
| 25 (buy 27) | 2-way PCB screw terminal, 5.08 mm, interlocking | Pedalboard R1–R8, C1–C4 and expression E1–E3 on board A (11); board D (14). |
| 1 | 3-way PCB screw terminal, 5.08 mm, same type | Expression W2, W3, E + on board D. |
| 3 | Male header 1×40, 2.54 mm | 48 input pins + 16 GND pins on board C; two 1×19 and three 1×4 on board D. |
| 5 runs | CAT5/CAT5e cable, solid core | Board D to boards A (3) and C (2); measure the run first. |
| 1 kit | 22 AWG solid-core hookup wire, 10 colours | Colour code is in the build guide. |
| 1 kit | Dupont female crimp housings/pins | Piston and stop wires onto board C pins. |
| 3 | 10 kΩ linear pot | Expression shoes, only if not reusing originals (measure first). |
| 16 + 16 | M3 nylon standoffs 10 mm + screws, plywood base | Mounting. |

Teensy outputs are 3.3 V only. Do not connect any 5 V source to its pins (VIN on board A row 1 stays empty).
