# Setting up the console in Hauptwerk (plan part 10)

Written 2026-12-28. **Not run on a real Hauptwerk.** Menu names come from older guides (see Sources); in the current version they may sit somewhere else. hauptwerk.com refused automated reading, so the official guide was not checked: keep it open beside this.

## Before the computer

- [ ] Decide the edition. Open: the console is being used with GrandOrgue for now (2026-12-30). The free edition was removed in version 5; the current ones are Lite (subscription) and Advanced. Version 9 is current and version 10 is announced for early 2027.
- [ ] Check the computer's memory: Hauptwerk loads all samples into RAM. The bundled St. Anne's organ needs at least 2 GB; larger organs need much more.
- [ ] Use an audio interface with its own ASIO driver if you can (lowest delay).
- [ ] Have a mouse or touch screen: the stop tabs are not wired, so stops are drawn on screen or by pistons.

## Teensy first

- [ ] Flash `console_midi` with USB type Serial + MIDI (`usb=serialmidi`).
- [ ] Open the serial monitor. It should list `0 held.` Anything listed with nothing pressed is a wiring fault: send `b` to find shorts.
- [ ] Send `i`. All six chips (U1–U6) should show `FF`.
- [ ] Calibrate the shoes: all three at heel, send `c`, rock each fully to toe, send `c`. Until then they send nothing (kept that way, decided 2026-12-30).
- [ ] Send `v`, press one thing of each kind and check what prints. Send `v` again to stop.
- [ ] If any pedal plays the wrong note: send `p`, then press all 32 from low C to top G.
- [ ] Close the serial monitor.

## Hauptwerk, once

- [ ] Start Hauptwerk and finish the first-run wizard.
- [ ] MIDI ports: tick **LD-34 Console** as a console MIDI IN port.
- [ ] Audio outputs: pick the audio interface (ASIO) and the left and right channels.
- [ ] Set the port on each assignment to "any enabled port" if offered. Channels already keep the divisions apart, and Windows may rename ports.

## Hauptwerk, for each organ you load

Load St. Anne's first. Settings are saved per organ.

**Keyboards** (Organ settings → Keyboards, or right-click the on-screen keyboard and choose auto-detect):

| Console | Hauptwerk | MIDI channel | Lowest note |
|---|---|---|---|
| Lower manual | Great | 1 | 36 |
| Upper manual | Swell | 2 | 36 |
| Third manual (not fitted) | Choir or none | 3 | 36 |
| Pedalboard | Pedal | 4 | 36 |

- [ ] Play bottom C and top C on each and check the right division and pitch sound.

**Shoes** (right-click the on-screen shoe, choose auto-detect, move the real shoe end to end a few times, press Done):

| Console shoe | Hauptwerk | Sent as |
|---|---|---|
| Left | Great and Pedal expression | CC 1, 2 or 3 on channel 6 |
| Centre | Swell expression | CC 1, 2 or 3 on channel 6 |
| Right | Crescendo | CC 1, 2 or 3 on channel 6 |

- [ ] St. Anne's may have no crescendo or only one enclosed division; skip what it lacks.
- [ ] Heel is quiet and toe is loud. If reversed, recalibrate (`c`) starting at heel.

**Pistons and toe studs** (right-click the on-screen piston, choose auto-detect, press the real one). Each sends a note on channel 5, on while held.

The assignments below were accepted on 2026-12-30. They match the labels already on the console:

| Console | Hauptwerk function |
|---|---|
| Set | Setter |
| Cancel | General cancel |
| General 1–5 (Great rail), 6–10 (Swell rail) | Master generals 1–10 |
| Toe Gen 6–10 | The same master generals 6–10 |
| Great 1–6, Swell 1–6 | Great and Swell divisionals 1–6 |
| Ped 1–4 | Pedal divisionals 1–4 |
| SW/PD (rail and toe), GT/PD (rail and toe), SW/GT (rail and toe) | Reversible for that coupler |
| Tutti I, Tutti II | Tutti (or master generals 19 and 20, set to loud) |
| R (recall), Cres B, Piano Damper | No certain equivalent: leave unassigned |

Master generals exist for every organ. Divisionals, reversibles, tutti and crescendo depend on the organ loaded.

- [ ] Set a test registration: draw stops, press Set, press General 1, cancel, press General 1 again.

## Last checks

- [ ] Every key and pedal once, bottom to top: no silent note, no double.
- [ ] A big two-hand chord with pedals: nothing extra sounds.
- [ ] Quit Hauptwerk, unplug USB, plug in, start again: everything still responds.
- [ ] Set Hauptwerk to load the chosen organ at start (General settings → General preferences).

## If auto-detect does nothing

1. Check LD-34 Console is ticked as console MIDI IN.
2. Close the Arduino serial monitor and any other program using MIDI.
3. In the serial monitor, send `v` and confirm the control prints an event. If it does not, the fault is in the wiring, not Hauptwerk.
4. For a shoe: it must be calibrated first (`i` shows on or off).

## Sources

- [Wersi upgrade guide, chapter 6](https://www.wersiorganshowcase.com/Wersi%20Technology%20Upgrade_OAX%20-%20Chapter6.pdf): Organ settings → Keyboards, shoe auto-detect, setter and master generals, load organ at start.
- [Hauptwerk Explained, MIDIWorks](https://www.midiworks.ca/ebook/hauptwerk_explained.pdf): first-run wizard, MIDI ports, audio outputs.
- [Hauptwerk prerequisites, version 9](https://hauptwerk.com/wp-content/uploads/2024/11/HauptwerkPrerequisites.pdf): memory and audio (seen as a search extract only).
- [Wikipedia: Hauptwerk](https://en.wikipedia.org/wiki/Hauptwerk): editions and versions.
- The "any enabled port" tip and right-click auto-detect for pistons come from web search extracts of forum posts and old user guides; treat them as likely, not certain.
- The order of steps, the tables of channels and notes (from `console_midi`) and the piston assignments are mine.
