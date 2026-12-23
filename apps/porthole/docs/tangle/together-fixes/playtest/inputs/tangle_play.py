# mypy: ignore-errors
# ruff: noqa
"""Replays the Tangle playtest on two to four simulated boards, by touch, tilt and time only.

SNAP=<headless sim> WORK=<empty dir> unshare -n python3 -B tangle_play.py [STEP ...]   (no STEP: all of them)
SEASONED=1 makes each kid finish a match alone first; the older build shows TOGETHER only then.
Pictures land in WORK/shots, every input in WORK/log.txt. Needs Pillow. The board driver is the one racing's playtest uses.
"""

import math, os, random, subprocess, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "racing-together/fixes/playtest/inputs"))
import fixes_boards as F

R = random.Random(3)
SIGN, PLAY, TOGETHER, AGAIN, TILE = (240, 38), (240, 322), (195, 402), (240, 350), (240, 315)
LIME = (198, 255, 57)
PINK = (255, 77, 222)
# board key -> profiles made on it, the last one plays
F.KIDS.update(
    {
        "K": [("Ada", 9), ("Oksana", 9)],
        "N": [("Ben", 6), ("Lou", 6), ("Penelope", 8)],
        "U": [("Tove", 8), ("Ada", 8), ("Max", 8), ("Оля", 8)],
        "M": [("Tove", 8), ("Ada", 8), ("Max", 8), ("Marisol", 8)],
    }
)


