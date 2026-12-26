#!/usr/bin/env python3
"""The layers (docs/architecture.md at the repo root): what each game and add-on reaches outside its own folder, and a
gate that holds games to os/api/ and the runtime and the shell to what is below them.

  python3 tools/boundary.py                       the coupling table, a report
  python3 tools/boundary.py --strict              the table, then fail on anything that reaches past its layer;
                                                  needs the games' host libraries (`make lint` builds them)

Headers: the distinct headers included from outside the game's folder. Not public: those of them that are not in os/api/:
the runtime's internals, the shell's, the firmware's, another game's. No game may include one.
Extern: declarations that reach past the headers. Services: uses of the runtime services, their types and constants too.

A game includes only its own folder, os/api/ and the standard library; declares no `extern` it does not define;
and its library (build/host/lib<game>.a) leaves undefined only what os/api/ defines and the system's own symbols. The
device's services have no global in os/api/, so a game that keeps to it has only AppEnter::svc to call.

os/api/ includes only itself, os/ only os/ and llm/, and shell/ only os/ and shell/, beside the headers in LAYER_SYSTEM and the
standard library: Arduino's and the board libraries' stay in firmware/. LAYER_EXCEPTIONS names the rest.

The Python tools follow the same line: a game's import its own and those in tools/, and tools/ imports no game's.
"""

import argparse
import ast
import functools
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
API = ROOT / "os/api"
BUILD = ROOT / "build/host"
INCLUDE_PATH = (ROOT / "os", ROOT / "os/api", ROOT / "shell", ROOT)  # the Makefile's INCLUDES, in its order
SERVICES = ("telemetry", "lan", "air", "lines", "spool")
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
ANGLED = re.compile(r"^\s*#\s*include\s*<([^>]+)>", re.M)
EXTERN = re.compile(r"^\s*extern\b[^;{]*", re.M)
COMMENT = re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/', re.S)
# What each layer may include, by path (llm/ is the language model and its data). firmware/, host/ and games/apps.h put the layers together and are not held.
LAYERS = {"os/api/": ("os/api/",), "os/": ("os/", "llm/"), "shell/": ("os/", "shell/")}
# The saves of the two games that were apps of their own before the shell existed, which it moves to profiles once.
LAYER_EXCEPTIONS = {("shell/migrate.cpp", "games/biscuit/pet.h"), ("shell/migrate.cpp", "games/pets-club/pet.h")}
# What the runtime and the shell may include that is not ours: files, compression, and memory and tasks on the board.
LAYER_SYSTEM = {"errno.h", "time.h", "sys/stat.h", "unistd.h", "miniz.h", "zlib.h", "esp_heap_caps.h"}
LAYER_SYSTEM |= {"freertos/FreeRTOS.h", "freertos/semphr.h", "freertos/task.h"}
C_HEADERS = {f"{n}.h" for n in "assert ctype float inttypes limits math stdarg stddef stdint stdio stdlib string strings".split()}


def resolve(name, *bases):
    """The included file relative to the app, from the first folder that has it; the name itself when none does."""
    for base in bases:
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
        outside |= {h for h in (resolve(n, file.parent, *INCLUDE_PATH) for n in INCLUDE.findall(text)) if not h.startswith(own)}
        code = uncommented(text)
        externs += [e.strip() for e in EXTERN.findall(code)]
        uses.update(re.findall(rf"\b({'|'.join(SERVICES)})::", code))
    return outside, externs, uses


def stray_includes(text, beside, game):
    """The includes of one file that are neither the game's, os/api/'s nor the standard library's."""
    homes = ("os/api/", game.relative_to(ROOT).as_posix() + "/")
    quoted = [n for n in INCLUDE.findall(text) if not resolve(n, beside, API, game).startswith(homes)]
    return quoted + [n for n in ANGLED.findall(text) if not ((API / n).exists() or n in C_HEADERS or re.fullmatch(r"\w+", n))]


