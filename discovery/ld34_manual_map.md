# LD-34 Fatar manual — key matrix map (Teensy 4.1)

Discovered 2026-12-06 with fatar_discovery.ino, 61 keys, all clean, every wire used.
Key 1 = lowest key. "1st" contact = first to close (BR), "2nd" = bottom contact (MK).

Scan direction: drive a group's BR or MK line LOW, read the 8 sense lines (INPUT_PULLUP).

## Drive lines (one BR + one MK per group of 8 keys)

| Group | Keys  | BR (1st) pin | MK (2nd) pin |
|-------|-------|--------------|--------------|
| 0     | 1–8   | 38 (J2-14)   | 36 (J2-16)   |
| 1     | 9–16  | 14 (J2-10)    | 40 (J2-12)   |
| 2     | 17–24 | 18 (J2-6)    | 16 (J2-8)    |
| 3     | 25–32 | 22 (J2-2)    | 20 (J2-4)    |
| 4     | 33–40 | 12 (J1-14)   | 25 (J1-16)   |
| 5     | 41–48 | 8 (J1-10)     | 10 (J1-12)   |
| 6     | 49–56 | 4 (J1-6)     | 6 (J1-8)     |
| 7     | 57–61 | 0 (J1-2)     | 2 (J1-4)     |

## Sense lines (key position within group)

| Position | Groups 0–3 (keys 1–32) | Groups 4–7 (keys 33–61) |
|----------|------------------------|-------------------------|
| 0        | 37 (J2-15)             | 26 (J1-15)              |
| 1        | 39 (J2-13)             | 24 (J1-13)              |
| 2        | 41 (J2-11)             | 11 (J1-11)              |
| 3        | 15 (J2-9)             | 9 (J1-9)               |
| 4        | 17 (J2-7)              | 7 (J1-7)                |
| 5        | 19 (J2-5)              | 5 (J1-5)                |
| 6        | 21 (J2-3)              | 3 (J1-3)                |
| 7        | 23 (J2-1)              | 1 (J1-1)                |

Key n (1-based): group = (n-1) / 8, position = (n-1) % 8.
Sense pins differ between the lower half (J2 plug) and upper half (J1 plug), so
driving a lower group only needs the lower sense set, and vice versa.

Wire numbers are the ribbon conductor numbers (pin 1 = red stripe). Both plugs have the
same layout: odd wires 1-15 are the sense (T) lines, T7 at 1 to T0 at 15; even wires are
the BR/MK pairs, BR at 14, 10, 6, 2 and MK at 16, 12, 8, 4.

Corrected 2026-12-28. The raw report (ld34_manual_report.txt) shows T on the odd pins of
J2 but on the even pins of J1. On 2026-12-09 J2 was "corrected" to match J1; that was the
wrong way round, so the notes and guides had every pair swapped and board B was wired
from them. Evidence: with the soldered board and a beep-checked cable, only C#, D#, F and
G of the first eight keys could be read, and the lowest C played on the normal firmware
once BR0 and T0 were crossed over. Proven on a bass plug; the other three plugs tried
showed the same swap. J1's raw labels were presumably from crossed tester jumpers; the
Teensy pin numbers were always right.

Both Adafruit 2104 breakouts and both new cables were beep-checked on 2026-12-09: pin 1
at row 1 side e, pin 2 across the gap on side f.
"J1"/"J2" here are the tester plugs (J2 happened to carry the bass half); the build
guide calls the bass plug J1.
