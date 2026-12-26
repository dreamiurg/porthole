#!/usr/bin/env python3
"""Rally's raster art: Codex images in art/*.png -> pictures.h and skyline<N>.h (RGB565, CLEAR = transparent).

One header per skyline keeps every generated file under the repository's 500 KB large-file hook.

Every PNG came from Codex's built-in image generator with both approved reference boards attached
(docs/superpowers/specs/porthole-racing/assets/reference/: Style 2 panels 2A-2D and the four-track
showcase), asked to match that style exactly, on a flat #00FF00 (or #FF00FF) key. PROMPTS below keeps
each asset's description; the shared preamble is in apps/porthole/docs/racing/art.md.

Each output cell takes the most common colour among its source pixels (within the most common 4-bit-per-channel
bucket, so noise does not split a flat area), never an average, which would invent colours; a cell that is mostly key
is transparent. Then each palette group (a track's backdrop, props and obstacle; the cars, pickups and clouds every
track shares) is reduced to one palette by a median cut whose entries are each box's most common colour, and every
picture is stored as 1-byte indices into its group's palette (0 = transparent), the backdrops zlib-packed. Backdrops
are first pulled toward their track's low sky, so the far layer is paler and lower in contrast than the road (docs/pixel-art.md, depth from
layers). Integer math only, so --check is byte-identical on every machine. The car is drawn by hand (CAR_FRAMES, read
pixel for pixel, its colours kept exact); rivals and the garage's paints are it with the body ramp swapped for their
own hue; the garage's stripes are bit masks over its body, one set per frame. Needs Pillow.
  python3 games/racing/tools/pictures.py           regenerate the headers
  python3 games/racing/tools/pictures.py --check   fail if any header is stale
"""

import colorsys
import functools
import sys
import zlib
from collections import Counter
from pathlib import Path

from PIL import Image

GAME = Path(__file__).resolve().parents[1]
GREEN, MAGENTA = "g", "m"
# (name, source, max w, max h, key): sizes in art pixels; the game draws them 2 panel px per art px at the player's depth.
# The car is drawn by hand on its own grid (art/car*.png, 34x28, transparent outside it) and read pixel for pixel:
# straight, then leaning into a left and a right turn (render.cpp picks one from the steering).
CAR_FRAMES = ("car.png", "car_left.png", "car_right.png")
FRAME_SUFFIX = ("", "_L", "_R")
SPRITES = (
    ("BOOST", "boost.png", 20, 20, MAGENTA),
    ("ROCKET", "rocket.png", 20, 20, GREEN),
    ("MISSILE", "missile.png", 10, 14, GREEN),
    ("PUFF", "puff.png", 18, 14, GREEN),
    ("ROCK", "rock.png", 28, 22, GREEN),
    ("CRATES", "crates.png", 28, 24, GREEN),
    ("SNOWBLOCK", "snowblock.png", 30, 20, GREEN),
    ("BARRIER", "barrier.png", 30, 20, GREEN),
    ("CACTUS", "cactus.png", 22, 46, MAGENTA),
    ("SPIRE", "spire.png", 24, 56, GREEN),
    ("PYLON", "pylon.png", 26, 64, GREEN),
    ("DRUMS", "drums.png", 30, 26, GREEN),
    ("PINE", "pine.png", 30, 56, MAGENTA),
    ("CHEVRON", "chevron.png", 28, 32, GREEN),
    ("LAMP", "lamp.png", 22, 64, GREEN),
    ("NEON", "neon.png", 28, 46, GREEN),
    ("CLOUDS", "clouds.png", 150, 50, MAGENTA),
)
BACKDROPS = (("BG0", "bg_desert.png"), ("BG1", "bg_industrial.png"), ("BG2", "bg_snow.png"), ("BG3", "bg_night.png"))  # skyline<N>.h
BACKDROP_W = 320  # 640 panel px at 2x; the game mirrors it to tile
HAZE = (0xF6D9A8, 0xFFA040, 0xD8ECFF, 0x4A2482)  # the air each track fades into: sand haze, then its low sky (art.py)
HAZE_PCT = (28, 12, 16, 28)  # how far each backdrop is pulled toward its haze: less where the haze is a strong colour
TRACK_COLOURS, KIT_COLOURS = 64, 128  # palette sizes: a track's scenery; the cars (twelve paints), pickups, clouds
RIVAL_HUES = (0.60, 0.13, 0.33)  # blue, gold, green
# The kid's paints (garage.h PAINT_NAME order; Red is CAR0): the same body recolor as the rivals, by
# (hue, saturation scale, lightness scale, lightness lift). Blue and Gold are the rivals' own hues (that rival then
# drives stock red).
PAINTS = (
    ("BLUE", (0.60, 1.0, 1.0, 0.0)),
    ("LIME", (0.24, 1.0, 1.0, 0.06)),
    ("PURPLE", (0.78, 0.9, 1.0, 0.0)),
    ("PINK", (0.92, 0.9, 1.0, 0.12)),
    ("WHITE", (0.60, 0.05, 0.35, 0.62)),
    ("BLACK", (0.65, 0.12, 0.45, 0.0)),
    ("GOLD", (0.13, 1.0, 1.0, 0.0)),
    ("CHROME", (0.56, 0.35, 1.5, 0.02)),
)


