#!/usr/bin/env python3
"""The game/OS boundary: what each game reaches outside its own folder, and a gate for the games held to os/api/.

  python3 tools/boundary.py                       the coupling table, a report
  python3 tools/boundary.py --strict GAME...      the table, then fail on anything these games (games/sand-jar,
                                                  addons/spools) reach past the boundary; needs their host libraries
                                                  (`make lint` builds them)

Headers: the distinct headers included from outside the game's folder. Not public: those of them that are not in os/api/
(or its forwards in os/): the runtime's internals, the shell's, the firmware's, another game's. No game may include one.
Extern: declarations that reach past the headers. Services: uses of the runtime services, their types and constants too.

A strict game includes only its own folder, os/api/ and the standard library; declares no `extern` it does not define;
and calls the device's services through AppEnter::svc, never through a global: its library (build/host/lib<game>.a) may
leave undefined only what os/api/ defines and the system's own symbols.
"""

import argparse
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build/host"
SERVICES = ("telemetry", "lan", "air", "lines", "spool", "trace")
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
ANGLED = re.compile(r"^\s*#\s*include\s*<([^>]+)>", re.M)
EXTERN = re.compile(r"^\s*extern\b[^;{]*", re.M)
COMMENT = re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/', re.S)
C_HEADERS = {f"{n}.h" for n in "assert ctype float inttypes limits math stdarg stddef stdint stdio stdlib string strings".split()}
# The globals that are inline in their headers, so no undefined symbol gives them away.
GLOBAL = re.compile(r"\b(?:lan::radio|air::feed|spool::station|trace::(?:on|line|sink))\s*\(")


def resolve(name, file):
    """The included file relative to the app, found the way the compiler does: beside the includer, then -Ios -Ios/api -Ishell -I."""
    for base in (file.parent, ROOT / "os", ROOT / "os/api", ROOT / "shell", ROOT):
        if (base / name).exists():
            return (base / name).resolve().relative_to(ROOT).as_posix()
    return name


def sources(game):
    return sorted(p for p in game.rglob("*") if p.suffix in (".h", ".cpp", ".inc"))


def uncommented(text):
    """The code alone: neither a string nor a comment is a use."""
    return COMMENT.sub(lambda m: '""' if m[0][0] == '"' else " ", text)


def measure(game):
    """(outside headers, externs, service uses) of one game's folder."""
    own = game.relative_to(ROOT).as_posix() + "/"
    outside, externs, uses = set(), [], Counter()
    for file in sources(game):
        text = file.read_text()
        outside |= {h for h in (resolve(n, file) for n in INCLUDE.findall(text)) if not h.startswith(own)}
        code = uncommented(text)
        externs += [e.strip() for e in EXTERN.findall(code)]
        uses.update(re.findall(rf"\b({'|'.join(SERVICES)})::", code))
    return outside, externs, uses


def stray_includes(text, beside, game, api):
    """The includes of one file that are neither the game's, os/api/'s nor the standard library's."""

    def allowed(name):
        hit = next((base / name for base in (beside, api, game) if (base / name).exists()), None)
        return hit and any(hit.resolve().is_relative_to(home) for home in (game, api))

    own = [n for n in INCLUDE.findall(text) if not allowed(n)]
    return own + [n for n in ANGLED.findall(text) if not ((api / n).exists() or n in C_HEADERS or re.fullmatch(r"\w+", n))]


def extern_names(declaration):
    """The names one `extern` declares: `extern const Font BODY, TITLE` is BODY and TITLE."""
    first, *rest = re.sub(r"\([^)]*\)|\[[^\]]*\]", "", declaration).split(",")
    return [part.split()[-1].lstrip("*&").split("::")[-1] for part in (first, *rest) if part.split()]


def symbols(files):
    """(defined, undefined) symbol names of object files or archives."""
    out = subprocess.run(["nm", "-P", *map(str, files)], capture_output=True, text=True, check=True).stdout
    rows = [line.split() for line in out.splitlines()]
    named = [r for r in rows if len(r) > 1]
    return {r[0] for r in named if r[1] not in "Uvw"}, {r[0] for r in named if r[1] in "Uvw"}