def extern_names(declaration):
    """The names one `extern` declares: `extern const Font BODY, TITLE` is BODY and TITLE."""
    first, *rest = re.sub(r"\([^)]*\)|\[[^\]]*\]", "", declaration).split(",")
    return [part.split()[-1].lstrip("*&").split("::")[-1] for part in (first, *rest) if part.split()]


@functools.cache
def symbols(built):
    """(defined, undefined) symbol names of a library, or of every object under a folder of the host build."""
    path = BUILD / built
    files = sorted(path.rglob("*.o")) if path.is_dir() else [path]
    out = subprocess.run(["nm", "-P", *map(str, files)], capture_output=True, text=True, check=True).stdout
    rows = [line.split() for line in out.splitlines()]
    named = [r for r in rows if len(r) > 1]
    return {r[0] for r in named if r[1] not in "Uvw"}, {r[0] for r in named if r[1] in "Uvw"}


def demangle(names):
    out = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True, check=True).stdout
    return out.splitlines()


def link_strays(name):
    """What the game's library needs from the project outside os/api/, and the names it defines."""
    defined, undefined = symbols(f"lib{name.replace('/', '_')}.a")
    project = set().union(*(symbols(f"obj/{d}")[0] for d in ("os", "shell", "games", "addons")))
    reached = (undefined - defined - symbols("obj/os/api")[0]) & project
    return demangle(sorted(reached)), {d.split("(")[0].split("::")[-1] for d in demangle(sorted(defined))}


def strays(name):
    """Every way a game reaches past the boundary, as lines to print."""
    game, found = ROOT / name, []
    reached, defined = link_strays(name)
    for file in sources(game):
        text, where = file.read_text(), file.relative_to(ROOT).as_posix()
        found += [f"{where}: includes {n}, which is not in the game's folder or os/api/" for n in stray_includes(text, file.parent, game)]
        code = uncommented(text)
        found += [f"{where}: extern {n}, which the game does not define" for e in EXTERN.findall(code) for n in extern_names(e) if n not in defined]
    return found + [f"{name}: calls {r}, which os/api/ does not define" for r in reached]


def layer_strays(where, text):
    """The includes of one runtime or shell file that point up, or at a board library."""
    allowed = next(below for layer, below in LAYERS.items() if where.startswith(layer))
    found = [resolve(n, (ROOT / where).parent, *INCLUDE_PATH) for n in INCLUDE.findall(text) + ANGLED.findall(text)]
    system = C_HEADERS | LAYER_SYSTEM
    return [n for n in found if not (n.startswith(allowed) or n in system or re.fullmatch(r"\w+", n) or (where, n) in LAYER_EXCEPTIONS)]


def layer_report():
    files = [f for layer in ("os", "shell") for f in sources(ROOT / layer)]
    named = [(f.relative_to(ROOT).as_posix(), f.read_text()) for f in files]
    return [f"{where}: includes {n}, which its layer may not" for where, text in named for n in layer_strays(where, text)]


def imported(trees):
    """The modules a parsed Python file imports, by their full names."""
    names = [a.name for n in trees if isinstance(n, ast.Import) for a in n.names]
    return names + [n.module for n in trees if isinstance(n, ast.ImportFrom) and n.module]


def tool_strays(text, own, shared, games):
    """What one Python tool takes from a game that is not its own; each set holds module and folder names."""
    trees = list(ast.walk(ast.parse(text)))
    foreign = games - own - shared - sys.stdlib_module_names
    found = [n for n in imported(trees) if re.sub(r"^(games|addons)\.", "", n).split(".")[0] in foreign]
    # A module name two games both use says nothing, so another game's folder may not be on the path either.
    paths = [ast.unparse(n) for n in trees if isinstance(n, ast.Call) and ast.unparse(n.func).startswith("sys.path.")]
    return found + [g for g in sorted(foreign) for p in paths if re.search(rf"['\"/]{re.escape(g)}['\"/]", p)]


