#!/usr/bin/env python3
"""Tangle's USB trace: record a board's TT lines and draw each round.

On the board, serial V toggles the trace (firmware/main.cpp); in the sim, `dbg trace` (to stderr). While it is on,
Tangle's play prints one line a frame (games/tangle/lab.cpp, Game::traceFrame):

  TT t=<ms> dt=<frame ms> a=<ax>,<ay>,<az> f=<fx>,<fy>,<fz> s=<steer x1000> h=<heading mrad> x=<px> y=<px> ev=<marks>

a: the raw gravity (mg, screen frame), f: filtered; marks joined by "|", "-" for none:
  start:<control>:<grip>:<speed/hole/turn/full/dead/expo%/smoothing>:lab<0|1>:bots<n>, tried, passed, crash:<cause>,
  end:<own|other|wall|alive>

  tangle_trace.py record PORT OUT.txt [--toggle]   keep the TT lines, print a line per round as it ends
  tangle_trace.py draw OUT.txt DIR                 one PNG per round: the path on the arena, steer and tilt in time
  tangle_trace.py selftest                         a synthetic trace through the parser and the drawing
"""

from __future__ import annotations

import argparse
import math
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path


@dataclass
class Frame:
    t: int
    dt: int
    a: tuple[int, int, int]
    f: tuple[int, int, int]
    steer: float
    heading: float
    x: float
    y: float
    marks: list[str]


@dataclass
class Round:
    start: str = ""
    frames: list[Frame] = field(default_factory=list)
    end: str = ""

    def count(self, mark: str) -> int:
        return sum(fr.marks.count(mark) for fr in self.frames)

    def summary(self) -> str:
        secs = (self.frames[-1].t - self.frames[0].t) / 1000 if self.frames else 0
        frames = len(self.frames)
        fps = frames * 1000 / max(1, sum(fr.dt for fr in self.frames))
        full = sum(abs(fr.steer) >= 0.99 for fr in self.frames) * 100 // max(1, frames)
        return f"{self.start or '?'}  {secs:.1f} s  end {self.end or '?'}  holes {self.count('passed')}/{self.count('tried')}  full {full}%  {fps:.0f} fps"


def parse_line(line: str) -> Frame | None:
    line = line.strip()
    if not line.startswith("TT "):
        return None
    kv = dict(part.split("=", 1) for part in line[3:].split() if "=" in part)
    try:
        a = tuple(int(v) for v in kv["a"].split(","))
        f = tuple(int(v) for v in kv["f"].split(","))
        ev = kv.get("ev", "-")
        return Frame(
            int(kv["t"]),
            int(kv["dt"]),
            (a[0], a[1], a[2]),
            (f[0], f[1], f[2]),
            int(kv["s"]) / 1000,
            int(kv["h"]) / 1000,
            float(kv["x"]),
            float(kv["y"]),
            [] if ev == "-" else ev.split("|"),
        )
    except (KeyError, ValueError, IndexError):
        return None


class Rounds:
    """Frames into rounds. A line's marks are in the order they happened: an end before a start on one line (the Lab
    starting over) closes the last round there, and the line's frame is the new round's first."""

    def __init__(self) -> None:
        self.done: list[Round] = []
        self.now: Round | None = None

    def add(self, fr: Frame) -> Round | None:
        ended = None
        opens = any(m.startswith("start:") for m in fr.marks)
        for m in fr.marks:
            if m.startswith("end:") and self.now:
                self.now.end = m[len("end:") :]
                if opens:
                    ended = self._close()
            elif m.startswith("start:"):
                if self.now and self.now.frames:
                    ended = self._close()
                self.now = Round(start=m[len("start:") :])
        if self.now is None:
            self.now = Round()
        self.now.frames.append(fr)
        if not opens and self.now.end:
            ended = self._close()
        return ended

    def _close(self) -> Round:
        r = self.now
        assert r is not None
        self.done.append(r)
        self.now = None
        return r

    def finish(self) -> list[Round]:
        if self.now and self.now.frames:
            self._close()
        return self.done


