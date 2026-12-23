#!/usr/bin/env python3
"""Rally's race together (or, --game tangle, a match of Tangle together) on two to four sims at once: `snap --serve` processes on this computer, each in its own
directory (its own saves), talking over UDP on 127.0.0.1 (host/sim.cpp SimLan), driven in step from here. Playing
together is always on, so a fresh sim needs no switch.

  python3 tools/together.py OUTDIR [--players N] [--chaos ROOM[:SEED]] [--game tangle [--apart]]   # after `make build/host/snap`
                                                                                       # writes OUTDIR/<kid>_*.bmp

All on the track cards: each sees the others' faces and Race!. Sam taps it, then the others, inside the party's few
seconds; all lift the puck like a wheel (the ring page fills: ready) and race on Sam's last track; the last kid in finishes first. Tangle: grown-ups' profiles
tap TOGETHER on the title, lock in the lobby and play rounds (held straight) until the match's Win page; with three or
more the last goes Home there (the others say it left), the guests tap AGAIN and wait, and the host's AGAIN starts the
next match for all.
Exits non-zero when a screen is not the one expected."""

import argparse
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SNAP = os.path.join(HERE, "..", "build", "host", "snap")
# Rally's targets (games/racing/render.h), at their centers in logical pixels.
RACE, AGAIN = (80, 41), (52, 112)  # Rally's cards and Results (games/racing/render.h)
TOGETHER, MAIN, EXIT = (80, 134), (80, 117), (80, 18)  # Tangle's title, Again, the home sign (games/tangle/render.h)


