# Allen MDS-36 MIDI conversion: plan

Started 2026-12-30. Status: **nothing mapped or measured yet.** Don't solder or buy driver parts from this page.

**First goal (owner, 2026-12-31):** get the two keyboards working over MIDI, then add a third keyboard on top. MIDI only. Allen's electronics don't have to be kept: use them only where that is easier.

**Whole goal:** play Hauptwerk or GrandOrgue from the console through a Teensy 4.1 (USB MIDI). Ideally the drawknobs also move by themselves when a piston is pressed.

**Not included:** the 17 rocker tabs (owner, 2026-12-30). They may have to come out to make room for the third keyboard; first check whether they share a data chain with the drawknobs.

**Before soldering anything:** pass the gates in [`../toolkit/lessons.md`](../toolkit/lessons.md).

## What we know, and how

| Fact | Proof |
|---|---|
| No computer inside, only amp and power. All keyboards and the drawknobs are there | Owner, 2026-12-30. The photos show some other small boards still fitted |
| Two manuals, moving drawknobs, AGO console; expression listed as Great-Pedal, Swell and Crescendo | [Allen's MDS-36 page](https://www.allenorgan.com/mds-36.htm) |
| 45 drawknobs: Pedal 13, Swell 14, Great 18 (one looks blank) | Counted in `photos/console-front.jpg` |
| 17 rocker tabs: Swell 3, Swell percussion 3, couplers 3, general 8 | Same photo |
| 31 pistons: 15 under the upper manual, 16 under the lower | Same photo |
| 3 expression pedals (Great-Pedal, Swell, Crescendo); toe studs Gen 6 to Gen 9 readable, more partly hidden | Same photo |
| Every drawknob seen from behind has its own circuit board. The two whose chips can be read carry a CD4013BFX by Harris (one dated 9245), like the rocker tab, with the same red and white plugs in the same places | `photos/drawknob-board-chip-side.jpg`, `photos/drawknob-boards.jpg` |
| Each drawknob has a square metal plate with a round hole and a round part inside it, probably the end of its coil | **Likely, unproven.** `photos/drawknob-board-chip-side.jpg` |
| Drawknob white plug, counted from the end nearest the chip: 1 yellow, 2 white, 3 blue, 4 red, 5 black, 6 green run on from knob to knob. Violet does not: one violet wire ends in position 7 and a different one starts in position 8 | Seen on the 7 plugs in `photos/drawknob-chain.jpg` where positions 7 and 8 are readable, in all three columns. By eye, not metered |
| The violet link snakes: in the left and right columns 7 goes to the knob above and 8 to the knob below; in the middle column it is the other way round | Same photo |
| Copper lines on a drawknob board join these CD4013 legs: 3 to 11 (both clocks), 5 to 9 (both data inputs), 2 to 12 (both inverted outputs), 7 to 8 (ground and one set input) | Followed by eye in `photos/drawknob-board-backlit.jpg`. **Unproven until metered;** don't wire from it |
| So the chip's two halves are probably doubled up to act as one stronger bit, giving one bit per knob in the chain | **Likely, unproven.** Follows from the joins above, which make sense together |
| Violet is the data handed from knob to knob; the six shared wires are power, ground and timing or control signals | **Likely, unproven.** Not known which of 7 and 8 is the input, or what each shared wire does |
| Each rocker tab also has its own circuit board, with yellow coils (two on the one seen side-on) and the same red and white connector chain, so the tabs were built to move too | `photos/tab-boards-and-loose-plugs.jpg`, `photos/inside-keyboard-end.jpg`. An earlier note wrongly called these drawknob boards |
| The chip on the end rocker tab board (plug marked L129) reads as CD4013BEX, made by Harris: two one-bit memories (D flip-flops). No other chip is visible on that board | `photos/tab-board-chip-side.jpg` |
| The knobs form a daisy chain, probably a shift register that sets the knobs and reads their positions. A Teensy could then run a chain with a few wires, through level converters | Chain: seen in the violet wiring above. Shift register and reading back: **unproven**. Whether the tabs are wired the same way is not checked |
| Two small flat parts with three solder joints each sit at the edge of each tab board, probably the coil transistors | **Likely, unproven.** Same photo |
| Small display board 903-1236: MM5486N serial LED display driver and a CD40106BEX. Could probably be reused | `photos/display-board.jpg`; reuse is a guess. "300V" on the ribbons is the cable's insulation rating, not a voltage present |
| At least eight unplugged connectors hang from a bar near the open back, wires intact and in their housings, two on grey cables marked A and B | `photos/loose-plugs.jpg` |
| A bundle of grey ribbons runs over the bar at one end of the console and hangs behind it, near an orange plug. At least two black ribbon sockets are visible there, plugged into nothing | `photos/ribbon-bundle.jpg`, `photos/loose-plugs.jpg` |
| Two of those ribbon ends have loose sockets and white labels. One reads 1004 KEY-OUT. It has roughly 10 wires. The other reads 1003 KEY-IN. Numbers and KEY-IN read by the owner, 2026-12-30. The numbers are probably the sockets on the missing computer (unproven). | `photos/ribbon-key-out.jpg` |
| Two more loose ribbons there are labelled 1005 STOP IN and 1007 STOP OUT | Read by the owner, 2026-12-30. |
| A loose 1008 LCD cable is there too. No 1006 was found | Read by the owner, 2026-12-31 |
| 1008 LCD probably feeds the small display board 903-1236 | **Unproven.** From the name; that board's chip is an LED driver, and the cable was not followed |
| STOP IN and STOP OUT probably lead to the 904-5870D boards (P731, P732) and the drawknob chain, so a Teensy could set and read the knobs there | **Likely, unproven.** From the names, and SD-OUT at P732; ribbons not followed end to end. The rocker tabs may be on the same chain |
| So the keyboards' own boards probably talked to the computer over this KEY-IN and KEY-OUT pair, and a Teensy could connect there without touching the key contacts (route A below) | **Likely, unproven.** Not followed to the keyboards; needs a supply, level converters and the signals decoded |
| Those ribbon ends are where the computer plugged in, so probably where a Teensy would connect. Bare metal posts, probably its mounts, stand on the same bar | **Likely, unproven.** `photos/ribbon-ends-behind-bar.jpg` |
| A round light-coloured cable with a moulded strain relief also ends there; its plug and purpose are not visible | Same photo |
| The board with the blue capacitor and heat sinks looks like the power supply; cables with orange plugs run from it, at least one of them loose | **Likely, unproven.** `photos/ribbon-bundle.jpg` |
| Knob boards are chained by plug-in connectors: a red one (yellow and black wires) and a white one (about 10 positions, thinner coloured wires) | Same photos |
| Red connector = coil power, white = logic power and control | **Unproven.** Guess from the wire sizes |
| Each key carries a metal plate, adjustable by a slotted screw, that reaches the edge of a long green strip. Behind the plates are dark rounded parts, and the strip shows one solder joint per key along its edge | `photos/tab-board-chip-side.jpg`, `photos/display-board.jpg` |
| So there is probably one sensor per key on the strip. Contact, magnetic or something else is not known | **Unproven** |
| Knob interface board: Allen 904-5870D, schematic or second number 081-8236, serial 7326, dated 1992. Between a grey ribbon and the knobs' white connector chain. Which board serves the knobs and which the tabs is not traced | `photos/knob-interface-904-5870D.jpg`, `photos/knob-interface-chips.jpg` |
| There are two of these 904-5870D boards. The second has serial 7267 and is marked SD-1. It has two ribbon sockets, P731 and P732; the ribbon in P732 is labelled SD-OUT P-732 | `photos/second-interface-board.jpg` |
| So P731 is probably the input, and the two boards are probably linked in a chain, computer to one board to the next | **Likely, unproven.** P731's ribbon label is not readable and neither ribbon has been followed to its end |
| Both chips on it (Z001, Z002) read as CD40106BEX, made by Harris, date codes 9314 and 9311: six inverting signal cleaners (Schmitt triggers) each. The part runs on 3 to 18 V, so it does not prove 5 V | `photos/knob-interface-chips.jpg`; a little blurred, last letters less certain |
| So that board only cleans up signals. Whatever picks out a knob is on the knob boards or came from the computer | **Likely, unproven** |
| The knobs' yellow and black pair comes from the perforated metal box side, through a small splice block, to the red connectors; it does not go through the interface board | `photos/drawknob-interface-board.jpg` |
| The perforated box is the power supply | **Unproven.** Label not seen |
| "Supposedly 5 V" | **Unproven.** Not known if it means the coils or only the electronics |
| Each manual has its own full-length circuit board (stickers 10415 and 10416) with several large many-legged chips. Ribbons link the two boards; one socket is marked P726 OUT, and one ribbon label seems to say SCAN IN | `photos/keyboard-scan-boards.jpg` |
| So the keys are scanned by Allen's own electronics, not brought out as a plain switch matrix like the LD-34 | **Likely, unproven.** From the chips and the few ribbon wires |
| Power box: assembly 903-4042, schematic 081-9085, input 117 V AC 400 W, screw terminals GND and two marked 12 V (signs not readable), several mains outlets, one marked UNSWITCHED | `photos/power-and-expression.jpg` |
| Each expression pedal turns a shaft through a slotted arm; looks like a potentiometer or similar, not confirmed | Same photo |

The factory MIDI went with the computer, so every key, pedal, piston and knob has to be read directly.

## Safety

- The silver Corcom box near the loose plugs is a mains filter with bare metal terminals. Never touch it with the console plugged in.
- Keep the console unplugged **from the wall**. The console's own switch is not enough: one outlet inside is marked 117 V AC UNSWITCHED, so it is live whenever the console is plugged in. Unplugged, keep fingers and tools out of the amplifiers and power supplies: they can hold a charge.
- Don't cut any cable or connector.
- Teensy 4.1 pins take 3.3 V at most. Never connect one to the Allen supply or to a 5 V signal.
- Never drive a coil from a Teensy pin, or leave a coil switched on.

## Pick up here

1. Photo: how one key is sensed, looking between the keys' metal plates and the green strip, console unplugged from the wall.
2. Measure the space above the upper keyboard: height, depth and width.
3. With a meter, unplugged: does one key's sensor open and close like a switch?

## Order of work

1. **The two keyboards.** Choose by how the keys are sensed:
   - **Sensors act like switches:** wire them to our own boards (diode matrix or 74HC165 input chips) run at 3.3 V from the Teensy, and drop Allen's scan chips. Preferred: every part is known.
   - **Sensors are something else:** either learn what Allen's boards do on KEY-IN and KEY-OUT, or fit our own sensor to each key.
   - Allen's boards are not the first choice: large chips, no documents, and no computer left to show the signals.
   Prove the map with every key.
2. **Third keyboard on top.** Easiest: a 61-key keyboard that already has USB MIDI, as a separate MIDI input. Or a bare keyboard with a known contact matrix, read by the same Teensy. Don't buy before measuring. The rocker tabs and display sit where it would go.
3. **Pedals, pistons, toe studs, expression.**
4. **Drawknobs,** later: read them first, then movement. Measure one knob first, move them in small groups, and add a hardware cut-off so a frozen Teensy can't leave a coil on.

## Open questions

- Were any cables cut? None seen so far: the loose ends visible have their connectors.
- Which wire feeds a drawknob chip? (Waiting for a meter. Unplugged from the wall, meter on beep: chip leg 14 to each wire of that knob's white plug. `photos/test-1-supply-leg.jpg` shows leg 14 on a tab board, same chip type.)
- What does each of the six shared wires do, and is violet's input 7 or 8? (Waiting for a meter: the lines near the white plug are hidden in the photo.)
- Do the drawknob coils still work? (Needs a meter.)
- Where did the far end of the interface board's ribbon plug in, and is that connector free? It may be the place to connect a Teensy, through level converters.
- How do the pedals, pistons and expression pedals connect? No loose cable is labelled for them. The coloured-wire plugs on the bar may be theirs; not traced. (Next photo: where the pedalboard's wires or contacts meet the console.)
- Are IN and OUT named from the computer's side or the keyboards' side?
- What supplied the scan boards, and at what voltage?
- What coil voltage and current?
- How does the control bus pick one knob out of the chain?
- Do the tabs share a data chain with the drawknobs? Only matters because unplugging them could then break the chain.
- How does a knob report its position?
- How many toe studs are there? (The pedalboard is there: owner, 2026-12-31.)
- Where did the 5 V figure come from?
