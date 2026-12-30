#!/usr/bin/env python3
"""Measure screenshots against each game's pixel-art look (docs/pixel-art.md). Report only: it never fails a run.

For a pixel-art game (grid > 0 in LOOKS) an RGB565 screenshot of the 480x480 panel is checked for two things:
  colours  distinct colours on the glass, against the game's palette cap (0 = no cap)
  grid     the share of art pixels (grid x grid blocks of panel pixels) that are one flat colour; below 100 %
           something on the screen is not on the art grid: native text, a smooth scale, a blend, mixed pixel sizes
A game drawn at native resolution (grid 0) is not pixel art: only its palette cap, if it has one, is checked.

  python3 tools/pixel_audit.py "Pets Club" build/host/a.bmp build/host/b.bmp
`make playtest` runs it on every `snap` and adds a "Pixel art" section to build/playtest/report.md.
"""

import functools
import sys

from PIL import Image, ImageChops, ImageDraw

# By App::name() ("shell" for the shell's own screens): (grid, cap). grid: panel px per art px, 0 = drawn at native
# resolution, not pixel art. cap: colours a screen may show, 0 = not checked. docs/pixel-art.md gives the reasons.
LOOKS = {
    "shell": (0, 0),  # native harbor, wheel, log, avatar editor and grown-ups' menu
    "Pets Club": (3, 32),  # indexed screens pass by construction; its rgb565 ones carry native Ukrainian words
    "Spooky": (3, 19),  # its own table (render.cpp)
    "Dawn": (3, 32),  # includes the shell's home sign
    "Star Fighter": (3, 24),  # tools/art.py
    "Sand Jar": (3, 0),  # grains lit at runtime, an approved exception
    "Toy Town": (2, 0),  # 240 px scenes, 64 colours per source image: the doll and text on top exceed it on screen
    "Kingdom": (2, 0),  # 240x120 scenes, colours kept on purpose
    "Rally": (0, 0),
    "Biscuit": (0, 0),
    "Island": (0, 0),  # native scenes and dialogue
    "Marble Kick": (0, 0),
    "Tilt FC": (0, 0),
    "Radar": (0, 0),
    "Times Cards": (0, 0),
    "Invisible Life": (0, 0),
    "Rimshot": (3, 26),  # its own table (render.cpp): five brick hues in three shades, gold, night and ink
    "Tangle": (0, 0),
    "Caledo": (0, 0),  # smooth glass, blended at runtime on purpose
    "Windup": (0, 0),
    "Whereabouts": (0, 0),
    "Fifty": (0, 0),
    "Goldwake": (2, 0),
    "Lemon Lane": (2, 0),  # 240 px scenes with native controls and text
    "Kiwi": (3, 0),  # 19 colours of its own (render.cpp), but its words are native anti-aliased text on panels  # flat neon vectors, a stated exception (docs/pixel-art.md)
}
RIM = 6  # panel px left off at the bezel: the mask's edge is not art


@functools.cache
def blocks(size, grid, ox, oy):
    """(L image of the art pixels wholly on the glass at this offset, 255 each; how many there are)."""
    on = Image.new("L", size, 0)
    ImageDraw.Draw(on).ellipse((RIM, RIM, size[0] - 1 - RIM, size[1] - 1 - RIM), fill=255)
    w, h = (size[0] - ox) // grid, (size[1] - oy) // grid
    b = on.crop((ox, oy, ox + w * grid, oy + h * grid)).reduce(grid).point(lambda v: 255 if v == 255 else 0)
    return b, b.histogram()[255]


def measure(img, grid):
    """(distinct colours on the glass, share of grid-aligned art pixels that are one flat colour, or None for grid 0)."""
    im = img.convert("RGB")
    on, _ = blocks(im.size, 1, 0, 0)
    fill = Image.new("RGB", im.size, im.getpixel((im.width // 2, im.height // 2)))
    colours = len(Image.composite(im, fill, on).getcolors(im.width * im.height))
    if grid <= 1:
        return colours, None
    best = 0.0
    for oy in range(grid):  # art can sit at any offset on the panel; the best offset is its grid
        for ox in range(grid):
            glass, total = blocks(im.size, grid, ox, oy)
            part = im.crop((ox, oy, ox + glass.width * grid, oy + glass.height * grid))
            same = part.resize(glass.size, Image.Resampling.NEAREST, reducing_gap=None).resize(part.size, Image.Resampling.NEAREST)
            r, g, b = ImageChops.difference(part, same).split()  # per channel: one 565 step of blue still counts
            split = ImageChops.lighter(ImageChops.lighter(r, g), b).point(lambda v: 255 if v else 0).reduce(grid)
            split = split.point(lambda v: 255 if v else 0)
            off = ImageChops.multiply(split, glass).histogram()[255]
            best = max(best, 1 - off / total if total else 1.0)
            if best == 1.0:  # most pixel-art screens sit at offset 0: stop there
                return colours, best
    return colours, best


def audit(path, game, surface="rgb565"):
    """Findings for one screenshot: a list of short strings, empty when the screen keeps its game's look. An indexed
    frame is the 160 px framebuffer expanded 3x in the 32-colour palette, on the grid by construction: not measured."""
    if game not in LOOKS:
        return [f"no entry for {game!r} in LOOKS (tools/pixel_audit.py)"]
    grid, cap = LOOKS[game]
    if surface == "indexed" or not (grid or cap):
        return []
    colours, flat = measure(Image.open(path), grid)
    out = [f"{colours} colours, cap {cap}"] if cap and colours > cap else []
    if flat is not None and flat < 1.0:
        out.append(f"{100 * (1 - flat):.1f}% of art pixels off the {grid}x grid")
    return out


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    game = sys.argv[1]
    for p in sys.argv[2:]:
        found = audit(p, game)
        print(f"{p}: {'; '.join(found) if found else 'ok'}")


if __name__ == "__main__":
    main()
