#!/usr/bin/env python3
"""Hear a Teensy's USB connection: useful for finding a loose plug or bad cable.

  soft chime      = Teensy connected (two quick rising notes)
  low beep        = disconnected
  buzz            = something is plugged in but cannot identify itself (Windows only)

Usage:  uv run toolkit/usb_watch.py [--minutes N] [--demo]     Ctrl+C stops it.

Standard library only. Windows and macOS. Any PJRC device (USB vendor 16C0) counts,
whatever sketch it runs. It only looks at the device list and never opens the port.
"""

import argparse
import io
import math
import os
import re
import struct
import subprocess
import sys
import tempfile
import time
import wave

RATE = 22050
WINDOWS = sys.platform == "win32"
MAC = sys.platform == "darwin"

# name: (timbre, [(frequency in Hz, seconds), ...])
SOUNDS = {
    "connected": ("chime", [(659.25, .11), (880, .4)]),
    "disconnected": ("beep", [(330, .3)]),
    "unidentified": ("brass", [(110, .12), (0, .06), (110, .12), (0, .06), (110, .12)]),
}


def make_wav(timbre, notes):
    brass = timbre == "brass"
    peak = {"brass": 6500, "beep": 14000, "chime": 6000}[timbre]
    samples = []
    harmonics = 10 if brass else 2
    for freq, secs in notes:
        count = int(secs * RATE)
        for k in range(count):
            t = k / RATE
            env = min(1, t / .03) * min(1, (count - k) / RATE / .04)
            if timbre == "chime":
                env *= math.exp(-7 * t)  # dies away like a struck bell
            vibrato = .04 * math.sin(2 * math.pi * 5.5 * t) if brass else 0
            v = 0
            for h in range(1, harmonics + 1):
                # brass: the upper harmonics swell in after the lower ones
                amp = env ** (1 + h * .3) / h ** .8 if brass else env / h ** 2
                v += amp * math.sin(h * (2 * math.pi * freq * t + vibrato))
            v *= peak
            samples.append(max(-32767, min(32767, int(v))))
    out = io.BytesIO()
    with wave.open(out, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(struct.pack("<%dh" % len(samples), *samples))
    return out.getvalue()


class Player:
    def __init__(self, folder):
        self.paths = {}
        self.proc = None
        for name, (timbre, notes) in SOUNDS.items():
            path = os.path.join(folder, name + ".wav")
            with open(path, "wb") as f:
                f.write(make_wav(timbre, notes))
            self.paths[name] = path

    def play(self, name, wait=False):
        """A new sound cuts off the one still playing."""
        if WINDOWS:
            import winsound
            flags = winsound.SND_FILENAME | (0 if wait else winsound.SND_ASYNC)
            winsound.PlaySound(self.paths[name], flags)
        else:
            self.stop()
            self.proc = subprocess.Popen(["afplay", self.paths[name]])
            if wait:
                self.proc.wait()

    def stop(self):
        if WINDOWS:
            import winsound
            winsound.PlaySound(None, 0)
        elif self.proc and self.proc.poll() is None:
            self.proc.terminate()
            self.proc.wait()


def usb_state():
    """connected / unidentified / disconnected, or None if the list could not be read."""
    if WINDOWS:
        import ctypes
        cfg = ctypes.WinDLL("cfgmgr32")
        flags = 0x101  # USB devices only, present only
        size = ctypes.c_ulong()
        if cfg.CM_Get_Device_ID_List_SizeW(ctypes.byref(size), "USB", flags):
            return None
        length = size.value + 512  # room for a device arriving between the calls
        buf = ctypes.create_unicode_buffer(length)
        if cfg.CM_Get_Device_ID_ListW("USB", buf, length, flags):
            return None
        ids = buf[:].upper()
        if "VID_16C0" in ids:
            return "connected"
        return "unidentified" if "VID_0000" in ids else "disconnected"
    result = subprocess.run(["ioreg", "-p", "IOUSB", "-l", "-w0"],
                            capture_output=True, text=True)
    if result.returncode:
        return None
    found = re.search(r'"idVendor" = %d\b' % 0x16C0, result.stdout)
    return "connected" if found else "disconnected"


def log(text):
    now = time.time()
    stamp = time.strftime("%H:%M:%S", time.localtime(now))
    print("%s.%03d  %s" % (stamp, now % 1 * 1000, text), flush=True)


def main():
    ap = argparse.ArgumentParser(description="Play sounds when a Teensy connects or disconnects.")
    ap.add_argument("--minutes", type=float, help="stop after this long (default: run until Ctrl+C)")
    ap.add_argument("--demo", action="store_true", help="play each sound once at the start")
    args = ap.parse_args()
    if not (WINDOWS or MAC):
        sys.exit("Only Windows and macOS are supported.")

    with tempfile.TemporaryDirectory() as folder:
        player = Player(folder)
        try:
            if args.demo:
                for name in SOUNDS:
                    log("demo: " + name)
                    player.play(name, wait=True)
                    time.sleep(.3)
            last = usb_state()
            log("start: %s" % last)
            drops = 0
            end = time.monotonic() + args.minutes * 60 if args.minutes else math.inf
            while time.monotonic() < end:
                state = usb_state()
                if state and state != last:
                    if last == "connected":
                        drops += 1
                    log("%s (drops so far: %d)" % (state, drops))
                    player.play(state)
                    last = state
                time.sleep(.1)
        except KeyboardInterrupt:
            pass
        finally:
            player.stop()
        log("stopped")


if __name__ == "__main__":
    main()
