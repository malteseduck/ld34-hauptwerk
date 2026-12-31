# Organ conversion workbench: analysis and plan

Written 2026-12-24. Status: **proposal**. Built so far: `diagnose.py`, its two test logs, `digest.py` (condenses transcripts), and screen prototypes (sources in `prototypes/`, viewable at https://claude.ai/artifact/QQm2yeuCBgQYmLB2TRbKfE). Everything else below is a design.

**Start the next conversion from [`lessons.md`](lessons.md):** the gates to pass before soldering.

**Goal:** convert any organ to MIDI with scripts and one local app, with no agent needed. An agent is an optional helper in a side drawer.

**Read for this:** condensed versions of the 8 organ transcripts on the MacBook (10 Nov to 24 Dec), the 8 on the Windows PC (10 Nov to 24 Dec; added 24 Dec), and this repo. "At least" counts come from the condensed transcripts, which cut long lines, so they are lower bounds. Counts say which computer they come from; with no label they are the Mac's.

**The two computers did different jobs.** Every hardware test (discovery, pedal order, MIDI, short test, the 14 December pedal runs) ran on the Mac. The PC sessions were design and guides: build guide, stage 1 guide, bench tests page, 74HC165 explainer, Rodgers 770 guide, harness tables. On the PC: at least 6 sketch compiles (the discovery sketch twice, the four bench sketches), 1 upload (discovery, 12 Nov, keyboard not connected), 1 upload that never ran (5 Dec, no Teensy on USB).

## 1. What we kept doing

| Task | What happened | Should become |
|---|---|---|
| Find the Teensy and check it runs the right sketch | Asked for almost every time. `arduino-cli` calls the 4.1 a "Teensy 3.2". Not on USB at first in at least 3 sessions | Script: `doctor` |
| Compile and upload | 13 compile, 12 upload and 12 `teensy_loader_cli` command lines. Failures: tool too old, folder with spaces, loader app crash, 0-byte file, missed button press | Script: `flash` |
| Read serial output | A new throwaway logger each time. Another program held the port at least 5 times, usually the Arduino Serial Monitor | One program owns the port and saves every run |
| "Press them all, tell me when done, I'll read the log" | The main loop, for keys, pedals and pistons. You waited for an answer after every pass | UI: live key walk |
| Work out which wire is bad | Done by reasoning over the log each time | Script: fault rules (`diagnose.py`) |
| Find an unknown harness's wiring | `fatar_discovery`, `probe`, Rodgers survey | Guided process plus one bench firmware |
| Put keys in order | `pedal_order`, Rodgers key walk, 61-key report | Guided process; saved to the profile |
| Copy maps into sketches, guides and notes | By hand. One count change touched up to 6 files, and published guides fell behind. PC: discovery results copied into project notes by hand; harness tables written twice, into the build guide and the stage 1 text, over about 4 rounds | Generated from one profile |
| Draw boards and wire lists | Layout data lives inside each HTML guide. One drawing was mirrored. PC: build guide hand-patched and republished at least 9 times in November and early December; stage 1 guide regenerated about 8 times in one evening; its assembler broke on a one-line edit (fixed line numbers) | Generated from the profile; one drawing library |
| Keep guide sources safe | PC: the build guide's source lived in a scratchpad and was gone by 20 November; rebuilt from the published copy. A second session's newer version had to be merged by hand once | Sources in the repo only (done since 8 December); the app publishes from them |
| Check a layout before soldering | PC: the "check" was a computed hole-by-hole pass in the browser (60 then 48 wires OK). It did not check room for the cable plugs | Layout rules in the drawing library: clearance per connector, from the profile |
| Follow wire lists at the bench | iPad beside the console, no saved link between list and test | UI: one wire at a time |
| Name the MIDI device, check the channel | Two devices both called "Teensy MIDI" hid the pedals from GrandOrgue | Script check after `flash` |

On 10 December one evening needed four uploads (order finder, MIDI, probe, MIDI again) because each job is its own sketch. One bench firmware would need none of those swaps.

## 2. Faults seen, and what a rule can say

| Seen in the data | Real cause | Rule | Certainty |
|---|---|---|---|
| Each pedal gives two notes, released in the same 2 ms | Pins 39 and 40 joined | Same sense line, two drive lines, same length, on 3 or more lines | Sure |
| 8 neighbouring keys silent | Pin 41 open | A drive line with no presses | Sure only if they were pressed |
| Keys 5, 13, 21, 29 silent | Bad joint at pin 17 | A sense line with no presses | Sure only if they were pressed |
| One key silent, neighbours fine | Contact or diode | Both its lines work elsewhere | Sure only if pressed |
| Two pins conduct both ways with keys up | Touching metal plugs; later a solder short | Short test | Sure |
| Nothing at all from one division | Drive wires missing; loose sockets; insulation under a screw | Can't tell which. Show an ordered checklist | Ambiguous |
| Commands "work half the time" | Two programs reading one port | Check who has the port open first | Sure |
| Port vanishes and returns | Loose cable or hub | Log connects and drops (`usb_watch.py`) | Sure it dropped, not why |
| On USB, no answer | Frozen sketch, wrong sketch | No reply to "who are you" | Ask for a replug |
| No Teensy at all, not even the bootloader (PC, 5 December) | Never confirmed; cable or port suspected | No USB device with the Teensy's ID | Sure it's absent, not why. Checklist: data cable, other port, press the button |
| Board B sockets one row apart (PC, 11 December) | Layout left one empty row; the cable plugs need two. A soldered socket had to come off | Clearance rule at drawing time, before any wire list | Sure, if the connector size is in the profile |
| Plug type recorded wrong (PC, 11â€“12 November) | "About an inch wide" taken as 2.54 mm IDC; it is Micro-MaTch | A fact with no proof is shown as unproven and blocks a parts order | Sure that it's unproven |
| Every wire beeps, no key plays; a held key joins two T pins to one BR pin, on all four sockets (PC, 27–28 December) | The pin map had every pair swapped, and board B was soldered from it | Current runs from a BR pin to a T pin (`ld-34/bench/hold_test.py`) | Sure with firmware that prints the direction |
| 3.3V and GND beep only with the Teensy in (PC, 27 December) | Never confirmed; gone after reseating and cleaning | Six-pair check in `lessons.md` | Sure it's there, not why |
| Teensy drops off USB dozens of times (PC, 27–28 December) | Its own USB socket is loose | `usb_watch.py` | Sure it dropped, not why |

**Proof it works without an agent:** `diagnose.py` reads both real pedal logs from 14 December and names both faults, the same answer reached in the session. Its self-test covers 6 made-up cases. It has not been tried on a live port or on manuals.

Four mistakes were the agent's, and the tool must make them impossible:

1. A new baseline wiped a finished 61-key run. **Every run is saved to a file before anything can clear it.**
2. It read "no presses" as "test 2 failed" when test 2 had not been done. **The app asks "did you press these?" before blaming a wire.**
3. It handed over an empty firmware file. **`flash` refuses a file with no program in it.**
4. It assumed a rewire that had not happened. **Two identical runs say "nothing changed since last time".**

Three more from the PC sessions, all in guides rather than tests:

5. It recorded the Fatar plug as 2.54 mm IDC from a guess and changed the plan, wiring, parts and schematic to match. **Each profile fact carries its proof; a guess stays marked as one.**
6. The guides told you to cut the pedal connector off. **A connector marked `neverCut` can't appear in a step that cuts it.**
7. Replacing a parts row cleared your Ordered and Have ticks. **Ticks are stored apart from the list they tick.**

Two from the soldered build, 27–28 December:

8. Two plugs disagreed and it changed one map to match the other, with no test. The wrong one was changed, and four sockets were soldered from it. **Readings that disagree block the drawing until a test settles them.**
9. It blamed cables, plugs and soldering before its own map, though all four sockets had the same fault. **The same fault everywhere points to what they share: the map or the firmware.**

## 3. What stays a human job

Soldering, crimping, metering, reading labels, choosing board layout and connectors. For each, the app gives the instruction, takes a tick or a number, and tests the result. Where an agent would help most (reading a photo of a connector, odd faults, a new chip family), the fallback is a form to fill in, the ordered checklist, and "Save a report" to show someone.

## 4. One profile per organ

One data file is the only place a pin, count or key order is written. Firmware settings, wire lists, parts counts, tests and guide tables are made from it.

```json
{
  "organ": "LD-34", "board": "teensy41", "usbName": "LD-34 Console",
  "scanners": [
    { "id": "keys", "type": "diode-matrix", "sense": [0,1,2,3,4,5,6,7], "driveLow": true, "settleUs": 10 },
    { "id": "pistons", "type": "74HC165", "load": 13, "clock": 37, "data": 38, "chips": 6 }
  ],
  "divisions": [
    { "name": "Great", "scanner": "keys", "drive": [8,9,10,11,12,17,18,19], "keys": 61, "firstNote": 36, "channel": 1, "order": "rising" },
    { "name": "Swell", "scanner": "keys", "drive": [20,21,22,23,24,25,26,27], "keys": 61, "firstNote": 36, "channel": 2, "order": "rising" },
    { "name": "Pedal", "scanner": "keys", "drive": [36,39,40,41], "keys": 32, "firstNote": 36, "channel": 4, "order": "falling-within-group" }
  ],
  "connectors": [
    { "id": "1051", "pitchMm": 2.54, "positions": 19, "wires": { "1-8": "Pedal sense 0-7", "16-19": "Pedal drive 0-3" }, "neverCut": true }
  ],
  "evidence": [{ "fact": "Pedal order", "how": "key walk", "date": "2026-12-10" }]
}
```

The Rodgers 770 fits the same shape with a different scanner:

```json
{
  "organ": "Rodgers 770", "board": "teensy41", "usbName": "Rodgers 770",
  "scanners": [{ "id": "keys", "type": "CD4021", "clock": 2, "load": 3, "loadActiveHigh": true, "halfClockUs": 5 }],
  "divisions": [
    { "name": "Great", "scanner": "keys", "data": 4, "bits": 64 },
    { "name": "Swell", "scanner": "keys", "data": 5, "bits": 64 },
    { "name": "Pedal", "scanner": "keys", "data": 6, "bits": 32, "check": "4 chips assumed; run the survey" }
  ]
}
```

What varies: scanner type, pins, divisions, connectors, key order. What doesn't: the steps, the fault rules, upload, MIDI output, run storage.

**Firmware: one shared program, settings compiled in from the profile.**

- It includes probe, short test, key walk and MIDI, so changing jobs needs no upload.
- It answers "who are you" with its version and a fingerprint of the profile, so the app can spot the wrong or an outdated sketch.
- It prints one machine-readable line per event, plus the current readable text.
- Changing a pin means a new upload. The alternative, settings stored on the Teensy, avoids that, but on 10 November a key map lived only on the chip and had to be recovered.

## 5. The app

**Recommended: one small Node program on the computer, opened in a browser.**

| Option | For | Against |
|---|---|---|
| **Node server and page** | The shared drawer's server half is already TypeScript; one process owns the port; the iPad can open it | Needs current Node (this Mac has 14.16.1; the PC has 24.18.1). Serial needs a package, not yet tried on either machine |
| Python server and page | Matches today's scripts; Lone Wolf's older drawer ran this way | Means keeping a second copy of the drawer's server |
| Browser only | Nothing to install | Can't compile or upload; I don't expect direct serial access on the iPad |
| Desktop app | Feels native | Most to build and package, for no bench benefit |

Everything the page does is also a command (`organ doctor`, `organ flash`, `organ walk pedal`), so a broken page never stops the work. `diagnose.py` is the reference: its rules move into the app with the same logs as tests.

**The agent drawer** is `packages/agent-drawer` from the harness repo, copied in with `harness sync`.

- It gets the page name and what is in view: organ, step, division, findings, log file.
- "Ask about this" on a finding fills the message box and waits for Send.
- With no agent installed, the button is hidden and nothing else changes.
- The agent never owns the serial port, and never flashes or clears a run by itself. It can suggest; you press the button.
- To settle first: **this repo is public and the harness repo is private.** Copying the drawer here publishes that code. `harness sync` also only knows Windows folders for two other projects today.

## 6. Screens and look

| Screen | Its one job |
|---|---|
| Wiring | The next wire, large enough to read across the console |
| Probe | Which wires meet, and which way the diodes point |
| Map | Name every key, lowest first |
| Flash | One button, with checks |
| Short test | Any pin touching another |
| Key walk | Live keys, with faults named as you play |
| Play | What the computer hears: device, channel, notes |
| Profile | The organ's facts, and how each was proven |

Three ideas were drawn:

1. **Console (recommended).** Steps are drawknobs, divisions run along the bottom, the keyboard itself shows faults.
2. **Music desk.** The iPad view: wires as notes on a staff, one at a time. Use it with the console.
3. **Pipe facade.** Every wire is a pipe that turns to bright tin when proven. Best as a progress page.

Sound matters because your eyes are on the wiring: a note for each good key, a buzz for a fault, off by default. Nothing should rely on color alone.

## 7. Order of work

| Phase | What you get | Done when |
|---|---|---|
| **1. Bench commands** | `doctor`, `flash`, `watch`, `walk` for the LD-34 | Upload and a pedal walk on both computers, no agent, both 14 December faults still found from the saved logs |
| 2. Console screens | Key walk, Flash, Short test, with run history | A full pedal test done from the page alone |
| 3. Profile | LD-34 file; pin tables, wire lists and key order made from it | Generated pins and `PED_KEY` match today's sketch exactly |
| 4. One bench firmware | Probe, map, short test and MIDI in one upload | Great, Swell and Pedal pass on the soldered boards |
| 5. Second organ | Rodgers profile and CD4021 scanner | The app runs both with no organ-specific code in the page |
| 6. Agent drawer | Optional helper | Everything still passes with the agent removed |

Phase 1 comes first because your next job, testing Great, Swell and pedals on the soldered boards, uses exactly those commands. Phases 1 to 3 can be tested with saved logs and a pretend Teensy.

## 8. Add the Windows PC's transcripts

Done 24 December: sections 1, 2 and 9 now include the PC's sessions. To repeat it later, on the PC, in this repo: `git pull`, then `python toolkit/digest.py --list` to see which sessions it finds, then the same without `--list`. That writes `toolkit/digest/`, which stays on that computer: git ignores it, because transcripts can hold private details and this repo is public. Then ask Claude Code there:

> Read toolkit/plan.md and every file in toolkit/digest. Update sections 1, 2 and 9 of the plan with what these sessions add, especially the Rodgers 770 and the 6 December key discovery. Say which computer each count comes from. Leave out personal details.

Commit the updated plan, not the digests.

## 9. Not verified

- The Rodgers 770 design: not built or played as of 10 December, and its two sketches have never been compiled (you asked for no compiling). Nothing later on either computer says otherwise.
- Whether pins 39, 40 and 41 have been fixed since 14 December. Neither computer's sessions record a fix.
- The four bench sketches (`probe`, `matrix_test`, `shiftreg_test`, `expression_test`) compile on the PC; none has a recorded run. The Mac ran `pedal_order` and `breadboard_midi` instead.
- Great and Swell keys on the breadboard: the pedal test is confirmed; playing every manual key there was not seen in either computer's sessions. The map in that guide was wrong (found 28 December), so they most likely never did.
- Direct serial packages for Node on either computer. The PC read serial with PowerShell's built-in serial class on 12 November; no package has been tried.
- `diagnose.py` on the PC: self-test passes and both 14 December logs give the same two faults (checked 24 December). Not tried on a live port.
