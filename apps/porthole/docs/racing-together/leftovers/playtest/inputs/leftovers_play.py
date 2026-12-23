# mypy: ignore-errors
# ruff: noqa
"""The steps this playtest added to the drivers of the two earlier ones, by touch, tilt and time only.

SNAP=<headless sim> WORK=<empty dir> unshare -n python3 -B leftovers_play.py STEP ...
Pictures land in WORK/shots, every input in WORK/log.txt. Needs Pillow.
"""

import os, sys
from pathlib import Path

DOCS = Path(__file__).resolve().parents[4]
sys.path[:0] = [str(DOCS / "tangle/together-fixes/playtest/inputs"), str(DOCS / "racing-together/messages/playtest/inputs")]
import messages_repro as M
import tangle_play as T

F, R, SIGN = T.F, T.R, T.SIGN
# A and B are not names but the letters that look alike.
F.KIDS.update(
    {
        "N": [("Sam", 8), ("Kai", 8), ("Mia", 8)],
        "A": [("Sam", 8), ("ИЙШЩ", 8)],
        "B": [("Sam", 8), ("Kai", 8), ("ГҐІЇЄ", 8)],
        "C": [("Sam", 8), ("Kai", 8), ("Mia", 8), ("Оля", 8)],
        "T": [("Тарас", 8)],
    }
)


def score_column(b, k):
    """The four totals on the match result, to compare between boards."""
    return b.frame(k).crop((290, 170, 350, 300)).tobytes()


def count_begins(b, k="P"):
    """Steps to the frame where the rim of the arena lights up in place of the lobby."""
    for _ in range(600):
        if max(sum(b.frame(k).getpixel((x, 240))) for x in range(20)) > 250:
            return
        b.t(33)
    raise RuntimeError("no countdown")


def finishes(b, ks, how):
    """The kids play on to the match result, then all tap AGAIN: one winner, same totals, a next match on every board?"""
    n = same = differ = 0
    while not b.over(ks[0]) and n < 1500:
        n += 1
        b.play(ks, 300)
        if all(b.banner(k) for k in ks):
            who = {T.winner(b, k) for k in ks}
            same, differ = same + (len(who) == 1), differ + (len(who) > 1)
            if len(who) > 1:
                b.shot(f"{how}-differ{differ}")
            b.t(2600)
    b.t(1500)
    b.shot(f"{how}-result")
    ok = all(b.over(k) for k in ks) and len({score_column(b, k) for k in ks}) == 1
    for k in reversed(ks):
        b.tap(k, *T.AGAIN)
        b.t(400)
    b.t(6000)
    b.shot(f"{how}-next")
    on = not any(b.over(k) for k in ks)
    print(f"{how}: one winner in {same} rounds, not in {differ}; same totals: {ok}; next match on all: {on}", flush=True)


def first_leaves(b):
    """The first board's kid holds the sign 1.3 s, that long after the count began (it lasts about 3 s). SEEDS=n for more runs."""
    for seed in range(int(os.environ.get("SEEDS", 1))):
        for ks in ("PO", "PKM", "PKNM"):
            for ms in (0, 700, 1700, 2600, 4000, 5500):
                how, stay = f"first-{len(ks)}-{ms}-{seed}", ks[1:]
                R.seed(seed)
                b.together(ks, os.environ.get("SEASONED") == "1", 0)
                count_begins(b)
                b.play(ks, ms)
                b.press("P", *SIGN, 1300)
                b.t(200)
                gone = b.left("P")
                for n in range(1, 7):
                    b.shot(f"{how}-{n}")
                    b.play(stay, 700)
                print(f"{how}: Pim {'left' if gone else 'IS STILL THERE'}", flush=True)
                finishes(b, stay, how)


def one_by_one(b):
    """Four boards; the first leaves, then the next first one, and so on; the last kid goes on with bots."""
    b.together("PKNM", ms=0)
    count_begins(b)
    b.play("PKNM", 3500)
    for n, k in enumerate("PKN"):
        b.press(k, *SIGN, 1300)
        for i in range(3):
            b.t(600)
            b.shot(f"onebyone-{n}-{i}")
        b.play("PKNM"[n + 1 :], 4000)
    finishes(b, "M", "onebyone")


def title(b, k="P"):
    im = b.frame(k)
    return any(im.getpixel((240, y)) == im.getpixel((160, y)) == im.getpixel((320, y)) == T.PINK for y in range(198, 210))


def tapped_out(b, gap, ms=0):
    """Pim is out and taps every gap ms where TAP TO SKIP is; Oki opens Tangle. Stops ms after the title came up."""
    R.seed(3)
    b.start("PO")
    b.open("P", 2500)
    b.wiggle("P")
    b.play("P", 1500)
    b.open("O")
    up = None
    while b.now[0] < 60000 and (up is None or b.now[0] < up + ms):
        b.tap("P", *T.PLAY)
        b.t(gap)
        if title(b):
            up = up or b.now[0]
        elif up:
            return b.now[0] - up
    return None


