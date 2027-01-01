# LD-34 Hauptwerk MIDI conversion — DIY Teensy encoder

## Goal

Convert an LD-34 organ console to a Hauptwerk MIDI console using a DIY Teensy 4.1 encoder instead of the Hauptwerk Hardware Tutti. Start with manuals + pedalboard; add pistons/stops later. Ultimately three manuals.

## Hardware facts

- Manuals are Fatar keyboards, each with two 16-pin connectors (one bass half, one treble half). Their ribbon plugs are TE Micro-MaTch 16-way male-on-wire (red, zigzag 1.27 mm), not 2.54 mm IDC. Plan: new cables from pre-made 2×8 IDC cables cut in half, with a Micro-MaTch plug (8-215083-6) crimped on the cut end for the keyboard. Keyboards, expression pedals and pedalboard all already have ribbon cables.
- Each key has two contacts: BR (break, first to close) and MK (make, second). Matrix is driven by strobe lines T0–T7; group lines of 8 notes each (group 0 = lowest 8).
- Likely per-connector layout: T0–T7 + BR groups (4) + MK groups (4) for that half. Unverified — pinout varies by Fatar model; must be confirmed by discovery sketch.
- Organ use needs only one contact set (BR or MK), no velocity.
- **Pedalboard confirmed 2026-12-09 (bench probe):** 8×4 diode matrix, 32 pedals, 12 wires. Probe wires W1–W8 are the diode ANODES (8 rows), W16–W19 the CATHODES (4 columns); every pedal is a distinct row/column pair. Wire as drawn: rows → Teensy 0–7 (shared T bus, read with pull-ups), columns → 36, 39, 40, 41 (driven LOW). Pedal order found 2026-12-10 (PED_KEY in breadboard_midi). Harness (from photos 2026-12-09): one white single-row connector labelled 1051, about 19 positions, probed one jumper per position left to right. Left group of 8 wires (white, grey, purple, blue, green, yellow, orange, red) = W1–W8 = rows → R1–R8. Middle positions 9–15 empty. Right group of 4 wires (three white, one brown) = W16–W19 = columns → C1–C4. Keep position order (position k → R k, 16–19 → C1–C4): the PED_KEY table assumes it.
- **Top-manual pistons confirmed 2026-12-09 (bench probe):** plain switches, no diodes, 16 wires = 1 common (probe W10) + 15 pistons, one wire each. The harness arrives on two 10-pin connectors: first connector pins 1–10 = W1–W10 (common = pin 10), second connector pins 1–6 = W11–W16, pins 7–10 empty. Common → GND, 15 wires → 74HC165 inputs. Lower manual has 16 pistons and there are 13 toe studs (counted from photo 2026-12-09, not probed yet). Stop tabs will NOT be wired (user decision 2026-12-09).
- **Console inventory from photo (2026-12-09)**, Allen Protégé console, 2 manuals (Swell top, Great bottom):
  - Swell piston rail (15): R, 6–10, SW/PD, 1–6, Tutti I, Tutti II — matches the probe.
  - Great piston rail (16, confirmed by the user): Set, 1–5, GT/PD, 1–6, SW/GT, Cres B, Cancel.
  - Stop tabs (~51 visible): Pedal 16 (incl. Great/Swell to Pedal, Pedal 2nd Voices; left end cut off), Swell 15 (incl. Tremulant, Swell 2nd Voices), Great 15 (incl. Chimes, Tremulant, Swell to Great, Great 2nd Voices), General 5 (Tuba Unenclosed, All Swells to Swell, Bass Coupler, Melody Coupler, Alternate Tuning). Not being wired (user decision).
  - Toe studs 13: Gen 6–10 (5), SW to GT, GT to PD, SW to PD (3 reversibles), Piano Damper, Ped 1–4 (4). 3 expression shoes: Great-Pedal, Swell, Crescendo.
  - Input total (no stop tabs): 15 + 16 + 13 = 44 → 6× 74HC165 (48 inputs, 4 spare).
