#!/usr/bin/env python3
"""Invisible Life art: art/frames + art/items -> generated/art_data.inc (zlib RGB565, os/api/packed_image.h).

The backdrop is a frame of the film the game is drawn from (used with the author's permission), scaled to the round
screen with the sky carried up above it; the bin labels and the title are baked in as chunky pixel lettering like the
film's. Item pictures were generated in the film's style from one of its frames (art/items, white cut out); each is
packed on its own, fitted to SPRITE px, with KEY where it is clear (packed565 has no transparency: the game skips KEY),
and where its googly eyes go (ITEM_EYES). The bins' own eyes are found in the backdrop (BIN_EYES), so the game can
blink them and turn them to the falling item.
  python3 tools/invisible_art.py           regenerate
  python3 tools/invisible_art.py --check   fail if the header is stale
  python3 tools/invisible_art.py --preview out.png   write the play screen, items and eyes marked, as a picture
Needs Pillow.
"""

import sys
import zlib
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parents[1]
FONT = HERE.parents[1] / "os/fonts/Andika-Bold.ttf"
GEN = HERE / "generated"
SKY = (187, 193, 147)
GROUND = (124, 101, 119)
FRAME_SCALE = 0.33
FRAME_TOP = 104  # the film frame's top edge on the screen: the bins stand on y = 370
SPRITE = 100  # an item fits SPRITE x SPRITE physical px
KEY = 0xF81F  # RGB565 magenta: a clear pixel of an item
BINS = [(74, 152, "COMPOST"), (207, 285, "RECYCLE"), (339, 416, "GARBAGE")]
ITEMS = [
    "can",
    "jug",
    "jar",
    "cereal",
    "carton",
    "yogurt",
    "news",
    "banana",
    "bone",
    "pizza",
    "napkin",
    "leaves",
    "apple",
    "bag",
    "chips",
    "poop",
    "foam",
    "shred",
    "foil",
    "clamshell",
    "fork",
]


OUTLINE = (40, 32, 44)
CUT = [255 if a > 100 else 0 for a in range(256)]  # hard-edged alpha for the blown-up letters


