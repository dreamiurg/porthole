#!/usr/bin/env python3
# mypy: ignore-errors
# ruff: noqa
"""Steer boards from their own rendered frames (a kid's eyes: where is the grey road?).

rally4_drive.py ROUNDS KEY:GAIN[:LAG] ...   e.g. rally4_drive.py 300 A:0.6:4 B:1.2 C:1.2
Every 3 tick-rounds each listed board is snapped, the road's centre is found at one row,
and the board is tilted toward it (GAIN; LAG = only re-steer every LAG looks, a sloppy kid).
Boards not listed keep their last tilt but are still ticked.
"""

import math, subprocess, sys
from PIL import Image

S = "/tmp/claude-0/-home-user/52d3f1c5-047e-54f3-8961-188d9a90ecf3/scratchpad"
DRV = [sys.executable, __file__.replace("rally4_drive.py", "driver.py")]


def d(*a):
    return subprocess.run(DRV + list(a), capture_output=True, text=True).stdout


def centre(k):
    d(k, "do", "snap", "drv")
    im = Image.open(f"{S}/run/{k}/build/host/drv.bmp").convert("RGB")
    xs = []
    for x in range(40, 440, 2):
        r, g, b = im.getpixel((x, 330))
        if abs(r - g) < 45 and abs(g - b) < 45 and 50 < (r + g + b) / 3 < 170:
            xs.append(x)
    return sum(xs) / len(xs) if len(xs) > 10 else None


rounds = int(sys.argv[1])
cfg = {}
for a in sys.argv[2:]:
    p = a.split(":")
    cfg[p[0]] = (float(p[1]), int(p[2]) if len(p) > 2 else 1)
look = 0
for i in range(0, rounds, 3):
    d("tick", "3")
    look += 1
    for k, (gain, lag) in cfg.items():
        if look % lag:
            continue
        c = centre(k)
        gx = 0 if c is None else max(-600, min(600, int(gain * (c - 240) * 6)))
        d(k, "do", "tilt", str(gx), str(int(math.sqrt(1e6 - gx * gx))), "0")
