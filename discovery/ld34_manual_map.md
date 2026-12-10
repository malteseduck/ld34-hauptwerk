# LD-34 Fatar manual — key matrix map (Teensy 4.1)

Discovered 2026-12-06 with fatar_discovery.ino, 61 keys, all clean, every wire used.
Key 1 = lowest key. "1st" contact = first to close (BR), "2nd" = bottom contact (MK).

Scan direction: drive a group's BR or MK line LOW, read the 8 sense lines (INPUT_PULLUP).

## Drive lines (one BR + one MK per group of 8 keys)

| Group | Keys  | BR (1st) pin | MK (2nd) pin |
|-------|-------|--------------|--------------|
| 0     | 1–8   | 38 (J2-14)   | 36 (J2-16)   |
| 1     | 9–16  | 14 (J2-10)   | 40 (J2-12)   |
| 2     | 17–24 | 18 (J2-6)    | 16 (J2-8)    |
| 3     | 25–32 | 22 (J2-2)    | 20 (J2-4)    |
| 4     | 33–40 | 12 (J1-13)   | 25 (J1-15)   |
| 5     | 41–48 | 8 (J1-9)     | 10 (J1-11)   |
| 6     | 49–56 | 4 (J1-5)     | 6 (J1-7)     |
| 7     | 57–61 | 0 (J1-1)     | 2 (J1-3)     |

## Sense lines (key position within group)

| Position | Groups 0–3 (keys 1–32) | Groups 4–7 (keys 33–61) |
|----------|------------------------|-------------------------|
| 0        | 37 (J2-15)             | 26 (J1-16)              |
| 1        | 39 (J2-13)             | 24 (J1-14)              |
| 2        | 41 (J2-11)             | 11 (J1-12)              |
| 3        | 15 (J2-9)              | 9 (J1-10)               |
| 4        | 17 (J2-7)              | 7 (J1-8)                |
| 5        | 19 (J2-5)              | 5 (J1-6)                |
| 6        | 21 (J2-3)              | 3 (J1-4)                |
| 7        | 23 (J2-1)              | 1 (J1-2)                |

Key n (1-based): group = (n-1) / 8, position = (n-1) % 8.
Sense pins differ between the lower half (J2 plug) and upper half (J1 plug), so
driving a lower group only needs the lower sense set, and vice versa.

Note: J-number labels on the J2 header may be reversed vs. physical ribbon
conductor numbers (parity flip seen in the cable-swap test). Teensy pin numbers are correct.