def read(path: Path) -> list[Round]:
    rounds = Rounds()
    for line in path.read_text().splitlines():
        fr = parse_line(line)
        if fr:
            rounds.add(fr)
    return rounds.finish()


def tilt_deg(f: tuple[int, int, int], f0: tuple[int, int, int]) -> float:
    """How far the filtered gravity turned from the round's first, in degrees (the trace has no neutral)."""
    dot = sum(p * q for p, q in zip(f, f0, strict=True))
    n = math.sqrt(sum(p * p for p in f)) * math.sqrt(sum(q * q for q in f0))
    return math.degrees(math.acos(max(-1.0, min(1.0, dot / n)))) if n else 0.0


def steer_colour(s: float) -> tuple[int, int, int]:
    """Left blue, straight white, right red, by how hard."""
    k = min(1.0, abs(s))
    return (255, int(255 * (1 - k)), int(255 * (1 - k))) if s > 0 else (int(255 * (1 - k)), int(255 * (1 - k)), 255)


def draw(r: Round, out: Path) -> None:
    from PIL import Image, ImageDraw

    w, h = 480 + 600, 480
    img = Image.new("RGB", (w, h), (8, 10, 18))
    d = ImageDraw.Draw(img)
    d.ellipse((240 - 224, 240 - 224, 240 + 224, 240 + 224), outline=(60, 120, 140), width=2)
    for p, q in zip(r.frames, r.frames[1:], strict=False):
        d.line((p.x, p.y, q.x, q.y), fill=steer_colour(q.steer), width=3)
    for fr in r.frames:
        for m in fr.marks:
            if m == "tried":
                d.ellipse((fr.x - 7, fr.y - 7, fr.x + 7, fr.y + 7), outline=(255, 210, 0), width=2)
            elif m == "passed":
                d.ellipse((fr.x - 5, fr.y - 5, fr.x + 5, fr.y + 5), fill=(80, 255, 80))
            elif m.startswith("crash:"):
                d.line((fr.x - 9, fr.y - 9, fr.x + 9, fr.y + 9), fill=(255, 60, 60), width=3)
                d.line((fr.x - 9, fr.y + 9, fr.x + 9, fr.y - 9), fill=(255, 60, 60), width=3)
    # Steer (-1..1, white) and tilt (degrees from the round's first, cyan, 0..45) against time.
    x0, x1, top, mid, bot = 500, w - 20, 40, 200, 440
    d.text((x0, 8), r.summary()[:90], fill=(230, 230, 230))
    d.line((x0, mid, x1, mid), fill=(60, 60, 70))
    d.text((x0, top - 14), "steer", fill=(230, 230, 230))
    d.text((x0, mid + 30), "tilt 0..45 deg", fill=(80, 230, 255))
    if len(r.frames) > 1:
        t0, t1 = r.frames[0].t, r.frames[-1].t
        f0 = r.frames[0].f

        def tx(t: int) -> float:
            return x0 + (x1 - x0) * (t - t0) / max(1, t1 - t0)

        steer = [(tx(fr.t), mid - fr.steer * (mid - top)) for fr in r.frames]
        tilt = [(tx(fr.t), bot - min(45.0, tilt_deg(fr.f, f0)) / 45 * (bot - mid - 40)) for fr in r.frames]
        d.line(steer, fill=(240, 240, 240), width=2)
        d.line(tilt, fill=(80, 230, 255), width=2)
        for fr in r.frames:
            for m in fr.marks:
                c = {"tried": (255, 210, 0), "passed": (80, 255, 80)}.get(m, (255, 60, 60) if m.startswith("crash:") else None)
                if c:
                    d.line((tx(fr.t), top, tx(fr.t), bot), fill=c)
    img.save(out)


