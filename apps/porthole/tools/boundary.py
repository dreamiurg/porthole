#!/usr/bin/env python3
"""What each game reaches outside its own folder: the coupling table of the game/OS boundary. A report, never a failure.

  python3 tools/boundary.py

Headers: the distinct headers included from outside the game's folder. Not public: those of them that are not in os/api/
(or its forwards in os/): the runtime's internals, the shell's, the firmware's, another game's. No game may include one. Extern: declarations that
reach past the headers. Services: uses of the runtime services that sit behind a global today.
"""

import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SERVICES = ("telemetry", "lan", "air", "lines", "spool", "trace")
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
EXTERN = re.compile(r"^\s*extern\b.*", re.M)
COMMENT = re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/', re.S)


def resolve(name, file):
    """The included file relative to the app, found the way the compiler does: beside the includer, then -Ios -Ishell -I."""
    for base in (file.parent, ROOT / "os", ROOT / "shell", ROOT):
        if (base / name).exists():
            return (base / name).resolve().relative_to(ROOT).as_posix()
    return name


def measure(game):
    """(outside headers, externs, service uses) of one game's folder."""
    own = game.relative_to(ROOT).as_posix() + "/"
    outside, externs, uses = set(), [], Counter()
    for file in sorted(p for p in game.rglob("*") if p.suffix in (".h", ".cpp", ".inc")):
        text = file.read_text()
        outside |= {h for h in (resolve(n, file) for n in INCLUDE.findall(text)) if not h.startswith(own)}
        code = COMMENT.sub(lambda m: '""' if m[0][0] == '"' else " ", text)  # neither a string nor a comment is a use
        externs += [e.strip() for e in EXTERN.findall(code)]
        uses.update(re.findall(rf"\b({'|'.join(SERVICES)})::", code))
    return outside, externs, uses


def main():
    print(f"{'game':<27}{'headers':>8}{'not public':>13}{'extern':>8}  services")
    for game in sorted([*ROOT.glob("games/*/"), *ROOT.glob("addons/*/")]):
        outside, externs, uses = measure(game)
        strays = sorted(h for h in outside if not (h.startswith("os/") and (ROOT / "os/api" / Path(h).name).exists()))
        used = ", ".join(f"{s} {uses[s]}" for s in SERVICES if uses[s])
        print(f"{game.relative_to(ROOT).as_posix():<27}{len(outside):>8}{len(strays):>13}{len(externs):>8}  {used or '-'}")
        for note in strays + externs:
            print(f"    {note}")


if __name__ == "__main__":
    main()
