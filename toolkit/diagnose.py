#!/usr/bin/env python3
"""Find wiring faults in a key-walk log from breadboard_midi or matrix_test (verbose on). No agent needed.

  python3 toolkit/diagnose.py LOG --division Pedal --drive 36,39,40,41 --sense 0,1,2,3,4,5,6,7 --keys 32
  python3 toolkit/diagnose.py --self-test

Rules read which lines conducted and when. They name the wire, say how sure they are, and
say what to check. Standard library only; it never opens a port.
"""
import argparse, collections, itertools, re, sys

EVENT = re.compile(r"^(\S.*?)\s+([A-G]#?-?\d)\s+\(\s*(\d+)\)\s+(?:(ON)\s+group\s+(\d+)\s+T(\d+)\s+"
                   r"\[drive (\d+), read (\d+)\]|off\s+(\d+) ms)")
SAME_MS = 2      # two contacts released within this are one key: hands are never this exact, twice
MIN_TWINS = 3    # and it must happen on at least this many different sense lines


def presses(text, division):
    """[(order, drive, sense, held ms or None)] in the order pressed."""
    out, down = [], {}
    for line in text.splitlines():
        m = EVENT.match(line)
        if not m or m[1].strip() != division:
            continue
        note = int(m[3])
        if m[4]:
            down[note] = len(out)
            out.append([len(out), int(m[7]), int(m[8]), None])
        elif note in down:
            out[down.pop(note)][3] = int(m[9])
    return out


def diagnose(text, division, drive, sense, keys):
    ps = presses(text, division)
    if not ps:
        return [("nothing", "unsure", f"No {division} key reached the Teensy.",
                 "One bad key cannot do this. Check, in order: the right sketch is running, the plug is on, "
                 "the drive wires are connected, wire ends are bare in the terminals. If all that is right, T and BR may be "
                 "swapped: hold one key and run ld-34/bench/hold_test.py.")]
    found, seen = [], {(d, s) for _, d, s, _ in ps}
    cells = list(itertools.product(drive, sense))[:keys]
    # One key read on two drive lines: pressed back to back, same sense line, same length.
    twins = collections.defaultdict(set)
    for a, b in zip(ps, ps[1:]):
        if a[1] != b[1] and a[2] == b[2] and None not in (a[3], b[3]) and abs(a[3] - b[3]) <= SAME_MS:
            twins[tuple(sorted((a[1], b[1])))].add(a[2])
    for (a, b), lines in sorted(twins.items()):
        if len(lines) >= MIN_TWINS:
            found.append(("joined", "sure", f"Pins {a} and {b} are joined.",
                          f"One key plays two notes on {len(lines)} of {len(sense)} sense lines, released within "
                          f"{SAME_MS} ms of each other. Playing slower will not change it. Look for touching wires or a shared row."))
    dead_drive = [d for d in drive if any(c[0] == d for c in cells) and not any(p[1] == d for p in ps)]
    dead_sense = [s for s in sense if not any(p[2] == s for p in ps)]
    for d in dead_drive:
        n = [i + 1 for i, c in enumerate(cells) if c[0] == d]
        found.append(("open", "if pressed", f"Pin {d} is silent.",
                      f"All {len(n)} keys on it are missing (matrix positions {n[0]} to {n[-1]}). If you pressed them, "
                      "that one wire is open: check its strip, terminal and jumper."))
    for s in dead_sense:
        found.append(("open", "if pressed", f"Pin {s} is silent.",
                      f"Every {len(sense)}th key is missing. If you pressed them, that one shared wire is open."))
    lone = [c for c in cells if c not in seen and c[0] not in dead_drive and c[1] not in dead_sense]
    for d, s in lone:
        found.append(("key", "if pressed", f"One key is missing: drive {d}, sense {s}.",
                      "Its neighbours on both wires work, so both wires are good. Press it again, then check its contact or diode."))
    return found


def self_test():
    D, S = [36, 39, 40, 41], list(range(8))

    def log(pairs):  # each item: the (drive, sense) contacts one key closes, and how long
        t = ""
        for contacts, ms in pairs:
            t += "".join(f"Pedal   C2   ({d + s:3d}) ON   group 0 T{s}  [drive {d}, read {s}]  held 1\n" for d, s in contacts)
            t += "".join(f"Pedal   C2   ({d + s:3d}) off  {ms} ms\n" for d, s in contacts)
        return t
    every = [([(d, s)], 300 + 7 * d + s) for d in D for s in S]
    kinds = lambda p: [(f[0], f[2]) for f in diagnose(log(p), "Pedal", D, S, 32)]
    assert kinds(every) == []
    assert kinds([]) == [("nothing", "No Pedal key reached the Teensy.")]
    assert kinds([p for p in every if p[0][0][0] != 41]) == [("open", "Pin 41 is silent.")]
    assert kinds([p for p in every if p[0][0][1] != 5]) == [("open", "Pin 5 is silent.")]
    assert kinds([p for p in every if p[0][0] != (39, 2)]) == [("key", "One key is missing: drive 39, sense 2.")]
    both = [([(39, s), (40, s)], ms) if c[0][0] in (39, 40) else (c, ms) for c, ms in every for s in [c[0][1]]]
    assert kinds(both) == [("joined", "Pins 39 and 40 are joined.")]
    print("self-test passed: 6 cases")


if __name__ == "__main__":
    ints = lambda s: [int(x) for x in s.split(",")]
    a = argparse.ArgumentParser()
    a.add_argument("log", nargs="?"); a.add_argument("--division", default="Pedal")
    a.add_argument("--drive", type=ints, default=[36, 39, 40, 41]); a.add_argument("--sense", type=ints, default=list(range(8)))
    a.add_argument("--keys", type=int, default=32); a.add_argument("--self-test", action="store_true")
    o = a.parse_args()
    if o.self_test:
        self_test(); sys.exit()
    if not o.log:
        a.error("give a log file, or --self-test")
    r = diagnose(open(o.log, encoding="utf-8", errors="replace").read(), o.division, o.drive, o.sense, o.keys)
    for kind, sure, title, detail in r:
        print(f"[{sure}] {title}\n    {detail}")
    print(f"{len(r)} problem(s) found." if r else "All keys read once each, no faults found.")
    sys.exit(1 if r else 0)
