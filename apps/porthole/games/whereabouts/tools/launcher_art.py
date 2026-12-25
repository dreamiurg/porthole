"""The Whereabouts launcher picture: a globe that fills the tile, one country lit, a pin in it.

Drawn pixel by pixel on the tile's own 38x28 grid in shell palette colors, saved 10x.
Run from apps/porthole: python3 games/whereabouts/tools/launcher_art.py games/whereabouts/art/launcher.png, then
python3 tools/launcher_icons.py.
"""

import sys

from PIL import Image

INKS = {
    ".": (0x1D, 0x2B, 0x53),  # night behind the globe
    "~": (0x29, 0xAD, 0xFF),  # sea
    "g": (0x00, 0xE4, 0x36),  # land
    "d": (0x00, 0x87, 0x51),
    "y": (0xFF, 0xEC, 0x27),  # the country to find
    "w": (0xFF, 0xF1, 0xE8),
    "r": (0xFF, 0x00, 0x4D),  # the pin
    "k": (0x1D, 0x2B, 0x53),
}
W, H = 38, 28
CX, CY, R = 19, 15, 16.5
LAND = (  # x0, y0, x1, y1, ink: blocky continents, x1 and y1 exclusive
    (4, 6, 12, 10, "g"), (6, 10, 11, 13, "g"), (8, 13, 10, 15, "g"), (9, 16, 14, 21, "d"), (10, 21, 13, 25, "d"),
    (20, 4, 33, 9, "g"), (19, 9, 24, 12, "g"), (28, 9, 34, 14, "g"), (30, 14, 32, 17, "g"), (30, 20, 34, 24, "d"),
)  # fmt: skip

img = Image.new("RGB", (W, H), INKS["."])
px = img.load()


def on_globe(x, y):
    return (x + 0.5 - CX) ** 2 + (y + 0.5 - CY) ** 2 <= R * R


def put(x, y, ink):
    if 0 <= x < W and 0 <= y < H and on_globe(x, y):
        px[x, y] = INKS[ink]


def rect(x0, y0, x1, y1, ink):
    for y in range(y0, y1):
        for x in range(x0, x1):
            put(x, y, ink)


rect(0, 0, W, H, "~")
for x0, y0, x1, y1, ink in LAND:
    rect(x0, y0, x1, y1, ink)
COUNTRY = ((16, 16, 28, 19), (18, 19, 30, 22), (20, 22, 27, 25))  # steps, so it reads as a coast and not a box
for x0, y0, x1, y1 in COUNTRY:  # the lit country's white border, then the country
    rect(x0 - 1, y0 - 1, x1 + 1, y1 + 1, "w")
for box in COUNTRY:
    rect(*box, "y")
PIN = (" kkkkk ", "krrrrrk", "krwwrrk", "krwwrrk", "krrrrrk", " krrrk ", "  krk  ", "   k   ")
for y, row in enumerate(PIN):
    for x, ink in enumerate(row):
        if ink != " ":
            put(19 + x, 11 + y, ink)
img.resize((W * 10, H * 10), Image.NEAREST).save(sys.argv[1])
