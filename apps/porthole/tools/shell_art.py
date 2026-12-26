#!/usr/bin/env python3
"""Pixel-art generator for the Porthole shell (profile avatars + shell icons).

Reuses the ASCII helpers of games/pets-club/tools/art.py. Avatars are drawn as the left half of a 20x20
face, mirrored, then given the same 1-px inner outline as the dog rig. Icons are single-color masks meant
for gfx::blitTint, like Pets Club's CHECK/ARROW.
Emits shell/shell_sprites.h and a preview sheet at build/art/shell_sheet.png (needs Pillow for the preview).
Run from apps/porthole/ (or anywhere: it chdirs there). `--check` exits 1 if the header is stale.
"""

import os
import re
import sys
from pathlib import Path

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "games", "pets-club", "tools"))
from art import K, T, ascii_img  # noqa: E402

HEADER = "shell/shell_sprites.h"
SHEET = "build/art/shell_sheet.png"
AV = 20  # avatar size

# Left half (10 columns) of each 20x20 face; mirrored to the right. Legend is art.py's LEGEND.
# Profile.avatar modulo the size of this table. Each scarf color uses a bank of the same twelve species.
AVATARS = {
    "dog": """
..........
......tttt
....tttttt
..bttttttt
.bbbtttttt
bbbbbttttt
bbbbbttttt
bbbbtwkttt
bbbbtkkttt
bbbbtttttt
bbbbttcccc
.bbbtccckk
.bbbtcccck
..bbtcckck
...btccckp
....tccccp
....ttcccc
.....ttttt
.......ttt
..........
""",
    "cat": """
..........
.l........
.ll.......
.lpl......
.lppl...ll
.lppplllll
llllllldld
lllllllldl
llllgkglll
llllgkglll
llllllllll
ldddllwwwp
lllllwwkwk
ldddlwwwkw
.lllllwwww
.lllllllll
..llllllll
....llllll
..........
..........
""",
    "bunny": """
....www...
...wwwww..
...wwpww..
...wwpww..
...wwpww..
...wwpww..
...wwpww..
..wwwpwwww
.wwwwwwwww
.wwwwwwwww
wwwwwkkwww
wwwwwkkwww
wwppwwwwwp
wwppwwwkwk
wwwwwwwwkw
.wwwwwwwww
.wwwwwwwww
..wwwwwwww
....wwwwww
..........
""",
    "fox": """
..........
.o........
.oo.......
.oDo......
.oDDo.....
.oDDDo....
.ooooooooo
oooooooooo
oooooooooo
ooooowkooo
oooookkooo
wwoooooooo
wwwwoooooo
.wwwwwwooo
..wwwwwwww
...wwwwwkk
....wwwwwk
......wwww
........ww
..........
""",
    "bear": """
..........
.XXXX.....
XXttXX....
XXttXXXXXX
XXXXXXXXXX
XXXXXXXXXX
XXXXXXXXXX
XXXXXwkXXX
XXXXXkkXXX
XXXXXXXXXX
XXXXXXtttt
XXXXXtttkk
XXXXXttttk
.XXXXttktk
.XXXXXttkt
..XXXXtttt
..XXXXXXXX
...XXXXXXX
.....XXXXX
..........
""",
    "puffin": """
.......nnn
.....nnnnn
...nnnnnnn
..nnnnnnnn
..nnwwwwnn
.nnwwwwwwn
.nwwwkkwww
nnwwwkwkww
nnwwwkkkww
nnwwwwwwOO
nnwwwwooyy
nnwwwrrooy
.nnwwwkroo
.nnwwwwkkk
..nnwwwwww
...nnswwww
...GGGssss
....GMMMMM
......GGGG
..........
""",
    "turtle": """
........ww
.....wwwww
....wwwwww
...wwwwwww
...lllllll
...nnnnnnn
..LLLLLLLL
.LLgggLLLL
.LggkkkLLL
LLggkwkLLL
LLLgkkkLLG
LLLggggggg
LLMggggggg
.Lcckggggg
.Lccckkccc
..Lcccckkk
...Lcccccc
....mmmmmm
.....vvvvv
..........
""",
    "panda": """
..........
.kkkk.....
kkkkkk....
kkkkkkwwww
kkkkwwwwww
.kwwwwwwww
wwwwwwwwww
wwwwkkkwww
wwwkkwkwww
wwkkkkkwww
wwkkkkwwww
wwwkkwwwww
wwwwwwwwkk
wpwwwwwwwk
wppwwwwkwk
.wwwwwwwkw
.wwwwwwwww
..wwwwwwww
....wwwwww
..........
""",
    "otter": """
........OO
.......OyO
.....OOOOO
....OyyOyy
...OOyyOyy
...ooooooo
.XXOyyOyyO
XttXoooooo
XttWWWWWWW
XXXWWwkWWt
.XWWWkkWtt
.XWWWWtttt
.XWttttckk
.XttcWccck
.Xttcckcck
..Xttcckkc
...Xttcccc
....XXtttt
.....oOyyy
..........
""",
    "macaw": """
.......BBB
....BBBBBB
...BBqqqqq
..BBqqLLLL
.BBqqLLLLL
.BBqwwwwLL
.BBwwOOwwL
BBwwwkwkww
BBwwwkkkwn
BBwnwwwwnd
BBwwnnwndS
.BBwwwnndS
.BBqqqnnnS
..Boooonnn
..BoOOOOnn
...oOyOOOn
....oOyyOO
.....oOyyy
.......ooo
..........
""",
    "seal": """
........SS
.......nSS
.....nnnnn
....nSnSnS
...nnSnSnS
...SSSSSSS
..nnnnnnnn
..lsllslll
.lslllllll
.slldlldll
llllwkklll
llllkkkllw
lllllllwwk
lwwwwwdwww
lllldwwkwk
.lwwwwwwkw
..llwwwwww
...lllllll
.....rrrrr
..........
""",
    "octopus": """
........nn
......nnnn
.....nSSnn
....nnSSnn
....nnnnOO
...RRnnnnn
..Rppppppp
..Rppppppp
..Rppkwkpp
..Rppkkkpp
..RPRppkpp
..RPRpppkk
..Rppppppp
RR.RRppppp
RpR.ROOOOO
RppRRppppp
.RpppRppRp
..RR.RppRp
....RppR.R
....RRR...
""",
}

