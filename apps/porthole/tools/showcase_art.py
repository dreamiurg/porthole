#!/usr/bin/env python3
"""Demo mode's showcase: shell/showcase/ -> shell/generated/showcase*.inc (zlib RGB565, os/api/packed_image.h).

Demo mode (shell/demo.cpp) shows three kinds of 480x480 pictures. The attract loop: the brand card, then a poster a
demo game (a host-sim snapshot kept in shell/showcase/<game>.png, darkened at the bottom under its name and what the
hands do). The cards behind "What is this?": three on navy, one idea each, the last the QR code. Every picture but the
QR card carries the QR key at the bottom, and every card the orange back button; shell/demo.cpp hit-tests both.
Everything is baked in at build time, so the board only inflates a picture.
  python3 tools/showcase_art.py           regenerate
  python3 tools/showcase_art.py --check   fail if the generated files are stale
  python3 tools/showcase_art.py --preview DIR   write every picture as a PNG
Needs Pillow. A poster's source is a sim snapshot: `snap` a game screen and copy the .bmp here as a PNG.
"""

import math
import sys
import zlib
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parents[1]
SRC = HERE / "shell/showcase"
GEN = HERE / "shell/generated"
ATK = HERE / "shell/fonts/AtkinsonHyperlegible-Regular.ttf"
AND = HERE / "os/fonts/Andika-Bold.ttf"
W, C = 480, 240

NAVY, NAVY2, MUTED = (24, 40, 82), (36, 58, 112), (170, 185, 215)
WHITE, SKY = (255, 255, 255), (173, 227, 255)
YELLOW, ORANGE = (255, 214, 80), (255, 160, 40)

# The demo games, in demo-launcher order (shell/demo.cpp DEMO_GAMES): source, title, what the hands do (3 words at
# most), and how many px the screen moves up so its subject (the ship, the pup, the bins) clears the caption.
POSTERS = [
    ("rally", "RALLY", "Turn to steer", 0),
    ("starfighter", "STAR FIGHTER", "Tilt and fire", 110),
    ("rimshot", "RIMSHOT", "Turn the paddle", 0),  # its source is the whole screen shrunk, so the paddle clears it
    ("tangle", "TANGLE", "Turn and hop", 0),
    ("tiltfc", "TILT FC", "Tilt to dribble", 120),
    ("marble", "MARBLE KICK", "Tilt to score", 0),
    ("pets", "PETS CLUB", "Raise a pup", 100),
    ("invlife", "INVISIBLE LIFE", "Sort the trash", 100),
]
# The budget (read from two steps away): 10 words a picture at most, no text under
# SMALL px (3.3 mm on the 53 mm glass), a headline of 46 px or more.
SMALL = 30
# Baked-in buttons; shell/demo.cpp hit-tests the same places (QR_BTN from the generated file, ui::back's circle).
QR_BTN = (68, 134, 24, 22)  # logical x, y, w, h; written into showcase.inc for the hit test
QR_BOX = (3 * QR_BTN[0], 3 * QR_BTN[1], 3 * (QR_BTN[0] + QR_BTN[2]), 3 * (QR_BTN[1] + QR_BTN[3]))
BACK_C, BACK_R = (C, 36), 33  # the shell's orange top button (os/api/ui.cpp)


def font(size, bold=False):
    # BASIC, like the games' font tools: raqm, where a machine has it, shapes a few px differently and --check goes stale.
    return ImageFont.truetype(str(AND if bold else ATK), size, layout_engine=ImageFont.Layout.BASIC)


def chord(y0, y1):
    """The glass's width at the rows y0..y1, less a margin."""
    dy = max(abs(y0 - C), abs(y1 - C))
    return 2 * math.sqrt(max(C * C - dy * dy, 0)) - 28


def ctext(d, y, s, look):
    """Centered at row y, shrunk until it fits the round glass there; never under SMALL. look: (size, fill, bold)."""
    size, fill, bold = look
    while True:
        f = font(size, bold)
        box = d.textbbox((0, y), s, font=f)
        if box[2] - box[0] <= chord(box[1], box[3]) or size <= SMALL:
            break
        size -= 2
    assert box[2] - box[0] <= chord(box[1], box[3]), f"{s!r} does not fit the glass at y {y}"
    d.text((C - (box[0] + box[2]) / 2, y), s, font=f, fill=fill)


def qr_button(d):
    """The way to the QR card from anywhere: a yellow key with a small code on it, bottom center."""
    x0, y0, x1, y1 = QR_BOX
    d.rounded_rectangle((x0, y0, x1, y1), 12, fill=YELLOW, outline=NAVY, width=3)
    u, gx, gy = 6, C - 21, (y0 + y1) // 2 - 21  # a 7x7 code of 6 px cells
    cells = ["1110111", "1010101", "1110111", "0001000", "1110101", "1010010", "1110101"]
    for r, row in enumerate(cells):
        for c, v in enumerate(row):
            if v == "1":
                d.rectangle((gx + c * u, gy + r * u, gx + c * u + u - 1, gy + r * u + u - 1), fill=NAVY)