def rest(b):
    """After taps that never stop: does PLAY, TOGETHER or the sign work after a rest of so many ms, or at once?"""
    for gap in (100, 300, 500, 800):
        print(f"gap {gap}: taps for 25 s on the title start a match after {tapped_out(b, gap, 25000)}", flush=True)
        b.shot(f"rest-{gap}-mashed")
        for name, at in (("PLAY", T.PLAY), ("TOGETHER", T.TOGETHER), ("SIGN", SIGN)):
            works = []
            for pause in (0, 300, 600, 900, 1200, 1500, 2000):
                tapped_out(b, gap, 1500)
                b.t(pause)
                b.tap("P", *at)
                b.t(500)
                if not title(b):
                    works.append(gap + pause)
                if pause in (0, 2000):
                    b.shot(f"rest-{gap}-{name}-{pause}")
            print(f"gap {gap}: {name} works after a rest of {works} ms, of {[gap + p for p in (0, 300, 600, 900, 1200, 1500, 2000)]}", flush=True)


def at_once(b):
    """The title has just come up under Pim's tapping finger; so many ms later he taps TOGETHER or the sign."""
    for name, at in (("TOGETHER", T.TOGETHER), ("SIGN", SIGN)):
        works = []
        for ms in (0, 100, 200, 300, 400, 500, 600, 800, 1000):
            tapped_out(b, 300)
            b.t(ms)
            b.tap("P", *at)
            b.t(500)
            if not title(b):
                works.append(ms)
        print(f"{name} works {works} ms after the title came", flush=True)


def held_over(b):
    """Pim is out and wants to leave: he holds the sign 1.3 s from so many ms before the title comes up."""

    def until(ms):
        R.seed(3)
        b.start("PO")
        b.open("P", 2500)
        b.wiggle("P")
        b.play("P", 1500)
        b.open("O")
        while b.now[0] < ms if ms else not title(b):
            b.t(33)

    until(None)
    up = b.now[0]
    for hold in (300, 700, 1300):
        for before in (1500, 1200, 900, 600, 400, 200, 100, 30, -100, -300, -600):
            until(up - before)
            b.press("P", *SIGN, hold)
            b.t(500)
            where = "left" if b.left("P") else "title" if title(b) else "elsewhere"
            print(f"holds {hold} ms from {before} ms before the title: {where}", flush=True)
            b.shot(f"held-{hold}-{before}")


def goes_dark(b):
    """The first board is switched off, or freezes and wakes up 8 s later, that long after the count began."""
    for how in ("killed", "frozen"):
        for ks in ("PO", "PKM", "PKNM"):
            for ms in (700, 4000):
                name, stay = f"dark-{how}-{len(ks)}-{ms}", ks[1:]
                R.seed(1)
                b.together(ks, os.environ.get("SEASONED") == "1", 0)
                count_begins(b)
                b.play(ks, ms)
                p = b.sims.pop("P")
                if how == "killed":
                    p.kill()
                    p.wait()
                for n in range(9):
                    b.shot(f"{name}-{n}")
                    b.play(stay, 900)
                if how == "frozen":
                    b.sims["P"] = p
                    for n in range(4):
                        b.t(1500)
                        b.shot(f"{name}-wakes-{n}")
                finishes(b, stay, name)
                if how == "frozen":
                    b.shot(f"{name}-end")


def on_purpose(b):
    """Pim stops when the title comes, reads it for so long, then taps PLAY fast; or he never tapped and Oki's arrival brings it."""
    for read in (300, 700, 1000, 1500, 2500):
        for gap in (100, 200, 400):
            tapped_out(b, 300)
            b.t(read)
            t0, n = b.now[0], 0
            while title(b) and n < 40:
                b.tap("P", *T.PLAY)
                b.t(gap)
                n += 1
            print(f"reads {read} ms, taps every {gap + 166} ms: {'PLAY never works' if title(b) else f'PLAY works on tap {n}'}", flush=True)
            if n > 1:
                b.shot(f"purpose-{read}-{gap}")


