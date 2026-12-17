#!/usr/bin/env python3
"""Drive the real board over serial: tap it, read what it shows, run playtest-style scripts.

    python3 tools/devctl.py shot build/device/now.png
    python3 tools/devctl.py tap 80 120            # logical px, same as the sim scripts
    python3 tools/devctl.py hold 80 120
    python3 tools/devctl.py stats                 # the firmware's "S" output
    python3 tools/devctl.py metrics               # "M": frame timings (last 64 frames) and free memory
    python3 tools/devctl.py fps [SECONDS]         # the screen's name and "M" every SECONDS (4) until Ctrl-C: play each game
                                                  # by hand and read its frame rate off the lines
    python3 tools/devctl.py tilt 0 1000 0         # hold gravity (milli-g, screen frame: +x right, +y down, +z out)
    python3 tools/devctl.py untilt                # back to the motion sensor
    python3 tools/devctl.py run tests/device/smoke.txt

Script commands (a subset of the sim's): tap X Y | hold X Y | wait MS | snap NAME | screen | echo TEXT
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
    time.sleep(0.05)
    p.reset_input_buffer()
    return p


def press(p: serial.Serial, x: int, y: int, ms: int) -> None:
    p.write(f"X{x},{y},{ms}\n".encode())
    time.sleep(ms / 1000 + 0.12)  # the press, then a few frames for the release to register


def rgb565(c: int) -> tuple[int, int, int]:
    r, g, b = (c >> 11) & 31, (c >> 5) & 63, c & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)  # bit replication, as the sim's snapshots


def frame(p: serial.Serial) -> tuple[int, int, list[tuple[int, int, int]]]:
    """The frame on the glass as (w, h, w*h RGB pixels). Header "FB w h [idx|565 runs]"; no token = idx (older firmware)."""
    p.reset_input_buffer()
    p.write(b"F\n")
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


def run_lines(p: serial.Serial, script: Path) -> None:
    for n, raw in enumerate(script.read_text().splitlines(), 1):
        words = raw.split("#", 1)[0].split()
        if not words:
            continue
        cmd, args = words[0], words[1:]
        if cmd in ("tap", "hold"):
            press(p, int(args[0]), int(args[1]), 80 if cmd == "tap" else 1000)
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


def main() -> None:
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cmd, args = sys.argv[1], sys.argv[2:]
    p = open_port()
    if cmd == "shot":
        shot(p, Path(args[0]) if args else OUT / "now.png")
    elif cmd in ("tap", "hold"):
        press(p, int(args[0]), int(args[1]), 80 if cmd == "tap" else 1000)
    elif cmd == "stats":
        print(stats(p))
    elif cmd in ("tilt", "untilt"):
        print(ask(p, tilt(args) if cmd == "tilt" else "G").strip())
    elif cmd == "metrics":
        print(ask(p, "M").strip())
    elif cmd == "fps":
        fps(p, float(args[0]) if args else 4)
    elif cmd == "run":
        run(p, Path(args[0]))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
