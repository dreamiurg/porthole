"""Windup level set and checker (design tool, not product code). python3 levels.py prints a table and asserts every claim.
Map: 5x5, '.' floor, '#' block, '*' star, robot as ^ > v < (its heading). Program tokens: F L R, loops as 3(F R) .
A slot is one tile: F, L, R, a loop opener (xN) or a loop end. A loop that runs to the end of the program needs no end tile."""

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
    (2, "Again, again", 2, ["..*..", ".....", ".....", ".....", "..^.."], "4(F"),
    (2, "Turn, then loop", 3, [".....", ".....", "^...*", ".....", "....."], "R 4(F"),
    (2, "Stairs", 5, ["...*.", ".....", ".....", "^....", "....."], "3(F R F L"),
    (2, "Big stairs", 6, ["....*", ".....", ".....", ".....", "^...."], "4(F R F L"),
    (2, "Loop, then walk", 6, ["....*", ".####", ".####", ".####", "^####"], "4(F ) R 4(F"),
    (2, "Tall stairs", 6, ["..*..", ".....", ".....", ".....", "^...."], "2(F F R F L"),
    (2, "Down the stairs", 6, [">....", ".....", ".....", ".....", "....*"], "4(F R F L"),
    (2, "Round the block", 5, [".....", ".###.", ".###.", ".###.", "^###*"], "3(4(F ) R"),
]


def parse(src):  # returns (tree, tiles); every token is one tile, a loop running to the end needs no ')'
    toks = re.findall(r"\d\(|\)|[FLR]", src)

    def blk(i):
        out = []
        while i < len(toks) and toks[i] != ")":
            if toks[i][-1] == "(":
                n = int(toks[i][0])
                body, i = blk(i + 1)
                out.append((n, body))
            else:
                out.append(toks[i])
                i += 1
        return out, i + 1

    return blk(0)[0], len(toks)


def flat(tree):
    for t in tree:
        if isinstance(t, tuple):
            for _ in range(t[0]):
                yield from flat(t[1])
        else:
            yield t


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
    nx, ny = x + D[h][0], y + D[h][1]
    if not (0 <= nx < 5 and 0 <= ny < 5) or (nx, ny) in walls:
        return None  # bump: the run stops
    return (nx, ny, h)


def run(rows, src):
    walls, s, star = read(rows)
    for c in flat(parse(src)[0]):
        s = step(s, c, walls)
        if s is None:
            return False
        if s[:2] == star:
            return True
    return False


def shortest(rows):  # shortest plain program (no loops), as a string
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
    print(f"{'#':>2} W {'name':<16} slots par plain  program")
    for i, (w, name, slots, rows, src) in enumerate(LEVELS, 1):
        plain = shortest(rows)
        src = src or " ".join(plain)
        tiles = parse(src)[1]
        print(f"{i:>2} {w} {name:<16} {slots:>5} {tiles:>3} {len(plain):>5}  {src}")
        assert run(rows, src), f"{name}: intended program fails"
        assert tiles <= slots <= 9, f"{name}: {tiles} tiles, {slots} slots"
        if w == 2:
            assert len(plain) > slots, f"{name}: solvable without a loop in {len(plain)} tiles"
    print("all levels check")
