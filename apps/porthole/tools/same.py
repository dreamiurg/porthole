#!/usr/bin/env python3
"""Proves a change is invisible: this tree against another commit, frame by frame, event by event, save by save.

  python3 tools/same.py [--base REV] [--report-only] [word ...]     (make same [BASE=REV]; it builds this tree's sim first)
  python3 tools/same.py --selftest

Plays every scenario of tests/playtests/ and a fixed-seed monkey in every game on two sims, REV's (default: where this
branch left origin/main; built under local/same/ at the repo root, 250 MB a commit, safe to delete) and this tree's, with
the same script, recorded by the sim's --record (host/record.h). Three lists must be identical: the hash of every
presented frame, every telemetry event with its props in order, and every byte saved, the open game's takeSave and
takeSide at the end included. Scenarios and games come from REV: what it does not have, there is nothing to compare
with. With words, only the scenarios (a game's monkey is `monkey <game>`) that contain one. --report-only prints the
differences and exits 0.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from itertools import zip_longest
from pathlib import Path

import playtest

ROOT = playtest.ROOT
REPO = ROOT.parent.parent
APP = ROOT.relative_to(REPO)
KINDS = {"F": "frames", "T": "telemetry", "S": "saves"}
# shortcut: a REV from before --record borrows these; drop this once no branch starts that far back
RECORDER = ("host/record.h", "host/sim.cpp", "os/telemetry.h", "os/telemetry.cpp")
LIMIT = 300 * playtest.TIMEOUT_SCALE  # seconds a run: only a hang takes that long


def git(*args):
    return subprocess.run(["git", *args], cwd=REPO, check=True, capture_output=True, text=True).stdout.strip()


def base_app(rev):
    """REV's app folder with its sim built, kept per commit."""
    sha = git("rev-parse", "--verify", f"{rev}^{{commit}}")
    tree = REPO / "local" / "same" / sha[:12]
    app = tree / APP
    if not app.exists():
        tree.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=tree.parent) as tmp:
            copy = Path(tmp) / "tree"
            copy.mkdir()
            with subprocess.Popen(["git", "archive", sha, APP.as_posix(), "tools"], cwd=REPO, stdout=subprocess.PIPE) as tar:
                subprocess.run(["tar", "-x", "-C", str(copy)], stdin=tar.stdout, check=True)
            if tar.returncode:
                sys.exit(f"same: git archive {sha} failed")
            if not (copy / APP / RECORDER[0]).exists():  # REV is from before --record: lend it this tree's
                for f in RECORDER:
                    shutil.copy(ROOT / f, copy / APP / f)
            copy.rename(tree)  # only once whole: a cut-short copy is never used
    build = subprocess.run(["make", "-C", str(app), "snap"], capture_output=True, text=True)
    if build.returncode:
        sys.exit(f"same: {sha[:12]} does not build\n{build.stderr[-4000:]}")
    return sha, app


def monkeys(app):
    """A fixed-seed monkey per game: three visits, held three ways, the last after a day away."""
    folders = [*app.glob("games/*/"), *app.glob("addons/*/")]
    names = {}
    for folder in folders:
        found = {n for f in folder.glob("*.h") for n in re.findall(r'\bname\(\) const override \{ return "([^"]+)"', f.read_text())}
        if len(found) != 1:
            sys.exit(f"same: no App::name() found in {folder}")
        names[folder.name] = found.pop().replace(" ", "-")
    out = {}
    for i, (folder, name) in enumerate(sorted(names.items())):
        lines = ["spool reader", "spool key"] if folder == "spools" else []
        lines += ["reset", "tilt 0 1000 0", "profile Sam 8"]
        for visit, tilt in enumerate(("0 1000 0", "250 900 -300", "-300 600 -740")):
            lines += [f"tilt {tilt}", f"app {name}", "wait 1500", f"monkey 120 {1000 + i * 10 + visit}", "reboot", "tap 80 70", "wait 600"]
            lines += ["skip 86400"] if visit == 1 else []
        lines += [f"app {name}", "wait 6000"]  # ends in the game, so its last save is compared
        out[f"monkey {folder}"] = lines
    return out


