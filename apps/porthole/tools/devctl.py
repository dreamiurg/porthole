#!/usr/bin/env python3
"""Drive the real board over serial: tap it, read what it shows, run playtest-style scripts.

    python3 tools/devctl.py shot build/device/now.png
    python3 tools/devctl.py tap 80 120            # logical px, same as the sim scripts
    python3 tools/devctl.py hold 80 120
    python3 tools/devctl.py stats                 # the firmware's "S" output
    python3 tools/devctl.py metrics               # "M": frame timings (last 64 frames) and free memory
    python3 tools/devctl.py fps [SECONDS]         # the screen's name and "M" every SECONDS (4) until Ctrl-C: play each game
                                                  # by hand and read its frame rate off the lines
    python3 tools/devctl.py profile SCRIPT        # run a script with every frame logged, then print the timings per screen
    python3 tools/devctl.py tilt 0 1000 0         # hold gravity (milli-g, screen frame: +x right, +y down, +z out)
    python3 tools/devctl.py untilt                # back to the motion sensor
    python3 tools/devctl.py awake [HOURS]         # no sleep for that long (8; up to 24; 0 ends it), so a computer never
                                                  # loses the board; a restart ends it too
    python3 tools/devctl.py run tests/device/smoke.txt

Script commands (a subset of the sim's): tap X Y | hold X Y | down X Y | move X Y | up | wait MS | snap NAME | screen | echo TEXT
| tilt X Y Z | untilt | metrics
| raw CMD (send a firmware serial command as-is, e.g. "raw T1790300000"). A run always ends with a bare "G" (untilt),
even on an error, so a script's tilt never outlives it. Snaps go to build/device/NAME.png at
480x480 with the round mask, like the sim's snapshots: an indexed frame upscaled 3x, an RGB565 frame as is.
Firmware side: "X<x>,<y>,<ms>", "F", "G<x>,<y>,<z>" / "G" and "M" in firmware/main.cpp. The port defaults to the first /dev/cu.usbmodem*; override with PORT=...
Opening the port does not reset the board (DTR/RTS are left alone).
"""

import glob
import os
import struct
import sys
import time
import zlib
from pathlib import Path

import serial  # pyserial: ships with PlatformIO's Python; `pip install pyserial` otherwise

OUT = Path("build/device")


