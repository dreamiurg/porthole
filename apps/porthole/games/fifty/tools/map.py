#!/usr/bin/env python3
"""The Census Bureau's state outlines -> generated/map.h and generated/shapes.h: the map, who touches whom, the shapes.

python3 games/fifty/tools/map.py  fetch the outlines (kept in build/) and write both headers

The outlines are cartographic boundaries, 1:5,000,000, cut at the shore, so a lake or a bay between two states is water.
A work of the US government: public domain. Needed again only when the source, the scale or the order of states changes.
"""

import hashlib
import struct
import tomllib
import urllib.request
import zipfile
from collections import defaultdict
from math import ceil, cos, hypot, radians, sin
from pathlib import Path

GAME = Path(__file__).resolve().parents[1]
READ = "2026-12-25"
NAME = "cb_2025_us_state_5m"
SHA256 = "8a45692bc532dbd38938a1924f445850cef2682ea67d750d7fd2f19cfe836903"
KEPT = GAME.parents[1] / "build" / f"{NAME}.zip"

# West, north, east, south, cells a degree. Three times closer than the play scale a thirtieth of a degree is one cell of
# the globe, 2 px. Alaska never needs the closer look, so its cells are twice as big. Its islands run on past 180 W.
# Hawaii's islets west of 161 W are smaller than a cell.
WINDOWS = [(-125, 50, -66, 24, 30), (-188, 72, -129, 51, 15), (-161, 23, -154, 18, 30)]
PLAY = 4.9  # the globe's scale while playing; 1 is the globe as wide as the glass
PX_DEGREE = 240 * PLAY * radians(1)  # at the play scale
SMALL_PX = 30  # no circle this wide fits inside: too small for a fingertip
SHAPE = 96  # px, the longer side


def outlines():
    """The rings of every state, by its postal code."""
    if not KEPT.exists():
        KEPT.parent.mkdir(exist_ok=True)
        with urllib.request.urlopen("https://www2.census.gov/geo/tiger/GENZ2025/shp/cb_2025_us_state_5m.zip") as page:
            KEPT.write_bytes(page.read())
    if hashlib.sha256(KEPT.read_bytes()).hexdigest() != SHA256:
        raise SystemExit(f"{KEPT} is not the file this was made from")
    with zipfile.ZipFile(KEPT) as z:
        shp, dbf = z.read(f"{NAME}.shp"), z.read(f"{NAME}.dbf")
    codes = postal_codes(dbf)
    at, states = 100, {}
    while at < len(shp):
        size = struct.unpack(">I", shp[at + 4 : at + 8])[0] * 2
        body = shp[at + 8 : at + 8 + size]
        at += 8 + size
        parts, points = struct.unpack("<II", body[36:44])
        starts = (*struct.unpack(f"<{parts}I", body[44 : 44 + 4 * parts]), points)
        numbers = struct.unpack(f"<{2 * points}d", body[44 + 4 * parts :])
        ring = list(zip(numbers[::2], numbers[1::2], strict=True))
        states[next(codes)] = [ring[a:b] for a, b in zip(starts, starts[1:], strict=False)]
    return states


def postal_codes(dbf):
    count, head, row = struct.unpack("<IHH", dbf[4:12])
    left = 1
    for field in range(32, head - 1, 32):
        if dbf[field : field + 11].rstrip(b"\0") == b"STUSPS":
            break
        left += dbf[field + 16]
    return (dbf[head + i * row + left :][:2].decode() for i in range(count))


def touching(states):
    """Who shares a stretch of border. A corner is a point, not a stretch, and across water nothing is shared."""
    owners, touch = defaultdict(set), defaultdict(set)
    for code, rings in states.items():
        for ring in rings:
            for a, b in zip(ring, ring[1:], strict=False):
                owners[frozenset((a, b))].add(code)
    for pair in owners.values():
        for code in pair:
            touch[code] |= pair - {code}
    return touch