def run(snap, lines, *flags):
    """The sim's (stdout, --record log) for one script, in a folder of its own."""
    with tempfile.TemporaryDirectory() as tmp:
        cwd = Path(tmp)
        (cwd / "build" / "host").mkdir(parents=True)
        out = playtest.run_script([str(snap), *flags], cwd, lines, time.monotonic() + LIMIT, LIMIT)
        log = cwd / "record.txt"
        return out, log.read_text().splitlines() if log.exists() else []


def record(snap, lines):
    """One recorded run: {kind: its lines}."""
    _, log = run(snap, lines, "--record", "record.txt")
    return {k: [line for line in log if line[0] == k] for k in KINDS}


def differences(was, now):
    """The first line that differs of each kind, as text; empty when the runs are the same."""
    out = []
    for kind, name in KINDS.items():
        apart = [(i, a, b) for i, (a, b) in enumerate(zip_longest(was[kind], now[kind])) if a != b]
        if apart:
            i, a, b = apart[0]
            out += [f"{name}: {len(apart)} of {max(len(was[kind]), len(now[kind]))} differ, first #{i}", f"  was {a}", f"  now {b}"]
    return out


def compare(name, job, snaps):
    """(name, counts, differences) of one scenario, a file or a monkey's lines, on both sims."""
    who = "REV"
    try:
        lines = playtest.expand(job, lambda so_far: run(snaps[0], so_far)[0])[0] if isinstance(job, Path) else job
        was = record(snaps[0], lines)
        who = "this tree"
        now = record(snaps[1], lines)
    except playtest.Fail as e:
        return name, {}, [f"{who} cannot play it: {e}", *e.context]
    return name, {k: len(v) for k, v in was.items()}, differences(was, now)


def selftest():
    run = {"F": ["F 0 home aa 0", "F 40 home bb 0"], "T": ["T 1 round_finished - level=1"], "S": ["S save a-s0 0102"]}
    assert differences(run, run) == []
    for kind, line in (("F", "F 40 home bc 0"), ("T", "T 1 round_finished - level=2"), ("S", "S save a-s0 0103")):
        found = differences(run, {**run, kind: [*run[kind][:-1], line]})
        assert found[0].startswith(f"{KINDS[kind]}: 1 of") and found[2] == f"  now {line}", found
    assert differences(run, {**run, "T": []})[2] == "  now None"  # an event lost at the end counts
    print("same: self-test passed")


def verdict(results, sha, whole):
    """Prints the differences and the totals; True when there were none."""
    bad = [(name, found) for name, _, found in results if found]
    total = {k: sum(counts.get(k, 0) for _, counts, _ in results) for k in KINDS}
    for name, found in sorted(bad):
        print(f"DIFFERS {name}", *(f"    {line}" for line in found), sep="\n")
    if whole and not all(total.values()):  # a recorder that writes nothing would agree with anything
        sys.exit(f"same: nothing recorded to compare: {total}")
    counted = ", ".join(f"{total[k]} {name}" for k, name in KINDS.items())
    print(f"same: {len(results) - len(bad)} of {len(results)} scenarios identical to {sha[:12]} ({counted})")
    return not bad


def pick(app, words):
    """{name: a scenario file, or a monkey's lines} of the scenarios asked for, the slowest first."""
    jobs = monkeys(app) | {p.stem: p for p in playtest.slowest_first((app / "tests/playtests").glob("*.txt"))}
    jobs = {n: j for n, j in jobs.items() if not words or any(w in n for w in words)}
    return jobs or sys.exit("same: no scenario matches")


def main():
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    parser.add_argument("--base")
    parser.add_argument("--report-only", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("words", nargs="*")
    args = parser.parse_args()
    if args.selftest:
        return selftest()
    sha, app = base_app(args.base or git("merge-base", "HEAD", "origin/main"))
    snaps = (app / "build/host/snap", ROOT / "build/host/snap")
    jobs = pick(app, args.words)
    with ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        results = list(pool.map(lambda n: compare(n, jobs[n], snaps), jobs))
    sys.exit(0 if verdict(results, sha, not args.words) or args.report_only else 1)


if __name__ == "__main__":
    main()