def late_tap(b):
    """Rally, three boards. Juno waits on Results, Pim has gone to Tracks, Oki follows; Juno taps so many ms later, once or on and on."""
    k = M.Kids()
    k.now = b.now

    def leaving():
        rest = M.miss_the_start(k, "PJO", "tap")
        k.tilt("J", *M.WHEEL)
        k.finish(*rest)
        k.tap("P", *M.TRACKS)
        k.t(2000)
        k.tap("O", *M.TRACKS)

    leaving()
    t0 = k.now[0]
    while not k.cards("J"):
        k.t(33)
    print(f"Juno's cards come up {k.now[0] - t0} ms after Oki's finger is up", flush=True)
    for name, at in (("where Again was", M.late.AGAIN), ("Race!", M.late.RACE), ("Night Run", M.NIGHT), ("Desert", (155, 205))):
        for ms in (0, 300, 600, 900, 1100, 1200, 1300, 1400, 1500, 1700, 2000, 3000):
            leaving()
            k.t(ms)
            box = (150, 125, 330, 200)
            before = k.frame("J").crop(box).tobytes()
            k.tap("J", *at)
            k.t(500)
            does = "opens a page" if not k.cards("J") else "changes Race!" if k.frame("J").crop(box).tobytes() != before else "nothing"
            print(f"{name}, {ms} ms: {does}", flush=True)
            k.shot(f"late-{name.split()[0]}-{ms}".replace("!", ""))
    for gap in (150, 300, 500, 800):
        leaving()
        t0 = k.now[0]
        while k.now[0] < t0 + 12000 and (k.now[0] < t0 + 1000 or k.cards("J")):
            k.tap("J", *M.late.AGAIN)
            k.t(gap)
        print(f"taps every {gap + 166} ms: {'still on the cards after 12 s' if k.cards('J') else f'a track opens after {k.now[0] - t0} ms'}", flush=True)
        k.shot(f"late-on-and-on-{gap}")
    k.stop()


def ukrainian(b):
    """Names in Ukrainian on every page of Tangle, then of Rally."""
    b.together("ABCT", ms=700)
    b.shot("uk-1-lobby")
    count_begins(b, "A")
    b.play("ABCT", 4500)
    b.shot("uk-2-play")
    for n in range(1, 4):
        b.to_banner("A")
        b.t(300)
        b.shot(f"uk-3-round-{n}")
        b.play("ABCT", 3000)
    b.to_end("ABCT")
    b.t(1000)
    b.shot("uk-4-result")
    b.tap("B", *T.AGAIN)
    b.t(500)
    b.shot("uk-5-again")
    for k in "ACT":
        b.tap(k, *T.AGAIN)
        b.t(300)
    b.t(5000)
    b.press("A", *SIGN, 1300)
    b.t(300)
    b.shot("uk-6-left")
    b.t(4000)
    b.press("B", *SIGN, 1300)
    b.t(300)
    b.shot("uk-7-left")
    k = M.Kids()
    k.now = b.now
    b.stop()
    k.fresh("ABCT")
    k.t(1500)
    k.shot("uk-r1-cards")
    k.tilt("T", *M.FLAT)
    k.join(*"ABCT")
    k.look("uk-r2-ring", 9000)
    k.tilt("T", *M.WHEEL)
    k.t(6000)
    k.look("uk-r3-race", 3000)
    k.finish(*"BATC")
    k.look("uk-r4-results")
    k.again("A")
    k.look("uk-r5-again", 500)
    k.tap("B", *M.TRACKS)
    k.look("uk-r6-tracks", 700)
    k.stop()


def evening(b):
    """The normal pass, no help and no `dbg`: a whole Tangle match of three new kids and one more, then a whole Rally race."""
    b.together("PJO", ms=700)
    b.shot("eve-1-lobby")
    count_begins(b)
    T0 = b.now[0]
    b.play("PJO", 1000)
    n = 0
    while not b.over("P"):
        b.shot(f"eve-2-tangle-{n:02}")
        for _ in range(8):
            if not b.over("P"):
                b.play("PJO", 500)
        n += 1
    b.t(1000)
    b.shot("eve-3-result")
    print(f"the first Tangle match took {(b.now[0] - T0) // 1000} s", flush=True)
    for x in "OJP":
        b.tap(x, *T.AGAIN)
        b.t(700)
    b.t(6000)
    b.shot("eve-4-next")
    b.play("PJO", 6000)
    k = M.Kids()
    k.now, k.sims = b.now, b.sims
    for x in "PJO":
        k.press(x, *SIGN, 1300)
        k.t(900)
        k.tap(x, 192, 405)
        k.t(700)
        k.tilt(x, *M.WHEEL)
    k.shot("eve-5-launcher")
    k.back_in(*"PJO")
    k.look("eve-6-cards", 1000)
    k.join(*"PJO")
    k.look("eve-7-in", 300)
    T0 = k.now[0]
    for n in range(12):
        done = k.drive("PJO", 13000, lambda: k.now[0] > T0 + 15000 and all(k.dark(x) for x in "PJO"))
        k.look(f"eve-8-rally-{n:02}")
        if done:
            break
    k.t(2000)
    k.shot("eve-9-results")
    print(f"the Rally race took {(k.now[0] - T0) // 1000} s from Race! to all three on Results: {bool(done)}", flush=True)
    k.again(*"JPO")
    k.look("eve-a-again", 9000)


STEPS = {f.__name__: f for f in (first_leaves, one_by_one, goes_dark, rest, at_once, held_over, on_purpose, late_tap, ukrainian, evening)}

if __name__ == "__main__":
    F.loopback_up()
    os.makedirs(F.WORK, exist_ok=True)
    boards = T.Tangle()
    for step in sys.argv[1:] or STEPS:
        STEPS[step](boards)
    boards.stop()
