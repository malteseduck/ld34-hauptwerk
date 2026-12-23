# LD-34 Hauptwerk MIDI conversion

DIY Teensy 4.1 USB-MIDI encoder for an LD-34 organ console (three Fatar manuals, pedalboard, pistons/stops, three expression shoes), replacing the Hauptwerk Hardware Tutti.

## Files

- `plan.md` — goal, hardware facts, architecture, final Teensy pin map, next steps, open questions. Start here.
- `parts.md` — parts to order now (discovery) and after discovery (full build, matches the build guide).
- `wiring.md` — discovery wiring: plug A → Teensy 0–12, 24–26 (one long edge); plug B → 23–14, 41–36 (other edge). Pin 13 (LED) and power pads skipped. Must match `PINS[]` in the sketch.
- `bench/` — bench-test sketches on the final pin map: `probe` (pedal/piston harness pairs + diode direction, usb=serial), `matrix_test` (reversed-diode key scan, MIDI ch 1–4), `shiftreg_test` (74HC165 chain, MIDI ch 5), `expression_test` (pots, CC 1–3 ch 6); the last three need `usb=serialmidi`. `bench/bench-tests.html` is the source of the Bench tests artifact: https://claude.ai/artifact/P7YK1v5Z973xPX1JoiBaHQ
- `fatar_discovery/fatar_discovery.ino` — the discovery sketch used for the 2026-12-06 run: maps one manual's two plugs over USB serial (115200; r = report, b = baseline, c = clear log, m = raw matrix, h = help). Pins follow `wiring.md` (J1 = plug A, J2 = plug B). Handles repeated/out-of-order presses and reports per-key drive/sense wires.
- `discovery/discovery.ino` — older discovery sketch (same wiring), superseded by `fatar_discovery`.
- `discovery/ld34_manual_map.md`, `discovery/ld34_manual_report.txt` — the discovered key map (Teensy pin per group/position, tester wiring) and the raw 61-key report.
- `ld34_manual_midi/` — USB MIDI test firmware for ONE manual on the discovery tester wiring (`usb=serialmidi`; device name "LD-34 Manual" via `name.c`). Ch 1, key 1 = note 36, note on at MK, off when BR opens, velocity from BR→MK time; serial `d` toggles note printing. For trying the manual in GrandOrgue/Hauptwerk before the boards are built.
- `build-guide.html` — build guide (hole-by-hole layout of boards A/B/C, wire lists, checks; paste discovery output into it to redraw board B). The only build reference (the old schematic artifact was deleted 2026-12-09). Edit this local file; it is published at https://claude.ai/artifact/FnnrgRFZz116PMvS9NxHrP (publish only when asked).
- `stage1-guide.html` — soldered stage 1 (Great, Swell, pedalboard) on boards A and B, a strict subset of `build-guide.html`: same holes, so later stages (Man III, expression, board C) only add parts. Generated: edit `stage1/body.html` (text) or `stage1/stage1.js` (stage-1 filter), then run `python stage1/build.py`, which splices in the build guide's CSS and drawing code. Rerun it after any build-guide layout change. Runs `breadboard_midi` unchanged. Local only.
- `rodgers-770/` — side project, not the LD-34: build guide for a Rodgers 770 (keyboards read through their own CD4021 boards), with `rodgers_tester` and `rodgers_midi` sketches. Edit the sketches or photos, then run `python rodgers-770/embed.py` to copy them into `build-guide.html` (a single self-contained file to share). Published at https://claude.ai/artifact/TDvqGbAhFrRBrjN7mQ8Tjh (declares the downloads capability for the sketch zip). Keep it free of names and personal details.
- `breadboard-guide.html` — temporary no-solder hookup of Great (Man I), Swell (Man II) and the pedalboard on one 830-hole breadboard, on the final pin map, running `bench/matrix_test`. Teensy in rows 1–24 (columns c/g, USB off row 1), 2104 sockets at rows 26/36/46/56; every jumper goes into a breadboard hole, none onto the Teensy, so it lifts out. Strobes daisy-chain Teensy → socket i/j holes → pedal rows. Published at https://claude.ai/artifact/FENQobnQvbwRAR9dryABcD (republish after edits so the iPad copy stays current).
- `bench/pedal_order/` — pedal order finder (usb=serial): press the 32 pedals low C to top G, prints `PED_KEY[4][8]` (pedal 0–31 per column/row).
- `breadboard_midi/` — MIDI firmware for the breadboard hookup (usb=serialmidi, USB name "LD-34 Console" via `name.c`): matrix_test's scan + `PED_KEY` table from `pedal_order`. Great ch 1, Swell ch 2, Pedal ch 4. Pedal order found 2026-12-10: pedal = column×8 + (7 − T), i.e. C1 (pin 36) = C2–G2 … C4 (pin 41) = C4–G4. Flashed and running on the breadboard 2026-12-10. Serial `b` = short test (keys and pedals up): pins 0–41 except 13 against each other, GND and 3V3.
- `bench/usb_watch.py` — plays a soft two-note chime when a Teensy connects over USB, a beep when it drops, a buzz when Windows sees it but cannot identify it (loose plug / bad cable). `uv run bench/usb_watch.py`; standard library only, Windows and macOS (macOS untested).
- `bench/shiftreg-explained.html` — illustrated explainer of the 74HC165 piston/stop chain (local only).

## Key facts and decisions