def pixel_text(text, size, color):
    """Lettering drawn small and blown up 3x with nearest-neighbor, with a dark outline: the film's chunky labels."""
    font = ImageFont.truetype(str(FONT), size)
    l, t, r, b = font.getbbox(text)
    im = Image.new("RGBA", (r - l + 4, b - t + 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            d.text((2 - l + dx, 2 - t + dy), text, font=font, fill=OUTLINE)
    d.text((2 - l, 2 - t), text, font=font, fill=color)
    big = im.resize((im.width * 3, im.height * 3), Image.NEAREST)
    alpha = big.getchannel("A").point(CUT)
    big.putalpha(alpha)
    return big


def backdrop(title=False):
    bg = Image.new("RGB", (480, 480), SKY)
    frame = Image.open(HERE / "art/frames/bins.jpg").convert("RGB")
    frame = frame.resize((480, round(frame.height * FRAME_SCALE)), Image.LANCZOS)
    # the sky above the frame: the frame's own top row, eased into the flat sky color upward
    top = frame.crop((0, 0, 480, 1))
    for y in range(FRAME_TOP):
        k = y / FRAME_TOP
        row = Image.blend(Image.new("RGB", (480, 1), SKY), top, k)
        bg.paste(row, (0, y))
    bg.paste(frame, (0, FRAME_TOP))
    d = ImageDraw.Draw(bg)
    d.rectangle((0, FRAME_TOP + frame.height - 2, 480, 480), fill=GROUND)
    if title:
        for text, y in (("INVISIBLE", 52), ("LIFE", 100)):
            t = pixel_text(text, 15, (238, 232, 205))
            bg.paste(t, ((480 - t.width) // 2, y), t)
    else:
        for x0, x1, name in BINS:
            t = pixel_text(name, 7, (238, 232, 205))
            half = int((240**2 - (374 + t.height - 240) ** 2) ** 0.5) - 10  # the glass's half width at its bottom
            x = min(max((x0 + x1 - t.width) // 2, 240 - half), 240 + half - t.width)  # kept off the round edge
            bg.paste(t, (x, 374), t)
    return bg


def sprite(name):
    """The item fitted to SPRITE, cropped to what shows. Soft edges go onto the outline color, as the film draws them."""
    im = Image.open(HERE / f"art/items/{name}.png").convert("RGBA")
    im = im.crop(im.getbbox())
    im.thumbnail((SPRITE, SPRITE), Image.LANCZOS)
    flat = Image.new("RGBA", im.size, OUTLINE + (255,))
    flat.alpha_composite(im)
    alpha = im.getchannel("A").point(lambda a: 255 if a >= 110 else 0)
    flat.putalpha(alpha)
    return flat


def middle_run(a, w, y, cx):
    """The solid run on row y nearest the middle cx (the one over cx if any), as (x0, x1), or None for an empty row."""
    runs, start = [], None
    for x in range(w + 1):
        on = x < w and a.getpixel((x, y))
        if on and start is None:
            start = x
        elif not on and start is not None:
            runs.append((start, x - 1))
            start = None
    return min(runs, key=lambda r: (not r[0] <= cx <= r[1], abs((r[0] + r[1]) / 2 - cx)), default=None)


def eyes(im):
    """Where an item's two eyes go (x, y, half spread, radius), sprite px: on its widest solid run a little above its
    middle, so a thin fork gets small eyes on its handle and a pizza box big ones on its lid."""
    a = im.getchannel("A")
    w, h = im.size
    pts = [(x, y) for y in range(h) for x in range(w) if a.getpixel((x, y))]
    cx = sum(p[0] for p in pts) / len(pts)
    cy = sum(p[1] for p in pts) / len(pts)
    best = None
    for y in range(max(0, int(cy - 0.25 * h)), int(cy) + 1):
        found = middle_run(a, w, y, cx)
        if found is None:
            continue
        x0, x1 = found
        run = x1 - x0 + 1
        score = run - abs(y - (cy - 0.12 * h)) * 0.8
        if best is None or score > best[0]:
            best = (score, (x0 + x1) // 2, y, run)
    _, x, y, run = best
    r = max(5, min(9, run // 9))
    spread = max(r + 1, min(run // 2 - r - 2, int(1.6 * r) + 2))
    return x, y, spread, r


def bin_eyes(play):
    """Each bin's two painted eyes in the backdrop (x, y, radius) and the bin's body color beside them."""
    out = []
    for x0, x1, _ in BINS:
        white = {(x, y) for y in range(285, 330) for x in range(x0, x1) if min(play.getpixel((x, y))) > 225}
        blobs = []
        while white:  # flood fill the white blobs
            todo, blob = [white.pop()], []
            while todo:
                p = todo.pop()
                blob.append(p)
                for q in ((p[0] + 1, p[1]), (p[0] - 1, p[1]), (p[0], p[1] + 1), (p[0], p[1] - 1)):
                    if q in white:
                        white.remove(q)
                        todo.append(q)
            blobs.append(blob)
        blobs = sorted(sorted(blobs, key=len)[-2:], key=lambda b: min(p[0] for p in b))
        eyes = []
        for b in blobs:
            xs, ys = [p[0] for p in b], [p[1] for p in b]
            eyes.append(((min(xs) + max(xs)) // 2, (min(ys) + max(ys)) // 2, (max(xs) - min(xs) + 2) // 2))
        mid = (eyes[0][0] + eyes[1][0]) // 2
        body = play.getpixel((mid, (eyes[0][1] + eyes[1][1]) // 2))  # between the eyes: the bin's own color
        out.append((eyes, rgb565_word(body)))
    return out


def rgb565_word(c):
    return (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3


def rgb565(image):
    keyed = image.mode == "RGBA"
    raw = image.convert("RGBA").tobytes()
    out = bytearray()
    for i in range(0, len(raw), 4):
        v = rgb565_word(raw[i : i + 3])
        if keyed and not raw[i + 3]:
            v = KEY
        elif v == KEY:
            v = KEY - 1  # never clear by accident
        out += bytes((v & 255, v >> 8))
    return bytes(out)


def array(name, image):
    data = zlib.compress(rgb565(image), 9)
    body = ",".join(str(b) for b in data)
    return f"static const uint8_t {name}_DATA[] = {{{body}}};\nstatic const PackedImage {name} = {{{image.width}, {image.height}, {name}_DATA, {len(data)}}};\n"


PART_LIMIT = 400_000  # source bytes per file, under the repo's 500 KB large-file check


def build():
    """Return {file name: text}: art_part_N.inc chunks plus art_data.inc, which includes them."""
    play = backdrop()
    arrays = [array("PLAY", play), array("TITLE", backdrop(True))]
    sprites = [sprite(n) for n in ITEMS]
    arrays += [array("ITEM_" + n.upper(), im) for n, im in zip(ITEMS, sprites, strict=True)]
    head = "// Generated by tools/invisible_art.py from art/. Do not edit.\n"
    chunks = [[]]
    for a in arrays:
        if chunks[-1] and sum(map(len, chunks[-1])) + len(a) > PART_LIMIT:
            chunks.append([])
        chunks[-1].append(a)
    files = {f"art_part_{i}.inc": head + "".join(c) for i, c in enumerate(chunks)}
    files["art_data.inc"] = (
        head
        + "".join(f'#include "art_part_{i}.inc"\n' for i in range(len(chunks)))
        + "static const PackedImage* const ITEM_ART[] = {"
        + ", ".join("&ITEM_" + n.upper() for n in ITEMS)
        + "};\n"
        + "static const Eyes ITEM_EYES[] = {"
        + ", ".join("{{{}, {}, {}, {}}}".format(*eyes(im)) for im in sprites)
        + "};\n"
        + "static const BinFace BIN_FACES[] = {"
        + ", ".join("{{{{{{{}, {}, {}}}, {{{}, {}, {}}}}}, 0x{:04X}}}".format(*e[0], *e[1], body) for e, body in bin_eyes(play))
        + "};\n"
    )
    return files


def main():
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        bg = backdrop().convert("RGBA")
        d = ImageDraw.Draw(bg)
        for i, n in enumerate(ITEMS[:12]):
            im = sprite(n)
            x, y = 10 + (i % 6) * 78, 6 + (i // 6) * 100
            small = im.resize((im.width * 3 // 4, im.height * 3 // 4))
            bg.alpha_composite(small, (x, y))
            ex, ey, sp, r = eyes(im)
            for dx in (-sp, sp):
                cx, cy, rr = x + (ex + dx) * 3 // 4, y + ey * 3 // 4, r * 3 // 4
                d.ellipse((cx - rr, cy - rr, cx + rr, cy + rr), fill="white", outline="black")
        for e, _ in bin_eyes(backdrop()):
            for cx, cy, r in e:
                d.ellipse((cx - r, cy - r, cx + r, cy + r), outline="red")
        bg.save(sys.argv[2])
        return 0
    files = build()
    present = {p.name for p in GEN.glob("art_*.inc")}
    if sys.argv[1:] == ["--check"]:
        stale = present != set(files) or any((GEN / n).read_text() != t for n, t in files.items())
        if stale:
            print("games/invisible-life/generated/ is stale: run python3 games/invisible-life/tools/invisible_art.py")
            return 1
        return 0
    for name in present - set(files):
        (GEN / name).unlink()
    for name, text in files.items():
        (GEN / name).write_text(text)
    print(f"wrote {len(files)} files to games/invisible-life/generated ({sum(map(len, files.values())) // 1024} KiB of source)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
