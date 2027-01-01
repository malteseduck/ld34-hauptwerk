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

1. Photo: how one key is sensed, looking between the keys' metal plates and the green strip, console unplugged from the wall. Per an Allen technician on the forum (see "From another MDS-36 owner's thread"), MDS keys are either magnetic reed switches to ground (a magnet on each key end) or OptoKey (a blade on each key passing through a slotted light sensor). Look for which.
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

## Driving the drawknob chain: approach and kit

Added 2027-01-01. Moving the knobs means driving Allen's chain ourselves, since the computer that did it is gone. Nothing below is proven on this console.

**Why it should be workable:** every chip identified on the knob side is a standard CMOS part (CD4013, CD40106, MM5486), with a public datasheet. Chains of such chips carry no packets or checksums: usually a clock, a data line (probably violet), a latch or load line, and maybe an enable. What we have to find is which wire is which, how many bits make one pass, the bit order, and the voltage. These chips hold their state with the clock stopped, so the chain can be stepped one pulse at a time and checked with a meter or an LED.

**Where it could get hard:**
- Coils: a wrong or stuck bit can leave a coil on and overheat it. Bench-test one knob board on a current-limited supply first, and keep the hardware cut-off from step 4 above.
- Voltage: the power box has 12 V terminals and these chips run up to 18 V, so the logic may be 12 V, not 5 V. Measure before choosing level converters; parts rated only to 5.5 V won't do.
- The keyboard scan boards (10415, 10416): if their large chips are Allen custom parts, skip decoding them and read the keys directly.

**Order:**
1. Ask Allen for the schematics printed on the boards (081-8236 knob interface, 081-9085 power box) and a service manual. See "Sources" below.
2. Measure the logic voltage on the knob chain.
3. Meter one knob board's six shared wires and violet (positions 7 and 8) to the CD4013 legs, using its datasheet.
4. On the bench, power one knob board from a current-limited supply and step it by hand.
5. Then a few knobs in the chain, then the whole chain, then the tabs if they share it.

**Kit:**
- Digital meter (continuity and DC volts).
- Current-limited bench supply, 0–15 V or more.
- 8-channel USB logic analyzer with PulseView (free, from the sigrok project): captures several lines at once and decodes clocked serial.
- Level converters rated for the measured voltage (for 12 V: transistor or open-drain stages, or CD4504 / CD40109 translators).
- A Teensy "chain poker" sketch, not yet written: serial commands to shift N bits, pulse the latch, step once and read back. It belongs in `../toolkit/`.
- Off-the-shelf fallback: Classic Organ Works' MDKC-1 drawknob controller with OUTN-1 driver boards, made for dual-magnet drawknobs and Hauptwerk (its literature is from 2010; check current support before buying).