- Fatar ribbon ends are **TE Micro-MaTch 16-pin male-on-wire plugs** (red, zigzag 1.27 mm contacts), confirmed by the user from the actual cable on 2026-11-12. Earlier notes saying "2.54 mm IDC, not Micro-MaTch" were wrong. Adafruit 2104 / 2.54 mm headers do not mate with them directly. Decision: the user makes **new cables** per keyboard plug: TE Micro-MaTch male-on-wire 8-215083-6 crimped onto the cut end of half a pre-made 2×8 2.54 mm IDC cable (one cable cut in half = two keyboard cables). Wire n = pin n on both, so maps are unchanged. Original cables stay untouched as spares.
- Breadboard hookup uses Adafruit 2104 IDC breakouts (fed by the new cables) and Adafruit 1957 male-male jumpers.
- Teensy 4.1 is 3.3 V only; never connect 5 V to any pin. All 74HC165s, pull-ups and pots run from the Teensy's 3V3.
- Never cut the organ's own harness plugs (pedal 1051, female 10-pin piston connectors, expression leads): the user wants to unplug them and use them elsewhere. Boards must accept each harness by plugging in (decided 2026-12-15). Piston rails are MTA-100 (2.54 mm) female plugs → male headers on board C. Pedalboard and toe studs end at the pedal end: a passive pedal-end breakout (headers → screw terminals) feeds long cables to board A (12 pedal cores) and board C (14 toe-stud cores, U5–U6); chosen 2026-12-23 over extending the 74HC165 chain. Board A keeps its pedal and expression screw terminals.
- Only the BR contact set is wired (no velocity). Strobe bus T0–T7 is shared by all manuals.
- One MIDI channel per division: Man I–III = 1–3, Pedal = 4, pistons/stops = 5, expression CC 1–3 on 6. Manual note = 36 + group×8 + strobe index.

## Status / open questions

- Discovery done 2026-12-06 (all 61 keys; map is in the build guide artifact). Both plugs share one layout: even pins 2–16 = T7..T0, BR at 13/9/5/1, MK at 15/11/7/3; J1 bass = groups 0–3, J2 treble = groups 4–7.
- Diodes have their **anodes on the T lines**, so the firmware drives BR lines LOW one at a time and reads T0–T7 (pins 0–7) with pull-ups. Board wiring unchanged.
- Pin 1 confirmed 2026-12-09: both new cables and both 2104 breakouts have pin 1 at row 1 side e, pin 2 across the gap on side f. The odd/even swap seen on plug B during discovery came from crossed tester jumpers (wire 1 on Teensy pin 22, wire 2 on 23, …), not the keyboard; both Fatar plugs have the same layout. Teensy pin numbers in the map were always correct.
- Pedalboard probed 2026-12-09: 8×4 diode matrix with anodes on the 8 row wires (probe W1–W8), cathodes on 4 column wires (W16–W19) — wire as drawn on the shared T bus. Harness is the white connector "1051": left 8 wires (positions 1–8) = rows, positions 9–15 empty, right 4 wires (16–19, three white + brown) = columns. Top-manual pistons probed: plain switches, 15 pistons + 1 common (W10), no diodes, on two 10-pin connectors (connector 1 pins 1–10 = W1–W10, common = pin 10; connector 2 pins 1–6 = W11–W16, 7–10 empty) → 74HC165 chain.
- Lower manual has 16 pistons, 13 toe studs (from photo: Gen 6–10, SW to GT, GT to PD, SW to PD, Piano Damper, Ped 1–4; not probed). Stop tabs are not wired (user decision). Pistons + toe studs = 44 inputs → 6× 74HC165 (48, 4 spare).
- Unverified: lower-manual piston and toe-stud wiring, exact toe-stud count.
- The 74HC165 chain is 6 chips (U1–U6, 48 inputs, 4 spare); board C has them at rows 3, 12, 21, 30, 39, 48.

## Tooling

- Git repo: https://github.com/malteseduck/ld34-hauptwerk (private, branch `main`). Worked on from this Windows PC and the user's MacBook: pull before editing, push after.

- arduino-cli 1.6.0 is installed at `C:\Program Files\Arduino CLI\arduino-cli.exe` (installed by winget; not on PATH in already-open shells) with the PJRC Teensy core `teensy:avr` 1.62.0.
- Compile: `arduino-cli compile --fqbn teensy:avr:teensy41:usb=serial discovery`
- Upload: `arduino-cli upload --fqbn teensy:avr:teensy41:usb=serial -p <port> discovery` (find the port with `arduino-cli board list`; first upload may need the Teensy's program button).
- Serial monitor: `arduino-cli monitor -p <port>`.
- On the MacBook (Intel): `arduino-cli upload` fails ("signal: hangup") and the Teensy Loader app crashes (SIGSEGV). Flash with `teensy_loader_cli` (Homebrew, installed 2026-12-10): `arduino-cli compile ... --output-dir /tmp/x <sketch>` then `teensy_loader_cli --mcu=TEENSY41 -w -v /tmp/x/<sketch>.ino.hex`, pressing the Teensy button if it waits. Never compile with `--build-path` inside the sketch folder: it left 0-byte hex files. `arduino-cli board list` mislabels the Teensy 4.1 as "Teensy 3.2"; `teensy_ports -L` (in the Teensy tools folder) names it correctly. Close the Arduino IDE's Serial Monitor before reading the port from here.
