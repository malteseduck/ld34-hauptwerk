# LD-34 Fatar manual — key matrix map (Teensy 4.1)

Discovered 2026-12-06 with fatar_discovery.ino, 61 keys, all clean, every wire used.
Key 1 = lowest key. "1st" contact = first to close (BR), "2nd" = bottom contact (MK).

Scan direction: drive a group's BR or MK line LOW, read the 8 sense lines (INPUT_PULLUP).

## Drive lines (one BR + one MK per group of 8 keys)

| Group | Keys  | BR (1st) pin | MK (2nd) pin |
|-------|-------|--------------|--------------|
| 0     | 1–8   | 38 (J2-13)   | 36 (J2-15)   |
| 1     | 9–16  | 14 (J2-9)    | 40 (J2-11)   |
| 2     | 17–24 | 18 (J2-5)    | 16 (J2-7)    |
| 3     | 25–32 | 22 (J2-1)    | 20 (J2-3)    |
| 4     | 33–40 | 12 (J1-13)   | 25 (J1-15)   |
| 5     | 41–48 | 8 (J1-9)     | 10 (J1-11)   |
| 6     | 49–56 | 4 (J1-5)     | 6 (J1-7)     |
| 7     | 57–61 | 0 (J1-1)     | 2 (J1-3)     |

## Sense lines (key position within group)

| Position | Groups 0–3 (keys 1–32) | Groups 4–7 (keys 33–61) |
|----------|------------------------|-------------------------|
| 0        | 37 (J2-16)             | 26 (J1-16)              |
| 1        | 39 (J2-14)             | 24 (J1-14)              |
| 2        | 41 (J2-12)             | 11 (J1-12)              |
| 3        | 15 (J2-10)             | 9 (J1-10)               |
| 4        | 17 (J2-8)              | 7 (J1-8)                |
| 5        | 19 (J2-6)              | 5 (J1-6)                |
| 6        | 21 (J2-4)              | 3 (J1-4)                |
| 7        | 23 (J2-2)              | 1 (J1-2)                |

Key n (1-based): group = (n-1) / 8, position = (n-1) % 8.
Sense pins differ between the lower half (J2 plug) and upper half (J1 plug), so
driving a lower group only needs the lower sense set, and vice versa.

Wire numbers are the ribbon conductor numbers (pin 1 = red stripe). The tester's
plug-B jumpers had each pair crossed (wire 1 on pin 22, wire 2 on pin 23, and so on);
the J2 labels above are corrected for that, and the Teensy pin numbers were always right.
Both plugs have the same layout: even wires 2-16 are the sense (T) lines, odd wires are
BR/MK pairs. Both Adafruit 2104 breakouts and both new cables were beep-checked on
2026-12-09: pin 1 at row 1 side e, pin 2 across the gap on side f.
"J1"/"J2" here are the tester plugs (J2 happened to carry the bass half); the build
guide calls the bass plug J1.