ICONS = {
    # Demo mode's QR key: the 7x7 code of tools/showcase_art.py qr_button, doubled.
    "QR": """
nnnnnn..nnnnnn
nnnnnn..nnnnnn
nn..nn..nn..nn
nn..nn..nn..nn
nnnnnn..nnnnnn
nnnnnn..nnnnnn
......nn......
......nn......
nnnnnn..nn..nn
nnnnnn..nn..nn
nn..nn....nn..
nn..nn....nn..
nnnnnn..nn..nn
nnnnnn..nn..nn
""",
    "PLUS": """
...kkk...
...kkk...
...kkk...
kkkkkkkkk
kkkkkkkkk
kkkkkkkkk
...kkk...
...kkk...
...kkk...
""",
    "LOCK": """
..kkk..
.k...k.
.k...k.
.k...k.
kkkkkkk
kkkkkkk
kkk.kkk
kkk.kkk
kkkkkkk
""",
    # The picker's Settings button: a gear, eight teeth around a hole.
    "GEAR": """
.....kkk.....
.kk..kkk..kk.
.kkkkkkkkkkk.
..kkkkkkkkk..
..kkk...kkk..
kkkk.....kkkk
kkkk.....kkkk
kkkk.....kkkk
..kkk...kkk..
..kkkkkkkkk..
.kkkkkkkkkkk.
.kk..kkk..kk.
.....kkk.....
""",
    # The picker's charging mark, after the battery's percentage.
    "BOLT": """
...kk
..kk.
.kk..
kkkkk
..kk.
.kk..
.k...
k....
""",
}

# The brightness levels (shell::Light), in full color for gfx::blit: a sun for each level, smaller as the light gets
# softer, and Auto, a sun and a moon: the light follows the time of day.
LIGHTS = {
    "LIGHT_AUTO": """
....o......nnn...
.o.....o.nnnn....
...ooo...nnn.....
..oyyyo.nnnn.....
o.oyyyo.nnnn.....
..oyyyo.nnnn.....
...ooo...nnn.....
.o.....o.nnnn....
....o......nnn...
""",
    "LIGHT_BRIGHT": """
........o........
........o........
..o.....o.....o..
...o.........o...
....o.ooooo.o....
.....oyyyyyo.....
....oyyyyyyyo....
....oyyyyyyyo....
ooo.oyyyyyyyo.ooo
....oyyyyyyyo....
....oyyyyyyyo....
.....oyyyyyo.....
....o.ooooo.o....
...o.........o...
..o.....o.....o..
........o........
........o........
""",
    "LIGHT_MEDIUM": """
......o......
.o....o....o.
..o.......o..
.....ooo.....
....oyyyo....
...oyyyyyo...
oo.oyyyyyo.oo
...oyyyyyo...
....oyyyo....
.....ooo.....
..o.......o..
.o....o....o.
......o......
""",
    "LIGHT_SOFT": """
....o....
.o.....o.
...ooo...
..oyyyo..
o.oyyyo.o
..oyyyo..
...ooo...
.o.....o.
....o....
""",
}