def back_button(d):
    (cx, cy), r = BACK_C, BACK_R
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=ORANGE, outline=(120, 60, 10), width=3)
    d.polygon([(cx - 16, cy), (cx + 2, cy - 15), (cx + 2, cy + 15)], fill=WHITE)
    d.rectangle((cx + 2, cy - 5, cx + 16, cy + 5), fill=WHITE)


def poster(name, title, action, up):
    im = Image.new("RGBA", (W, W), (10, 14, 30, 255))
    im.paste(Image.open(SRC / f"{name}.png").convert("RGBA"), (0, -up))
    shade = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    ImageDraw.Draw(shade).rectangle((0, 286, W, W), fill=(10, 14, 30, 235))
    im = Image.alpha_composite(im, shade).convert("RGB")
    d = ImageDraw.Draw(im)
    ctext(d, 288, title, (54, YELLOW, True))
    ctext(d, 352, action, (34, WHITE, True))
    qr_button(d)
    return im


def brand():
    im = Image.new("RGB", (W, W), SKY)
    d = ImageDraw.Draw(im)
    ctext(d, 132, "Porthole", (92, NAVY, True))
    ctext(d, 262, "Pick me up", (42, NAVY2, True))
    qr_button(d)
    return im


def card(lines, sub):
    """One idea: a headline of two lines (white, then yellow), and one line under it."""
    im = Image.new("RGB", (W, W), NAVY)
    d = ImageDraw.Draw(im)
    back_button(d)
    ctext(d, 112, lines[0], (52, WHITE, True))
    ctext(d, 176, lines[1], (52, YELLOW, True))
    ctext(d, 268, sub, (34, MUTED, False))
    qr_button(d)
    return im


def make_your_own():
    im = Image.new("RGB", (W, W), NAVY)
    d = ImageDraw.Draw(im)
    back_button(d)
    ctext(d, 72, "Make your own", (40, WHITE, True))
    qr = Image.open(SRC / "qr.png").convert("RGB")
    cell, quiet = 7, 3  # whole pixels a module, so a phone reads it at arm's length
    side = qr.width * cell
    d.rounded_rectangle((C - side // 2 - quiet * cell, 132, C + side // 2 + quiet * cell, 132 + side + 2 * quiet * cell), 10, fill=WHITE)
    im.paste(qr.resize((side, side), Image.NEAREST), (C - side // 2, 132 + quiet * cell))
    ctext(d, 384, "porthole.games", (36, YELLOW, True))
    return im


def pictures():
    posters = [(f"POSTER_{p[0].upper()}", poster(*p)) for p in POSTERS]
    cards = [
        ("CARD_WHAT", card(("Open source.", "Open hardware."), "Round-screen console for kids")),
        ("CARD_GROWS", card(("It gets harder", "as they get better"), "Math, reading, spelling.")),
        ("CARD_MAKE", make_your_own()),
    ]
    return [("BRAND", brand())], posters, cards


def rgb565(image):
    raw = image.convert("RGB").tobytes()
    out = bytearray()
    for i in range(0, len(raw), 3):
        r, g, b = raw[i : i + 3]
        v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
        out += bytes((v & 255, v >> 8))
    return bytes(out)


def array(name, image):
    data = zlib.compress(rgb565(image), 9)
    body = ",".join(str(b) for b in data)
    return f"static const uint8_t {name}_DATA[] = {{{body}}};\nstatic const PackedImage {name} = {{{W}, {W}, {name}_DATA, {len(data)}}};\n"


PART_LIMIT = 400_000  # source bytes per file, under the repo's 500 KB large-file check


def build():
    brands, posters, cards = pictures()
    head = "// Generated by tools/showcase_art.py from shell/showcase/. Do not edit.\n"
    chunks = [[]]
    for name, im in brands + posters + cards:
        a = array(name, im)
        if chunks[-1] and sum(map(len, chunks[-1])) + len(a) > PART_LIMIT:
            chunks.append([])
        chunks[-1].append(a)
    files = {f"showcase_part_{i}.inc": head + "".join(c) for i, c in enumerate(chunks)}
    files["showcase.inc"] = (
        head
        + "".join(f'#include "showcase_part_{i}.inc"\n' for i in range(len(chunks)))
        + "static const PackedImage* const POSTERS[] = {"
        + ", ".join("&" + n for n, _ in posters)
        + "};\nstatic const PackedImage* const CARDS[] = {"
        + ", ".join("&" + n for n, _ in cards)
        + "};\nconstexpr ui::Box QR_BTN = {"
        + ", ".join(map(str, QR_BTN))
        + "};\n"
    )
    return files


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--preview":
        out = Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        for name, im in sum(pictures(), []):
            im.save(out / f"{name.lower()}.png")
        return 0
    files = build()
    present = {p.name for p in GEN.glob("showcase*.inc")}
    if sys.argv[1:] == ["--check"]:
        if present != set(files) or any((GEN / n).read_text() != t for n, t in files.items()):
            print("shell/generated/showcase*.inc is stale: run python3 tools/showcase_art.py")
            return 1
        return 0
    GEN.mkdir(exist_ok=True)
    for n in present - set(files):
        (GEN / n).unlink()
    for n, t in files.items():
        (GEN / n).write_text(t)
    return 0


if __name__ == "__main__":
    sys.exit(main())