def tool_report():
    def modules(folder):
        return {p.stem for p in folder.rglob("*.py")}

    shared, homes = modules(ROOT / "tools"), games()
    others = set().union(*(modules(g) | {g.name} for g in homes))
    found = []
    for home in (ROOT / "tools", *homes):
        own = set() if home == ROOT / "tools" else modules(home) | {home.name}
        for file in sorted(home.rglob("*.py")):
            where = file.relative_to(ROOT).as_posix()
            found += [f"{where}: takes {n} from another game; share it from tools/" for n in tool_strays(file.read_text(), own, shared, others)]
    return found


def selftest():
    assert layer_strays("shell/shell.cpp", '#include "shell.h"\n#include "battery.h"\n#include <save.h>\n#include <math.h>\n') == []
    assert layer_strays("shell/shell.cpp", '#include "games/biscuit/pet.h"\n') == ["games/biscuit/pet.h"]
    assert layer_strays("shell/migrate.cpp", '#include "games/biscuit/pet.h"\n#include "firmware/net.h"\n') == ["firmware/net.h"]
    assert layer_strays("os/battery.h", '#include "api/save.h"\n#include "shell.h"\n#include <HTTPClient.h>\n#include <new>\n') == ["shell/shell.h", "HTTPClient.h"]
    assert layer_strays("os/api/ui.h", '#include "gfx.h"\n#include "../battery.h"\n') == ["os/battery.h"]
    game = ROOT / "games/living-kingdom"
    text = '#include "save.h"\n#include <save.h>\n#include <stdint.h>\n#include <new>\n#include "gfx565.h"\n'
    assert stray_includes(text, game, game) == []
    bad = '#include "shell.h"\n#include "../biscuit/pet.h"\n#include <battery.h>\n#include "os/save.h"\n#include <Arduino.h>\n'
    assert sorted(stray_includes(bad, game, game)) == ["../biscuit/pet.h", "Arduino.h", "battery.h", "os/save.h", "shell.h"]
    assert extern_names("extern const font::Font BODY, TITLE") == ["BODY", "TITLE"]
    assert extern_names("extern const char* const NAMES[COUNT]") == ["NAMES"]
    assert extern_names("extern void poke(int a, int b)") == ["poke"]
    tool = "import json\nfrom art import rig\nfrom covers import slug\nfrom fontpack import pack\nfrom PIL import Image\nimport biscuit.tools.art\n"
    assert tool_strays(tool, {"covers"}, {"fontpack"}, {"art", "covers", "biscuit"}) == ["biscuit.tools.art", "art"]
    tool = "sys.path.insert(0, str(ROOT / 'games/pets-club/tools'))\nfrom art import rig\nfrom games.biscuit.tools import art\n"
    assert tool_strays(tool, {"art", "racing"}, set(), {"art", "biscuit", "pets-club"}) == ["games.biscuit.tools", "pets-club"]
    assert uncommented('f("a"); // extern int x;\n') == 'f("");  \n'
    print("boundary: self-test passed")


def games():
    return sorted([*ROOT.glob("games/*/"), *ROOT.glob("addons/*/")])


def report():
    print(f"{'game':<27}{'headers':>8}{'not public':>13}{'extern':>8}  services")
    for game in games():
        outside, externs, uses = measure(game)
        inside = sorted(h for h in outside if not h.startswith("os/api/"))
        used = ", ".join(f"{s} {uses[s]}" for s in SERVICES if uses[s])
        print(f"{game.relative_to(ROOT).as_posix():<27}{len(outside):>8}{len(inside):>13}{len(externs):>8}  {used or '-'}")
        for note in inside + externs:
            print(f"    {note}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--strict", action="store_true")
    args = parser.parse_args()
    if args.selftest:
        return selftest()
    report()
    if not args.strict:
        return
    found = [line for game in games() for line in strays(game.relative_to(ROOT).as_posix())]
    found += layer_report() + tool_report()
    if found:
        sys.exit("\n".join(["boundary: code reaches past its layer (docs/architecture.md, os/api/README.md):", *found]))
    print(f"boundary: {len(games())} games and add-ons, nothing outside os/api/; os/ and shell/ include nothing above them")


if __name__ == "__main__":
    main()
