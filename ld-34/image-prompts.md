# Image prompts (for Gemini or another image generator)

These show roughly what the build looks like. They are not wiring references: image generators can't draw pin-accurate wiring. Wire from the build guide (https://claude.ai/artifact/FnnrgRFZz116PMvS9NxHrP) and `plan.md`.

## Prompt 1: whole console, overview

```
Technical cutaway illustration, clean isometric style, white background, labeled with callouts. A traditional church/theatre organ console (Rodgers/Allen style, dark wood) seen from the back with the rear panel removed.

Inside: three stacked 61-note keyboard manuals. Under each manual, two flat grey 16-wire ribbon cables with black rectangular IDC plugs (one labeled "bass", one "treble") run down to a single circuit board mounted on the inside back wall.

At the floor, a 32-note wooden pedalboard with a flat ribbon cable running up to the same board. On the right, three foot-operated expression shoes (swell pedals), each with a small rotary potentiometer and a thin 3-wire cable to the board. Above the manuals, a row of stop tabs and thumb pistons with a bundled wiring harness going to the board.

The circuit board: a green perfboard about 15 x 10 cm with a small blue Teensy 4.1 microcontroller board plugged into female headers. A black micro-USB cable runs from the Teensy out of the console to a laptop on a stand showing a virtual pipe organ program (organ stop jambs on screen).

Callout labels: "Manual I", "Manual II", "Manual III", "Pedalboard", "Expression pedals", "Pistons & stops", "Teensy 4.1 encoder board", "USB MIDI to Hauptwerk PC". Accurate proportions, realistic materials, soft lighting, no text other than the labels.
```

## Prompt 2: encoder board, close-up

```
Top-down product photo style illustration of a hand-built electronics board on a green 2.54 mm perfboard, about 15 x 10 cm, white background, with neat labels.

Left-centre: a small blue Teensy 4.1 microcontroller board (about 6 cm long, two rows of header pins, micro-USB connector and a microSD slot at its ends) plugged into black female header strips. A black micro-USB cable leaves the board's edge.

Along the top edge: six black shrouded 2x8 IDC box headers in a row, each with a grey 16-wire ribbon cable plugged in, labeled "MAN I BASS", "MAN I TREBLE", "MAN II BASS", "MAN II TREBLE", "MAN III BASS", "MAN III TREBLE". Eight parallel blue wires form a bus linking the six headers together and back to the Teensy. Orange wires run from each header to the Teensy.

Right side: four black 16-pin DIP chips (74HC165) in sockets in a row, each with a slim black 9-pin resistor network standing beside it and a small yellow ceramic capacitor next to it. Green wires connect the chips in a chain and back to the Teensy.

Along the bottom edge: a black 2x5 IDC box header labeled "PISTONS", a 12-way green screw terminal block labeled "PEDALBOARD", and three 3-way screw terminals labeled "EXPR 1", "EXPR 2", "EXPR 3", each with a small yellow capacitor; purple wires run from these to the Teensy.

Neat point-to-point solid-core wiring, solder joints visible, realistic, sharp focus, even lighting.
```