class Sim:
    app = ("Rally", 7)  # the game and the profiles' age

    def __init__(self, name, profiles, out, chaos=None):
        self.name, self.out = name, out
        self.dir = tempfile.mkdtemp(prefix=f"porthole-{name}-")
        os.makedirs(os.path.join(self.dir, "build", "host"))
        args = [SNAP, "--serve", "--fresh"] + (["--chaos", chaos] if chaos else [])
        self.p = subprocess.Popen(args, cwd=self.dir, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        for kid in profiles:
            self.do(f"profile {kid} {self.app[1]}")
        self.do(f"app {self.app[0]}")

    def cmd(self, line):
        self.p.stdin.write((line + "\n").encode())
        self.p.stdin.flush()
        reply = self.p.stdout.readline().decode().strip()
        self.said = []
        while reply != "ok":  # a script command's own output comes first
            if reply.startswith("screen="):
                self.screen = reply[7:]
            self.said.append(reply)
            reply = self.p.stdout.readline().decode().strip()

    def do(self, line):
        self.cmd("do " + line)

    def snap(self, shot):
        self.do(f"snap together_{shot}")
        os.replace(os.path.join(self.dir, "build", "host", f"together_{shot}.bmp"), os.path.join(self.out, f"{self.name}_{shot}.bmp"))

    def expect(self, screen):
        self.do("screen")
        if self.screen != screen:
            sys.exit(f"{self.name}: on {self.screen}, expected {screen}")

    def close(self):
        self.p.stdin.close()
        self.p.wait()
        self.p.stdout.close()


class TangleSim(Sim):
    app = ("Tangle", 18)


def tick(sims, ms):
    for _ in range(0, ms, 66):
        for s in sims:
            s.cmd("tick 66")


def expect(sims, screen):
    for s in sims:
        s.expect(screen)


def rally(sims):
    sims[-1].do("tilt 0 0 -1000")  # the last kid's puck lies flat until the ring page
    tick(sims, 1000)
    sims[0].snap("tracks")
    for i, s in enumerate(sims):
        s.do(f"tap {RACE[0]} {RACE[1]}")
        tick(sims, 300)
        if i == 0:
            sims[-1].snap("friend_in")  # a tick on the face of the kid who tapped Race!
        if i == 1:
            sims[0].snap("in_tracks")  # two in: "In! Go in N"
            sims[-1].snap("ready_tracks")
    tick(sims, 6000)
    expect(sims, "race_calibrate")
    tick(sims, 2000)  # held like a wheel, the ring fills: ready; the last kid's puck still lies flat
    sims[0].snap("waiting")
    sims[-1].do("tilt 0 1000 0")
    tick(sims, 2200)
    expect(sims, "race_countdown")
    tick(sims, 9000)
    expect(sims, "race_play")
    for s in sims:
        s.snap("race")
    for s in reversed(sims):
        s.do("dbg lastlap")
        tick(sims, 1500)
    sims[0].snap("results_waiting")
    tick(sims, 7000)
    expect(sims, "race_results")
    for s in sims:
        s.snap("results")
    for s in sims[:-1]:
        s.do(f"tap {AGAIN[0]} {AGAIN[1]}")
    tick(sims, 3000)  # their rings fill: with two ready, the seconds until they go without the last kid
    sims[-1].snap("again")
    sims[-1].do(f"tap {AGAIN[0]} {AGAIN[1]}")
    tick(sims, 3000)
    expect(sims, "race_countdown")


def apart(sims):
    """--apart: the last board goes out of range for 6 s mid-match (it plays on alone), then comes back and gives way."""
    last = sims[-1]
    last.do("screen")
    last.cmd("apart 1")
    tick(sims, 2000)
    last.snap("apart")
    tick(sims, 4000)
    last.do("screen")
    last.snap("alone")
    last.cmd("apart 0")
    tick(sims, 1500)
    for s in sims:
        s.snap("healed")


def to_win(sims, cut):
    """Plays to the Win page; with `cut`, the last sim goes out of range after the first round's card."""
    over = False
    for _ in range(600):  # straight ahead, every round ends on the wall: the match is over within a few minutes
        tick(sims, 300)
        sims[0].do("screen")
        if sims[0].screen == "tangle_over" and not over:
            over = True
            tick(sims, 800)  # past the crash, the card
            for s in sims:
                s.snap("over")
            if cut:
                apart(sims)
        if sims[0].screen == "tangle_win":
            break
    tick(sims, 1000)
    expect(sims, "tangle_win")


def same_end(sims):
    """Every board ends the match with the same scores (so the same winner)."""
    ends = set()
    for s in sims:
        s.snap("win")
        s.do("debug")
        ends.add(next(w for line in s.said for w in line.split() if w.startswith("score=")))
    if len(ends) > 1:
        sys.exit(f"the boards end the match differently: {sorted(ends)}")


def tangle(sims, cut=False):
    for s in sims:
        s.do("tilt 0 1000 0")
        s.do("dbg title")  # past the how-to card a first match opens on
    tick(sims, 1000)
    sims[0].snap("title")
    for s in sims:
        s.do(f"tap {TOGETHER[0]} {TOGETHER[1]}")
        tick(sims, 300)
    tick(sims, 1500)
    sims[0].snap("lobby")
    tick(sims, 7000)
    for s in sims:
        s.do("screen")
        if s.screen not in ("tangle_count", "tangle_play", "tangle_over"):
            sys.exit(f"{s.name}: on {s.screen}, expected a round together")
    tick(sims, 3000)
    for s in sims:
        s.snap("play")
    to_win(sims, cut)
    same_end(sims)
    if len(sims) > 2:  # one goes Home: the others say so, and the party plays on without it
        sims[-1].do(f"tap {EXIT[0]} {EXIT[1]}")
        sims = sims[:-1]
        tick(sims, 400)
        sims[0].snap("left")
        tick(sims, 3000)  # the notice's time
    for s in sims[1:]:
        s.do(f"tap {MAIN[0]} {MAIN[1]}")
    tick(sims, 600)
    expect(sims, "tangle_win")  # a guest's AGAIN waits for the host's
    sims[0].snap("wants_again")
    sims[1].snap("waiting")
    sims[0].do(f"tap {MAIN[0]} {MAIN[1]}")
    tick(sims, 400)
    expect(sims, "tangle_count")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out", nargs="?", default=".")
    ap.add_argument("--players", type=int, choices=(2, 3, 4), default=2)
    ap.add_argument("--game", choices=("rally", "tangle"), default="rally")
    ap.add_argument("--chaos", metavar="ROOM[:SEED]", help="each sim's link in a host/chaos.h room, seeds SEED, SEED+1, ...")
    ap.add_argument("--apart", action="store_true", help="tangle: the last board out of range for 6 s after round 1")
    a = ap.parse_args()
    players, out = a.players, os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    kids = [("sam", ["Sam"]), ("oki", ["Kai", "Oki"]), ("kai", ["Kai"]), ("mia", ["Mia"])][:players]
    room, _, seed = (a.chaos or "").partition(":")
    chaos = [f"{room}:{int(seed or 1) + i}" if room else None for i in range(players)]
    kind = TangleSim if a.game == "tangle" else Sim
    sims = [kind(name, profiles, out, chaos[i]) for i, (name, profiles) in enumerate(kids)]
    try:
        if a.game == "tangle":
            tangle(sims, a.apart)
        else:
            rally(sims)
    finally:
        for s in sims:
            s.close()
    print(f"together: ok, {a.game}, {players} players,", out)


if __name__ == "__main__":
    main()
