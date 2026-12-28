#!/usr/bin/env python3
"""Porthole playtest runner (the shell and Pets Club): scripted playthroughs with assertions, a UI audit, and sanitizer monkey runs.

  python3 tools/playtest.py            every scenario in tests/playtests/ (make playtest builds the sims first)
  python3 tools/playtest.py 06 monkey  only scenarios whose file name contains one of the words

PLAYTEST_SNAP and PLAYTEST_OUT override the non-monkey sim binary and the report directory, and PLAYTEST_TIMEOUT_SCALE
multiplies every scenario's time limit (make coverage sets all three: its -O0 sim is slower). PLAYTEST_TOUCH=ROOM plays
every scripted scenario through one of host/touch_noise.h's rooms (`shaky`: noise the board must absorb, so every check
still holds), PLAYTEST_TOUCH_MONKEY=ROOM the monkeys' gestures (make playtest-touch), each seeded by its scenario's name.

A scenario is a sim script (host/sim.cpp) plus runner directives; docs/playtesting.md has the syntax and the rules.
Directives that need live state (follow-glow, solve-word, turn-pages, answer-book, answer-puzzle, answer-read, answer-uk, wait-until) run the script so far, read the
answer and append the taps or waits: the sim is deterministic, so every run replays the same game. Report: build/playtest/report.md.
"""

import math
import os
import re
import subprocess
import sys
import tempfile
import time
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

# Imported once here, not inside the scenarios' threads: two threads importing it at once can see it half loaded.
try:
    import pixel_audit
except ModuleNotFoundError as e:
    if e.name != "PIL":
        raise
    pixel_audit = None

ROOT = Path(__file__).resolve().parent.parent
OUT = Path(os.environ.get("PLAYTEST_OUT") or ROOT / "build" / "playtest").resolve()
SNAP = Path(os.environ.get("PLAYTEST_SNAP") or ROOT / "build" / "host" / "snap").resolve()
TIMEOUT_SCALE = float(os.environ.get("PLAYTEST_TIMEOUT_SCALE") or 1)
_pal = (ROOT / "os/api/palette.h").read_text()


def _block(pattern: str, text: str) -> str:
    """First capture group of a required source pattern; fail loudly if the source moved."""
    m = re.search(pattern, text, re.S)
    if not m:
        raise SystemExit(f"playtest: pattern not found in game source: {pattern}")
    return m[1]


PALETTE = [int(h, 16) for h in re.findall(r"0x([0-9A-Fa-f]{6})", _block(r"PALETTE_RGB\[C_COUNT\] = \{(.*?)\};", _pal))]
COLOR = [n.lower() for n in re.findall(r"\bC_([A-Z]+)\b", _block(r"enum Col : uint8_t \{(.*?)\};", _pal))][: len(PALETTE)]


def _bodies(text: str, opener: str) -> list:
    """Every function body that starts with `opener` (ending in its `{`), up to the brace that closes it."""
    out = []
    for m in re.finditer(re.escape(opener), text):
        depth, i = 1, m.end()
        while depth and i < len(text):
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        out.append(text[m.end() : i])
    return out


def _screens() -> set:
    """The shell's screen names and every game's (each lists its names in a `static const char* const N[]`, in any of the
    game's .cpp files: a game split into screen files keeps its table wherever screenName() lives).

    expect-screen matches by name alone, so a name two sources share is ambiguous: fail and ask for a game prefix."""
    literal = r'"(\w+(?:\.\w+)*)"'  # Island's media screens include "card.0"
    table = r"static const char\* (?:const )?N\[\w*\] = \{(.*?)\};"
    tables = [("shell/shell.cpp", _block(table, (ROOT / "shell/shell.cpp").read_text()))]
    for path in sorted([*ROOT.glob("games/*/*.cpp"), *ROOT.glob("addons/*/*.cpp")]):
        text = path.read_text()
        tables += [(path.relative_to(ROOT).as_posix(), t) for t in re.findall(table, text, re.S)]
        for body in _bodies(text, "screenName() const {"):  # names returned as plain literals
            tables.append((path.relative_to(ROOT).as_posix(), " ".join(f'"{n}"' for n in re.findall("return " + literal, body))))
        # A name built at run time from a prefix and a table (Toy Town: "toytown_%s" over PAGES): every prefixed entry.
        for prefix, name in re.findall(r'"(\w+_)%s",\s*(\w+)\[', text):
            sources = [text] + [h.read_text() for h in path.parent.glob("*.h")]
            entries = next((m[1] for m in (re.search(name + r"\[\w*\] = \{(.*?)\};", t, re.S) for t in sources) if m), "")
            tables.append((path.relative_to(ROOT).as_posix(), " ".join(f'"{prefix}{e}"' for e in re.findall(literal, entries))))
    owner: dict = {}
    for src, names in tables:
        for name in re.findall(literal, names):
            if owner.setdefault(name, src) != src:
                raise SystemExit(f"playtest: screen name {name!r} is in {owner[name]} and {src}; prefix the game's")
    return set(owner)