- Teensy 4.1: 55 I/O pins, 3.3 V logic (NOT 5 V tolerant), native USB MIDI.

## Planned architecture

- Shared strobe bus T0–T7 (8 pins), paralleled to all three manuals.
- Each manual: 8 sense lines to its own Teensy pins (24 total).
- Pistons and toe studs (stop tabs not wired): 74HC165 shift-register chain (3 pins), no diodes needed. Pedals: diode matrix on the strobe bus (confirmed).
- Swell shoes / crescendo: potentiometers on analog pins (3).
- Total ≈ 38–42 of 55 pins.
- One MIDI channel per division (e.g. Man I=1, Man II=2, Man III=3, Pedal=4, Pistons/stops=5, Expression CC 1–3 on 6).
- Note = lowest note + group*8 + T index (61-note manual from C → MIDI 36).

### Full-build pin map

Encoder side uses 2.54 mm IDC (Adafruit 2104); the keyboard side is Micro-MaTch via the new cables. Build guide (the build reference): https://claude.ai/artifact/FnnrgRFZz116PMvS9NxHrP

| Teensy pin | Signal |
|---|---|
| 0–7 | T0–T7 strobe (all manuals and pedal rows) |
| 8–11, 12, 17–19 | Man I BR0–3 (bass), BR4–7 (treble) |
| 20–23, 24–27 | Man II BR0–3, BR4–7 |
| 28–31, 32–35 | Man III BR0–3, BR4–7 |
| 36, 39, 40, 41 | Pedal columns C1–C4 |
| 13 / 37 / 38 | 74HC165 LOAD / CLK / DATA (pin 13 LED blinks, harmless) |
| 14, 15, 16 | Expression 1–3 (A0–A2), 10k pots |

Pin numbers are final; the manual BR/strobe assignments come from the discovery map. Only BR is wired; MK pins unconnected.

74HC165 chain: 6 chips (U1–U6, 48 inputs) for 44 inputs (top 15, lower 16, toe studs 13), 4 spare. Planned split (2026-12-23): Swell U1–U2, Great U3–U4, toe studs U5–U6.

Harness connections (decided 2026-12-15/23): the organ's plugs are never cut. Piston rails are female 10-pin MTA-100 (2.54 mm) plugs → male headers on board C, mounted near the rails (layout to draw). Pedalboard (1051) and toe studs end at the pedal end: a passive pedal-end breakout board (headers → screw terminals, no chips) feeds long cables: 12 cores to board A R1–R8/C1–C4, 14 cores (13 studs + common) to board C U5–U6 and GND (option 1, chosen over extending the 74HC165 chain to the pedal end). Expression shoes keep the board A screw terminals via a long cable. Breakout = board D, drawn in the build guide 2026-12-24 (stage 1 guide: pedal section). 1051 pitch is 2.54 mm. Expression leads end there too, on 4-way plugs 1040–1042: they plug onto board D, and 5 cores (shared 3.3 V and GND, three wipers) go to board A's expression terminals. Their wires still have to be metered. Also open: toe-stud plug (probably the red 19-way, not metered), cable lengths. Manual III can be wired now and left unplugged.

## Next steps

1. Discovery sketch: connect both 16-pin plugs of ONE manual (32 pins) directly to the Teensy. Drive one pin LOW at a time, all others INPUT_PULLUP (safe with unknown pinout). User presses keys bottom to top; sketch logs which pin pairs conduct and diode direction, then prints the map: which pins are T0–T7, BR groups, MK groups, unused; note per pair. Output over USB serial.
2. Build perfboard adapter: strobe bus + per-manual sense lines, from the discovered map.
3. Main firmware: matrix scan + debounce + shift-register read + analog smoothing → USB MIDI. Include a "learn" mode to calibrate lowest note per manual.
4. Map in Hauptwerk via auto-detect.

## Tooling

- Use arduino-cli with the Teensy core (or PlatformIO) to compile/upload; read serial monitor to capture discovery output.
