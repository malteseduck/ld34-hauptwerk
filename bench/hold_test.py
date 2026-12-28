#!/usr/bin/env python3
# /// script
# dependencies = ["pyserial"]
# ///
"""Hold ONE key: says if its T and BR lines reach the right Teensy pins, or are swapped.

  uv run bench/hold_test.py                 live, with breadboard_midi on the Teensy (Ctrl+C stops)
  uv run bench/hold_test.py --save run.log  also save what the Teensy said
  uv run bench/hold_test.py --read run.log  judge a saved log
  uv run bench/hold_test.py --self-test

It works even when no key plays, because it uses the firmware's short test (command b), which
tries every pin against every other in both directions. Hold the lowest key, then the next one.
Close any other program that has the serial port open.
"""
import argparse
import re
import sys
import time

T_PINS = set(range(8))
DRIVE_PINS = {8, 9, 10, 11, 12, *range(17, 36), 36, 39, 40, 41}   # BR lines and pedal columns
LINK = re.compile(r"(SHORT|ONE-WAY)[^:]*(?::[^:]*)?: pin (\d+)\b.*? to pin (\d+)\b(?:.*?current (\d+)->(\d+))?")


def links(text):
    """[(kind, pin, pin, (from, to) or None)]"""
    out = []
    for line in text.splitlines():
        m = LINK.search(line)
        if m:
            out.append((m[1], int(m[2]), int(m[3]), (int(m[4]), int(m[5])) if m[4] else None))
    return out


def judge(found):
    """(verdict, explanation) for one held key."""
    if not found:
        return "nothing", "no contact seen. If a key is down: swapped pairs, a plug not seated, or the wrong plug."
    shorts = [f for f in found if f[0] == "SHORT"]
    if shorts:
        return "short", "joined both ways: " + ", ".join(f"pins {a} and {b}" for _, a, b, _ in shorts)
    names = ", ".join(f"{a}-{b}" for _, a, b, _ in found)
    flows = [f[3] for f in found]
    if all(flows):
        if any(a in DRIVE_PINS and b in T_PINS for a, b in flows):
            return "swapped", f"current runs from a BR pin to a T pin ({names}). T and BR are swapped: check the pin map first."
        if len(flows) == 1 and flows[0][0] in T_PINS and flows[0][1] in DRIVE_PINS:
            return "right", f"T pin {flows[0][0]}, BR or column pin {flows[0][1]}."
        if all(a in T_PINS and b in DRIVE_PINS for a, b in flows):
            return "unclear", f"right direction but {len(flows)} links ({names}). Hold only one key."
        return "unclear", f"unexpected pins ({names}). Is the plug the right way round, in the right socket?"
    # older firmware does not print the direction: one key must make exactly one T-to-BR link
    if len(found) == 1 and len({found[0][1], found[0][2]} & T_PINS) == 1:
        return "probably right", f"one link ({names}). Update breadboard_midi to be sure of the direction."
    drives = [({a, b} - T_PINS) for _, a, b, _ in found]
    if len(found) == 2 and all(len(d) == 1 for d in drives) and drives[0] == drives[1]:
        return "swapped", f"one key joins two T pins to one BR pin ({names}). If only one key is down, T and BR are swapped."
    return "unclear", f"links: {names}. Hold only one key."


def self_test():
    real = ("  ONE-WAY (diode: key held or stuck contact?): pin 0 (T0) to pin 8 (Great BR0)\n"
            "  ONE-WAY (diode: key held or stuck contact?): pin 1 (T1) to pin 8 (Great BR0)\n")   # 28 Dec 2026, C#
    one = "  ONE-WAY (diode: key held or stuck contact?): pin 1 (T1) to pin 8 (Great BR0)"
    cases = [("Short test: no shorts found", "nothing"), (real, "swapped"), (one, "probably right"),
             (one + ", current 1->8", "right"), (one + ", current 8->1", "swapped"),
             ("  SHORT: pin 39 (Pedal C2) to pin 40 (Pedal C3)", "short"),
             (real.replace("(Great BR0)", "(Great BR0), current 8->1").replace("current 8->1", "current 8->0", 1), "swapped")]
    for text, want in cases:
        got = judge(links(text))[0]
        assert got == want, (text, got, want)
    print(f"self-test passed: {len(cases)} cases")


def read_log(path):
    last, block, stamp = None, [], ""

    def flush():
        nonlocal last
        if block:
            v = judge(links("\n".join(block)))
            if v != last:
                print(f"{stamp}  {v[0].upper()}: {v[1]}")
            last = v
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            if "ONE-WAY" in line or "SHORT:" in line:
                block.append(line)
            else:
                flush()
                block = []
                if re.match(r"\d\d:\d\d:\d\d", line):
                    stamp = line[:8]
                if "nothing connected" in line or "no shorts found" in line:
                    last = None
    flush()


def live(port, save):
    import serial
    from serial.tools import list_ports
    out = open(save, "a", encoding="utf-8") if save else None
    last = None

    def say(text):
        nonlocal last
        if text != last:
            print(time.strftime("%H:%M:%S  ") + text, flush=True)
        last = text
    print("Hold ONE key fully down for a few seconds. Lowest key first, then the next. Ctrl+C stops.")
    try:
        while True:
            name = port or next((p.device for p in list_ports.comports() if p.vid == 0x16C0), None)
            if not name:
                say("no Teensy on USB")
                time.sleep(1)
                continue
            try:
                with serial.Serial(name, 115200, timeout=.3) as s:
                    while True:
                        s.reset_input_buffer()
                        s.write(b"b\n")
                        text, end = "", time.monotonic() + 3
                        while time.monotonic() < end and not re.search(r"problem\(s\) found|no shorts found", text):
                            text += s.read(4096).decode("utf-8", "replace")
                        if out:
                            out.write(time.strftime("%H:%M:%S\n") + text + "\n")
                            out.flush()
                        if not re.search(r"problem\(s\) found|no shorts found", text):
                            say("the Teensy does not answer: is breadboard_midi on it?")
                        else:
                            v = judge(links(text))
                            say(f"{v[0].upper()}: {v[1]}")
                        time.sleep(.3)
            except (serial.SerialException, OSError) as e:
                say(f"USB dropped, or another program has the port ({type(e).__name__})")
                time.sleep(1)
    except KeyboardInterrupt:
        pass
    finally:
        if out:
            out.close()


if __name__ == "__main__":
    a = argparse.ArgumentParser(description="Hold one key and see if its lines are right or swapped.")
    a.add_argument("--port")
    a.add_argument("--save", metavar="FILE")
    a.add_argument("--read", metavar="FILE")
    a.add_argument("--self-test", action="store_true")
    o = a.parse_args()
    if o.self_test:
        self_test()
    elif o.read:
        read_log(o.read)
    else:
        sys.exit(live(o.port, o.save))