def open_port() -> serial.Serial:
    port = os.environ.get("PORT") or next(iter(sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/ttyACM*"))), None)
    if not port:
        sys.exit("no board found; set PORT=...")
    # Leave DTR/RTS at the OS default (both asserted = neutral for the auto-reset transistors). Setting them
    # one at a time passes through DTR=0/RTS=1, which pulls EN low and reboots the board, or strands it in
    # download mode (blank, unresponsive screen) if IO0 is caught low.
    p = serial.Serial(port, 115200, timeout=3)
    wake(p)
    return p


def wake(p: serial.Serial) -> None:
    """Light sleep loses the bytes that end it, so a run of newlines goes first; an awake board ignores them.
    A woken board stays dark, and the touch that lights it is swallowed: one press here, so the next one counts."""
    timeout, p.timeout = p.timeout, 0.2
    slept = False
    for _ in range(3):
        p.write(b"\n" * 64)
        time.sleep(0.05)
        p.write(b"A\n")
        end = time.time() + 1.5  # a woken board starts its panel before it reads
        while time.time() < end and not (line := p.readline()).startswith(b"[accel]"):
            slept = slept or b"woke after" in line
        if line.startswith(b"[accel]"):
            break
        slept = True
    else:
        sys.exit("the board does not answer: touch its screen, or unplug the cable and plug it back in")
    if slept:
        press(p, 0, 0, 80)  # outside the round glass
        time.sleep(0.6)  # WakeGate's quiet window
    time.sleep(0.2)
    p.reset_input_buffer()  # answers to the rounds before; not "until quiet", which a log that never stops never is
    p.timeout = timeout


def press(p: serial.Serial, x: int, y: int, ms: int) -> None:
    p.write(f"X{x},{y},{ms}\n".encode())
    time.sleep(ms / 1000 + 0.12)  # the press, then a few frames for the release to register


def finger(p: serial.Serial, cmd: str, args: list[str], at: list[int], ms: int = 3000) -> list[int]:
    """down, move and up: each X moves the held finger; "up" ends the hold where it is."""
    at = [int(a) for a in args] or at
    p.write(f"X{at[0]},{at[1]},{1 if cmd == 'up' else ms}\n".encode())
    time.sleep(0.03)
    return at


def rgb565(c: int) -> tuple[int, int, int]:
    r, g, b = (c >> 11) & 31, (c >> 5) & 63, c & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)  # bit replication, as the sim's snapshots


def frame(p: serial.Serial) -> tuple[int, int, list[tuple[int, int, int]]]:
    """The frame on the glass as (w, h, w*h RGB pixels). Header "FB w h [idx|565 runs]"; no token = idx (older firmware)."""
    p.reset_input_buffer()
    p.write(b"F\nM\n")  # the line M prints pushes out the frame's last bytes, which can wait in the USB buffer
    while True:  # skip any log lines printed before the header
        line = p.readline()
        if not line:
            sys.exit("no frame from the board (is the Porthole firmware with the F command flashed?)")
        if line.startswith(b"FB "):
            break
    head = line.split()
    w, h, kind = int(head[1]), int(head[2]), head[3].decode() if len(head) > 3 else "idx"
    if kind == "565":  # (count, color) runs; 115200 baud moves about 11 KB/s, so the timeout follows the size
        runs, timeout = int(head[4]), p.timeout
        p.timeout = 5 + runs * 4 / 10_000
        data = p.read(runs * 4)
        p.timeout = timeout
        if len(data) != runs * 4:
            sys.exit(f"short frame: {len(data)} of {runs * 4} run bytes")
        out = [px for n, c in struct.iter_unpack("<HH", data) for px in [rgb565(c)] * n]
        if len(out) != w * h:
            sys.exit(f"short frame: {len(out)} of {w * h} px")
        return w, h, out
    timeout, p.timeout = p.timeout, 5 + (w * h + 64) / 10_000
    data = p.read(w * h + 64)
    p.timeout = timeout
    px, pal565 = data[: w * h], data[w * h :]
    if len(px) != w * h or len(pal565) != 64:
        sys.exit(f"short frame: {len(px)} px, {len(pal565)} palette bytes")
    pal = [rgb565(c) for (c,) in struct.iter_unpack("<H", pal565)]
    return w, h, [pal[i] if i < len(pal) else (32, 32, 32) for i in px]


def write_png(path: Path, w: int, h: int, px: list[tuple[int, int, int]]) -> None:
    scale = 480 // w  # the panel is 480 px: an indexed frame is upscaled 3x
    W, H, r = w * scale, h * scale, w * scale / 2
    rows = bytearray()
    for y in range(H):
        rows.append(0)
        for x in range(W):
            inside = (x - r + 0.5) ** 2 + (y - r + 0.5) ** 2 <= r * r
            rows += bytes(px[(y // scale) * w + x // scale] if inside else (32, 32, 32))

    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(bytes(rows), 6)) + chunk(b"IEND", b""))


def shot(p: serial.Serial, path: Path) -> None:
    write_png(path, *frame(p))
    print(f"snap {path}")


def ask(p: serial.Serial, cmd: str) -> str:
    """Send a firmware serial command and return what it printed."""
    p.reset_input_buffer()
    p.write(f"{cmd}\n".encode())
    time.sleep(0.4)
    return p.read(p.in_waiting).decode(errors="replace")


def stats(p: serial.Serial) -> str:
    return ask(p, "S")


def awake(p: serial.Serial, hours: float) -> str:
    said = next((ln for ln in ask(p, f"E{round(hours * 60)}").splitlines() if ln.startswith("[porthole] awake")), None)
    return said or sys.exit("not done: HOURS is 0 to 24, and the firmware must know the E command")


def screen(text: str) -> str:
    """The "screen=NAME" word of an "S" answer. Every game opened since boot prints one, the one on the glass last."""
    return next((ln.split()[0] for ln in reversed(text.splitlines()) if ln.startswith("screen=")), "screen=?")


def fps(p: serial.Serial, gap: float) -> None:
    """A line per sample until Ctrl-C. "M" averages the last 64 frames (2 to 4 s), so a shorter gap repeats frames."""
    try:
        while True:
            print(screen(stats(p)), ask(p, "M").strip().removeprefix("[metrics] "), flush=True)
            time.sleep(gap)
    except KeyboardInterrupt:
        pass


def tilt(args: list[str]) -> str:
    """The firmware's gravity override: "tilt X Y Z" -> "G<x>,<y>,<z>". A bare "G" (untilt) clears it, so never send one here."""
    if len(args) != 3:
        sys.exit(f"tilt needs X Y Z (milli-g), got: {' '.join(args) or 'nothing'}")
    return "G" + ",".join(str(int(a)) for a in args)


def run(p: serial.Serial, script: Path) -> None:
    try:
        run_lines(p, script)
    finally:
        ask(p, "G")  # a held gravity would otherwise stay on until the next reboot


def percentile(values: list[float], q: float) -> float:
    return sorted(values)[min(len(values) - 1, int(len(values) * q))]


Frame = tuple[float, float, float, float, bool, str]


def report(frames: list[Frame]) -> None:
    """Timings in ms from (start, update, render, total, finger down, screen) of every frame, oldest first."""
    kinds: dict[str, list[tuple[float, ...]]] = {}
    turns, presses = [], []
    for was, now, after in zip(frames, frames[1:], frames[2:], strict=False):
        if was[5] != now[5]:
            turns.append(now[3])  # the frame that changed the screen: it ends with the new picture on the glass
            print(f"turn {was[5]:>16} > {now[5]:<16} {now[3]:7.1f}")
            continue
        if now[4] and not was[4]:
            presses.append(was[3] + now[3])  # at worst the finger lands just after the frame before read the glass
        kinds.setdefault(f"{now[5]} {'held' if now[4] else 'idle'}", []).append((now[1], now[2], after[0] - now[0]))
    print(f"{'frames':<24} {'n':>5} {'median':>7} {'p95':>7} {'worst':>7} {'update':>7} {'render':>7}")
    for name, rows in sorted(kinds.items()):
        total = [r[2] for r in rows]
        mean = [sum(r[k] for r in rows) / len(rows) for k in (0, 1)]
        print(f"{name:<24} {len(rows):>5} {percentile(total, 0.5):7.1f} {percentile(total, 0.95):7.1f} {max(total):7.1f} {mean[0]:7.1f} {mean[1]:7.1f}")
    for name, values in (("page turn", turns), ("press to glass", presses)):
        if values:
            print(f"{name}: n={len(values)} median={percentile(values, 0.5):.1f} p90={percentile(values, 0.9):.1f} worst={max(values):.1f}")


def profile(p: serial.Serial, script: Path) -> None:
    if "trace off" in (said := ask(p, "V")):  # it was on: that dumps and closes the old log
        while "FT end" not in said:
            if not (said := p.readline().decode(errors="replace")):
                sys.exit("the old frame log was cut short")
        ask(p, "V")
    run(p, script)
    p.reset_input_buffer()
    p.write(b"V\n")
    frames: list[Frame] = []
    while line := p.readline().decode(errors="replace"):
        if line.startswith("FT end"):
            return report(frames)
        if line.startswith("FT ") and len(words := line.split()) == 7:
            start, update, render, total = (int(w) / 1000 for w in words[1:5])
            frames.append((start, update, render, total, words[5] == "1", words[6]))
    sys.exit("the frame log was cut short")


def run_lines(p: serial.Serial, script: Path) -> None:
    at = [80, 80]
    for n, raw in enumerate(script.read_text().splitlines(), 1):
        words = raw.split("#", 1)[0].split()
        if not words:
            continue
        cmd, args = words[0], words[1:]
        if cmd in ("tap", "hold"):
            press(p, int(args[0]), int(args[1]), 80 if cmd == "tap" else 1000)
        elif cmd in ("down", "move", "up"):
            at = finger(p, cmd, args, at)
        elif cmd == "wait":
            time.sleep(int(args[0]) / 1000)
        elif cmd == "snap":
            shot(p, OUT / f"{args[0]}.png")
        elif cmd == "screen":
            print(screen(stats(p)))
        elif cmd == "echo":
            print(" ".join(args))
        elif cmd in ("tilt", "untilt"):
            print(ask(p, tilt(args) if cmd == "tilt" else "G").strip())
        elif cmd == "metrics":
            print(ask(p, "M").strip())
        elif cmd == "raw":
            p.write((" ".join(args) + "\n").encode())
            time.sleep(0.3)
        else:
            print(f"{script}:{n}: '{cmd}' has no device equivalent, skipped")


def answer(p: serial.Serial, cmd: str, args: list[str]) -> str | None:
    """What the board says to a command that only prints; None for any other command."""
    if cmd == "stats":
        return stats(p)
    if cmd == "metrics":
        return ask(p, "M").strip()
    if cmd == "awake":
        return awake(p, float(args[0]) if args else 8)
    if cmd in ("tilt", "untilt"):
        return ask(p, tilt(args) if cmd == "tilt" else "G").strip()
    return None


def main() -> None:
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cmd, args = sys.argv[1], sys.argv[2:]
    p = open_port()
    if (said := answer(p, cmd, args)) is not None:
        print(said)
    elif cmd == "shot":
        shot(p, Path(args[0]) if args else OUT / "now.png")
    elif cmd in ("tap", "hold"):
        press(p, int(args[0]), int(args[1]), 80 if cmd == "tap" else 1000)
    elif cmd == "fps":
        fps(p, float(args[0]) if args else 4)
    elif cmd == "profile":
        profile(p, Path(args[0]))
    elif cmd == "run":
        run(p, Path(args[0]))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
