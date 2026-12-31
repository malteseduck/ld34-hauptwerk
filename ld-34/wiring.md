# Discovery wiring (step 1)

Diagram: build guide, "Addendum · tester wiring" (https://claude.ai/artifact/FnnrgRFZz116PMvS9NxHrP#tester). This file and that addendum must stay in step with `PINS[]` in `discovery/discovery.ino`.

One manual, both plugs, to a bare Teensy 4.1 through 32 jumpers. No resistors, no power or ground wires: the sketch uses the Teensy's internal pull-ups and USB is the only power.

Chain, once per keyboard plug (A and B, both to the same Teensy):

```
Fatar PCB header → Micro-MaTch plug → half IDC cable → IDC socket
  → Adafruit 2104 on the solderless breadboard (across the centre gap)
  → 16 jumpers (Adafruit 1957) → Teensy pins
```

The breakouts can sit anywhere on the breadboard; the diagram's placement (B above the Teensy, A below) is not to scale. Each jumper runs from the breadboard hole in line with a 2104 leg to its Teensy pin. Follow the pin numbers, not the drawing's orientation.

Each plug goes to one long edge of the Teensy, in physical order starting at the USB end. Skip the power pads, pin 13 (it has the LED on it, which would upset the reading) and pins 27–35. It does not matter which keyboard plug you call A: the sketch works out which is bass.

```
                 USB
          ┌───────█───────┐
 B edge   │ Vin GND 3.3V  │   A edge
 B1 → 23  │               │  0 ← A1
 B2 → 22  │               │  1 ← A2
 B3 → 21  │               │  2 ← A3
 B4 → 20  │               │  3 ← A4
 B5 → 19  │               │  4 ← A5
 B6 → 18  │               │  5 ← A6
 B7 → 17  │               │  6 ← A7
 B8 → 16  │   Teensy 4.1  │  7 ← A8
 B9 → 15  │  (top view)   │  8 ← A9
 B10 → 14 │               │  9 ← A10
  (skip)13│               │ 10 ← A11
 (skip)GND│               │ 11 ← A12
 B11 → 41 │               │ 12 ← A13
 B12 → 40 │               │ 3.3V (skip)
 B13 → 39 │               │ 24 ← A14
 B14 → 38 │               │ 25 ← A15
 B15 → 37 │               │ 26 ← A16
 B16 → 36 │               │ 27–32 unused
  35–33   └───────────────┘
  unused
```

| Plug A pin | Teensy pin | | Plug B pin | Teensy pin |
|---|---|---|---|---|
| 1 | 0 | | 1 | 23 |
| 2 | 1 | | 2 | 22 |
| 3 | 2 | | 3 | 21 |
| 4 | 3 | | 4 | 20 |
| 5 | 4 | | 5 | 19 |
| 6 | 5 | | 6 | 18 |
| 7 | 6 | | 7 | 17 |
| 8 | 7 | | 8 | 16 |
| 9 | 8 | | 9 | 15 |
| 10 | 9 | | 10 | 14 |
| 11 | 10 | | 11 | 41 |
| 12 | 11 | | 12 | 40 |
| 13 | 12 | | 13 | 39 |
| 14 | 24 | | 14 | 38 |
| 15 | 25 | | 15 | 37 |
| 16 | 26 | | 16 | 36 |

No ground or power wire to the keyboard. The sketch prints pins as plug pin plus Teensy pin, e.g. `A5(4)` or `B11(41)`.

## Hookup notes

- Keyboard end: make a new cable (half of a pre-made 2×8 IDC cable, with a Micro-MaTch 8-215083-6 plug crimped on the cut end; red stripe to pin 1 on both) and plug its IDC socket onto an Adafruit 2104 breakout on the breadboard. The original red Micro-MaTch plugs do not fit 2.54 mm pins.
- Teensy end: solder male headers (long pins down) along both long edges, then plug the other end of each jumper onto its Teensy pin. Use the PJRC pinout card to find pins.
- Plug pin numbering: pin 1 is at the red stripe and at the triangle on the 2104. On both connector types wire n = pin n. IDC numbering alternates rows: odd pins (1, 3, 5 …) on one row, even pins (2, 4, 6 …) on the other, pins 1 and 2 side by side. The diagram assumes the 2104's legs follow the same layout; beep IDC pins 1 and 2 to the legs once to confirm. Check the pin-1 mark on the Fatar PCB.
- A mis-plugged jumper shows up in the serial output as a wrong pair, since every pin is printed as plug pin plus Teensy pin.
- After the run, send `p` and paste the map into "Your keyboard's pin map" in the build guide.
- Only the Teensy's USB powers anything. Leave the keyboard's other connections unplugged.
- Never connect a 5 V source to any Teensy pin.
