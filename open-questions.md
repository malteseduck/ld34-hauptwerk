# The plan's open questions, researched 2026-12-28

The four questions are from the project plan's "Open questions from the guide". Three are already mostly answered by this repo's own measurements, which the plan does not yet show.

| Question | Short answer | Still open |
|---|---|---|
| Is the pedalboard a diode matrix, cathodes on the rows? | A diode matrix, yes, but **anodes** on the 8 rows | Nothing |
| 10-pin piston harness pinout? | Swell rail measured | Great rail |
| How many stops and pistons? More than 32 needs a fifth 74HC165 | 44 switch inputs; six chips, already in the build guide | Toe studs and Great rail not probed |
| Adafruit 2104 leg layout? | Odd pins one side, even the other, pins 1 and 2 side by side | Nothing |

## 1. Pedalboard

**Measured (this repo):** 32 pedals, 8 × 4 diode matrix, diode anodes on the 8 row wires (1051 positions 1–8), cathodes on the 4 column wires (positions 16–19). Bench probe 2026-12-09 (`plan.md`, `build-guide.html`). Pedal order found 2026-12-10 (`breadboard_midi`).

**Web:** I found no published wiring for the LD-34 pedalboard. The [LD-34 owner's manual](https://www.churchofjesuschrist.org/bc/content/shared/english/pdf/callings/music/organ-manuals/OrganManual_Allen_Model_LD34_eng.pdf?lang=deu) is a player's manual. On an older Allen model (182-C) a hobbyist also reports a diode-isolated matrix ([Casavant Opus 400 notes](https://sites.google.com/site/casavantopus400/allen-182-c-exp)); that is a different organ and says nothing certain about this one.

**My reading:** the plan's "cathodes on the rows" is the wrong way round. The firmware and boards follow the measurement. Pedals go on the strobe bus, not on board C.

## 2. The 10-pin piston harness

**Measured (this repo), Swell rail:** plain switches, no diodes, 15 pistons and one common.

| Connector | Pins | Signal |
|---|---|---|
| first | 1–9 | pistons (probe wires W1–W9) |
| first | 10 | common (W10) |
| second | 1–6 | pistons (W11–W16) |
| second | 7–10 | empty |

Which wire is which button was not recorded. Hauptwerk learns each button, so it does not need to be.

**Web:** nothing found for this harness. A conversion of another Allen reports the pistons wired in parallel to a shared ground ([Casavant Opus 400](https://sites.google.com/site/casavantopus400/allen-adc-encoder)), which fits.

**Still to do:** probe the Great rail (16 pistons) to find its common.

## 3. How many controls

**Sourced, the Allen LD-34 owner's manual** (AOC P/N 033-00169, revised 04/2012, "Setting pistons"): ten General pistons, five of them duplicated on toe studs; six divisional pistons each for Swell and Great; four Pedal divisional toe studs. It also names the reversible Crescendo B piston, Tutti I and II, the "R" recall piston, and the Piano Damper toe stud.

**From this repo's console photos (2026-12-09):**

| Place | Count | Controls |
|---|---|---|
| Swell rail | 15 | R, 6–10, SW/PD, 1–6, Tutti I, Tutti II |
| Great rail | 16 | Set, 1–5, GT/PD, 1–6, SW/GT, Cres B, Cancel |
| Toe studs | 13 | Gen 6–10, SW to GT, GT to PD, SW to PD, Piano Damper, Ped 1–4 |

**My reading:** the photo counts agree with the manual (10 generals split 1–5 and 6–10; 6 + 6 divisionals; 5 general toe studs; 4 pedal toe studs). Total 44. Four 74HC165s give 32 inputs and five give 40, so it needs **six** (48, with 4 spare). The build guide already has six. Stop tabs (about 51) are not wired, by the owner's decision.

**Also from the manual ("Expression & crescendo shoes"):** left shoe = Great and Pedal, centre = Swell, right = Crescendo. Which of the plugs 1040–1042 is which is still to be found.

**Check:** a second manual exists for the [LD-34b](https://churchofjesuschrist.org/bc/content/shared/english/pdf/callings/music/organ-manuals/OrganManual_Allen_Model_LD34b_eng.pdf?lang=eng) (2018, touch screen). It lists the same piston counts, so the answer holds for either.

## 4. Adafruit 2104 legs

**Measured (this repo, 2026-12-09, both breakouts):** odd IDC pins on one side (column e), even pins across the gap (column f), pin 1 at the lowest row, pins 1 and 2 side by side.

**Web:** the [Adafruit product page](https://www.adafruit.com/product/2104) gives no leg layout or datasheet. The beep test is the only source, and it is enough.

## Noticed on the way

The LD-34's own manual says the organ has MIDI OUT ports. If the original electronics still worked, they could drive Hauptwerk without the Teensy, though not the same way (the organ must stay powered, and pistons send program changes). This is only a note; the Teensy build does not depend on it.