SCREENS = _screens()
TAP_ANYWHERE = {"splash", "celebrate", "intro", "gift"}  # screens where the whole glass is the button
NOTICES = {"saves_shut"}  # nothing to tap by design: the way out is a computer
# The hidden system menu is for grown-ups (a user decision of 2026-10-18): 18 px (6 mm) targets pass there without the
# kids' 24x22 WARN. The 18 px FAIL and every other rule still hold; the kids' "news" screen is not in it.
GROWN_UPS = {
    "sys_info",
    "sys_updates",
    "sys_wifi",
    "sys_pass",
    "sys_join",
    "sys_home",
    "sys_addr",
    "sys_find",
    "sys_admin",
    "sys_pin",
    "sys_pin_set",
    "sys_pin_again",
    "sys_reset",
    "sys_remove",
    "sys_players",
    "sys_player_pin",
    "sys_player",
    "sys_clock",
    "sys_time",
    "sys_window",
    "sys_allow",
    "sys_zone",
    "sys_zone_search",
    "sys_games",
    "sys_about",
    "sys_setup_again",
    "setup_who",
    "setup_time",
    "setup_code",
    "setup_done",
}
# The grown-ups' full QWERTY keyboard (a user decision of 2026-10-18): 12 px (4 mm) keys pass on these screens. Every
# tap goes to the nearest key and the pressed key shows big above the finger; under 12 px still fails.
KEYBOARDS = {"sys_pass", "sys_addr", "sys_zone_search"}
KEY_OP_VALUE = r"(\w+)\s*(==|!=|<=|>=|=|<|>)\s*(.+)"  # `expect` and `wait-until`: key, op, value
SANITIZER = re.compile(r"ERROR: (Address|Leak)Sanitizer|runtime error:")
OPS = {
    "=": lambda a, b: a == b,
    "==": lambda a, b: a == b,
    "!=": lambda a, b: a != b,
    "<": lambda a, b: a < b,
    "<=": lambda a, b: a <= b,
    ">": lambda a, b: a > b,
    ">=": lambda a, b: a >= b,
}


class Fail(Exception):
    def __init__(self, msg, context=()):
        super().__init__(msg)
        self.context = list(context)


def rgb(c):  # a text color from the audit: a palette index (indexed games) or "#rrggbb" (RGB565 games)
    return PALETTE[c] if isinstance(c, int) else int(c[1:], 16)


def color_name(c):
    return COLOR[c] if isinstance(c, int) else c


def contrast(a, b):  # WCAG 2 contrast ratio of two audit colors
    def lum(c):
        r, g, b = (v / 255 for v in ((c >> 16) & 255, (c >> 8) & 255, c & 255))
        r, g, b = (v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4 for v in (r, g, b))
        return 0.2126 * r + 0.7152 * g + 0.0722 * b

    hi, lo = sorted((lum(rgb(a)), lum(rgb(b))), reverse=True)
    return (hi + 0.05) / (lo + 0.05)


