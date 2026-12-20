"""The Spools launcher picture: a filament spool seen face on, an NFC wave beside it, on charcoal.

Run from apps/porthole: python3 addons/spools/tools/launcher_art.py addons/spools/art/launcher.png, then
python3 tools/launcher_icons.py.
"""

import sys

from PIL import Image, ImageDraw

S = 10
W, H = 38 * S, 28 * S
img = Image.new("RGB", (W, H), (0x4A, 0x4A, 0x3C))
d = ImageDraw.Draw(img)
cx, cy = 14 * S, 14 * S
d.ellipse([cx - 12 * S, cy - 12 * S, cx + 12 * S, cy + 12 * S], fill=(0x3A, 0x3F, 0x58))  # flange
d.ellipse([cx - 11 * S, cy - 11 * S, cx + 11 * S, cy + 11 * S], fill=(0xFF, 0xA3, 0x00))  # filament
for r in (9, 6):
    d.ellipse([cx - r * S, cy - r * S, cx + r * S, cy + r * S], outline=(0xC4, 0x7A, 0x3A), width=S)  # windings
d.ellipse([cx - 4 * S, cy - 4 * S, cx + 4 * S, cy + 4 * S], fill=(0xC2, 0xC3, 0xC7))  # hub
d.ellipse([cx - 2 * S, cy - 2 * S, cx + 2 * S, cy + 2 * S], fill=(0x4A, 0x4A, 0x3C))  # bore
for r in (5, 9, 13):  # the tag's waves
    d.arc([29 * S - r * S, cy - r * S, 29 * S + r * S, cy + r * S], -50, 50, fill=(0x6E, 0xE7, 0xB7), width=int(1.6 * S))
d.ellipse([28 * S, cy - S, 30 * S, cy + S], fill=(0x6E, 0xE7, 0xB7))
img.save(sys.argv[1])