def spans(rings, row):
    """Where a line through the middle of a row is inside the rings: pairs of whole columns, end not included."""
    y, cuts = row + 0.5, []
    for ring in rings:
        for (x0, y0), (x1, y1) in zip(ring, ring[1:], strict=False):
            if (y0 <= y) != (y1 <= y):
                cuts.append(x0 + (y - y0) / (y1 - y0) * (x1 - x0))
    cuts = [ceil(x - 0.5) for x in sorted(cuts)]
    return [(a, b) for a, b in zip(cuts[::2], cuts[1::2], strict=True) if a < b]


def in_cells(rings, window):
    """The rings that reach into a window, in its cells."""
    west, north, east, south, scale = window
    width, height = (east - west) * scale, (north - south) * scale
    out = []
    for ring in rings:
        turn = 360 if west < -180 and ring[0][0] > 0 else 0
        xs, ys = [(x - turn - west) * scale for x, _ in ring], [(north - y) * scale for _, y in ring]
        if min(xs) < width and max(xs) > 0 and min(ys) < height and max(ys) > 0:
            out.append(list(zip(xs, ys, strict=True)))
    return out


def raster(window, states, order):
    west, north, east, south, scale = window
    width, height = (east - west) * scale, (north - south) * scale
    cells = bytearray(width * height)
    for number, code in enumerate(order, 1):
        rings = in_cells(states[code], window)
        for row in range(height) if rings else ():
            for a, b in spans(rings, row):
                a, b = max(a, 0), min(b, width)
                cells[row * width + a : row * width + b] = bytes([number]) * max(0, b - a)
    return cells


def packed(cells):
    runs, start = bytearray(), 0
    for i in range(1, len(cells) + 1):
        if i == len(cells) or cells[i] != cells[start] or i - start == 255:
            runs += bytes([i - start, cells[start]])
            start = i
    return runs


def area(ring):
    return abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(ring, ring[1:], strict=False))) / 2


