"""Compile backgrounds at logical resolution and portraits with swappable scarf inks.
The board draws straight from flash into the panel, with no asset cache or decoder.
"""

import math
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1] / "shell"
ART = ROOT / "harbor"
GEN = ROOT / "generated"
# Centers and radii of the painted disks in crew.png, in reading order.
CREW = [(x, y, 164) for y in (187, 542, 897) for x in (185, 543, 902, 1261)]


def palette(image, n):
    colors = image.getpalette() or []
    colors.extend([0] * (n * 3 - len(colors)))
    return [(r >> 3) << 11 | (g >> 2) << 5 | b >> 3 for r, g, b in zip(colors[::3], colors[1::3], colors[2::3], strict=True)]


def numbers(values):
    return "{" + ",".join(map(str, values)) + "}"


def cloth(i, hsv, x, y):
    h, s, v = hsv
    # Hue intervals in Pillow's 0..255 scale, below the chin only.
    lo, hi, start = (
        (-14, 5, 60),
        (13, 38, 67),
        (117, 147, 63),
        (179, 221, 60),
        (106, 147, 61),
        (-14, 5, 66),
        (12, 40, 64),
        (171, 215, 62),
        (-14, 5, 60),
        (110, 145, 64),
        (12, 39, 64),
        (175, 213, 62),
    )[i]
    # The otter has golden fur right above the knot and a paw resting on it.
    if i == 1 and (y >= 84 + abs(x - 54) // 2 or (30 < x < 78 and y < 73 and h < 24)):
        return False
    return y >= start and s > 100 and v > 22 and lo <= (h - 256 if h > 235 else h) <= hi


def spans(size):
    # A source row covers its entire height when scaled. Keep one extra pixel for fixed-point rounding.
    r = size // 2
    for y in range(-r, r):
        near = min(abs(y), abs(y + 1))
        yield min(r, math.ceil(math.sqrt(r * r - near * near)) + 1)


def row_centers(size, name):
    centers, start = [], 0
    for half in spans(size):
        centers.append(start + half)
        start += half * 2
    return [f"constexpr int16_t {name}_X[] = " + numbers(centers) + ";", f"constexpr int {name}_BYTES = {start};"]


def badge(im, size, i=None):
    rgb = im.resize((size, size), Image.Resampling.LANCZOS)
    colors = 112 if i is not None else 96
    indexed = rgb.quantize(colors)
    px = bytearray(indexed.tobytes())
    if i is not None:
        for k, hsv in enumerate(rgb.convert("HSV").get_flattened_data()):
            if cloth(i, hsv, k % size * 100 // size, k // size * 100 // size):
                px[k] = 112 + hsv[2] // 16
        assert sum(1 for color in px if color >= 112) > size * size // 30
    rows = []
    for y, half in enumerate(spans(size)):
        mid = y * size + size // 2
        rows.append(",".join(map(str, px[mid - half : mid + half])) + ",")
    return ["{" + numbers(palette(indexed, colors)) + ",{", *rows, "}},"]


def scene(src):
    # Each visible 16px block has a local RGB565 palette and two pixels per byte.
    images = {s: src.resize((480 // s, 480 // s), Image.Resampling.LANCZOS) for s in (2, 3)}
    blocks, bands = [], []
    top = 0
    while top < 480:
        scale = 2 if 48 <= top < 144 else 3  # keep the curved lettering sharp
        im = images[scale]
        r, y = im.width // 2, top // scale
        dy = max(0, r - (y + 16), y - r)
        edge = (r - math.ceil(math.sqrt(r * r - dy * dy))) // 16
        bands.append(numbers((scale, edge, im.width // 16 - edge * 2)))
        top += 16 * scale
        for x in range(edge * 16, im.width - edge * 16, 16):
            tile = im.crop((x, y, x + 16, y + 16)).quantize(16)
            px = tile.tobytes()
            packed = numbers(a * 16 + b for a, b in zip(px[::2], px[1::2], strict=True))
            blocks.append("{" + numbers(palette(tile, 16)) + "," + packed + "},")
    assert top == 480
    return ["{", *blocks, "},"], bands


def games():
    # Permanent app IDs in reading order on games.png. Spools has its own round reel.
    ids = (2, 20, 13, 19, 16, 8, 3, 1, 6, 5, 10, 14, 11, 7, 15, 4, 12, 9, 18, 21)
    centers = [(x, y) for y in (143, 421, 699, 978) for x in (140, 418, 698, 974, 1254)]
    sheet = Image.open(ART / "games.png").convert("RGB")
    icons = {k: sheet.crop((x - 130, y - 130, x + 130, y + 130)) for k, (x, y) in zip(ids, centers, strict=True)}
    icons[17] = Image.open(ROOT.parent / "addons/spools/art/launcher.png").convert("RGB").crop((4, 14, 256, 266))
    icons[22] = Image.open(ROOT.parent / "games/whereabouts/art/launcher.png").convert("RGB").crop((50, 0, 330, 280))
    states = Image.open(ROOT.parent / "games/fifty/art/launcher.png").convert("RGB")
    icons[23] = Image.new("RGB", (380, 380), states.getpixel((0, 0)))  # from sea to sea, so the whole country shows
    icons[23].paste(states, (0, 60))
    icons[25] = Image.open(ROOT.parent / "games/goldwake/art/launcher.png").convert("RGB")
    icons[24] = Image.open(ROOT.parent / "games/lemon-lane/art/launcher.png").convert("RGB")
    return [line for k in range(1, len(icons) + 1) for line in badge(icons[k], 42)]


def build():
    sky = Image.open(ART / "skies.png").convert("RGB")
    sources = [sky.crop((x + 5, 5, x + 715, 715)) for x in (0, 724, 1448)]
    sources.append(Image.open(ART / "deck.png").convert("RGB"))
    for i, src in enumerate(sources):
        lines, bands = scene(src)
        yield f"scene{i}", lines
        if not i:
            yield (
                "edges",
                [
                    "constexpr Band BANDS[] = " + numbers(bands) + ";",
                    f"constexpr int BLOCKS = {len(lines) - 2};",
                    *row_centers(56, "FACE"),
                    *row_centers(42, "GAME"),
                ],
            )
    yield "games", games()
    crew = Image.open(ART / "crew.png").convert("RGB")
    faces = [badge(crew.crop((x - r, y - r, x + r, y + r)), 56, i) for i, (x, y, r) in enumerate(CREW)]
    yield "faces", [line for face in faces for line in face]


def main():
    for name, lines in build():
        file = GEN / f"harbor_{name}.inc"
        text = "// Generated by tools/harbor_art.py.\n" + "\n".join(lines) + "\n"
        if "--check" in sys.argv:
            if not file.exists() or text != file.read_text():
                sys.exit(f"Stale {file.name}. Run tools/harbor_art.py")
        else:
            file.write_text(text)


if __name__ == "__main__":
    main()
