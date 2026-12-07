#!/usr/bin/env python3
"""Demo mode's showcase: shell/showcase/ -> shell/generated/showcase*.inc (zlib RGB565, os/packed_image.h).

Demo mode (shell/demo.cpp) shows two kinds of 480x480 pictures. Posters: a real screen of each demo game (a host-sim
snapshot kept in shell/showcase/<game>.png), darkened at the bottom under its name, a one-line hook and "Tap to play".
Slides: "How it's made", six cards drawn here on navy in the shell's two fonts. Everything is baked in at build time,
so the board only inflates a picture; the numbers on the slides are written below, so update them here.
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
WHITE, SKY, GREEN, PINK = (255, 255, 255), (173, 227, 255), (110, 220, 140), (255, 120, 160)
YELLOW, ORANGE, LINE = (255, 214, 80), (255, 160, 40), (90, 110, 160)

# The demo games, in demo-launcher order (shell/demo.cpp DEMO_GAMES): source, title, hook.
POSTERS = [
    ("rally", "RALLY", "Hold it like a wheel. Turn to steer."),
    ("starfighter", "STAR FIGHTER", "Bank to steer, tap to fire."),
    ("tiltfc", "TILT FC", "Tilt the board to dribble and score."),
    ("pets", "PETS CLUB", "A pup to raise: walks, tricks, books."),
    ("marble", "MARBLE KICK", "Tilt the ball into the goal."),
    ("invlife", "INVISIBLE LIFE", "Tilt the trash into the right bin."),
]
# Porthole releases a week (Sunday starts) from the GitHub releases page, 2026-09-20 .. 2026-12-06.
RELEASES = [15, 3, 0, 9, 15, 15, 4, 6, 38, 20, 8, 4]


def font(size, bold=False):
    return ImageFont.truetype(str(AND if bold else ATK), size)


def ctext(d, y, s, f, fill=WHITE):
    d.text((C - d.textlength(s, font=f) / 2, y), s, font=f, fill=fill)


def poster(name, title, hook):
    im = Image.open(SRC / f"{name}.png").convert("RGBA")
    shade = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    ImageDraw.Draw(shade).rectangle((0, 318, W, W), fill=(10, 14, 30, 235))
    im = Image.alpha_composite(im, shade).convert("RGB")
    d = ImageDraw.Draw(im)
    ctext(d, 326, title, font(38, True), YELLOW)
    ctext(d, 374, hook, font(23))
    ctext(d, 408, "Tap to play", font(22, True), GREEN)
    return im


def slide(i, title, sub):
    im = Image.new("RGB", (W, W), NAVY)
    d = ImageDraw.Draw(im)
    ctext(d, 64, title, font(30, True))
    ctext(d, 104, sub, font(20), MUTED)
    for k in range(6):  # which of the six this is
        cx, r = C - 45 + k * 18, 5 if k == i else 3
        d.ellipse((cx - r, 446 - r, cx + r, 446 + r), fill=WHITE if k == i else LINE)
    return im, d


def intro():
    im, d = slide(0, "More than a console", "Games and learning, one round screen")
    rows = [
        (PINK, "13 games", "racing, football, a dog to raise"),
        (GREEN, "Learns with the kid", "times tables, reading, words"),
        (YELLOW, "Updates itself", "new versions over wifi, every week"),
        (SKY, "One round ESP32 screen", "480x480 touch, tilt, no buttons"),
    ]
    for i, (col, a, b) in enumerate(rows):
        y = 150 + i * 64
        d.ellipse((88, y + 6, 116, y + 34), fill=col)
        d.text((130, y), a, font=font(25, True), fill=WHITE)
        d.text((130, y + 31), b, font=font(19), fill=MUTED)
    return im


def adapts():
    im, d = slide(1, "It adapts to each kid", "Times Cards, one kid's 7x8 (example)")
    x0, y0, x1, y1 = 92, 150, 400, 330
    d.line((x0, y1, x1, y1), fill=MUTED, width=2)
    d.line((x0, y0, x0, y1), fill=MUTED, width=2)
    d.text((x0 - 34, y0 - 4), "6 s", font=font(17), fill=MUTED)
    d.text((x0 - 34, y1 - 16), "0 s", font=font(17), fill=MUTED)
    pts = [5.8, 5.1, 6.0, 4.2, 3.9, 3.1, 3.4, 2.4, 2.0, 1.7, 1.5, 1.4]
    right = [0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1]

    def at(i, v):
        return x0 + 12 + i * (x1 - x0 - 24) / (len(pts) - 1), y1 - v / 6.5 * (y1 - y0)

    band = [at(i, v * 1.2) for i, v in enumerate(pts)] + [at(i, v * 0.7) for i, v in reversed(list(enumerate(pts)))]
    d.polygon(band, fill=NAVY2)
    d.line([at(i, v) for i, v in enumerate(pts)], fill=SKY, width=3)
    for i, v in enumerate(pts):
        x, y = at(i, v)
        d.ellipse((x - 7, y - 7, x + 7, y + 7), fill=GREEN if right[i] else PINK)
    ctext(d, 352, "Fast and right: the card waits longer", font(20))
    ctext(d, 380, "Slow or wrong: it comes back sooner", font(20))
    return im


def teaches():
    im, d = slide(2, "It teaches", "Math, English, Ukrainian: one engine")
    skills = [("Plus and minus", 0.82, GREEN), ("Times tables", 0.58, SKY), ("English reading", 0.74, YELLOW), ("Ukrainian words", 0.41, PINK)]
    for i, (name, v, col) in enumerate(skills):
        y = 146 + i * 52
        d.text((90, y), name, font=font(21), fill=WHITE)
        d.rounded_rectangle((90, y + 28, 390, y + 42), 7, fill=NAVY2)
        d.rounded_rectangle((90, y + 28, 90 + int(300 * v), y + 42), 7, fill=col)
    d.regular_polygon((118, 380, 20), 5, fill=YELLOW, rotation=-90)
    d.text((148, 362), "Harder puzzles pay more stars", font=font(21), fill=WHITE)
    d.text((148, 388), "and the kid levels up as they go", font=font(19), fill=MUTED)
    return im


def updates():
    im, d = slide(3, "Updates over the air", f"{sum(RELEASES)} releases since late September")
    x0, base, top = 74, 330, max(RELEASES)
    for i, n in enumerate(RELEASES):
        x, h = x0 + i * 28, n / top * 170
        d.rounded_rectangle((x, base - max(h, 3), x + 21, base), 4, fill=ORANGE if n == top else SKY)
    peak = RELEASES.index(top)
    d.text((x0 + peak * 28 - 2, base - 196), str(top), font=font(18, True), fill=ORANGE)
    for i, label in ((0, "Sep"), (2, "Oct"), (6, "Nov"), (11, "Dec")):
        d.text((x0 + i * 28 - 2, base + 8), label, font=font(15), fill=MUTED)
    ctext(d, 360, "Every merge ships a beta. Stable 3 days later.", font(19))
    ctext(d, 386, "The board checks once a day by itself.", font(19), MUTED)
    return im


def loop():
    im, d = slide(4, "Play data tunes it", "Random ids, never a name")
    steps = [("Kids play", GREEN), ("Usage stats", SKY), ("Weekly review", YELLOW), ("Code change", PINK), ("Update", ORANGE)]
    cy = 268
    pos = [(C + 140 * math.cos(math.radians(-90 + i * 72)), cy + 6 + 112 * math.sin(math.radians(-90 + i * 72))) for i in range(5)]
    for i in range(5):
        d.line((*pos[i], *pos[(i + 1) % 5]), fill=LINE, width=3)
    for (x, y), (name, col) in zip(pos, steps, strict=True):
        w = d.textlength(name, font=font(17, True)) + 20
        d.rounded_rectangle((x - w / 2, y - 18, x + w / 2, y + 18), 18, fill=col)
        d.text((x - w / 2 + 10, y - 12), name, font=font(17, True), fill=NAVY)
    ctext(d, cy - 14, "Claude reads", font(18), MUTED)
    ctext(d, cy + 8, "the week", font(18), MUTED)
    return im


def make_your_own():
    im, d = slide(5, "Make your own", "Open source. Print the case.")
    qr = Image.open(SRC / "qr.png").convert("RGB")
    im.paste(qr.resize((170, 170), Image.NEAREST), (C - 85, 136))
    ctext(d, 318, "porthole.games", font(30, True), YELLOW)
    ctext(d, 358, "Written with Claude Code.", font(18))
    ctext(d, 382, "An AI playtester tries every change.", font(18))
    return im


def pictures():
    posters = [(f"POSTER_{n.upper()}", poster(n, t, h)) for n, t, h in POSTERS]
    slides = [(f"SLIDE_{i}", f()) for i, f in enumerate([intro, adapts, teaches, updates, loop, make_your_own])]
    return posters, slides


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
    posters, slides = pictures()
    head = "// Generated by tools/showcase_art.py from shell/showcase/. Do not edit.\n"
    chunks = [[]]
    for name, im in posters + slides:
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
        + "};\nstatic const PackedImage* const SLIDES[] = {"
        + ", ".join("&" + n for n, _ in slides)
        + "};\n"
    )
    return files


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--preview":
        out = Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        posters, slides = pictures()
        for name, im in posters + slides:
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