def write(path, text, check):
    if check:
        try:
            current = Path(path).read_text(encoding="utf-8")
        except FileNotFoundError:
            current = ""
        if current != text:
            print(f"{path} is out of date: run `python3 tools/shell_art.py`")
            sys.exit(1)
        print(f"{path} up to date")
        return False
    with open(path, "w") as f:
        f.write(text)
    return True


def face(half):
    rows = half.strip("\n").split("\n")
    assert len(rows) == AV and all(len(r) == AV // 2 for r in rows), "avatar half must be 10x20"
    im = ascii_img("\n".join(r + r[::-1] for r in rows))
    im.outline(K)
    return im


def px(im):
    return ",".join(str(c) for row in im.px for c in row)


def header(avatars, icons, lights):
    out = [
        "// AUTO-GENERATED by tools/shell_art.py. Edit the generator, not this file.",
        "#pragma once",
        '#include "gfx.h"',
        f"constexpr int NUM_AVATARS = {len(avatars)};",
        "// Profile.avatar index: " + ", ".join(f"{i} {n}" for i, n in enumerate(avatars)),
    ]
    for name, im in avatars.items():
        out.append(f"static const uint8_t avatar_{name}_px[] = {{{px(im)}}};")
    out.append("static const gfx::Sprite SPR_AVATARS[NUM_AVATARS] = {" + ", ".join(f"{{{AV},{AV},avatar_{n}_px}}" for n in avatars) + "};")
    for name, im in icons.items():
        out.append(f"static const uint8_t spr_{name.lower()}_px[] = {{{px(im)}}};")
        out.append(f"static const gfx::Sprite SPR_{name} = {{{im.w},{im.h},spr_{name.lower()}_px}};")
    out.append("// shell::Light order: " + ", ".join(lights))
    for name, im in lights.items():
        out.append(f"static const uint8_t spr_{name.lower()}_px[] = {{{px(im)}}};")
    out.append("static const gfx::Sprite SPR_LIGHTS[] = {" + ", ".join(f"{{{im.w},{im.h},spr_{n.lower()}_px}}" for n, im in lights.items()) + "};")
    return "\n".join(out) + "\n"


def emit(check=False):
    avatars = {name: face(art) for name, art in AVATARS.items()}
    icons = {name: ascii_img(art) for name, art in ICONS.items()}
    lights = {name: ascii_img(art) for name, art in LIGHTS.items()}
    if not write(HEADER, header(avatars, icons, lights), check):
        return
    print(f"wrote {HEADER} ({len(avatars)} avatars, {len(icons)} icons)")
    preview(list(avatars.values()) + list(lights.values()), list(icons.values()))


def preview(avatars, icons):
    try:
        from PIL import Image
    except ImportError:
        print("Pillow missing; skipping preview")
        return
    src = Path("os/api/palette.h").read_text(encoding="utf-8")
    pal = [int(h, 16) for h in re.findall(r"0x[0-9A-Fa-f]{6}", src[src.index("PALETTE_RGB") :])[:32]]
    # Row 1: avatars at 8x zoom. Row 2: avatars + icons at 3x (true device size), icons on a button-ish bg.
    Z, D, pad = 8, 3, 4
    W = max(len(avatars) * (AV + pad) * Z, 1)
    H = (AV + pad) * Z + (AV + pad) * D * 2
    img = Image.new("RGB", (W, H), (0x60, 0x80, 0x60))
    px = img.load()

    def put(im, ox, oy, s, ink=None):
        for y in range(im.h):
            for x in range(im.w):
                c = im.px[y][x]
                if c == T:
                    continue
                rgb = pal[c if ink is None else ink]
                for dy in range(s):
                    for dx in range(s):
                        px[ox + x * s + dx, oy + y * s + dy] = ((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255)

    for i, im in enumerate(avatars):
        put(im, i * (AV + pad) * Z, pad * Z // 2, Z)
    y2 = (AV + pad) * Z
    for i, im in enumerate(avatars):
        put(im, i * (AV + pad) * D, y2, D)
    x = len(avatars) * (AV + pad) * D + 10 * D
    for im in icons:
        put(im, x, y2, D, ink=7)  # white, as tinted on an orange/green button
        put(im, x, y2 + (AV + pad) * D, D)  # raw mask
        x += (im.w + 4) * D
    os.makedirs(os.path.dirname(SHEET), exist_ok=True)
    img.save(SHEET)
    print(f"wrote {SHEET}")


if __name__ == "__main__":
    os.chdir(os.path.dirname(os.path.abspath(__file__)) + "/..")  # apps/porthole, wherever this runs from
    emit(check="--check" in sys.argv)