class Tangle(F.Boards):
    def start_more(self, k):
        """Switches on one more board while the others go on."""
        d = f"{F.WORK}/{k}"
        os.makedirs(d + "/build/host", exist_ok=True)
        self.sims[k] = subprocess.Popen([F.SNAP, "--serve", "--fresh"], cwd=d, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        for name, age in F.KIDS[k]:
            self.cmd(k, f"do profile {name} {age}")
        self.t(1000)

    def open(self, k, ms=0):
        """Launcher, the arrow twice, the light trails picture."""
        for at in ((288, 406), (288, 406), TILE):
            self.tap(k, *at)
            self.t(400 if at != TILE else ms)

    def turn(self, k, deg):
        a = math.radians(deg)
        self.tilt(k, int(1000 * math.sin(a)), int(1000 * math.cos(a)))

    def wiggle(self, k):
        """What TURN TO START asks for."""
        for d in (20, 40, 20, 0, -20, 0):
            self.turn(k, d)
            self.t(200)

    def play(self, ks, ms):
        """Kids who steer a little left and right and hop now and then; they do not look where they go."""
        for _ in range(0, ms, 300):
            for k in ks:
                if R.random() < 0.5:
                    self.turn(k, R.choice([-25, -12, 0, 12, 25]))
                if R.random() < 0.05:
                    self.tap(k, 240, 240)
            self.t(300)

    def over(self, k):
        im = self.frame(k)
        return all(im.getpixel((240, y)) == LIME for y in (311, 312, 388, 389))

    def banner(self, k):
        im = self.frame(k)
        return all(sum(im.getpixel((x, 189))) > 150 for x in range(100, 400, 20))

    def to_end(self, ks):
        for _ in range(1500):
            self.play(ks, 300)
            if self.over(ks[0]):
                return
        raise RuntimeError("no match result after 450 s")

    def to_banner(self, k):
        for _ in range(3000):
            if self.banner(k):
                return
            self.t(33)
        raise RuntimeError("no round result after 99 s")

    def left(self, k):
        """The launcher's green lawn shows at the bottom."""
        r, g, _ = self.frame(k).getpixel((240, 470))
        return g > 120 and r < 100

    def together(self, ks, seasoned=False, ms=8000):
        """From the launcher into the first countdown. seasoned: each has finished a match alone before."""
        self.start(ks)
        if seasoned:
            for k in ks:
                self.open(k, 3000)
                self.wiggle(k)
                self.to_end([k])
                self.t(1000)
                self.tap(k, *SIGN)
                self.t(800)
            for k in ks:
                self.tap(k, *TILE)
        else:
            for k in ks:
                self.open(k)
        self.t(1500)
        for k in ks:
            self.tap(k, *TOGETHER)
        self.t(ms)


def find(b):
    """1. New players at once, a slow second one, and one who starts turning before the friend is there."""
    b.start("PO")
    b.open("P"), b.open("O", 1500)
    b.shot("1-same-time")
    b.tap("P", *TOGETHER)
    b.t(1000)
    b.shot("1-pim-in-lobby")
    b.start("PO")
    b.open("P", 7000)
    b.open("O", 1500)
    b.shot("1-oki-7s-later")
    b.start("PO")
    b.open("P", 2500)
    b.wiggle("P")
    b.t(3000)
    b.open("O", 5000)
    b.shot("1-pim-turned-first")
    b.wiggle("O")
    b.play("PO", 6000)
    b.shot("1-both-alone")
    b.start("PO")
    b.open("P"), b.open("O", 1500)
    b.tap("O", *PLAY)
    b.t(300)
    b.tap("P", *TOGETHER)
    b.t(4000)
    b.shot("1-oki-chose-play")
    b.start("P")
    b.open("P", 4000)
    b.shot("1-alone")


def seasoned(b):
    """2. Both have finished a match before: no word that a friend is near."""
    b.together("PO", seasoned=True)
    b.t(1000)
    b.shot("2-first-countdown")
    b.to_end("PO")
    b.t(1000)
    b.tap("P", *SIGN), b.tap("O", *SIGN)
    b.t(800)
    b.tap("P", *TILE), b.tap("O", *TILE)
    b.t(6000)
    b.shot("2-both-on-title")
    b.tap("P", *TOGETHER)
    b.t(6000)
    b.shot("2-pim-waits")
    b.start("PO")
    b.open("P", 3000)
    b.wiggle("P")
    b.to_end("P")
    b.t(1000)
    b.tap("P", *SIGN)
    b.t(800)
    b.tap("P", *TILE)
    b.t(500)
    b.open("O", 4000)
    b.shot("2-pim-played-oki-new")


def sign(b):
    """3. A tap (100 ms) and a hold on the orange sign at every moment; prints whether the kid left."""
    old = os.environ.get("SEASONED") == "1"
    b.together("PO", old)
    b.to_banner("P")
    T = b.now[0]
    for off in (-3000, -1500, -600, -300, -100, 0, 300, 900, 1500, 2100, 2700, 3300, 4000, 5200):
        for ms in (100, 1300):
            R.seed(3)
            b.together("PO", old)
            while b.now[0] < T + off:
                b.t(33)
            if ms == 100 and off in (300, 2700):
                b.shot(f"3-{off}-before")
            b.press("P", *SIGN, ms)
            b.t(300)
            gone = b.left("P")
            b.say(f"sign {ms} ms at {off}: {'LEFT' if gone else 'stays'}")
            print(f"sign {ms:>4} ms, {off:>5} ms from the round's result: {'LEFT' if gone else 'stays'}", flush=True)
            b.t(300)
            if ms == 100 and off in (-3000, 300, 2700):
                b.shot(f"3-{off}-tapped")
            if ms == 1300 and off in (2100, 4000):
                b.t(1200)
                b.shot(f"3-{off}-friend-gets-round")
                b.t(1800)
                b.shot(f"3-{off}-friend-gets-round-2")


def back(b):
    """3b. After that tap Pim opens Tangle again at once."""
    b.together("PO", os.environ.get("SEASONED") == "1")
    b.to_banner("P")
    b.t(300)
    b.tap("P", *SIGN)
    b.t(700)
    b.tap("P", *TILE)
    b.t(3000)
    b.shot("3b-pim-is-back")


def slips(b):
    """4. On the sign during play: how long is a hold, sliding off it, a finger beside it."""
    old = os.environ.get("SEASONED") == "1"
    for name, at, ms, to in (
        ("500", SIGN, 500, None),
        ("700", SIGN, 700, None),
        ("900", SIGN, 900, None),
        ("1100", SIGN, 1100, None),
        ("beside-1300", (285, 60), 1300, None),
        ("below-1300", (240, 85), 1300, None),
        ("slide", SIGN, 0, (240, 200)),
    ):
        b.together("PO", old)
        b.t(2500)
        if to:
            b.down("P", *at)
            b.t(400)
            b.cmd("P", f"move {to[0] // 3} {to[1] // 3}")
            b.t(1200)
            b.cmd("P", "up")
            b.t(66)
        else:
            b.press("P", *at, ms)
        b.t(300)
        print(f"sign {name}: {'LEFT' if b.left('P') else 'stays'}", flush=True)


def again(b):
    """5. One Again takes everyone along; a hop tap at the end lands on it; a friend who left is not found again."""
    old = os.environ.get("SEASONED") == "1"
    b.together("PO", old)
    b.to_end("PO")
    T = b.now[0]
    b.shot("5-result")
    while b.over("O"):
        b.tap("P", *AGAIN)
        b.t(100)
    print(f"Pim taps on where AGAIN is: the result is gone on Oki's board after {b.now[0] - T} ms", flush=True)
    b.t(300)
    b.shot("5-oki-taken-along")
    b.to_end("PO")
    b.t(1000)
    b.tap("O", *SIGN)
    b.t(400)
    b.shot("5-oki-left")
    b.tap("O", *TILE)
    b.t(1500)
    b.tap("O", *TOGETHER)
    b.t(3000)
    b.shot("5-oki-back-in-lobby")
    b.tap("P", *AGAIN)
    b.t(6000)
    b.shot("5-pim-plays-bots")
    b.press("P", *SIGN, 1300)
    b.t(500)
    b.tap("P", *TILE)
    b.t(1000)
    b.tap("P", *TOGETHER)
    b.t(3000)
    b.shot("5-found-after-both-left")


def names(b):
    """6. Three and four boards, short, long and Ukrainian names."""
    old = os.environ.get("SEASONED") == "1"
    for n, ks in enumerate(("JKNU", "UMNK", "PKM")):
        b.together(ks, old, 700)
        b.shot(f"6-{n}-lobby")
        b.t(10500)
        b.shot(f"6-{n}-play")
        b.to_banner(ks[0])
        b.t(200)
        b.shot(f"6-{n}-round")
        b.to_end(ks)
        b.shot(f"6-{n}-result")
        b.t(1500)
        b.tap(ks[1], *AGAIN)
        b.t(400)
        b.shot(f"6-{n}-again")
        b.t(4000)
        b.press(ks[2], *SIGN, 1300)
        b.t(300)
        b.shot(f"6-{n}-third-left")
        b.play(ks[:2], 5000)
        b.shot(f"6-{n}-goes-on")


def winner(b, k):
    """The seat whose color the round's result is written in: the brightest color on the title row."""
    seats = {"cyan": (80, 220, 240), "pink": (255, 80, 200), "lime": (190, 250, 60), "amber": (255, 180, 70)}
    im, n = b.frame(k), dict.fromkeys(seats, 0)
    for y in range(204, 236, 2):
        for x in range(70, 410, 2):
            p = im.getpixel((x, y))
            if max(p) > 180:
                n[min(seats, key=lambda c: sum((a - q) ** 2 for a, q in zip(p, seats[c])))] += 1
    return max(n, key=n.get)


def rounds(b):
    """7. Do all boards name the same winner? Forty rounds each of two, three and four boards, then five where nobody steers."""
    old = os.environ.get("SEASONED") == "1"
    for ks, n, steer in (("PO", 40, 1), ("PKM", 40, 1), ("JKNU", 40, 1), ("JKNU", 5, 0)):
        b.together(ks, old)
        same = differ = 0
        while same + differ < n:
            for _ in range(500):
                if b.over(ks[0]):
                    b.t(1000)
                    b.tap(ks[0], *AGAIN)
                if all(b.banner(k) for k in ks):
                    break
                b.play(ks, 300) if steer else b.t(300)
            who = [winner(b, k) for k in ks]
            if len(set(who)) == 1:
                same += 1
            else:
                differ += 1
                if differ == 1:
                    b.shot(f"7-{ks}-{steer}-differ")
                b.say(f"boards name {who}")
            b.t(3000)
        print(f"{ks}{'' if steer else ' not steering'}: {same} rounds with one winner on every board, {differ} where the boards differ", flush=True)


def leaves(b):
    """8. One of three leaves while the others are alive; who may start the next match, and waiting for that board."""
    old = os.environ.get("SEASONED") == "1"
    b.together("PKM", old)
    b.t(1500)
    b.shot("8-three-alive")
    b.press("M", *SIGN, 1000)
    b.shot("8-marisol-leaves")
    b.t(1000)
    b.shot("8-marisol-left")
    b.to_end("PK")
    b.t(1500)
    b.tap("K", *AGAIN)
    b.t(30000)
    b.shot("8-oksana-waits-30s")
    b.tap("P", *SIGN)
    b.t(1000)
    b.shot("8-pim-left")
    b.t(5000)
    b.shot("8-pim-left-6s")
    b.together("PKM", old)
    b.t(1500)
    b.press("P", *SIGN, 1000)
    b.t(1000)
    b.shot("8-first-board-left")
    b.t(4000)
    b.shot("8-first-board-left-5s")


def early(b):
    """9. Pim turned and plays alone; Oki opens Tangle just after his first round, or in a later one."""
    for name, rounds_before, extra in (("just-after", 1, 300), ("in-countdown", 1, 2600), ("third-round", 2, 6500)):
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        for n in range(rounds_before):
            b.to_banner("P")
            b.t(extra if n == rounds_before - 1 else 3000)
        b.open("O", 1000)
        b.shot(f"9-{name}-0")
        for n in range(1, 4):
            b.play("P", 6000)
            b.shot(f"9-{name}-{n}")


def comes_back(b, k, *how):
    """k is in the launcher and goes back to TOGETHER."""
    b.tap(k, *TILE)
    b.t(1500)
    b.shot("-".join((*how, "0-back")))
    b.tap(k, *TOGETHER)
    b.t(2500)
    b.shot("-".join((*how, "1-lobby")))


def then_again(b, ks, first, *how):
    """The friends finish, one taps AGAIN, and all boards are watched for 12 s."""
    if not b.over(ks[0]):
        b.to_end(ks)
        b.t(1500)
    b.shot("-".join((*how, "2-result")))
    b.tap(first, *AGAIN)
    for n in range(6):
        b.t(2000)
        b.shot("-".join((*how, f"3-again-{n}")))


def two_back(b):
    """10. One of two leaves in a round, on its result or on the match result, and comes back; the other taps AGAIN."""
    old = os.environ.get("SEASONED") == "1"
    for gone, stays in ("OP", "PO"):
        for when in ("round", "result", "win"):
            b.together("PO", old)
            if when == "round":
                b.t(2500)
            elif when == "result":
                b.to_banner("P")
                b.t(300)
            else:
                b.to_end("PO")
                b.t(1000)
            b.press(gone, *SIGN, 100 if when == "win" else 1000)
            b.t(800)
            comes_back(b, gone, "10", gone, when)
            then_again(b, stays, stays, "10", gone, when)


def three_back(b):
    """11. The same with three boards, two friends still playing; either of them taps AGAIN."""
    old = os.environ.get("SEASONED") == "1"
    for gone, first in ("MP", "MK", "KP", "KM", "PK", "PM"):
        stay = [k for k in "PKM" if k != gone]
        b.together("PKM", old)
        b.t(2500)
        b.press(gone, *SIGN, 1000)
        b.t(800)
        comes_back(b, gone, "11", gone, first)
        then_again(b, stay, first, "11", gone, first)


def again_near(b):
    """12. AGAIN while the one who left is only on the title, back in the launcher, or gone to another game."""
    for where in ("title", "launcher", "other-game"):
        b.together("PO")
        b.to_end("PO")
        b.t(1000)
        b.tap("O", *SIGN)
        b.t(800)
        if where != "launcher":
            b.tap("O", *(TILE if where == "title" else (110, 215)))
        b.t(6000)
        then_again(b, "P", "P", "12", where)


def late(b):
    """13. Oki opens 1 to 60 s after Pim turned, and turns too if she gets the lesson."""
    for wait in (1, 4, 8, 12, 16, 20, 30, 60):
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        b.play("P", wait * 1000)
        b.open("O", 1500)
        b.shot(f"13-{wait:02}-0")
        b.play("P", 1500)
        b.wiggle("O")
        for n in range(1, 7):
            b.play("PO", 5000)
            b.shot(f"13-{wait:02}-{n}")


def pulled(b):
    """14. Pim turned and is alive in his first round when Oki opens: his board every 0.3 s."""
    b.start("PO")
    b.open("P", 2500)
    b.wiggle("P")
    b.t(4500)
    b.open("O")
    for n in range(16):
        b.shot(f"14-{n:02}")
        b.t(300)


def left_again(b):
    """15. Oki leaves the match result; Pim taps AGAIN 0.3 to 6 s later while she is in the launcher."""
    for ms in (300, 1000, 2000, 3000, 4500, 6000):
        b.together("PO")
        b.to_end("PO")
        b.t(1000)
        b.tap("O", *SIGN)
        b.t(ms)
        b.shot(f"15-{ms}-0")
        b.tap("P", *AGAIN)
        for n in range(1, 4):
            b.t(2500)
            b.shot(f"15-{ms}-{n}")


def last_result(b):
    """16. The last round's result turns into the match result: a tap or a hold on the sign around that change."""
    b.together("PO")
    b.to_end("PO")
    log = b.now[0]
    for off in (-1500, -600, -300, -100, 0, 200, 600):
        for ms in (100, 500, 1000):
            R.seed(3)
            b.together("PO")
            while b.now[0] < log + off:
                left = log + off - b.now[0]
                b.play("PO", 300) if left > 300 else b.t(left)
            b.press("P", *SIGN, ms)
            b.t(300)
            print(f"sign {ms} ms, {off} ms from the match result: {'LEFT' if b.left('P') else 'stays'}", flush=True)


def skips(b):
    """17. Oki opens in Pim's first round. He taps to skip, or goes on tapping, where PLAY comes up; or she taps TOGETHER at once."""
    for how in ("one-tap", "keeps-tapping", "taps-middle", "oki-together", "oki-play"):
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        b.t(4500)
        b.open("O", 1500)
        if how == "oki-together":
            b.tap("O", *TOGETHER)
        elif how == "oki-play":
            b.tap("O", *PLAY)
        elif how == "one-tap":
            b.tap("P", *PLAY)
        for n in range(8):
            for _ in range(5):
                if how in ("keeps-tapping", "taps-middle"):
                    b.tap("P", *(PLAY if how == "keeps-tapping" else (240, 240)))
                    b.t(270)
                else:
                    b.t(400)
            b.shot(f"17-{how}-{n}")


def on_win(b):
    """18. Pim's whole match alone is over when Oki opens Tangle; he taps AGAIN 1 s or 6 s later, or not at all."""
    for ms in (1000, 6000, 0):
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        b.to_end("P")
        b.t(3000)
        b.open("O", ms or 1000)
        b.shot(f"18-{ms}-0")
        if ms:
            b.tap("P", *AGAIN)
        for n in range(1, 6):
            b.t(2000)
            b.shot(f"18-{ms}-{n}")


def new_back(b):
    """19. New kids: one leaves the first match together halfway, comes back and does what the board says; the friend plays on."""
    for ks, gone in (("PO", "O"), ("PO", "P"), ("PKM", "M"), ("PKM", "P")):
        stay = [k for k in ks if k != gone]
        how = f"19-{ks}-{gone}"
        b.together(ks)
        b.to_banner(ks[0])
        b.t(6500)
        b.press(gone, *SIGN, 1000)
        b.t(800)
        b.tap(gone, *TILE)
        b.t(2500)
        b.shot(f"{how}-0-back")
        b.wiggle(gone)
        for n in range(1, 5):
            b.play(ks, 5000)
            b.shot(f"{how}-{n}")
        for _ in range(1200):
            if b.over(stay[0]):
                break
            b.play(ks, 300)
        b.t(1500)
        b.shot(f"{how}-5-result")
        b.tap(stay[0], *AGAIN)
        for n in range(6, 9):
            b.t(2500)
            b.shot(f"{how}-{n}-again")


def four_back(b):
    """20. Four boards, one or two leave a round and come back to TOGETHER; the friends finish and one taps AGAIN."""
    old = os.environ.get("SEASONED") == "1"
    for gone, first in (("M", "P"), ("P", "K"), ("NM", "P"), ("PM", "K"), ("NM", "K")):
        b.together("PKNM", old)
        b.t(2000)
        for k in gone:
            b.press(k, *SIGN, 1000)
        b.t(800)
        for k in gone:
            b.tap(k, *TILE)
        b.t(1500)
        for k in gone:
            b.tap(k, *TOGETHER)
        b.t(2500)
        b.shot(f"20-{gone}-{first}-1-lobby")
        then_again(b, [k for k in "PKNM" if k not in gone], first, "20", gone, first)


def one_of_four(b):
    """21. One of four comes back; a friend taps AGAIN, and after 4 s the two others tap AGAIN as well, or do nothing for 15 s."""
    old = os.environ.get("SEASONED") == "1"
    for seed, gone, first, others in ((1, "M", "P", "KN"), (2, "N", "P", "KM"), (3, "P", "K", "NM"), (4, "M", "P", "")):
        ks = "PKNM"
        R.seed(seed)
        b.together(ks, old)
        b.t(2000)
        b.press(gone, *SIGN, 1000)
        b.t(800)
        b.tap(gone, *TILE)
        b.t(1500)
        b.tap(gone, *TOGETHER)
        b.t(2500)
        b.to_end([k for k in ks if k != gone])
        b.t(1500)
        b.shot(f"21-{seed}-{gone}-0-result")
        b.tap(first, *AGAIN)
        for n in range(1, 5):
            b.t(1000)
            b.shot(f"21-{seed}-{gone}-{n}")
        for k in others:
            b.tap(k, *AGAIN)
            b.t(500)
        for n in range(5, 10):
            b.t(3000)
            b.shot(f"21-{seed}-{gone}-{n}")


def second_again(b):
    """22. Three boards, one is back in the lobby: the friend whose AGAIN waits taps first, then the other one."""
    old = os.environ.get("SEASONED") == "1"
    for gone, first, then in (("M", "K", "P"), ("P", "M", "K")):
        b.together("PKM", old)
        b.t(2500)
        b.press(gone, *SIGN, 1000)
        b.t(800)
        b.tap(gone, *TILE)
        b.t(1500)
        b.tap(gone, *TOGETHER)
        b.t(2500)
        b.to_end([k for k in "PKM" if k != gone])
        b.t(1500)
        b.tap(first, *AGAIN)
        b.t(4000)
        b.shot(f"22-{gone}-0-waits")
        b.tap(then, *AGAIN)
        for n in range(1, 7):
            b.t(1500)
            b.shot(f"22-{gone}-{n}")


def too_late(b):
    """23. Four boards, Marisol is back; Pim taps AGAIN, Oksana and Penelope are still reading and tap it 8 and 12 s later."""
    old = os.environ.get("SEASONED") == "1"
    for name, waits in (("first-pim", (("P", 8000), ("K", 4000), ("N", 12000))), ("first-oksana", (("K", 4000), ("P", 8000), ("N", 12000)))):
        b.together("PKNM", old)
        b.t(2000)
        b.press("M", *SIGN, 1000)
        b.t(800)
        b.tap("M", *TILE)
        b.t(1500)
        b.tap("M", *TOGETHER)
        b.t(2500)
        b.to_end("PKN")
        b.t(1500)
        b.shot(f"23-{name}-0-result")
        for k, ms in waits:
            b.tap(k, *AGAIN)
            for n in range(ms // 2000):
                b.t(2000)
                b.shot(f"23-{name}-{k}-{n}")


def split(b):
    """24. One kid is back in the lobby, one friend taps AGAIN: who of the others is still on the result 3 s and 9 s later?"""
    old = os.environ.get("SEASONED") == "1"
    for ks in ("PKM", "PKNM", "MNKP"):
        for seed in range(1, 6):
            gone, first = ks[-1], ks[0]
            others = ks[1:-1]
            R.seed(seed)
            b.together(ks, old)
            b.t(1500 + 700 * seed)
            b.press(gone, *SIGN, 1000)
            b.t(800)
            b.tap(gone, *TILE)
            b.t(1500)
            b.tap(gone, *TOGETHER)
            b.t(2500)
            b.to_end(ks[:-1])
            b.t(1000 + 400 * seed)
            b.tap(first, *AGAIN)
            b.t(3000)
            at3 = [k for k in others if b.over(k)]
            b.t(6000)
            at9 = [k for k in others if b.over(k)]
            print(f"{ks} run {seed}: {gone} is back, {first} taps AGAIN; on the result after 3 s: {at3}, after 9 s: {at9}", flush=True)


def mixed(b):
    """25. Pim has finished a match and is on the title, in the lobby or playing alone; Oki, new, opens Tangle and does the lesson."""
    for where in ("title", "lobby", "playing"):
        b.start("PO")
        b.open("P", 3000)
        b.wiggle("P")
        b.to_end("P")
        b.t(1000)
        b.tap("P", *SIGN)
        b.t(800)
        b.tap("P", *TILE)
        b.t(1500)
        if where != "title":
            b.tap("P", *(TOGETHER if where == "lobby" else PLAY))
            b.t(3000)
        b.open("O", 3000)
        b.shot(f"25-{where}-0")
        b.wiggle("O")
        for n in range(1, 7):
            b.play("PO" if where == "playing" else "O", 5000)
            b.shot(f"25-{where}-{n}")


def lobby_left(b):
    """26. Oki is back in the lobby, then taps the arrow; Pim taps AGAIN 0.3, 1.5 or 3 s later."""
    for ms in (300, 1500, 3000):
        b.together("PO", os.environ.get("SEASONED") == "1")
        b.t(2500)
        b.press("O", *SIGN, 1000)
        b.t(800)
        b.tap("O", *TILE)
        b.t(1500)
        b.tap("O", *TOGETHER)
        b.t(1000)
        b.to_end("P")
        b.t(1500)
        b.tap("O", *SIGN)
        b.t(ms)
        b.shot(f"26-{ms}-0")
        b.tap("P", *AGAIN)
        for n in range(1, 4):
            b.t(2500)
            b.shot(f"26-{ms}-{n}")


def chose_play(b):
    """27. Both new kids read A FRIEND IS NEAR; Oki wants to play alone. Pim stays on the title or waits in the lobby."""
    for where in ("title", "lobby"):
        b.start("PO")
        b.open("P"), b.open("O", 1500)
        b.tap("O", *PLAY)
        b.t(500)
        if where == "lobby":
            b.tap("P", *TOGETHER)
        b.t(1500)
        b.wiggle("O")
        for n in range(8):
            b.play("O", 4000)
            b.shot(f"27-{where}-{n}")


def last_card(b):
    """28. Oki opens Tangle around the card of the last round of Pim's first match, ms before the match result; then AGAIN."""

    def until(t):
        R.seed(3)
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        while t is None and not b.over("P") or t is not None and b.now[0] < t:
            b.play("P", 300) if t is None or t - b.now[0] > 300 else b.t(33)

    until(None)
    end = b.now[0]
    for ms in (6000, 3500, 2500, 1800, 1200, 600, 0):
        until(end - ms - 1300)
        b.open("O")
        b.shot(f"28-{ms:04}-0")
        for n in range(1, 5):
            b.t(1500)
            b.shot(f"28-{ms:04}-{n}")
        won = b.over("P")
        b.tap("P", *(AGAIN if won else TOGETHER))
        b.t(1500)
        b.shot(f"28-{ms:04}-5")
        b.tap("O", *TOGETHER)
        b.t(1500)
        b.shot(f"28-{ms:04}-6")
        print(f"Oki opens {ms} ms before the match result: Pim {'gets the match result' if won else 'has no match result'}", flush=True)


def impatient(b):
    """29. Oki opens Tangle in Pim's match; Pim taps all the time where TAP TO SKIP is, at four speeds, in three rounds."""
    for wait in (1500, 14000, 30000):
        for gap in (100, 200, 330, 600):
            R.seed(3)
            b.start("PO")
            b.open("P", 2500)
            b.wiggle("P")
            b.play("P", wait)
            b.open("O")
            for n in range(20000 // (gap + 166)):
                b.tap("P", *PLAY)
                b.t(gap)
                if n * (gap + 166) // 1000 != (n - 1) * (gap + 166) // 1000 and n * (gap + 166) // 1000 in (6, 9, 12, 15, 18):
                    b.shot(f"29-{wait:05}-{gap}-{n * (gap + 166) // 1000:02}")


def third(b):
    """30. Pim and Oki are in their match, Marisol, new, waits in the lobby; Pim taps AGAIN. Then: she taps the arrow around that tap."""
    old = os.environ.get("SEASONED") == "1"
    for off in (None, -1500, -600, -200, 0, 300, 1000, 3000):
        b.together("PO", old)
        b.start_more("M")
        b.open("M", 1500)
        name = f"30-{'stays' if off is None else off}"
        b.shot(f"{name}-0")
        b.tap("M", *TOGETHER)
        b.t(1000)
        b.to_end("PO")
        b.t(1500)
        b.shot(f"{name}-1")
        if off is not None and off < 0:
            b.tap("M", *SIGN)
            b.t(-off)
        b.tap("P", *AGAIN)
        if off is not None and off >= 0:
            b.t(off)
            b.tap("M", *SIGN)
        for n in range(2, 7):
            b.t(2000)
            b.shot(f"{name}-{n}")


def behind(b):
    """31. Pim and Oki finish, Marisol, new, waits in the lobby. Pim taps AGAIN at 12 moments: does Oki come along? Then the missed case in pictures."""

    def ready(ms):
        R.seed(3)
        b.together("PO")
        b.start_more("M")
        b.open("M", 1500)
        b.tap("M", *TOGETHER)
        b.t(1000)
        b.to_end("PO")
        b.t(ms)
        b.tap("P", *AGAIN)

    missed = []
    for ms in range(1000, 3400, 200):
        ready(ms)
        b.t(3000)
        if b.over("O"):
            missed.append(ms)
    print(f"Oki is left on the result in {len(missed)} of 12: {missed}", flush=True)
    for tap_after in (3500, 12000) if missed else ():
        ready(missed[0])
        b.t(1000)
        b.shot(f"31-{tap_after:05}-0")
        b.t(tap_after - 1000)
        b.shot(f"31-{tap_after:05}-1")
        b.tap("O", *AGAIN)
        for n in range(2, 6):
            b.t(2000)
            b.shot(f"31-{tap_after:05}-{n}")


def stops(b):
    """32. Pim taps TAP TO SKIP n times a gap apart after Oki came, then stops: what is on his board, and how long does the round card stay?"""
    for gap in (200, 330, 400, 500, 600, 800, 1000):
        R.seed(3)
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        b.play("P", 1500)
        b.open("O")
        card = gone = None
        while b.now[0] < 40000:
            if b.now[0] < 26000:
                b.tap("P", *PLAY)
            b.t(gap)
            shown = b.banner("P")
            if shown and card is None:
                card = b.now[0]
                b.shot(f"32-{gap:04}-card")
            if card and not shown and gone is None:
                gone = b.now[0]
                b.t(300)
                b.shot(f"32-{gap:04}-after")
                break
        print(f"a tap every {gap + 166} ms until 26000: the round card shows from {card} to {gone}", flush=True)


def skips_last(b):
    """33. Pim taps where TAP TO SKIP is through his whole first match, a tap every 0.4 s: nobody near, or Oki opens near its end."""
    for near in (False, True):
        R.seed(3)
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        came, seen = False, None
        while b.now[0] < 150000 and seen is None:
            b.tap("P", 240, 330)
            b.t(200)
            if near and not came and b.now[0] > 40000:
                b.open("O")
                came = True
            if b.over("P"):
                seen = b.now[0]
        b.shot(f"33-{'oki-near' if near else 'alone'}")
        print(f"tapping all the time, {'Oki opens at 40000' if near else 'alone'}: match result at {seen}", flush=True)


def title_up(b):
    """34. Pim never stops tapping where TAP TO SKIP is: how long the title is up before a tap hits PLAY."""

    def title(k):
        im = b.frame(k)
        return any(im.getpixel((240, y)) == im.getpixel((160, y)) == im.getpixel((320, y)) == PINK for y in range(198, 210))

    for gap in (100, 200, 330, 600, 800, 1000):
        R.seed(3)
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        b.play("P", 1500)
        b.open("O")
        up = gone = down = None
        while b.now[0] < 40000 and gone is None:
            if down is None:
                b.down("P", 240, 322)
                down = b.now[0]
            b.t(33)
            if b.now[0] - down == 99:
                b.cmd("P", "up")
            if b.now[0] - down >= 166 + gap:
                down = None
            if title("P"):
                up = up or b.now[0]
            elif up:
                gone = b.now[0]
        print(f"a tap every {gap + 166} ms: the title comes at {up}, a tap has hit PLAY at {gone}", flush=True)


NEW = (early, two_back, three_back, again_near, late, pulled, left_again, last_result, skips)
NEW += (on_win, new_back, four_back, one_of_four, second_again, too_late, split, mixed, lobby_left, chose_play)
NEW += (last_card, impatient, third, behind, stops, skips_last, title_up)
STEPS = {f.__name__: f for f in (find, seasoned, sign, back, slips, again, names, rounds, leaves, *NEW)}

if __name__ == "__main__":
    F.loopback_up()
    os.makedirs(F.WORK, exist_ok=True)
    boards = Tangle()
    for step in sys.argv[1:] or STEPS:
        R.seed(3)
        STEPS[step](boards)
    boards.stop()
