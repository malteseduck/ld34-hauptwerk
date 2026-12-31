# Organ console MIDI conversions

Teensy 4.1 USB-MIDI encoders for organ consoles, one folder per organ. The repo is still called `ld34-hauptwerk` after the first one.

## Folders

- `ld-34/` — LD-34 console (three Fatar manuals, pedalboard, pistons), the main project. **Read `ld-34/CLAUDE.md` before any LD-34 work.** Moved here from the repo root 2026-12-30; older notes and guides may show paths without `ld-34/`.
- `allen-mds-36/` — Allen MDS-36, a console with its computer removed. Start with `allen-mds-36/plan.md`. Nothing mapped or measured yet. Goal includes moving drawknobs.
- `rodgers-770/` — side project, not the LD-34: build guide for a Rodgers 770 (keyboards read through their own CD4021 boards), with `rodgers_tester` and `rodgers_midi` sketches. Edit the sketches or photos, then run `python rodgers-770/embed.py` to copy them into `build-guide.html` (a single self-contained file to share). Published at https://claude.ai/artifact/TDvqGbAhFrRBrjN7mQ8Tjh (declares the downloads capability for the sketch zip). Keep it free of names and personal details.
- `toolkit/usb_watch.py` — plays a soft two-note chime when a Teensy connects over USB, a beep when it drops, a buzz when Windows sees it but cannot identify it (loose plug / bad cable). `uv run toolkit/usb_watch.py`; standard library only, Windows and macOS (macOS untested).
- `toolkit/` — proposal for a reusable, agent-optional organ conversion workbench: `plan.md` (start here), `diagnose.py` (names wiring faults from a key-walk log; `--self-test`), `logs/` (real pedal logs it is checked against), `digest.py` (condenses local Claude Code transcripts into git-ignored `toolkit/digest/`), `prototypes/` (screen sources; viewable at https://claude.ai/artifact/QQm2yeuCBgQYmLB2TRbKfE).
- `toolkit/lessons.md` — **read before soldering or planning another conversion**: the gates to pass (map, breadboard, one socket, shorts, USB), bench kit, and what to do when nothing plays.

## Rules for every organ

- Never change a pin map by reasoning: when readings disagree, get a test that settles it and write the proof beside the change. No soldering from a map until every key of a plug has played through it (see `toolkit/lessons.md`).
- Teensy 4.1 is 3.3 V only; never connect 5 V to any pin.
- Facts belong to one organ: never carry a pin map, connector or voltage from one folder to another.

## Tooling

- Git repo: https://github.com/malteseduck/ld34-hauptwerk (public, branch `main`: commit no personal details or transcripts). Worked on from this Windows PC and the user's MacBook: pull before editing, push after.

- On this Windows PC use the arduino-cli 1.4.1 inside the Arduino IDE, `%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe` (not on PATH; compiled `breadboard_midi` 2026-12-30). The earlier `C:\Program Files\Arduino CLI` copy was gone on 2026-12-30. It works with the PJRC Teensy core `teensy:avr` 1.62.0.
- Compile: `arduino-cli compile --fqbn teensy:avr:teensy41:usb=serial ld-34/discovery`
- Upload: `arduino-cli upload --fqbn teensy:avr:teensy41:usb=serial -p <port> ld-34/discovery` (find the port with `arduino-cli board list`; first upload may need the Teensy's program button).
- Serial monitor: `arduino-cli monitor -p <port>`.
- On the MacBook (Intel): `arduino-cli upload` fails ("signal: hangup") and the Teensy Loader app crashes (SIGSEGV). Flash with `teensy_loader_cli` (Homebrew, installed 2026-12-10): `arduino-cli compile ... --output-dir /tmp/x <sketch>` then `teensy_loader_cli --mcu=TEENSY41 -w -v /tmp/x/<sketch>.ino.hex`, pressing the Teensy button if it waits. Never compile with `--build-path` inside the sketch folder: it left 0-byte hex files. `arduino-cli board list` mislabels the Teensy 4.1 as "Teensy 3.2"; `teensy_ports -L` (in the Teensy tools folder) names it correctly. Close the Arduino IDE's Serial Monitor before reading the port from here.