def middle(window, cells, number, mainland):
    """Its middle, on its own land: the cell nearest the middle of its largest piece."""
    west, north, east, _, scale = window
    width = (east - west) * scale
    (left, right), (low, high) = ((min(v), max(v)) for v in zip(*mainland, strict=True))
    inside = [((i % width + 0.5) / scale + west, north - (i // width + 0.5) / scale) for i, c in enumerate(cells) if c == number]
    piece = [p for p in inside if left <= p[0] <= right and low <= p[1] <= high]
    lon, lat = (sum(p[k] for p in piece) / len(piece) for k in (0, 1))
    return min(piece, key=lambda p: hypot((p[0] - lon) * cos(radians(lat)), p[1] - lat))


def is_small(window, cells, number, lat):
    """Whether no circle of SMALL_PX fits inside it at the play scale."""
    west, _, east, _, scale = window
    width, radius = (east - west) * scale, SMALL_PX / 2 / PX_DEGREE * scale
    disc = []
    for dy in range(-int(radius), int(radius) + 1):
        half = int((radius**2 - dy**2) ** 0.5 / cos(radians(lat)))
        disc.append((dy * width - half, bytes([number]) * (2 * half + 1)))
    return not any(c == number and all(cells[i + left : i + left + len(row)] == row for left, row in disc) for i, c in enumerate(cells))


def shape(rings, lon, lat):
    """What the globe shows with the state in the middle of the glass, SHAPE px long: width, height, runs off and on."""
    s, c = sin(radians(lat)), cos(radians(lat))
    seen = []
    for ring in rings:
        turned = [(radians(x - lon), sin(radians(y)), cos(radians(y))) for x, y in ring]
        seen.append([(cl * sin(dx), s * cl * cos(dx) - c * sl) for dx, sl, cl in turned])
    xs, ys = [x for r in seen for x, _ in r], [y for r in seen for _, y in r]
    scale = SHAPE / max(max(xs) - min(xs), max(ys) - min(ys))
    seen = [[((x - min(xs)) * scale, (y - min(ys)) * scale) for x, y in r] for r in seen]
    width, height = (min(SHAPE, ceil((max(v) - min(v)) * scale)) for v in (xs, ys))
    runs, end = bytearray(), 0
    for row in range(height):
        for a, b in spans(seen, row):
            gap = row * width + a - end
            while gap > 255:
                runs += bytes([255, 0])
                gap -= 255
            runs += bytes([gap, b - a])
            end = row * width + b
    return width, height, runs


def rows(data):
    return "\n".join("  " + ",".join(map(str, data[i : i + 40])) + "," for i in range(0, len(data), 40))


HEAD = f"""// Generated by games/fifty/tools/map.py from the US Census Bureau's cartographic boundaries of 2025
// ({NAME}, public domain), read on {READ}.
#pragma once
#include <stdint.h>

namespace fifty {{
"""


def write_map(maps, lands):
    windows, runs = [], bytearray()
    for (west, north, east, south, scale), cells in zip(WINDOWS, maps, strict=True):
        part = packed(cells)
        size = f"{(east - west) * scale}, {(north - south) * scale}"
        windows.append(f"  {{{west}, {north}, {scale}, {size}, {len(runs)}, {len(part)}}},")
        runs += part
    (GAME / "generated/map.h").write_text(
        HEAD
        + """struct Window {            // a piece of the map, in cells row by row from its north-west corner
  int16_t west, north;     // degrees
  uint8_t scale;           // cells a degree
  uint16_t width, height;
  uint32_t first, bytes;   // its part of RUNS
};
inline constexpr Window WINDOWS[] = {   // the lower 48, Alaska (from 188 W: its last islands are past 180), Hawaii
"""
        + "\n".join(windows)
        + """
};
struct Land {              // in the order of STATES
  char code[3];
  float lon, lat;          // the middle of its largest piece, on its own land
  bool small;              // too small for a fingertip at the play scale, with others beside it
  uint64_t touches;        // the states it shares a border with, a bit each
};
inline constexpr Land LANDS[] = {
"""
        + "\n".join(lands)
        + f"""
}};
constexpr float PLAY = {PLAY}f;   // the globe's scale while playing, by which `small` was decided; 1: as wide as the glass
constexpr uint8_t DC = {len(lands) + 1};   // Washington, D.C. on the map
// How many cells, then whose: 0 none of ours, 1 the first of STATES, and so on.
inline constexpr uint8_t RUNS[] = {{
{rows(runs)}
}};
}}  // namespace fifty
"""
    )
    return len(runs)


def write_shapes(shapes, strip):
    (GAME / "generated/shapes.h").write_text(
        HEAD
        + f"""struct Shape {{
  uint8_t width, height;   // px, the longer one {SHAPE}
  uint16_t first, bytes;   // its part of SHAPE_RUNS
}};
inline constexpr Shape SHAPES[] = {{   // in the order of STATES
"""
        + "\n".join(shapes)
        + f"""
}};
// Pixels to skip, then to fill, on through the rows.
inline constexpr uint8_t SHAPE_RUNS[] = {{
{rows(strip)}
}};
}}  // namespace fifty
"""
    )


def main():
    states = outlines()
    order = [s["code"] for s in tomllib.loads((GAME / "content/states.toml").read_text())["state"]]
    touch, bit = touching(states), {code: 1 << i for i, code in enumerate(order)}
    maps = [raster(w, states, [*order, "DC"]) for w in WINDOWS]
    lands, shapes, strip = [], [], bytearray()
    for number, code in enumerate(order, 1):
        mainland = max(states[code], key=area)
        window, cells = next((w, c) for w, c in zip(WINDOWS, maps, strict=True) if in_cells([mainland], w))
        lon, lat = middle(window, cells, number, mainland)
        touches = sum(bit[o] for o in touch[code] if o in bit)
        small = "true" if touches and is_small(window, cells, number, lat) else "false"
        lands.append(f'  {{"{code}", {lon:.2f}f, {lat:.2f}f, {small}, 0x{touches:x}}},')
        near = [r for r in states[code] if in_cells([r], window)]
        width, height, runs = shape(near, lon, lat)
        shapes.append(f"  {{{width}, {height}, {len(strip)}, {len(runs)}}},")
        strip += runs
    write_shapes(shapes, strip)
    print(f"map {write_map(maps, lands)} bytes, shapes {len(strip)} bytes")


if __name__ == "__main__":
    main()