**Sources (searched 2027-01-01):**
- Organ Forum threads, not readable from here (the site refuses automated reading); open them in a browser: [Need help with my new (old) Allen MDS-36](https://organforum.com/forums/forum/organ-building-repair-restoration/electronic-organs/31857-need-help-with-my-new-old-allen-mds-36), [Adding Hauptwerk to an Allen MDS instrument](https://organforum.com/forums/forum/electronic-organs-midi/classic-church-electronic-organs/16344-adding-hauptwerk-to-an-allen-mds-instrument), [Allen Organ ADC MIDI conversion](https://organforum.com/forums/forum/electronic-organs-midi/classic-church-electronic-organs/45643-allen-organ-adc-midi-conversion). Search snippets of the last say an older Allen (ADC) bus was two streams clocked together, 512 bits every ~6.4 ms, sampled on the falling clock edge: a different model, a hint only.
- [A Large Undertaking](https://forum.hauptwerk.com/viewtopic.php?t=20374) (Hauptwerk forum): a 300-drawknob Allen console converted with its knobs working.
- [MDKC-1 manual](https://midiworks.ca/files/MDKC-1%20Manual%201_2.pdf): see "From the MDKC-1 manual" below.
- Allen: service documents go to its own technicians ([customer support](https://www.allenorgan.com/customer-support.html): support@allen-organ.com, 610-966-2202, Macungie PA; read 2027-01-01). Ask with the console's model and serial number and the board and schematic numbers above. A forum report says Allen's US service department once sent a hobbyist a complete schematic. Used service manuals for some models turn up on eBay.

### From the MDKC-1 manual

[MDKC-1 manual](https://midiworks.ca/files/MDKC-1%20Manual%201_2.pdf), version 1.2, firmware 1.4, 2010 (Classic Organ Works). Read 2027-01-01. It describes the maker's own board, not the MDS-36.

- **Not a drop-in for our chain.** Each stop goes to its own 4-pin plug: 1 switch, 2 common +12 V, 3 off coil, 4 on coil. The MDKC-1 reads the switches and drives the coils itself. Our knobs each carry an Allen CD4013 board in a serial chain, so using an MDKC-1 means bypassing those boards and wiring each knob's switch and two coils to it. That only works if our knobs are dual-coil with a separate switch: **not checked.** Its "Kimber-Allen" wiring row is a different drawknob maker, not Allen Organ.
- **Pulse, never hold:** each coil gets a pulse, typically 250 ms. A knob whose switch already shows the wanted position is not pulsed.
- **Calibrate per stop:** pulse all on, wait 5 s, pulse all off. A stop that doesn't follow gets a longer or repeated pulse, saved per stop; one that never responds is skipped. A good model for our own test mode.
- **Power:** about 0.5 A peak per stop at 12 V, so roughly 22 A if all 45 knobs move at once (General Cancel). It splits the feed into two terminals, each fused 6 A continuous (12 A peak) and wired straight to the supply. An unregulated supply needs a large reservoir capacitor. Fits the forum claim of a separate magnet ("capture") supply in the MDS.
- **Drive:** coil common to +12 V, each coil switched to ground (its OUTN-1 "negative driver" boards).
- **Reversed-plug check:** a reversed stop plug makes the switch read on, through both coils in series. Test: power up with every knob off and plug them in; any knob that moves is miswired.
- **MIDI:** one channel, the same control-change codes for switch in and coil out. Hauptwerk sends stop changes back, so a stop changed on screen moves the knob. The example values in the extracted text are garbled; don't copy them.
- 48 stops per board, up to 3 boards. Written for Hauptwerk 3 and 4; check current support before buying.

### From another MDS-36 owner's thread

[Need help with my new (old) Allen MDS-36](https://organforum.com/forums/forum/organ-building-repair-restoration/electronic-organs/31857-need-help-with-my-new-old-allen-mds-36), May 2014, text pasted by the owner 2027-01-01. Another console, whose computer was still there; the main replier says he has serviced organs since 1969. Claims from that thread, not checked on ours:
- MDS keyboards came with one of two systems: magnetic reed switches to ground, with a magnet at the end of each key ("easy to midify"), or OptoKey, a photo-interrupter at each key with a knife-edge blade moving through its slot.
- The big black power supply on the console floor is only for the drawknob magnets (the "capture" supply). Ours may be the perforated box that feeds the knobs' red connectors: unproven.
- AC box 903-4042 (the number on ours) holds a delayed-12 V circuit that switches the "switched" outlets, to turn the amplifiers on after the computer is stable. So its 12 V terminals are probably that delay signal, not logic power. It is the first thing to fail after a surge.
- The computer cage's boards carry +15 V, −15 V and +5 V, marked at their power connectors. The main board is MN-2; it also held the MIDI port.
- The console controller (drawer on the left under the drawknobs) has a self test that exercises the drawknobs; its "console controller / MIDI owner's manual" has test procedures, resets and MIDI details. Worth finding a copy.
- Another member's advice: strip the Allen electronics but keep the manuals and their wiring, pedalboard wiring, piston connections, drawknob power supply, and all drawknobs and wiring.
- The photos are gone: the one full-length image link returns 404 (checked 2027-01-01), and the rest were shortened in the paste. The linked YouTube video could not be checked from here.

### From an MDS-40S owner's thread

[Adding Hauptwerk to an Allen MDS instrument](https://organforum.com/forums/forum/electronic-organs-midi/classic-church-electronic-organs/16344-adding-hauptwerk-to-an-allen-mds-instrument), 2011, page 1 of 8, text pasted by the owner 2027-01-01. On a complete MDS-40S, with its computer, the factory MIDI drove Hauptwerk fully: keys, every general and divisional piston, toe studs, couplers, stop tabs, tremulants, expression and crescendo (22 steps). Nothing in it about the internal wiring. What it means for us: a working MDS computer (the cage with its main board) would give this console factory MIDI, probably including moving drawknobs. **Decided by the owner 2027-01-01:** decode the chain ourselves rather than look for used MDS cage boards first.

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