def demangle(names):
    out = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True, check=True).stdout
    return dict(zip(names, out.splitlines(), strict=True))


def objects(folder, skip=()):
    return [p for p in sorted((BUILD / "obj" / folder).rglob("*.o")) if not any(p.is_relative_to(BUILD / "obj" / s) for s in skip)]


def link_strays(name):
    """What the game's library needs from the project outside os/api/, and the names it defines."""
    defined, undefined = symbols([BUILD / f"lib{name.replace('/', '_')}.a"])
    public = symbols(objects("os/api"))[0]
    elsewhere = symbols([p for d in ("os", "shell", "games", "addons") for p in objects(d, ("os/api", name))])[0]
    reached = sorted((undefined - defined - public) & elsewhere)
    return list(demangle(reached).values()), {d.split("(")[0].split("::")[-1] for d in demangle(sorted(defined)).values()}


def strays(name):
    """Every way a strict game reaches past the boundary, as lines to print."""
    game, found = ROOT / name, []
    reached, defined = link_strays(name)
    for file in sources(game):
        text, where = file.read_text(), file.relative_to(ROOT).as_posix()
        found += [f"{where}: includes {n}, which is not in the game's folder or os/api/" for n in stray_includes(text, file.parent, game, ROOT / "os/api")]
        code = uncommented(text)
        found += [f"{where}: {call.rstrip('( ')}() is a global service: use AppEnter::svc" for call in GLOBAL.findall(code)]
        found += [f"{where}: extern {n}, which the game does not define" for e in EXTERN.findall(code) for n in extern_names(e) if n not in defined]
    return found + [f"{name}: calls {r}, which os/api/ does not define" for r in reached]


def selftest():
    api, game = ROOT / "os/api", ROOT / "games/living-kingdom"
    text = '#include "save.h"\n#include <save.h>\n#include <stdint.h>\n#include <new>\n#include "gfx565.h"\n'
    assert stray_includes(text, game, game, api) == []
    bad = '#include "shell.h"\n#include "../biscuit/pet.h"\n#include <battery.h>\n#include "os/save.h"\n#include <Arduino.h>\n'
    assert sorted(stray_includes(bad, game, game, api)) == ["../biscuit/pet.h", "Arduino.h", "battery.h", "os/save.h", "shell.h"]
    assert extern_names("extern const font::Font BODY, TITLE") == ["BODY", "TITLE"]
    assert extern_names("extern const char* const NAMES[COUNT]") == ["NAMES"]
    assert extern_names("extern void poke(int a, int b)") == ["poke"]
    code = uncommented('lan::radio()->start(); // trace::line("x")\nlan::State s = lan::S_OFF; telemetry::P("a", 1L);')
    assert GLOBAL.findall(code) == ["lan::radio("]
    print("boundary: self-test passed")


def report():
    print(f"{'game':<27}{'headers':>8}{'not public':>13}{'extern':>8}  services")
    for game in sorted([*ROOT.glob("games/*/"), *ROOT.glob("addons/*/")]):
        outside, externs, uses = measure(game)
        inside = sorted(h for h in outside if not (h.startswith("os/") and (ROOT / "os/api" / Path(h).name).exists()))
        used = ", ".join(f"{s} {uses[s]}" for s in SERVICES if uses[s])
        print(f"{game.relative_to(ROOT).as_posix():<27}{len(outside):>8}{len(inside):>13}{len(externs):>8}  {used or '-'}")
        for note in inside + externs:
            print(f"    {note}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--strict", nargs="*", metavar="GAME", default=[])
    args = parser.parse_args()
    if args.selftest:
        return selftest()
    report()
    found = [line for name in args.strict for line in strays(name)]
    if found:
        sys.exit("\n".join(["boundary: a strict game reaches past os/api/ (os/api/README.md):", *found]))
    print(f"boundary: {len(args.strict)} strict, nothing outside os/api/")


if __name__ == "__main__":
    main()
