"""Windup level set and checker (design tool, not product code). python3 levels.py prints a table and asserts.
Map: 5x5, '.' floor, '#' block, '*' star, robot as ^ > v < (its heading).
Program tokens: F L R, J (jump two squares, over whatever is between; must land on floor), and two repeat tiles that come AFTER what they repeat (do it N times in all):
"again" written 2x 3x 4x repeats the one tile just before it; "all again" written 2X 3X 4X repeats everything laid
before it. Every token is one tile in one slot."""

from collections import deque
import re

D = [(0, -1), (1, 0), (0, 1), (-1, 0)]
LEVELS = [  # (world, name, slots open, map rows, intended program; None = the checker's shortest plain program)
    (1, "First steps", 3, [".....", "..*..", ".....", "..^..", "....."], None),
    (1, "Long walk", 4, ["..*..", ".....", ".....", ".....", "..^.."], None),
    (1, "Turn right", 4, [".....", ".....", "..^*.", ".....", "....."], None),
    (1, "Corner", 6, [".....", ".....", "..*..", ".....", "^...."], None),
    (1, "Other way", 6, [".....", ".*...", ".....", "...<.", "....."], None),
    (1, "Round the box", 8, [".....", "..*..", "..#..", "..^..", "....."], None),
    (1, "Two walls", 9, ["..*..", "##...", ".....", "...##", "....^"], None),
    (1, "The long way", 9, ["*....", ".....", "#....", ".....", "^...."], None),
    (2, "Again, again", 2, ["..*..", ".....", ".....", ".....", "..^.."], "F 4x"),
    (2, "Turn, then again", 3, [".....", ".....", "^...*", ".....", "....."], "R F 4x"),
    (2, "Two counts", 5, [".....", ".....", "...*.", ".....", "^...."], "F 2x R F 3x"),
    (2, "Up and over", 5, ["....*", ".####", ".####", ".####", "^####"], "F 4x R F 4x"),
    (2, "Stairs", 5, ["...*.", "#....", ".....", "^....", "....."], "F R F L 3X"),
    (2, "Big stairs", 5, ["....*", "#....", ".....", ".....", "^...."], "F R F L 4X"),
    (2, "Tall stairs", 6, ["..*..", "#....", ".....", ".....", "^#..."], "F 2x R F L 2X"),
    (2, "Round the block", 4, [".....", ".###.", ".###.", ".###.", "^###*"], "F 4x R 3X"),
    (3, "Hop", 3, ["..*..", ".....", "#####", ".....", "..^.."], "F J F"),
    (3, "Two fences", 2, ["..*..", "#####", ".....", "#####", "..^.."], "J 2x"),
    (3, "Hop and turn", 6, ["....*", ".....", "#####", ".....", "^...."], "F J F R F 4x"),
    (3, "Island", 5, [".....", ".###.", ".#*#.", ".###.", "^...."], "R F 2x L J"),
    (3, "Hurdles", 6, ["*#.#.", ".#.#.", ".####", ".#.#.", ".#.#^"], "L J 2x R F 4x"),
    (3, "The pocket", 7, ["##*#.", "##.#.", "##.#.", ".###.", "^...."], "R F 2x L J F 2x"),
    (3, "Fence run", 6, ["....*", "####.", "#.#..", ".####", "^...."], "R F 4x L J 2x"),
    (3, "Hop the stairs", 5, ["#..#*", "..#..", ".#...", "#....", "^...."], "J R J L 2X"),
]


def expand(src):
    toks = re.findall(r"\d[xX]|[FLRJ]", src)
    els = []  # elements so far; each a list of moves
    for t in toks:
        if t[-1] == "x":  # repeat the one tile before it
            if els:
                els[-1] = els[-1] * int(t[0])
        elif t[-1] == "X":  # repeat everything so far
            els = [[m for el in els for m in el] * int(t[0])]
        else:
            els.append([t])
    return [m for el in els for m in el], len(toks)


def read(rows):
    walls = set()
    start = star = None
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c == "#":
                walls.add((x, y))
            elif c == "*":
                star = (x, y)
            elif c in "^>v<":
                start = (x, y, "^>v<".index(c))
    return walls, start, star


def step(s, c, walls):
    x, y, h = s
    if c == "L":
        return (x, y, (h + 3) % 4)
    if c == "R":
        return (x, y, (h + 1) % 4)
    n = 2 if c == "J" else 1
    nx, ny = x + n * D[h][0], y + n * D[h][1]
    if not (0 <= nx < 5 and 0 <= ny < 5) or (nx, ny) in walls:
        return None  # bump: the run stops
    return (nx, ny, h)


def run(rows, src):
    walls, s, star = read(rows)
    for c in expand(src)[0]:
        s = step(s, c, walls)
        if s is None:
            return False
        if s[:2] == star:
            return True
    return False


def shortest(rows):  # shortest plain program (no repeats, no jumps), as a string; None: there is none
    walls, s, star = read(rows)
    seen = {s}
    q = deque([(s, "")])
    while q:
        s, p = q.popleft()
        for c in "FLR":
            t = step(s, c, walls)
            if t and t not in seen:
                if t[:2] == star:
                    return p + c
                seen.add(t)
                q.append((t, p + c))


if __name__ == "__main__":
    assert expand("F 4x")[0] == list("FFFF") and expand("F R 2X L")[0] == list("FRFRL") and expand("F 2x R 2X")[0] == list("FFRFFR")
    print(f"{'#':>2} W {'name':<17} slots par plain  program")
    for i, (w, name, slots, rows, src) in enumerate(LEVELS, 1):
        plain = shortest(rows)
        src = src or " ".join(plain)
        tiles = expand(src)[1]
        print(f"{i:>2} {w} {name:<17} {slots:>5} {tiles:>3} {len(plain) if plain else '-':>5}  {src}")
        assert run(rows, src), f"{name}: intended program fails"
        assert tiles <= slots <= 9, f"{name}: {tiles} tiles, {slots} slots"
        if i in range(17, 24):
            assert plain is None, f"{name}: reached without a jump"
        elif w == 3:
            assert plain is None or len(plain) > slots + 2, f"{name}: too easy without a jump"
        if w == 2:
            assert len(plain) > slots, f"{name}: solvable without a repeat in {len(plain)} tiles"
    print("all levels check")
