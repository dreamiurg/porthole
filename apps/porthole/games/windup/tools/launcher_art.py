"""The Windup launcher picture: the red tin robot's face, its key above, inside the brass ring of the program's slots.

Drawn pixel by pixel on the tile's own 38x28 grid in shell palette colors, saved 10x.
Run from apps/porthole: python3 games/windup/tools/launcher_art.py games/windup/art/launcher.png, then
python3 tools/launcher_icons.py.
"""

import math
import sys

from PIL import Image

W, H = 38, 28
BENCH, RING, RING_D = (0x7A, 0x4B, 0x2A), (0xFF, 0xA3, 0x00), (0xE6, 0xB2, 0x7A)
CREAM, RED, WHITE, INK = (0xFF, 0xF7, 0xD6), (0xE0, 0x3C, 0x3C), (0xFF, 0xFF, 0xFF), (0x3B, 0x26, 0x1A)
TILES = ((0x2E, 0x7D, 0x5B), (0xFF, 0x77, 0xA8), (0x29, 0xAD, 0xFF))

img = Image.new("RGB", (W, H), BENCH)
px = img.load()


def disc(cx, cy, r, c):
    for y in range(H):
        for x in range(W):
            if math.hypot(x + 0.5 - cx, y + 0.5 - cy) <= r:
                px[x, y] = c


def rect(x0, y0, x1, y1, c):  # x1, y1 exclusive
    for y in range(y0, y1):
        for x in range(x0, x1):
            px[x, y] = c


disc(19, 14, 18.5, RING)  # the ring runs off the top and bottom of the tile: the face stays big
disc(19, 14, 13.2, RING_D)
disc(19, 14, 12.4, CREAM)
for i, (x, y) in enumerate(((3, 14), (35, 14), (31, 5), (7, 5), (31, 23), (7, 23))):
    disc(x, y, 2.3, TILES[i % 3])
rect(18, 3, 20, 7, INK)  # the key
rect(15, 2, 23, 4, INK)
rect(11, 7, 27, 22, RED)  # the head, its corners cut
for x, y in ((11, 7), (26, 7), (11, 21), (26, 21)):
    px[x, y] = CREAM
rect(9, 11, 11, 17, INK)  # ears
rect(27, 11, 29, 17, INK)
for x in (13, 20):
    rect(x, 10, x + 5, 15, WHITE)
    rect(x + 2, 11, x + 4, 14, INK)
rect(15, 18, 23, 20, WHITE)  # a grin of tin teeth
for x in (17, 20):
    rect(x, 18, x + 1, 20, INK)
img.resize((W * 10, H * 10), Image.NEAREST).save(sys.argv[1])
