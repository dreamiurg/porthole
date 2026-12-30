"""Packs large 4 bpp glyphs into the runs os/api/font.h calls PACKED. They are mostly empty or solid: a quarter of the flash.

For type of 44 px and up: smaller letters draw slower from runs than from plain rows, and save little. Not for text drawn
again and again under a small font::clip (Tilt FC's banners): runs above the clip still have to be read, rows do not.
"""

import zlib

PACKED = 1 << 31  # font::PACKED, set in a packed glyph's bitmapIndex


def rows4(coverage):
    """Two values 0..15 to a byte, the first one high: a plain glyph's rows."""
    out = [*coverage, 0] if len(coverage) % 2 else coverage
    return bytes(a << 4 | b for a, b in zip(out[::2], out[1::2], strict=True))


def deflated(bitmap):
    """A whole bitmap as font.h's zlib form: (the stream, glyph 0, which gives its unpacked and packed sizes)."""
    stream = zlib.compress(bytes(bitmap), 9)
    if len(stream) >= 1 << 16:
        raise ValueError("the packed size must fit glyph 0's 16 bits")
    return list(stream), (len(bitmap), len(stream), 0, 0, 0, 0)


def pack(coverage, width):
    """One glyph's coverage (a value 0..15 for each pixel, row by row) as bytes."""
    out = []
    for at in range(0, len(coverage), width):
        row = coverage[at : at + width]
        x = 0
        while x < width:
            value, end = row[x], x + 1
            if value in (0, 15):
                while end < width and row[end] == value:
                    end += 1
                if end < width:
                    end = min(end, x + 15)
                out += [value, 15 if end == width else end - x - 1]
            else:
                out.append(value)
            x = end
    return rows4(out)


class Bitmap:
    """A font's packed glyphs. Two that look the same (A and А) are stored once."""

    def __init__(self):
        self.data, self.seen = [], {}

    def add(self, coverage, width):
        """The glyph's bitmapIndex."""
        packed = pack(coverage, width)
        if packed not in self.seen:
            self.seen[packed] = len(self.data)
            self.data += packed
        return self.seen[packed] | PACKED
