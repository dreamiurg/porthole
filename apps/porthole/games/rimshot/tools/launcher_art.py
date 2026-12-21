"""The Rimshot launcher picture: the bottom of the arena, close up. The cream paddle on the rim, the ball just off it,
and an arc of bricks above with one brick breaking, on the game's dark ground.

Drawn pixel by pixel on the tile's own 38x28 grid in shell palette colors, saved 10x.
Run from apps/porthole: python3 games/rimshot/tools/launcher_art.py games/rimshot/art/launcher.png, then
python3 tools/launcher_icons.py.
"""

import math
import sys

from PIL import Image

W, H = 38, 28
GROUND, RIM, RIM_DIM = (0x16, 0x21, 0x3E), (0x5F, 0xB8, 0xF5), (0x3A, 0x3F, 0x58)
PADDLE, PADDLE_EDGE, BALL, STREAK = (0xFF, 0xF7, 0xD6), (0xE6, 0xB2, 0x7A), (0xFF, 0xF1, 0xE8), (0x83, 0x76, 0x9C)
BRICKS = [(0xE0, 0x58, 0x7A), (0xFF, 0xA3, 0x00), (0x6E, 0xE7, 0xB7), (0x29, 0xAD, 0xFF), (0xFF, 0x77, 0xA8)]
CX, CY = 19.0, -10.0  # the arena's center, above the tile: only its bottom is shown
TOPS = (2, 5, 6, 5, 2)  # five bricks of 6x5, stepping down to the middle: the bottom of the ring of bricks
BREAKING = 3  # the brick the ball just hit


def polar(x, y):
    dx, dy = x + 0.5 - CX, y + 0.5 - CY
    return math.hypot(dx, dy), math.degrees(math.atan2(dx, dy))  # angle 0 straight down, positive to the right


img = Image.new("RGB", (W, H), GROUND)
px = img.load()
for y in range(H):
    for x in range(W):
        r, a = polar(x, y)
        if 35.5 <= r < 37.5:
            px[x, y] = RIM if r >= 36.5 else RIM_DIM  # the rim, its inner edge dimmer
        elif 32 <= r < 35.5 and abs(a) < 16:
            px[x, y] = PADDLE if r >= 33 else PADDLE_EDGE  # the paddle rides the rim
for i, top in enumerate(TOPS):
    if i != BREAKING:
        for y in range(top, top + 5):
            for x in range(1 + 7 * i, 7 + 7 * i):
                px[x, y] = BRICKS[i]
# the breaking brick: two shards left in place, three chips flying off
for x, y in ((22, 8), (23, 8), (22, 9), (23, 9), (24, 9), (26, 6), (26, 7), (26, 8), (27, 8)):
    px[x, y] = BRICKS[BREAKING]
for (x, y), c in (((24, 4), BRICKS[BREAKING]), ((29, 10), BRICKS[BREAKING]), ((21, 4), BALL)):
    px[x, y] = c
# the ball, just off the paddle and flying up and right at that brick, a short streak behind it
for x, y in ((14, 21), (15, 20), (16, 19), (15, 21), (16, 20), (17, 19), (17, 18)):
    px[x, y] = STREAK
for y in range(6):
    for x in range(6):
        if (x in (0, 5)) + (y in (0, 5)) < 2:
            px[17 + x, 12 + y] = BALL
img.resize((W * 10, H * 10), Image.NEAREST).save(sys.argv[1])
