#!/usr/bin/env python3
"""The places: content/places.toml, checked, -> generated/places.h. content/later.toml waits: checked, not in the game.

python3 games/whereabouts/tools/content.py          check the ledger and write the header
python3 games/whereabouts/tools/content.py --check  check both
python3 games/whereabouts/tools/content.py --due    list the records whose source was read over a year ago
"""

import datetime
import json
import re
import sys
import tomllib
from collections import deque
from math import atan2, cos, degrees, hypot, radians, sin
from pathlib import Path

GAME = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(GAME.parents[1] / "tools"))
from fact_ledger import source_problems, text_problems  # noqa: E402

LEDGER, LATER = GAME / "content/places.toml", GAME / "content/later.toml"
OUT, MAP = GAME / "generated/places.h", GAME.parents[1] / "os/api/earth_data.h"
CONTINENTS = ["North America", "South America", "Europe", "Africa", "Asia", "Oceania"]
PACK, SAVED = 16, 64  # places a pack; bits in the save
PAGE = 30, 45  # words of the page behind a fact: worth opening, and it fits the round glass at reading size
WIDTH, HEIGHT = 1080, 540  # the map's cells, three a degree
TINTS = 5


def problems(places, later):
    """Everything wrong with the ledger, a line each."""
    known = places + later
    if len({p["flag"] for p in known}) != len(known) or len(places) > SAVED:
        yield "every place needs its own flag, and a bit in the save"
    if [p["pack"] for p in places] != [i // PACK + 1 for i in range(len(places))]:
        yield f"packs hold {PACK} places each, in order"
    texts = [t.get(k, "") for p in known for t in p["fact"] for k in ("text", "more")]
    yield from (f"told twice: {t}" for t in set(texts) if texts.count(t) > 1)
    for p in known:
        for line in place_problems(p, known):
            yield f"{p['name']}: {line}"


def place_problems(p, places):
    if not (GAME / f"content/flags/{p['flag']}.svg").exists():
        yield "no flag"
    if p["continent"] not in CONTINENTS:
        yield f"unknown continent {p['continent']}"
    if "twin" in p and not any(o["flag"] == p["twin"] and o.get("twin") == p["flag"] for o in places):
        yield "its twin does not name it back"
    if len(p["fact"]) != 2 or len(p["clue"]) != 3:
        yield "needs two facts and three clues"
    if p["clue"][0].get("fact") not in (1, 2):
        yield "the first clue does not say which fact it is"
    yield from source_problems(p)
    for entry in (*p["fact"], *p["clue"]):
        yield from text_problems(entry["text"])
    yield from page_problems(p["fact"])
    own = p["name"].removeprefix("the ").lower()
    yield from (f"a clue names it: {c['text']}" for c in p["clue"] if own in c["text"].lower())


def page_problems(facts):
    for f in facts:
        yield from text_problems(f.get("more", ""), *PAGE)
        if not isinstance(f.get("more_checked"), datetime.date):
            yield f"a page with no day it was read: {f['text']}"
        if not str(f.get("more_source", f.get("source"))).startswith("https://"):
            yield f"a page with no source: {f['text']}"


def world():
    """The shared map: its names, and its cells row by row from the north."""
    text = MAP.read_text()
    names, runs = text.split("NAMES[] = {")[1].split("};")[0], text.split("RUNS[] = {")[1].split("};")[0]
    names = [n.strip().strip('"') for n in names.strip().rstrip(",").split(",\n")]
    numbers = [int(n) for n in re.findall(r"\d+", runs)]
    cells = bytearray()
    for count, country in zip(numbers[::2], numbers[1::2], strict=True):
        cells += bytes([country]) * count
    assert len(cells) == WIDTH * HEIGHT
    return names, cells


def mainland(cells, country):
    """The cells of its largest piece of land."""
    left = {i for i, c in enumerate(cells) if c == country}
    pieces = []
    while left:
        start = left.pop()
        piece, queue = [start], deque([start])
        while queue:
            y, x = divmod(queue.popleft(), WIDTH)
            for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                near = (y + dy) * WIDTH + (x + dx) % WIDTH
                if near in left:
                    left.remove(near)
                    piece.append(near)
                    queue.append(near)
        pieces.append(piece)
    return max(pieces, key=lambda p: sum(cos(radians(90 - (i // WIDTH + 0.5) / 3)) for i in p))


def middle(cells, country):
    """Its middle in whole degrees east and north, on its own land."""
    vectors = []
    for i in mainland(cells, country):
        y, x = divmod(i, WIDTH)
        lon, lat = radians((x + 0.5) / 3 - 180), radians(90 - (y + 0.5) / 3)
        vectors.append((cos(lat) * cos(lon), cos(lat) * sin(lon), sin(lat), cos(lat)))
    total = [sum(v[k] * v[3] for v in vectors) for k in range(3)]
    size = hypot(*total)
    x, y, z, _ = max(vectors, key=lambda v: round(sum(v[k] * total[k] for k in range(3)) / size, 9))
    # a cell's middle can be an exact half degree: without the inner rounding each computer's maths library picks a side
    return round(round(degrees(atan2(y, x)), 6)), round(round(degrees(atan2(z, hypot(x, y))), 6))


def tints(names, cells):
    """A tint for each number on the map, 1 to TINTS, that no country touching it shares; 0 for the sea and nameless land."""
    named = [i > 0 and n != "nullptr" for i, n in enumerate(names)]  # number 0 is the sea
    touch = [set() for _ in names]
    for i, c in enumerate(cells):
        y, x = divmod(i, WIDTH)
        for near in (cells[y * WIDTH + (x + 1) % WIDTH], cells[i + WIDTH] if y + 1 < HEIGHT else 0):
            if near != c and named[c] and named[near]:
                touch[c].add(near)
                touch[near].add(c)
    tint = [0] * len(names)
    left = {c for c in range(len(names)) if named[c]}
    while left:  # the country with the fewest tints to choose from goes first, each takes the tint used least so far
        c = max(left, key=lambda c: (len({tint[n] for n in touch[c]} - {0}), len(touch[c]), -c))
        left.remove(c)
        tint[c] = min(set(range(1, TINTS + 1)) - {tint[n] for n in touch[c]}, key=lambda t: (tint.count(t), t))
    return tint


def header(places):
    names, cells = world()
    flags = [p["flag"] for p in places]
    rows = []
    for p in places:
        country = names.index(p["map"])
        lon, lat = middle(cells, country)
        twin = flags.index(p["twin"]) if p.get("twin") in flags else -1
        numbers = f"{country}, {CONTINENTS.index(p['continent'])}, {twin}, {p['clue'][0]['fact'] - 1}, {lon}, {lat}"
        rows.append(f"  {{{json.dumps(p['name'])}, {numbers},")
        for kind in ("text", "more"):
            rows.append("   {" + ",\n    ".join(json.dumps(f[kind]) for f in p["fact"]) + "},")
        rows.append("   {" + ",\n    ".join(json.dumps(c["text"]) for c in p["clue"]) + "}},")
    continents = ", ".join(json.dumps(c) for c in CONTINENTS)
    tint = tints(names, cells)
    tint_rows = "\n".join("  " + ", ".join(map(str, tint[i : i + 40])) + "," for i in range(0, len(tint), 40))
    return (
        f"""// Generated by games/whereabouts/tools/content.py from content/places.toml, where every fact has its source.
#pragma once
#include <stdint.h>

namespace whereabouts {{
struct Place {{
  const char* name;            // as it reads inside a sentence: "the United States"
  uint8_t map;                 // its number on the shared map
  uint8_t continent;           // in CONTINENTS
  int8_t twin;                 // the place whose flag looks like its own, -1: none
  uint8_t riddle;              // the fact its first clue is about, 0 or 1
  int16_t lon, lat;            // the middle of its largest land, degrees east and north
  const char* facts[2];
  const char* more[2];         // the page behind each fact
  const char* clues[3];        // from hard to easy
}};
inline constexpr const char* CONTINENTS[] = {{{continents}}};
constexpr int PACK_PLACES = {PACK};   // the first pack is the first {PACK} places, and so on
inline constexpr Place PLACES[] = {{   // a place's position is its bit in the save
"""
        + "\n".join(rows)
        + "\n};\nconstexpr int N_PLACES = sizeof PLACES / sizeof PLACES[0];\n"
        + f"// By number on the map: 1 to {TINTS}, never a neighbour's; 0 is the sea and the land with no name.\n"
        + f"inline constexpr uint8_t TINT[] = {{\n{tint_rows}\n}};\n}}  // namespace whereabouts\n"
    )


def main():
    places, later = (tomllib.loads(f.read_text())["place"] for f in (LEDGER, LATER))
    if "--due" in sys.argv:
        old = datetime.date.today() - datetime.timedelta(days=365)
        for p in places + later:
            for entry in (*p["fact"], *p["clue"]):  # a clue was read on the day its place was
                if entry.get("yearly") and entry.get("checked", p["checked"]) < old:
                    print(f"{p['name']}: {entry['text']} {entry.get('source', p['about'])}")
                if entry.get("more_yearly") and entry["more_checked"] < old:
                    print(f"{p['name']}: {entry['more']} {entry.get('more_source', entry['source'])}")
        return
    wrong = list(problems(places, later))
    if wrong:
        sys.exit("\n".join(wrong))
    text = header(places)
    if "--check" not in sys.argv:
        OUT.write_text(text)
    elif not OUT.exists() or OUT.read_text() != text:
        sys.exit("generated/places.h is stale: run games/whereabouts/tools/content.py")


if __name__ == "__main__":
    main()