def audit(tag, screen, regions, texts, full):
    """UI rules in logical px (1 px = 0.33 mm). Returns [(severity, rule, tag, detail)]."""
    out = []

    def add(sev, rule, detail):
        out.append((sev, rule, tag, detail))

    def name(r):
        return f"region {r[0]},{r[1]} {r[2]}x{r[3]}"

    if full:
        add("WARN", "audit", "registry full: some regions or texts were not recorded")
    if screen == "sys_verifying":
        if regions or len(texts) != 2:
            add("FAIL", "update verification", "expected status and power reminder with no active controls")
    elif not regions and screen not in TAP_ANYWHERE | NOTICES:
        add("WARN", "dead screen", "nothing tappable")
    for r in regions:
        x, y, w, h = r
        floor = 12 if screen in KEYBOARDS else 18
        if min(w, h) < floor:
            add("FAIL", "target size", f"{name(r)}: {min(w, h)} px < {floor} px ({floor // 3} mm)")
        elif (w < 24 or h < 22) and screen not in GROWN_UPS:
            add("WARN", "target size", f"{name(r)}: under 24x22 px (8 mm)")
        inside = sum((px + 0.5 - 80) ** 2 + (py + 0.5 - 80) ** 2 <= 6400 for px in range(x, x + w) for py in range(y, y + h)) / max(1, w * h)
        dist = math.hypot(x + w / 2 - 80, y + h / 2 - 80)
        if inside < 0.85 or dist > 70:
            add("FAIL", "round edge", f"{name(r)}: {inside:.0%} inside the glass, center {dist:.0f} px from the middle")
    for i, a in enumerate(regions):
        for b in regions[i + 1 :]:
            ox = min(a[0] + a[2], b[0] + b[2]) - max(a[0], b[0])
            oy = min(a[1] + a[3], b[1] + b[3]) - max(a[1], b[1])
            if ox > 0 and oy > 0:  # intersecting: up to 4 px of hit padding is fine
                if ox > 4 and oy > 4:

                    def holds(p, q):
                        return p[0] <= q[0] and p[1] <= q[1] and p[0] + p[2] >= q[0] + q[2] and p[1] + p[3] >= q[1] + q[3]

                    nested = holds(a, b) or holds(b, a)
                    add("WARN" if nested else "FAIL", "overlap", f"{name(a)} and {name(b)} share {ox}x{oy} px" + (" (nested)" if nested else ""))
            elif math.hypot(max(0, -ox), max(0, -oy)) < 2:
                add("WARN", "spacing", f"{name(a)} and {name(b)} are {math.hypot(max(0, -ox), max(0, -oy)):.0f} px apart")
    for i, (x, y, w, h, c, bg) in enumerate(texts):
        indexed = isinstance(c, int)  # textShadow is the 8x8 font's; RGB565 boxes are not scaled glyphs
        if indexed and i + 1 < len(texts) and texts[i + 1][:4] == (x - h // 8, y - h // 8, w, h):
            continue  # a textShadow shadow (drawn first, offset by the scale): judged with its letters below
        t = f"text {x},{y} {w}x{h} {color_name(c)}"
        sh = texts[i - 1] if indexed and i and texts[i - 1][:4] == (x + h // 8, y + h // 8, w, h) else None
        t += f" (with a {color_name(sh[4])} shadow)" if sh else ""
        far = max(math.hypot(px - 80, py - 80) for px in (x, x + w) for py in (y, y + h))
        if far > 79:
            add("FAIL", "clipped text", f"{t}: a corner is {far:.1f} px from the middle (> 79)")
        if c != bg:  # equal means the sampler saw the text itself: unknown
            k = contrast(c, bg)
            if k < 4:
                add("FAIL" if k < 2.5 else "WARN", "contrast", f"{t} on {color_name(bg)}: {k:.2f}:1 (< {'2.5' if k < 2.5 else '4.0'})")
    return out


def text_colors(line):  # "color=I bg=J" (palette indices) or "rgb=RRGGBB bg=RRGGBB"
    kv = dict(re.findall(r"(\w+)=(\w+)", line))
    return ("#" + kv["rgb"].lower(), "#" + kv["bg"].lower()) if "rgb" in kv else (int(kv["color"]), int(kv["bg"]))


def segments(out):  # output between `echo @@<id>` and `echo @@`, per id
    seg, cur = {}, None
    for line in out.splitlines():
        if line.startswith("@@"):
            cur = line[2:] or None
            if cur:
                seg[cur] = []
        elif cur:
            seg[cur].append(line)
    return seg


def pairs(lines):  # latest key=value pairs of the debug output
    d = {}
    for line in lines:
        d.update(re.findall(r'(\w+)=("[^"]*"|[^\s\]]+)', line))
    return {k: v.strip('"') for k, v in d.items()}


def plan(d, seg, where, arg=""):
    """Taps for the interactive directives, computed from the live state."""
    if d == "follow-glow":
        glows = [ln.split()[1:3] for ln in seg if ln.startswith("glow ")]
        if not glows:
            raise Fail(f"{where}: no glow in 6 s", seg)
        return [c for x, y in glows for c in (f"tap {x} {y}", "wait 250")]
    kv = pairs(seg)
    if d == "turn-pages":  # Pets Club: page through the open book, its picture pages too, to its question
        if "turns" not in kv:
            raise Fail(f"{where}: no book open", seg)
        # a book not read yet turns a page only after its words at the kid's pace: wait out the longest page each time,
        # and at least a picture's 600 ms; tap the arrow's row, since a tap on a picture itself does not turn it
        gate = int(kv.get("page_gate", 0))
        return [f"wait {max(gate + 50, 650)}", "tap 120 130"] * max(0, int(kv["turns"]))
    if d == "answer-book":
        if "correct" not in kv:
            raise Fail(f"{where}: no book open", seg)
        return ["wait 1050", f"tap 80 {int(kv.get('answer_y', 74)) + int(kv['correct']) * int(kv.get('answer_step', 22)) + 9}"]
    if d == "answer-puzzle":  # Pets Club: `answer-puzzle right` or `wrong` taps that answer of the question shown
        if kv.get("answered") != "-1" or "answer" not in kv:
            raise Fail(f"{where}: no puzzle waiting for an answer", seg)
        pick = int(kv["answer"]) if arg == "right" else (int(kv["answer"]) + 1) % 3
        return [f"tap {(41, 80, 119)[pick]} 105"]
    if d == "answer-uk":  # Pets Club's Ukrainian: `answer-uk right` taps the answer (every syllable, in order), `wrong` a miss
        if kv.get("answered") != "-1" or "uk_taps" not in kv:
            raise Fail(f"{where}: no Ukrainian question waiting for an answer", seg)
        if arg != "right" and "uk_wrong" not in kv:
            raise Fail(f"{where}: no wrong answer left to tap", seg)
        taps = kv["uk_taps"].split(";") if arg == "right" else [kv["uk_wrong"]]
        return [line for t in taps for line in (f"tap {t.replace(',', ' ')}", "wait 300")]
    if d == "answer-read":  # Pets Club's little reads: `answer-read right` or `wrong`, the answer rows under the question
        if kv.get("read_answered") != "-1" or "read_answer" not in kv:
            raise Fail(f"{where}: no little read waiting for an answer", seg)
        pick = int(kv["read_answer"]) if arg == "right" else (int(kv["read_answer"]) + 1) % 3
        return [f"tap 80 {int(kv['read_ay']) + pick * 24 + 11}"]
    if "word" not in kv:
        raise Fail(f"{where}: no word on screen", seg)
    word, cols, tiles = kv["word"], int(kv["cols"]), kv["tiles"]
    x0, y0 = (41, 66) if cols == 3 else (28, 60)
    used, taps = set(), []
    for ch in word[int(kv["typed"]) :]:  # meant for the start of a word: tiles already typed are not in the debug output
        i = next((i for i, t in enumerate(tiles) if t == ch and i not in used), None)
        if i is None:
            raise Fail(f"{where}: letter {ch} of {word} is not among the tiles {tiles}", seg)
        used.add(i)
        taps.append(f"tap {x0 + (i % cols) * 26 + 12} {y0 + (i // cols) * 26 + 12}")
    return taps


def wait_until(arg, where, probe):
    """`wait-until <key><op><value> <max ms>`: 40 ms waits up to the first frame whose debug output shows it."""
    m = re.fullmatch(KEY_OP_VALUE + r"\s+(\d+)", arg)
    if not m:
        raise Fail(f"{where}: expected `wait-until <key><op><value> <max ms>`")
    key, op, want, steps = m.group(1), m.group(2), m.group(3), int(m.group(4)) // 40
    seg = probe([c for n in range(steps) for c in ("wait 40", f"echo @@w{n}", "debug")])
    for n in range(steps):
        got = pairs(seg.get(f"w{n}", [])).get(key)
        if got is not None and compare(key, got, op, want):
            return ["wait 40"] * (n + 1)
    raise Fail(f"{where}: no {key}{op}{want} within {m.group(4)} ms")


def compare(key, got, op, want):
    if key in ("books", "profile") and "/" not in want:
        got = got.split("/")[0]
    if key == "play":
        got, want = got.rstrip("s"), want.rstrip("s")
    try:
        got, want = float(got), float(want)
    except ValueError:
        if op not in ("=", "==", "!="):
            raise Fail(f"cannot order {got!r} {op} {want!r}") from None
    return OPS[op](got, want)


def unroll(text):  # (line number, line) with `repeat N` ... `end` blocks unrolled; blocks do not nest
    out, block = [], None
    for no, line in enumerate(text.splitlines(), 1):
        w = line.split()
        if w[:1] == ["repeat"]:
            if block is not None or len(w) != 2 or not w[1].isdigit():
                raise Fail(f"line {no}: expected `repeat N` outside another repeat")
            block, times = [], int(w[1])
        elif w == ["end"] and block is not None:
            out, block = out + block * times, None
        else:
            (out if block is None else block).append((no, line))
    if block is not None:
        raise Fail("`repeat` without `end`")
    return out


def thumb(im):  # 320 px: a 3x-upscaled 160 px frame stays crisp (NEAREST), a real 480 px frame is filtered (LANCZOS)
    from PIL import Image, ImageChops, ImageDraw

    small = im.resize((160, 160), Image.NEAREST)
    glass = Image.new("L", im.size)
    ImageDraw.Draw(glass).ellipse((4, 4, im.width - 4, im.height - 4), fill=255)  # the mask edge cuts 3x3 blocks: skip it
    diff = Image.composite(ImageChops.difference(im, small.resize(im.size, Image.NEAREST)), Image.new("RGB", im.size), glass)
    return small.resize((320, 320), Image.NEAREST) if diff.getbbox() is None else im.resize((320, 320), Image.LANCZOS)


def make_sheet(snaps, dest):
    try:
        from PIL import Image, ImageDraw
    except ImportError:  # sheets are optional
        return False
    shots = [(p.stem, thumb(Image.open(p).convert("RGB"))) for p in snaps if p.exists()]
    if not shots:
        return False
    cols = min(4, len(shots))
    sheet = Image.new("RGB", (cols * 328 + 8, (len(shots) + cols - 1) // cols * 344 + 8), (24, 24, 24))
    draw = ImageDraw.Draw(sheet)
    for i, (label, im) in enumerate(shots):
        x, y = 8 + i % cols * 328, 8 + i // cols * 344
        sheet.paste(im, (x, y))
        draw.text((x, y + 324), label, fill=(235, 235, 235))
    sheet.save(dest)
    return True


def run_scenario(path):
    res = {"name": path.stem, "fails": [], "ui": [], "sheets": [], "checks": 0, "sec": 0.0}
    start = time.monotonic()
    for old in OUT.glob(f"{path.stem}-*.png"):  # no stale sheet survives a renamed or removed `sheet`
        old.unlink()
    with tempfile.TemporaryDirectory() as tmp:  # own cwd: the sim writes saves and snaps under build/host/
        (Path(tmp) / "build" / "host").mkdir(parents=True)
        try:
            play(path, Path(tmp), res, start)
        except Fail as e:
            res["fails"].append((str(e), e.context))
        except Exception as e:  # a harness bug must show up as a failure, not kill the other scenarios
            res["fails"].append((f"harness error: {e!r}", []))
    res["sec"] = time.monotonic() - start
    return res


def scenario_limit(path):
    # The family fixture renders thirty active minutes through override expiry, including under -O0 coverage. The
    # UI audit walks every reachable screen: 27.5 s of 30 under coverage on an idle machine, so any load timed it out.
    return (120 if "monkey" in path.stem or path.stem in ("29_family_controls", "30_ui_audit") else 30) * TIMEOUT_SCALE


def touch_args(path):
    """The sim's --touch ROOM:SEED for this scenario (none unless PLAYTEST_TOUCH or PLAYTEST_TOUCH_MONKEY names a room)."""
    monkey = "monkey" in path.stem  # a monkey scenario's noise plays only during its `monkey` commands
    room = os.environ.get("PLAYTEST_TOUCH_MONKEY" if monkey else "PLAYTEST_TOUCH")
    flag = "--touch-monkey" if monkey else "--touch"
    return [flag, f"{room}:{zlib.crc32(path.stem.encode()) % 100000 + 1}"] if room else []


def run_script(cmd, cwd, lines, deadline, limit):
    """Runs the sim `cmd` (its binary, then any flags) on the script so far."""
    binary = Path(cmd[0])
    (cwd / "script.txt").write_text("\n".join(lines) + "\n")
    try:
        p = subprocess.run(
            [cmd[0], "--fresh", "--script", "script.txt", *cmd[1:]],
            cwd=cwd,
            capture_output=True,
            text=True,
            errors="replace",
            timeout=max(1.0, deadline - time.monotonic()),
            env=dict(os.environ, UBSAN_OPTIONS="print_stacktrace=1"),
        )
    except subprocess.TimeoutExpired as e:
        raise Fail(f"timeout: over {limit:g} s", (e.stdout or b"").decode(errors="replace").splitlines()[-12:]) from None
    bad = SANITIZER.search(p.stdout + p.stderr)
    if bad or p.returncode or "unknown command" in p.stderr:
        what = "sanitizer error" if bad else f"exit code {p.returncode}" if p.returncode else "unknown sim command"
        raise Fail(f"{what} ({binary.name})", p.stdout.splitlines()[-8:] + ["--- stderr"] + p.stderr.splitlines()[:80])
    return p.stdout


def check_expect(res, where, data, output):
    key, op, want = data
    got = pairs(output).get(key)
    try:
        ok = got is not None and compare(key, got, op, want)
    except Fail as e:
        ok, got = False, f"{got} ({e})"
    if not ok:
        res["fails"].append((f"{where}: got {key}={got}" if got is not None else f"{where}: no {key}= in the debug output", output))


def check_ui(res, where, data, output):
    head = pairs(output[:1])
    regions = [tuple(map(int, ln.split()[1:5])) for ln in output if ln.startswith("region ")]
    texts = [tuple(map(int, ln.split()[1:5])) + text_colors(ln) for ln in output if ln.startswith("text ")]
    full = int(head.get("regions", 0)) >= 96 or int(head.get("texts", 0)) >= 64
    screen = head.get("screen", "?")
    tag = data if data.startswith(screen) else f"{data} ({screen})" if data else screen
    res["ui"] += [(f, where) for f in audit(tag, screen, regions, texts, full)]


def check_result(res, kind, data, where, output):
    if kind == "expect":
        check_expect(res, where, data, output)
    elif kind == "expect-screen":
        got = pairs(output).get("screen", "?")
        if not (got in SCREENS if data == "*" else got in data.split("|")):
            res["fails"].append((f"{where}: screen is {got}", output))
    elif kind == "ui-check":
        check_ui(res, where, data, output)


def sheet_outputs(cwd, out, checks):
    snaps, sheet_at = [], {}
    sheet_ids = {c[0] for c in checks if c[2] == "sheet"}
    for line in out.splitlines():
        if line.startswith("wrote "):
            snaps.append(cwd / line[6:])
        elif line.startswith("@@") and line[2:] in sheet_ids:
            sheet_at[line[2:]], snaps = snaps, []
    return sheet_at


def pixel_looks(cwd, out):
    """(snap, game, findings) for every snap, measured by tools/pixel_audit.py against the game on the glass; None
    without Pillow. Report only: docs/pixel-art.md says what each game's look is."""
    if pixel_audit is None:
        return None
    last, shot = {}, None  # a name snapped twice holds only its last picture: measure that one, once
    for line in out.splitlines():
        if line.startswith("wrote "):
            shot = cwd / line[6:]
        elif line.startswith("look ") and shot:
            last[shot] = line[5:].split(" ", 1)
            shot = None
    return [(p.stem, game, pixel_audit.audit(p, game, surface)) for p, (surface, game) in last.items() if p.exists()]


def collect_results(path, cwd, res, out, checks):
    seg, sheet_at = segments(out), sheet_outputs(cwd, out, checks)
    res["looks"] = pixel_looks(cwd, out)
    for qid, where, kind, data in checks:
        output = seg.get(qid)
        if output is None:
            res["fails"].append((f"{where}: no output (the sim stopped early)", out.splitlines()[-12:]))
            continue
        res["checks"] += 1
        if kind == "sheet":
            dest = OUT / f"{path.stem}-{data or 'sheet'}.png"
            if make_sheet(sheet_at.get(qid, []), dest):
                res["sheets"].append(dest)
        else:
            check_result(res, kind, data, where, output)


def expand(path, run_sim):
    """The scenario as a plain sim script, and its checks [(id, where, kind, data)]. run_sim(lines) plays a script so far
    and returns its output: the directives that need live state read their answers from it."""
    lines, checks = [], []

    def query(cmd, where, kind, data=None):
        qid = str(len(checks))
        checks.append((qid, where, kind, data))
        lines.extend([f"echo @@{qid}", *([cmd] if cmd else []), "echo @@"])
        return qid

    def run(extra=()):
        return run_sim(lines + list(extra))

    for no, raw in unroll(path.read_text()):
        w = raw.split()
        if not w or w[0].startswith("#"):
            continue
        d, arg, where = w[0], " ".join(w[1:]), f"line {no} `{raw.strip()}`"
        if d == "expect":
            m = re.fullmatch(KEY_OP_VALUE, arg)
            if not m:
                raise Fail(f"{where}: expected `expect <key><op><value>`")
            query("debug", where, d, m.groups())
        elif d in ("expect-screen", "ui-check", "sheet"):
            query({"expect-screen": "screen", "ui-check": "ui", "sheet": None}[d], where, d, arg)
        elif d in ("follow-glow", "solve-word", "turn-pages", "answer-book", "answer-puzzle", "answer-read", "answer-uk"):
            qid = query("watch 6000" if d == "follow-glow" else "debug", where, "info")
            lines.extend(plan(d, segments(run()).get(qid, []), where, arg))
        elif d == "wait-until":
            lines.extend(wait_until(arg, where, lambda poll: segments(run(poll))))
        else:
            lines.append(raw.strip())
    return lines, checks


def play(path, cwd, res, start):
    binary, limit = sim_for(path), scenario_limit(path)

    def run_sim(lines):
        return run_script([str(binary), *touch_args(path)], cwd, lines, start + limit, limit)

    lines, checks = expand(path, run_sim)
    collect_results(path, cwd, res, run_sim(lines), checks)


def ui_count(r, sev):
    return len({f for f, _ in r["ui"] if f[0] == sev})


def failed(r):
    return bool(r["fails"]) or ui_count(r, "FAIL") > 0 or ui_count(r, "WARN") > 0  # warnings are errors


def pixel_report(results):
    """The "Pixel art" section: every snap against its game's look (tools/pixel_audit.py). Report only."""
    if any(r.get("looks", ()) is None for r in results):
        return ["", "## Pixel art", "", "Not measured: tools/pixel_audit.py needs Pillow (pip install pillow)."]
    games = {}
    for r in results:
        for snap, game, found in r.get("looks") or []:
            games.setdefault(game, []).append((f"{r['name']}/{snap}", found))
    md = [
        "",
        "## Pixel art",
        "",
        "Report only, never a failure: each snap measured against its game's look (`docs/pixel-art.md`, "
        "`LOOKS` in `tools/pixel_audit.py`): colours on the glass over the palette cap, and art pixels off the game's grid.",
        "",
        "| Game | Snaps | With findings | Examples |",
        "| --- | --- | --- | --- |",
    ]
    for game, shots in sorted(games.items()):
        bad = [(where, found) for where, found in shots if found]
        shown = "<br>".join(f"{where}: {'; '.join(found)}" for where, found in bad[:3])
        md.append(f"| {game} | {len(shots)} | {len(bad)} | {shown} |")
    return md


def report(results):
    try:
        rev = subprocess.run(["git", "describe", "--always", "--dirty"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    except OSError:
        rev = ""
    md = [
        "# Pets Club playtest report",
        "",
        f"`python3 tools/playtest.py` at {rev or 'unknown revision'}, {time.strftime('%Y-%m-%d %H:%M %Z')}: "
        f"{sum(not failed(r) for r in results)} of {len(results)} scenarios pass. A scenario fails on a failed directive, a crash, "
        "a sanitizer report or any UI finding: FAIL and WARN both fail a run (warnings are errors).",
        "",
        "| Scenario | Result | Checks | Failures | UI FAIL | UI WARN | Time |",
        "| --- | --- | --- | --- | --- | --- | --- |",
    ]
    for r in results:
        md.append(
            f"| {r['name']} | {'FAIL' if failed(r) else 'PASS'} | {r['checks']} | {len(r['fails'])} | {ui_count(r, 'FAIL')} | {ui_count(r, 'WARN')} | {r['sec']:.1f} s |"
        )
    if any(r["fails"] for r in results):
        md += ["", "## Failures"]
        for r in results:
            for msg, ctx in r["fails"]:
                md += ["", f"**{r['name']}**: {msg}"] + (["", "```", *ctx, "```"] if ctx else [])
    seen = {}  # finding -> scenarios; the same screen audited twice reports once
    for r in results:
        for f, _ in r["ui"]:
            seen.setdefault(f, set()).add(r["name"])
    groups = {}
    for f in sorted(seen, key=lambda f: (f[0] != "FAIL", f[1], f[2], [int(n) for n in re.findall(r"\d+", f[3])])):  # FAIL first, then top-left first
        groups.setdefault(f[:3], []).append(f[3])
    md += [
        "",
        "## UI findings",
        "",
        f"{sum(f[0] == 'FAIL' for f in seen)} FAIL (hard rule) and {sum(f[0] == 'WARN' for f in seen)} WARN (soft rule) "
        "findings. Logical px: 1 px = 0.33 mm, the glass is the circle of radius 80 around (80,80).",
        "",
        "| Severity | Rule | Screen | Count | Findings | Seen in |",
        "| --- | --- | --- | --- | --- | --- |",
    ]
    for (sev, rule, tag), details in groups.items():
        names = sorted(set().union(*(seen[(sev, rule, tag, d)] for d in details)))
        shown = "<br>".join(details[:4]) + (f"<br>... {len(details) - 4} more below" if len(details) > 4 else "")
        md.append(f"| {sev} | {rule} | {tag} | {len(details)} | {shown} | {', '.join(names)} |")
    long = [(k, d) for k, d in groups.items() if len(d) > 4]
    if long:
        md += ["", "### Complete lists", ""]
        for (sev, rule, tag), details in long:
            md += [f"<details><summary>{sev} {rule} on {tag}: {len(details)}</summary>", "", *[f"- {d}" for d in details], "", "</details>", ""]
    md += pixel_report(results)
    sheets = [s for r in results for s in r["sheets"]]
    if sheets:
        md += ["", "## Contact sheets", ""] + [f"- {os.path.relpath(s, ROOT)}" for s in sheets]
    (OUT / "report.md").write_text("\n".join(md) + "\n")


def slowest_first(paths):  # ponytail: monkeys, then the longest scripts; record past times if this guesses badly
    return sorted(paths, key=lambda p: ("monkey" not in p.stem, -p.stat().st_size))


def sim_for(path):  # monkeys run under the sanitizers
    return ROOT / "build" / "host" / "snap-asan" if "monkey" in path.stem else SNAP


def main():
    want = sys.argv[1:]
    paths = [p for p in sorted((ROOT / "tests" / "playtests").glob("*.txt")) if not want or any(w in p.stem for w in want)]
    missing = sorted({os.path.relpath(sim_for(p), ROOT) for p in paths if not sim_for(p).exists()})
    if missing or not paths:
        sys.exit(f"playtest: {'missing ' + ', '.join(missing) + ' (run make playtest)' if missing else 'no scenario matches'}")
    OUT.mkdir(parents=True, exist_ok=True)
    results = []
    # One worker per CPU, the slowest scenarios first so none starts last and holds up the run.
    with ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        running = {p: pool.submit(run_scenario, p) for p in slowest_first(paths)}
        for p in paths:  # reported in name order
            r = running[p].result()
            results.append(r)
            print(f"{'FAIL' if failed(r) else 'PASS'} {r['name']} ({r['sec']:.1f} s, {r['checks']} checks, UI {ui_count(r, 'FAIL')} FAIL / {ui_count(r, 'WARN')} WARN)")
            for msg, ctx in r["fails"]:
                print(f"     {msg}")
                for line in ctx[:40]:
                    print(f"     | {line}")
            for (_, rule, tag, detail), where in dict.fromkeys((f, w) for f, w in r["ui"]):
                print(f"     {where}: {rule} on {tag}: {detail}")
    report(results)
    bad = sum(failed(r) for r in results)
    if not any(r["sheets"] for r in results) and any("\nsheet" in p.read_text() for p in paths):
        print("note: no contact sheets written (pip install pillow to get them)")
    print(f"{len(results) - bad} of {len(results)} scenarios pass; report: {os.path.relpath(OUT / 'report.md', ROOT)}")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
