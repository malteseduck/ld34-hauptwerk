# LD-34 Hauptwerk MIDI conversion — DIY Teensy encoder

## Goal

Convert an LD-34 organ console to a Hauptwerk MIDI console using a DIY Teensy 4.1 encoder instead of the Hauptwerk Hardware Tutti. Start with manuals + pedalboard; add pistons/stops later. Ultimately three manuals.

## Hardware facts

- Manuals are Fatar keyboards, each with two 16-pin connectors (one bass half, one treble half). Their ribbon plugs are TE Micro-MaTch 16-way male-on-wire (red, zigzag 1.27 mm), not 2.54 mm IDC. Plan: new cables from pre-made 2×8 IDC cables cut in half, with a Micro-MaTch plug (8-215083-6) crimped on the cut end for the keyboard. Keyboards, expression pedals and pedalboard all already have ribbon cables.
- Each key has two contacts: BR (break, first to close) and MK (make, second). Matrix is driven by strobe lines T0–T7; group lines of 8 notes each (group 0 = lowest 8).
- Likely per-connector layout: T0–T7 + BR groups (4) + MK groups (4) for that half. Unverified — pinout varies by Fatar model; must be confirmed by discovery sketch.
- Organ use needs only one contact set (BR or MK), no velocity.
- **Pedalboard confirmed 2026-12-09 (bench probe):** 8×4 diode matrix, 32 pedals, 12 wires. Probe wires W1–W8 are the diode ANODES (8 rows), W16–W19 the CATHODES (4 columns); every pedal is a distinct row/column pair. Wire as drawn: rows → Teensy 0–7 (shared T bus, read with pull-ups), columns → 36, 39, 40, 41 (driven LOW). Pedal order within the matrix still to be set with learn mode.
- **Top-manual pistons confirmed 2026-12-09 (bench probe):** plain switches, no diodes, 16 wires = 1 common (probe W10) + 15 pistons, one wire each. Common → GND, 15 wires → 74HC165 inputs. Lower manual has 17 pistons and there appear to be 12 toe studs (counted by the user 2026-12-09, not probed yet).
- **Console inventory from photo (2026-12-09)**, Allen Protégé console, 2 manuals (Swell top, Great bottom):
  - Swell piston rail (15): R, 6–10, SW/PD, 1–6, Tutti I, Tutti II — matches the probe.
  - Great piston rail (16 visible): Set, 1–5, GT/PD, 1–6, SW/GT, Cres B, Cancel. The user counted 17; one may be off the photo's left edge.
  - Stop tabs (~51 visible): Pedal 16 (incl. Great/Swell to Pedal, Pedal 2nd Voices; left end cut off), Swell 15 (incl. Tremulant, Swell 2nd Voices), Great 15 (incl. Chimes, Tremulant, Swell to Great, Great 2nd Voices), General 5 (Tuba Unenclosed, All Swells to Swell, Bass Coupler, Melody Coupler, Alternate Tuning). Switch type and whether they have lamps/indicators not checked.
  - Toe studs ~12 (SW to GT, GT to PD, SW to PD reversibles visible), 3 expression shoes (Great-Pedal, Swell, Crescendo).
  - Rough input total: 15 + 17 + 12 + ~51 ≈ 95 → 12× 74HC165 (96 inputs), with almost nothing spare; 13 chips gives headroom. Lit tabs driven by Hauptwerk would also need outputs (e.g. 74HC595 chain). Known so far: 15 + 17 + 12 = 44 inputs → at least 6× 74HC165 (48), before any middle-manual pistons or stops. The 10-pin harness mentioned earlier is still unmapped.
- Teensy 4.1: 55 I/O pins, 3.3 V logic (NOT 5 V tolerant), native USB MIDI.

## Planned architecture

- Shared strobe bus T0–T7 (8 pins), paralleled to all three manuals.
- Each manual: 8 sense lines to its own Teensy pins (24 total).
- Pistons, stops, toe studs: 74HC165 shift-register chain (3 pins), no diodes needed. Pedals: diode matrix on the strobe bus (confirmed).
- Swell shoes / crescendo: potentiometers on analog pins (3).
- Total ≈ 38–42 of 55 pins.
- One MIDI channel per division (e.g. Man I=1, Man II=2, Man III=3, Pedal=4, Pistons/stops=5, Expression CC 1–3 on 6).
- Note = lowest note + group*8 + T index (61-note manual from C → MIDI 36).

### Full-build schematic (rev B)

Target design: https://claude.ai/artifact/WBPXuMfGGGT8y4W3Swnn8M. Encoder side uses 2.54 mm IDC (Adafruit 2104); the keyboard side is Micro-MaTch via the new cables. Build guide: https://claude.ai/artifact/FnnrgRFZz116PMvS9NxHrP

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

Known gaps: 4× 74HC165 gives only 32 inputs, and pistons + toe studs counted so far need 44 (top 15, lower 17, toe studs 12), so plan on at least 6 chips; add more for stops (8 inputs each). Manual III can be wired now and left unplugged.

## Next steps

1. Discovery sketch: connect both 16-pin plugs of ONE manual (32 pins) directly to the Teensy. Drive one pin LOW at a time, all others INPUT_PULLUP (safe with unknown pinout). User presses keys bottom to top; sketch logs which pin pairs conduct and diode direction, then prints the map: which pins are T0–T7, BR groups, MK groups, unused; note per pair. Output over USB serial.
2. Build perfboard adapter: strobe bus + per-manual sense lines, from the discovered map.
3. Main firmware: matrix scan + debounce + shift-register read + analog smoothing → USB MIDI. Include a "learn" mode to calibrate lowest note per manual.
4. Map in Hauptwerk via auto-detect.

## Tooling

- Use arduino-cli with the Teensy core (or PlatformIO) to compile/upload; read serial monitor to capture discovery output.