def keyed(p, key):
    r, g, b = p
    return g > r + 60 and g > b + 60 if key == GREEN else r > g + 60 and b > g + 60 and abs(r - b) < 90


def rgb565(r, g, b):
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def bbox(img, key):
    px = img.load()
    xs, ys = [], []
    for y in range(0, img.height, 2):
        for x in range(0, img.width, 2):
            if not keyed(px[x, y], key):
                xs.append(x)
                ys.append(y)
    return min(xs), min(ys), max(xs) + 2, max(ys) + 2


def cell(px, xs, ys, key):
    pixels = [px[x, y] for y in ys for x in xs]
    solid = [p for p in pixels if not keyed(p, key)]
    if len(solid) * 2 < len(pixels):
        return None
    bucket = Counter((r >> 4, g >> 4, b >> 4) for r, g, b in solid).most_common(1)[0][0]
    chosen = Counter(p for p in solid if (p[0] >> 4, p[1] >> 4, p[2] >> 4) == bucket)
    return min(chosen, key=lambda p: (-chosen[p], p))  # the most common colour; ties by value, so it is stable


def grid(img, box, w, h, key):
    x0, y0, x1, y1 = box
    px = img.load()
    out = []
    for gy in range(h):
        ys = range(y0 + gy * (y1 - y0) // h, max(y0 + gy * (y1 - y0) // h + 1, y0 + (gy + 1) * (y1 - y0) // h))
        row = []
        for gx in range(w):
            xs = range(x0 + gx * (x1 - x0) // w, max(x0 + gx * (x1 - x0) // w + 1, x0 + (gx + 1) * (x1 - x0) // w))
            row.append(cell(px, xs, ys, key))
        out.append(row)
    return out


def fit(box, mw, mh):
    bw, bh = box[2] - box[0], box[3] - box[1]
    if bw * mh >= bh * mw:
        return mw, max(1, (bh * mw + bw // 2) // bw)
    return max(1, (bw * mh + bh // 2) // bh), mh


def sprite(source, mw, mh, key):
    img = Image.open(GAME / "art" / source).convert("RGB")
    box = bbox(img, key)
    w, h = fit(box, mw, mh)
    return grid(img, box, w, h, key)


def drawn(source):
    img = Image.open(GAME / "art" / source).convert("RGBA")
    return [[img.getpixel((x, y))[:3] if img.getpixel((x, y))[3] else None for x in range(img.width)] for y in range(img.height)]


def backdrop(source, haze, pct):
    img = Image.open(GAME / "art" / source).convert("RGB")
    h = (img.height * BACKDROP_W + img.width // 2) // img.width
    rows = grid(img, (0, 0, img.width, img.height), BACKDROP_W, h, GREEN)
    while rows and all(c is None for c in rows[0]):  # empty sky above the tallest peak
        rows.pop(0)
    hz = (haze >> 16 & 255, haze >> 8 & 255, haze & 255)
    return [[None if p is None else tuple((v * (100 - pct) + w * pct) // 100 for v, w in zip(p, hz, strict=True)) for p in row] for row in rows]


def spread(box, k):
    return max(c[k] for c, _ in box) - min(c[k] for c, _ in box)


def median_cut(counts, n):
    """At most n colours for a Counter of colours: split the box with the widest channel at its weighted median until
    there are n boxes; each box keeps its most common colour (a colour of the art, never a mean)."""
    boxes = [sorted(counts.items())]
    while len(boxes) < n:
        i = max(range(len(boxes)), key=lambda j: (max(spread(boxes[j], k) for k in range(3)), -j))
        k = max(range(3), key=lambda k: (spread(boxes[i], k), -k))
        if spread(boxes[i], k) == 0:
            break
        box = sorted(boxes[i], key=lambda e: (e[0][k], e[0]))
        half, run, cut = sum(w for _, w in box) // 2, 0, 1
        for j, (_, w) in enumerate(box[:-1]):
            run += w
            cut = j + 1
            if run >= half:
                break
        boxes[i : i + 1] = [box[:cut], box[cut:]]
    return sorted(min(b, key=lambda e: (-e[1], e[0]))[0] for b in boxes)


def snap(group, n, keep=()):
    """(palette, {name: rows of indices}) for pictures {name: rows of colours} that share one palette; index 0 is
    transparent, so colours start at 1. The colours in keep stay exact; the rest are cut down to fill the palette, and
    each colour goes to its nearest palette entry (RGB weighted 2:4:3)."""
    keep = set(keep)
    rest = Counter(p for rows in group.values() for row in rows for p in row if p is not None and p not in keep)
    palette = sorted(keep | set(median_cut(rest, n - len(keep))))

    @functools.cache
    def pick(p):
        return 1 + min(range(len(palette)), key=lambda i: (sum(w * (a - b) ** 2 for w, a, b in zip((2, 4, 3), p, palette[i], strict=True)), i))

    return palette, {name: [[0 if p is None else pick(p) for p in row] for row in rows] for name, rows in group.items()}


# The car's body ramp, dark to light (docs/pixel-art.md, one palette): (hue turn in degrees, lightness, saturation).
# Shadows turn toward blue, lights toward yellow, so every paint keeps the hue shift. art/car*.png are painted in
# STOCK, the red ramp; every other colour on them (glass, tires, lamps) stays as drawn.
BODY_RAMP = ((-22, 0.18, 0.62), (-10, 0.33, 0.72), (0, 0.48, 0.85), (12, 0.60, 0.95), (26, 0.74, 1.0))


def toward(deg, goal, step):
    """deg turned at most step degrees toward goal, the short way round."""
    gap = (goal - deg + 180) % 360 - 180
    return (deg + max(-step, min(step, gap))) % 360


def body_ramp(hue, sat_k=1.0, light_k=1.0, lift=0.0):
    out = []
    for turn, light, sat in BODY_RAMP:
        h = toward(hue * 360, 240 if turn < 0 else 60, abs(turn))
        rgb = colorsys.hls_to_rgb(h / 360, min(0.95, light * light_k + lift), min(1.0, sat * sat_k))
        out.append(tuple(round(v * 255) for v in rgb))
    return out


STOCK = body_ramp(0.0)


def recolor(rows, hue, sat_k=1.0, light_k=1.0, lift=0.0):
    swap = dict(zip(STOCK, body_ramp(hue, sat_k, light_k, lift), strict=True))
    return [[swap.get(p, p) for p in row] for row in rows]


# Stripes (garage.h STRIPE_NAME order from 1): a bit per car pixel, row-major, set only on the body's paint, so a stripe
# never covers glass, lights or tires. render.cpp colors the set pixels by the paint under them.
# Each shape gets the body's left and right ends on that row of the straight car; a leaning frame takes the straight
# car's stripe, each row moved as far as that row of the car moved.
def racing_stripe(x, y, left, right):
    return abs(x * 2 - left - right) in range(3, 8)


FLAME_REACH = (3, 7, 10, 5, 9, 12, 6, 10, 7, 4, 2)  # rows 12..22, the lower body: tongues from both sides inward


def flames(x, y, left, right):
    side = min(x - left, right - x)
    return 12 <= y < 12 + len(FLAME_REACH) and side < FLAME_REACH[y - 12]


BOLT = (10, 9, 8, 7, 6, 10, 9, 8, 7, 6, 5)  # rows 12..22: a zigzag bolt on each flank


def lightning(x, y, left, right):
    side = min(x - left, right - x)
    return 12 <= y < 12 + len(BOLT) and BOLT[y - 12] - 2 <= side <= BOLT[y - 12]


STRIPES = (("RACING", racing_stripe), ("FLAMES", flames), ("LIGHTNING", lightning))


def moved(a, b, last):
    """How far row b is row a moved sideways: the shift that lines up the most pixels, on a tie the nearest to last
    (the row above's), as a plain row lines up equally well at more than one."""
    return max(range(-3, 4), key=lambda d: (sum(p is not None and 0 <= x + d < len(b) and b[x + d] == p for x, p in enumerate(a)), -abs(d - last)))


def mask(rows, shape, straight):
    bits, d = [], 0
    for y, (row, ref) in enumerate(zip(rows, straight, strict=True)):
        xs = [x for x, p in enumerate(ref) if p in STOCK] or [0]
        d = moved(ref, row, d)
        bits += [int(0 <= x - d < len(ref) and p in STOCK and ref[x - d] in STOCK and shape(x - d, y, xs[0], xs[-1])) for x, p in enumerate(row)]
    data = [sum(bits[i + k] << k for k in range(8) if i + k < len(bits)) for i in range(0, len(bits), 8)]
    return data


def emit_mask(name, data):
    return [f"inline constexpr uint8_t {name}[] = {{{','.join(f'0x{b:02X}' for b in data)}}};"]


def emit_palette(name, palette):
    data = ",".join(f"0x{rgb565(*p):04X}" for p in palette)
    return [f"inline constexpr uint16_t {name}[] = {{0,{data}}};  // [0] unused: transparent"]


def emit(name, rows, palette, same=None):
    """A picture; same: an earlier one with the same pixels, whose array it shares (a rival in a paint's colour)."""
    data = ",".join(str(p) for row in rows for p in row)
    px = f"{same}_PX" if same else f"{name}_PX"
    return [f"inline constexpr uint8_t {px}[] = {{{data}}};"] * (not same) + [
        f"inline constexpr Pic {name}{{{len(rows[0])},{len(rows)},{px},{palette}}};",
    ]


def emit_packed(name, rows, palette):
    """A backdrop: the biggest pictures, zlib-packed (render.cpp unpacks a track's when it is first shown)."""
    raw = bytes(p for row in rows for p in row)
    data = zlib.compress(raw, 9)
    return [
        f"inline constexpr uint8_t {name}_PX[] = {{{','.join(map(str, data))}}};",
        f"inline constexpr Skyline {name}{{{len(rows[0])},{len(rows)},{{{name}_PX,{len(data)},{len(raw)}}},{palette}}};",
    ]


PREAMBLE = "// AUTO-GENERATED by tools/pictures.py from art/*.png. Edit the PNGs or the generator, never this file."


TRACK_PICS = (("CACTUS", "SPIRE", "ROCK"), ("PYLON", "DRUMS", "CRATES"), ("PINE", "CHEVRON", "SNOWBLOCK"), ("LAMP", "NEON", "BARRIER"))


@functools.cache
def pictures():
    """(kit palette, kit pictures, [(track palette, track pictures)]): every picture as rows of palette indices."""
    raw = {name: sprite(source, mw, mh, key) for name, source, mw, mh, key in SPRITES}
    kit = {n: r for n, r in raw.items() if not any(n in t for t in TRACK_PICS)}
    cars = {}
    for suffix, source in zip(FRAME_SUFFIX, CAR_FRAMES, strict=True):
        car = cars[f"CAR0{suffix}"] = drawn(source)
        for name, look in PAINTS:
            cars[f"PAINT_{name}{suffix}"] = recolor(car, *look)
        for i, hue in enumerate(RIVAL_HUES):
            cars[f"CAR{i + 1}{suffix}"] = recolor(car, hue)
    kit.update(cars)
    keep = {p for rows in cars.values() for row in rows for p in row if p is not None}
    tracks = []
    for i, (_, source) in enumerate(BACKDROPS):
        group = {f"BG{i}": backdrop(source, HAZE[i], HAZE_PCT[i]), **{n: raw[n] for n in TRACK_PICS[i]}}
        tracks.append(snap(group, TRACK_COLOURS))
    return (*snap(kit, KIT_COLOURS, keep), tracks)


def skyline(i):
    palette, rows = pictures()[2][i]
    return "\n".join(
        [
            PREAMBLE,
            "#pragma once",
            '#include "pic.h"',
            "namespace racing::pic {",
            *emit_palette(f"PAL_TRACK{i}", palette),
            *emit_packed(f"BG{i}", rows[f"BG{i}"], f"PAL_TRACK{i}"),
            "}  // namespace racing::pic",
            "",
        ]
    )


def header():
    kit_palette, kit, tracks = pictures()
    lines = [PREAMBLE, "#pragma once", '#include "pic.h"']
    lines += [f'#include "skyline{i}.h"' for i in range(len(BACKDROPS))]
    lines += ["namespace racing::pic {"]
    lines += emit_palette("PAL_KIT", kit_palette)
    seen = {}
    for name in kit:
        key = str(kit[name])
        lines += emit(name, kit[name], "PAL_KIT", seen.get(key))
        seen.setdefault(key, name)
    for i, (_, rows) in enumerate(tracks):
        for name in TRACK_PICS[i]:
            lines += emit(name, rows[name], f"PAL_TRACK{i}")

    def colours(name):
        return [[None if p == 0 else kit_palette[p - 1] for p in row] for row in kit[name]]

    for s in FRAME_SUFFIX:
        for name, shape in STRIPES:
            lines += emit_mask(f"STRIPE_{name}{s}", mask(colours(f"CAR0{s}"), shape, colours("CAR0")))

    def table(f):
        return "{" + ", ".join(f(s) for s in FRAME_SUFFIX) + "}"

    frames, n = len(FRAME_SUFFIX), len(PAINTS) + 1
    lines += [
        "// By frame: straight, leaning left, leaning right.",
        f"inline constexpr const Pic* PAINT[{frames}][{n}] = " + table(lambda s: "{" + ", ".join([f"&CAR0{s}"] + [f"&PAINT_{p}{s}" for p, _ in PAINTS]) + "}") + ";",
        f"inline constexpr const uint8_t* STRIPE[{frames}][{len(STRIPES) + 1}] = "
        + table(lambda s: "{" + ", ".join(["nullptr"] + [f"STRIPE_{p}{s}" for p, _ in STRIPES]) + "}")
        + ";  // a bit per car pixel",
        f"inline constexpr const Pic* CAR[{frames}][4] = " + table(lambda s: "{" + ", ".join(f"&CAR{i}{s}" for i in range(4)) + "}") + ";",
        "inline constexpr const Pic* PICKUP[2] = {&BOOST, &ROCKET};",
        "inline constexpr const Pic* OBSTACLE[4] = {&ROCK, &CRATES, &SNOWBLOCK, &BARRIER};",
        "inline constexpr const Pic* PROP[4][2] = {{&CACTUS, &SPIRE}, {&PYLON, &DRUMS}, {&PINE, &CHEVRON}, {&LAMP, &NEON}};",
        "inline constexpr const Skyline* BACKDROP[4] = {&BG0, &BG1, &BG2, &BG3};",
        "}  // namespace racing::pic",
        "",
    ]
    return "\n".join(lines)


def outputs():
    yield GAME / "pictures.h", header()
    for i in range(len(BACKDROPS)):
        yield GAME / f"skyline{i}.h", skyline(i)


def main():
    check = "--check" in sys.argv[1:]
    for path, text in outputs():
        if not check:
            path.write_text(text, encoding="utf-8")
            print(f"wrote {path.relative_to(GAME.parents[1])}")
        elif not path.exists() or path.read_text(encoding="utf-8") != text:
            sys.exit(f"{path.name} out of date: run games/racing/tools/pictures.py")
    if check:
        print("racing pictures up to date")


if __name__ == "__main__":
    main()
