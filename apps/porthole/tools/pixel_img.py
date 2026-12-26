"""Hand-drawn pixel art in Python: the shared palette's names, a small indexed image and pictures typed as ASCII.

For the art generators of the shell and of any game that draws this way.
"""

T = 255
# palette indices (see os/api/palette.h)
K, NAVY, PLUM, DKGREEN, BROWN, DKGRAY, LTGRAY, WHITE, RED, ORANGE, YELLOW, GREEN, BLUE, LAV, PINK, PEACH = range(16)
TAN, DKBROWN, CREAM, SKY, NIGHT, WOOD, DKWOOD, WALL, FLOOR, MINT, LEAF, GOLD, MUD, WATER, ROSE, SLATE = range(16, 32)
LEGEND = {
    ".": T,
    "k": K,
    "n": NAVY,
    "m": PLUM,
    "G": DKGREEN,
    "b": BROWN,
    "d": DKGRAY,
    "l": LTGRAY,
    "w": WHITE,
    "r": RED,
    "o": ORANGE,
    "y": YELLOW,
    "g": GREEN,
    "B": BLUE,
    "v": LAV,
    "p": PINK,
    "P": PEACH,
    "t": TAN,
    "D": DKBROWN,
    "c": CREAM,
    "s": SKY,
    "N": NIGHT,
    "W": WOOD,
    "X": DKWOOD,
    "a": WALL,
    "f": FLOOR,
    "M": MINT,
    "L": LEAF,
    "O": GOLD,
    "u": MUD,
    "q": WATER,
    "R": ROSE,
    "S": SLATE,
}


class Img:
    def __init__(self, w, h):
        self.w, self.h, self.px = w, h, [[T] * w for _ in range(h)]

    def set(self, x, y, c):
        x, y = int(round(x)), int(round(y))
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y][x] = c

    def get(self, x, y):
        return self.px[y][x] if 0 <= x < self.w and 0 <= y < self.h else T

    def outline(self, col=DKBROWN, skip=()):
        """Inner outline: filled pixels touching transparency (or the edge) become col."""
        mark = []
        for y in range(self.h):
            for x in range(self.w):
                c = self.px[y][x]
                if c == T or c in skip:
                    continue
                if any(self.get(x + dx, y + dy) == T for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    mark.append((x, y))
        for x, y in mark:
            self.px[y][x] = col

    def paste(self, other, x, y):
        for yy in range(other.h):
            for xx in range(other.w):
                c = other.px[yy][xx]
                if c != T:
                    self.set(x + xx, y + yy, c)


def ascii_img(rows):
    rows = [r for r in rows.strip("\n").split("\n")]
    w = max(len(r) for r in rows)
    im = Img(w, len(rows))
    for y, r in enumerate(rows):
        for x, ch in enumerate(r.ljust(w, ".")):
            im.px[y][x] = LEGEND[ch]
    return im
