#!/usr/bin/env python3
"""One thing has one name (docs/architecture.md): fails on a file, type, function or variable that uses
a word this code calls something else. Comments and texts are not names, so they are not checked.

  python3 tools/names.py             check every source file
  python3 tools/names.py --selftest

A new pair goes in WORDS when a second word for the same thing is found and renamed.
"""

import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
# American, as most of the code always was.
SPELLING = {"colour": "color", "grey": "gray", "centre": "center", "centred": "centered", "neighbour": "neighbor", "favourite": "favorite"}
# Where the rule holds (a path from the repository's root, "" for all of it), and {the other word: the one we use}.
WORDS = (
    ("", SPELLING),
    ("apps/porthole/games/goldwake/", {"clash": "battle"}),
    *((f, {"customer": "guest", "visitor": "guest"}) for f in ("apps/porthole/games/lemon-lane/", "apps/porthole/host/lemon", "apps/porthole/host/test_lemon")),
    ("apps/porthole/host/test_chaos", {"rally": "racing"}),  # the folder's word; Rally is its name on the screen
)
SOURCES = {".h", ".cpp", ".inc", ".py", ".js", ".mjs"}
SKIP = re.compile(r"/(docs|vendor|generated)/")  # old playtest scripts, others' code, tools' output
QUOTED = r'"(?:\\.|[^"\\\n])*"|(?<!\d)\'(?:\\.|[^\'\\\n])*\''
C_TEXT = re.compile(QUOTED + r"|`(?:\\.|[^`\\])*`|//[^\n]*|/\*.*?\*/", re.S)
PY_TEXT = re.compile(r'""".*?"""|' + QUOTED + r"|#[^\n]*", re.S)


def words(name):
    """The words of a name in any case style, in lower case and without a plural s: steerColours is steer, colour."""
    return [w.lower().removesuffix("s") for w in re.findall(r"[A-Z]+(?![a-z])|[A-Z]?[a-z]+", name)]


def strays(path, text):
    """Every name in one file, and in its path, that uses another word for a thing we have a word for."""
    other = {k: v for folder, pairs in WORDS if path.startswith(folder) for k, v in pairs.items()}
    code = (PY_TEXT if path.endswith(".py") else C_TEXT).sub(" ", text)
    names = [(path, path), *((f"{path}: {n}", n) for n in sorted(set(re.findall(r"[A-Za-z_]\w+", code))))]
    return [f"{where} says {w}; the word here is {other[w]}" for where, name in names for w in words(name) if w in other]


def selftest():
    text = '// the grey one\nint greyRow = 0;  /* centre */\nputs("colour");\nconst int GREYS[2] = {}, greyhound = 1;\n'
    assert [s.split()[1] for s in strays("apps/a.cpp", text)] == ["GREYS", "greyRow"]
    assert [s.split()[1] for s in strays("a.cpp", "wait(10'000); int greyRow = 1; char c = 'x';")] == ["greyRow"]  # 10'000 opens no quote
    assert strays("tools/a.py", '"""A colour."""\nx = "it\'s grey"  # centre\n') == []
    assert strays("apps/grey_row.txt", "") == ["apps/grey_row.txt says grey; the word here is gray"]
    print("names: self-test passed")


def main():
    if "--selftest" in sys.argv:
        return selftest()
    listed = subprocess.run(["git", "ls-files", "-co", "--exclude-standard"], cwd=REPO, capture_output=True, text=True, check=True)
    files = [f for f in listed.stdout.splitlines() if not SKIP.search(f"/{f}") and (REPO / f).is_file()]
    found = [s for f in files for s in strays(f, (REPO / f).read_text() if Path(f).suffix in SOURCES else "")]
    if found:
        sys.exit("\n".join(["names: two words for one thing (WORDS in tools/names.py):", *found]))
    print(f"names: {len(files)} files, one word for each thing")


if __name__ == "__main__":
    main()
