# LD-34 Hauptwerk MIDI conversion — DIY Teensy encoder

## Goal

Convert an LD-34 organ console to a Hauptwerk MIDI console using a DIY Teensy 4.1 encoder instead of the Hauptwerk Hardware Tutti. Start with manuals + pedalboard; add pistons/stops later. Ultimately three manuals.

## Hardware facts

- Manuals are Fatar keyboards, each with two 16-pin connectors (one bass half, one treble half). Their ribbon plugs are TE Micro-MaTch 16-way male-on-wire (red, zigzag 1.27 mm), not 2.54 mm IDC. Plan: new cables from pre-made 2×8 IDC cables cut in half, with a Micro-MaTch plug (8-215083-6) crimped on the cut end for the keyboard. Keyboards, expression pedals and pedalboard all already have ribbon cables.
- Each key has two contacts: BR (break, first to close) and MK (make, second). Matrix is driven by strobe lines T0–T7; group lines of 8 notes each (group 0 = lowest 8).
- Likely per-connector layout: T0–T7 + BR groups (4) + MK groups (4) for that half. Unverified — pinout varies by Fatar model; must be confirmed by discovery sketch.
- Organ use needs only one contact set (BR or MK), no velocity.
- Pedalboard and pistons are probably plain switches with a common (no diodes). **Open question:** the schematic draws the pedalboard as an 8×4 diode matrix (reed switch + diode per pedal) on the shared strobe bus. That is unverified for the LD-34; check the pedalboard before wiring it.
- Existing piston harness uses a 10-pin connector (pinout unknown — map with multimeter).
- Teensy 4.1: 55 I/O pins, 3.3 V logic (NOT 5 V tolerant), native USB MIDI.

## Planned architecture

- Shared strobe bus T0–T7 (8 pins), paralleled to all three manuals.
- Each manual: 8 sense lines to its own Teensy pins (24 total).
- Pistons, stops, toe studs: 74HC165 shift-register chain (3 pins), no diodes needed. Pedals: either on the same chain (plain switches) or as a diode matrix on the strobe bus (see open question above).
- Swell shoes / crescendo: potentiometers on analog pins (3).
- Total ≈ 38–42 of 55 pins.
- One MIDI channel per division (e.g. Man I=1, Man II=2, Man III=3, Pedal=4, Pistons/stops=5, Expression CC 1–3 on 6).
- Note = lowest note + group*8 + T index (61-note manual from C → MIDI 36).

### Full-build schematic (rev B)

Target design: https://claude.ai/artifact/WBPXuMfGGGT8y4W3Swnn8M. Encoder side uses 2.54 mm IDC (Adafruit 2104); the keyboard side is Micro-MaTch via the new cables. Build guide: https://claude.ai/artifact/FnnrgRFZz116PMvS9NxHrP

| Teensy pin | Signal |
|---|---|
| 0–7 | T0–T7 strobe (all manuals, and pedal rows if diode matrix) |
| 8–11, 12, 17–19 | Man I BR0–3 (bass), BR4–7 (treble) |
| 20–23, 24–27 | Man II BR0–3, BR4–7 |
| 28–31, 32–35 | Man III BR0–3, BR4–7 |
| 36, 39, 40, 41 | Pedal columns C1–C4 (if diode matrix) |
| 13 / 37 / 38 | 74HC165 LOAD / CLK / DATA (pin 13 LED blinks, harmless) |
| 14, 15, 16 | Expression 1–3 (A0–A2), 10k pots |

Pin numbers are final; the manual BR/strobe assignments come from the discovery map. Only BR is wired; MK pins unconnected.

Known gaps: 4× 74HC165 gives only 32 inputs, so count stops/pistons/toe studs and add chips. Manual III can be wired now and left unplugged.

## Next steps

1. Discovery sketch: connect both 16-pin plugs of ONE manual (32 pins) directly to the Teensy. Drive one pin LOW at a time, all others INPUT_PULLUP (safe with unknown pinout). User presses keys bottom to top; sketch logs which pin pairs conduct and diode direction, then prints the map: which pins are T0–T7, BR groups, MK groups, unused; note per pair. Output over USB serial.
2. Build perfboard adapter: strobe bus + per-manual sense lines, from the discovered map.
3. Main firmware: matrix scan + debounce + shift-register read + analog smoothing → USB MIDI. Include a "learn" mode to calibrate lowest note per manual.
4. Map in Hauptwerk via auto-detect.

## Tooling

- Use arduino-cli with the Teensy core (or PlatformIO) to compile/upload; read serial monitor to capture discovery output.
