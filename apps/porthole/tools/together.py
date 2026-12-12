#!/usr/bin/env python3
"""Rally's race together on two to four sims at once: `snap --serve` processes on this computer, each in its own
directory (its own saves), talking over UDP on 127.0.0.1 (host/sim.cpp SimLan), driven in step from here. Each turns
Race together on first (Device 3/3; off by default, so a sim's Rally is solo).

  python3 tools/together.py OUTDIR [--players N] [--chaos ROOM[:SEED]]   # after `make build/host/snap`; writes OUTDIR/<kid>_*.bmp

All on the track cards: each sees the others' faces and Race!. Sam taps it, then the others, inside the party's few
seconds; all set their grip and race on Sam's last track; the last kid in finishes first.
Exits non-zero when a screen is not the one expected."""

import argparse
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SNAP = os.path.join(HERE, "..", "build", "host", "snap")
# Rally's targets (games/racing/render.h), at their centers in logical pixels.
RACE, GO = (80, 20), (106, 124)


class Sim:
    def __init__(self, name, profiles, out, chaos=None):
        self.name, self.out = name, out
        self.dir = tempfile.mkdtemp(prefix=f"porthole-{name}-")
        os.makedirs(os.path.join(self.dir, "build", "host"))
        args = [SNAP, "--serve", "--fresh"] + (["--chaos", chaos] if chaos else [])
        self.p = subprocess.Popen(args, cwd=self.dir, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.do("dbg together")  # Device 3/3's Race together: off on a fresh board
        for kid in profiles:
            self.do(f"profile {kid} 7")
        self.do("app Rally")

    def cmd(self, line):
        self.p.stdin.write((line + "\n").encode())
        self.p.stdin.flush()
        reply = self.p.stdout.readline().decode().strip()
        while reply != "ok":  # a script command's own output comes first
            if reply.startswith("screen="):
                self.screen = reply[7:]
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


def tick(sims, ms):
    for _ in range(0, ms, 66):
        for s in sims:
            s.cmd("tick 66")


def expect(sims, screen):
    for s in sims:
        s.expect(screen)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out", nargs="?", default=".")
    ap.add_argument("--players", type=int, choices=(2, 3, 4), default=2)
    ap.add_argument("--chaos", metavar="ROOM[:SEED]", help="each sim's link in a host/chaos.h room, seeds SEED, SEED+1, ...")
    a = ap.parse_args()
    players, out = a.players, os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    kids = [("sam", ["Sam"]), ("oki", ["Kai", "Oki"]), ("kai", ["Kai"]), ("mia", ["Mia"])][:players]
    room, _, seed = (a.chaos or "").partition(":")
    chaos = [f"{room}:{int(seed or 1) + i}" if room else None for i in range(players)]
    sims = [Sim(name, profiles, out, chaos[i]) for i, (name, profiles) in enumerate(kids)]
    try:
        tick(sims, 1000)
        sims[0].snap("tracks")
        for i, s in enumerate(sims):
            s.do(f"tap {RACE[0]} {RACE[1]}")
            tick(sims, 300)
            if i == 1:
                sims[0].snap("in_tracks")  # two in: "In! Go in N"
                sims[-1].snap("ready_tracks")
        tick(sims, 6000)
        expect(sims, "race_calibrate")
        for s in sims[:-1]:
            s.do(f"tap {GO[0]} {GO[1]}")
            tick(sims, 1200)
            s.do(f"tap {GO[0]} {GO[1]}")
        tick(sims, 400)
        sims[0].snap("waiting")
        sims[-1].do(f"tap {GO[0]} {GO[1]}")
        tick(sims, 1200)
        sims[-1].do(f"tap {GO[0]} {GO[1]}")
        tick(sims, 600)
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
    finally:
        for s in sims:
            s.close()
    print(f"together: ok, {players} players,", out)


if __name__ == "__main__":
    main()