def record(port: str, out: Path, toggle: bool, baud: int) -> None:
    try:
        import serial
    except ImportError:
        sys.exit("record needs pyserial: pip install pyserial (or: uv run --with pyserial tools/tangle_trace.py record ...)")
    rounds = Rounds()
    with serial.Serial(port, baud, timeout=1) as s, out.open("a") as f:
        if toggle:
            s.write(b"V\n")
        print(f"recording {port} to {out}; ctrl-c stops", file=sys.stderr)
        try:
            while True:
                line = s.readline().decode("ascii", "replace")
                fr = parse_line(line)
                if not fr:
                    continue
                f.write(line.strip() + "\n")
                ended = rounds.add(fr)
                if ended:
                    print(f"round {len(rounds.done)}: {ended.summary()}", flush=True)
        except KeyboardInterrupt:
            pass
        finally:
            if toggle:
                s.write(b"V\n")


def draw_all(trace: Path, outdir: Path) -> list[Path]:
    outdir.mkdir(parents=True, exist_ok=True)
    made = []
    for i, r in enumerate(read(trace), 1):
        p = outdir / f"round_{i:03d}.png"
        draw(r, p)
        made.append(p)
        print(f"{p}: {r.summary()}")
    return made


def synthetic() -> str:
    """Two rounds: a circle with a hole tried and passed and a crash; then one steered right and left, ended alive."""
    lines = []
    t = 0
    for rnd in range(2):
        for k in range(120):
            t += 16
            s = 0.6 if rnd == 0 else (1.0 if k < 60 else -1.0)
            a = k * 0.05
            marks = []
            if k == 0:  # the Lab starting over: the last round's end and this one's start on one line
                marks += (["crash:own", "end:own"] if rnd else []) + [f"start:grip:wheel:50/32/2.1/22/2.5/35/1.5:lab{rnd}:bots{3 * rnd}"]
            if rnd == 0 and k == 40:
                marks.append("tried")
            if rnd == 0 and k == 44:
                marks.append("passed")
            if k == 119 and rnd == 1:
                marks.append("end:alive")
            x, y = 240 + 100 * math.cos(a), 240 + 100 * math.sin(a)
            lines.append(f"TT t={t} dt=16 a=0,1000,{k} f={int(300 * s)},950,0 s={int(s * 1000)} h={int(a * 1000)} x={x:.1f} y={y:.1f} ev={'|'.join(marks) or '-'}")
        lines.append("[porthole] something else on the line")
    return "\n".join(lines) + "\n"


def selftest() -> None:
    assert parse_line("noise") is None and parse_line("TT t=1 dt=x") is None
    with tempfile.TemporaryDirectory() as tmp:
        trace = Path(tmp) / "t.txt"
        trace.write_text(synthetic())
        rounds = read(trace)
        assert len(rounds) == 2, rounds
        assert len(rounds[0].frames) == 120 and len(rounds[1].frames) == 120, [len(r.frames) for r in rounds]
        a, b = rounds
        assert a.start.startswith("grip:wheel:50/32") and a.end == "own" and a.count("tried") == 1 and a.count("passed") == 1, a.summary()
        assert b.end == "alive" and len(b.frames) == 120 and "holes 0/0" in b.summary() and "full 100%" in b.summary(), b.summary()
        assert "62 fps" in a.summary(), a.summary()
        assert abs(tilt_deg((0, 1000, 0), (0, 0, -1000)) - 90) < 1e-6
        try:
            import PIL  # noqa: F401
        except ImportError:
            print("tangle_trace selftest: parser ok; Pillow missing, drawing not checked")
            return
        made = draw_all(trace, Path(tmp) / "png")
        assert len(made) == 2 and all(p.stat().st_size > 1000 for p in made)
    print("tangle_trace selftest: ok")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    rec = sub.add_parser("record", help="keep a board's TT lines")
    rec.add_argument("port")
    rec.add_argument("out", type=Path)
    rec.add_argument("--toggle", action="store_true", help="send V at the start and the end (the trace's switch)")
    rec.add_argument("--baud", type=int, default=115200)
    dr = sub.add_parser("draw", help="one PNG per round")
    dr.add_argument("trace", type=Path)
    dr.add_argument("outdir", type=Path)
    sub.add_parser("selftest")
    args = ap.parse_args()
    if args.cmd == "record":
        record(args.port, args.out, args.toggle, args.baud)
    elif args.cmd == "draw":
        draw_all(args.trace, args.outdir)
    else:
        selftest()


if __name__ == "__main__":
    main()
