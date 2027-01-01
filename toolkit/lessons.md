# Before you solder the next one

Lessons from the LD-34 stage 1 build, 27–28 December 2026. Work through the gates in order. Each has a pass mark; don't start the next until it passes.

## What went wrong

Both Fatar plugs were probed. **They disagreed** about which side the T lines were on. The notes "corrected" one plug to match the other, without a test, and picked the wrong one. The guides were drawn from that map. Four sockets were soldered exactly as drawn. No key played.

Every wire beeped correctly, because **a beep test only proves the wires match the drawing. It can't tell you the drawing is wrong.** Only a key press through the real cable and the real pin map can.

It got as far as solder because nobody had recorded a manual key playing on the breadboard. Only the pedals had been proven there.

## The rules

1. **Play before you solder.** Every key of one plug, through the final cable, on the final pins, with the final firmware, and the log saved.
2. **When two readings disagree, stop and measure.** Never fix a map by reasoning.
3. **Solder one socket, play it, then do the next.** A wrong map then costs one socket, not four.
4. **Write down how each fact was proven.** "Assumed" is allowed, but it blocks soldering.

## Gates

### 1. The map
- [ ] Probe **both** plugs of a keyboard. The layouts must agree, pin for pin.
- [ ] Beep every tester jumper from plug pin to Teensy pin before trusting the labels.
- [ ] Check the map with the meter alone, no Teensy: meter in diode mode, lowest key held, red probe on that key's T pin, black on its BR pin. Expect roughly 0.4–0.8 with the key down and OL with it up. For the LD-34 bass plug that is red on 15, black on 14. *(Not tried yet; expected from the map.)*
- [ ] Keep the raw report. If a label is changed later, write the test that proved it beside the change.

**Pass:** two plugs agree, and the meter agrees with them.

### 2. The breadboard
- [ ] Same sockets, cables, pins and firmware as the final build.
- [ ] `uv run ld-34/bench/hold_test.py`, hold the lowest key, then the next one up. Both must say **right**.
- [ ] Play every key of every plug, one at a time. Save the log.

**Pass:** each key plays once, on the right note, for **every** division. Pedals passing says nothing about the manuals.

### 3. One socket
- [ ] Solder board A, then **one** socket on board B with its wires.
- [ ] Beep the wires, then the short checks below.
- [ ] Play all the keys on that plug.

**Pass:** all of them play. Only then solder the other sockets, playing each as you go.

### 4. Shorts, every time the Teensy goes back in
Without the Teensy the GND strips aren't joined to each other, and neither are the 3.3V strips, so one check isn't enough. On board A, beep each 3.3V strip against each GND strip:

| | A-1a (GND) | A-2h (GND) | A-15h (GND) |
|---|---|---|---|
| **A-3h (3.3V)** | no beep | no beep | no beep |
| **A-15a (3.3V)** | no beep | no beep | no beep |

- [ ] All six silent with the Teensy out.
- [ ] USB unplugged, Teensy in: A-3h to A-1a silent.
- [ ] Send `b` with all keys up: "no shorts found".

The guides still list only one of these pairs.

### 5. USB
- [ ] Keep `uv run toolkit/usb_watch.py` running. No drops for a full minute, with the cable touched gently, before any other test.
- [ ] Tie the USB cable to the base from the start. The Teensy's own socket worked loose on this build.
- [ ] Close GrandOrgue if the watcher is silent: it can hold the speaker.

## Have these on the bench first

| Item | Why |
|---|---|
| Multimeter with beep **and** diode mode | Beep finds breaks; diode mode finds which way a key conducts |
| 40 male-male jumpers | Test a changed connection before moving any solder |
| 2×8 double-male pin strips, normal and long-pin | Reach a cable's contacts; join two cables face to face |
| One uncut 2×8 cable, black connectors both ends | Joined face to face it swaps every pair (1↔2, 3↔4 …). Our strips were too short, so this is untested |
| Known-good USB **data** cable | The first one tried gave no device at all |
| A spare Teensy | Its USB socket is the weak part |

## Nothing plays: find it in ten minutes

1. **USB steady?** Watcher quiet for a minute.
2. **Short test** with keys up: `b`.
3. **Hold one key at a time**, lowest first: `uv run ld-34/bench/hold_test.py`.

| Hold the lowest key, then the next | Meaning | Next |
|---|---|---|
| Right, right | Wiring is good | Play every key |
| Nothing, then **swapped** | T and BR are on each other's side | Check the **map**, not the cables |
| Nothing, nothing | No path | Plugs seated? Right plug, right socket? |

4. **Beep tests pass but it still doesn't play?** Suspect the drawing. Go back to the raw probe report.
5. **Prove the fix with two jumpers** on one key before unsoldering anything.

## Two faults that look alike

- **Same fault on every socket:** it's in something they share, so the map or the firmware. Not four bad cables.
- **Fault on one socket:** it's local, so a joint, a wire or a cable.

This build showed the same swap on all four sockets from the start. Cables, plugs and soldering were still suspected first, and that cost most of the time.

## For whoever is helping (person or agent)

- Give one test at a time: which part, which end, which hole for each probe, what should happen, what each result means.
- If the builder says "that worked before", treat it as evidence.
- Prefer pressing a key to taking things apart.
- Don't name a culprit until a test has separated it from the others.
- Say when the fault may be in your own drawing.
