#!/usr/bin/env python3
"""The files that instruct agents and configure the gates still match the repository.

  python3 tools/check_harness.py

- A link, a backticked path or a `make` target in an agent brief, a skill, an agent or a guide leads somewhere.
- A brief keeps to its size (root AGENTS.md) and has its CLAUDE.md symlink.
- A file .semgrepignore names exists, so a file that moved does not leave its exclusion behind.
- A Python tool has one version everywhere it is pinned.
"""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
APP = Path("apps/porthole")
GUIDES = re.compile(
    r"(^|/)AGENTS\.md$|^\.claude/.*\.md$|^\.github/.*\.md$|^[^/]+\.md$|^docs/[^/]+\.md$"
    r"|^apps/porthole/(README|docs/(playtesting|pixel-art|telemetry-events)|docs/platform/[^/]+|os/api/README|addons/README)\.md$"
)
LINK = re.compile(r"\]\(([^)\s]+)\)")
CODE = re.compile(r"```.*?```|`[^`\n]+`", re.S)
PATH = re.compile(r"`([\w.-]+(?:/[\w.-]+)+/?)`")
INSIDE = re.compile(r"Paths are inside `([^`]+)`")
MAKE = re.compile(r"\bmake (?:-C \S+ )?([a-z][\w-]*)")
MADE = ("build/", "local/", "output/")  # written by a build or a tool, never committed
PINNED = (".pre-commit-config.yaml", ".github/workflows/ci.yml", "tools/cloud-setup.sh", "docs/development.md", "platform/requirements.txt")
PIN = re.compile(r"\b([A-Za-z][\w-]*)==(\d[\w.]*)")
MAX_LINES = {"AGENTS.md": 100, "apps/porthole/AGENTS.md": 100}
MAX_GAME_LINES = 40


def anchors(text):
    """The anchors GitHub gives a page's headings."""
    return {re.sub(r"[^\w\- ]", "", h.lower()).strip().replace(" ", "-") for h in re.findall(r"^#+ (.+)$", text, re.M)}


def link_problem(guide, target, root=ROOT):
    path, _, anchor = target.partition("#")
    if "://" in target or target.startswith("mailto:"):
        return ""
    file = (root / guide).parent / path if path else root / guide
    if not file.exists():
        return f"links to {path}, which does not exist"
    if anchor and file.suffix == ".md" and anchor not in anchors(file.read_text()):
        return f"links to {target}, which has no such heading"
    return ""


def path_problem(guide, path, inside="", root=ROOT):
    """A path is relative to the root, the app, the guide, or the folder a guide says its "Paths are inside". One whose
    first folder is none of ours is something else."""
    bases = (root, root / APP, (root / guide).parent, *([root / inside] if inside else []))
    if path.startswith(MADE) or not any((b / path.split("/")[0]).is_dir() for b in bases):
        return ""
    if any((b / path).exists() for b in bases) or "NN_" in path:
        return ""
    return f"names {path}, which does not exist"


def targets(makefile):
    """Every name a Makefile has a rule for, a pattern rule as a regular expression."""
    rules = re.findall(r"^([^\t#:=\n][^:=\n]*):(?!=)", makefile, re.M)
    return [re.escape(name).replace("%", ".+") for rule in rules for name in rule.split()]


def make_problem(name, known):
    return "" if any(re.fullmatch(t, name) for t in known) else f"names `make {name}`, which no Makefile has"


def guide_problems(guide, known):
    text = (ROOT / guide).read_text()
    code, inside = CODE.findall(text), INSIDE.search(text)
    found = [link_problem(guide, t) for t in LINK.findall(text)]
    found += [path_problem(guide, p, inside[1] if inside else "") for p in PATH.findall(text)]
    found += [make_problem(name, known) for c in code for name in MAKE.findall(c)]
    if guide.endswith("AGENTS.md"):
        most, lines = MAX_LINES.get(guide, MAX_GAME_LINES), len(text.splitlines())
        found.append(f"has {lines} lines, over its {most}: move steps to a skill and reasons to docs/" if lines > most else "")
        twin = (ROOT / guide).with_name("CLAUDE.md")
        linked = twin.is_symlink() and twin.readlink() == Path("AGENTS.md")
        found.append("" if linked else "has no CLAUDE.md symlink beside it")
    return [f"{guide}: {f}" for f in dict.fromkeys(found) if f]


def ignore_problems():
    lines = (ROOT / ".semgrepignore").read_text().split()
    files = [n for n in lines if Path(n).suffix and not n.endswith("/")]
    return [f".semgrepignore: names {n}, which does not exist" for n in files if not (ROOT / n).exists()]


def pin_problems(texts):
    seen: dict[str, dict[str, str]] = {}
    for where, text in texts.items():
        for name, version in PIN.findall(text):
            seen.setdefault(name.lower(), {}).setdefault(version, where)
    return [f"{name} is pinned to {' and '.join(f'{v} in {w}' for v, w in at.items())}" for name, at in seen.items() if len(at) > 1]


def selftest():
    here = "tools/check_harness.py"
    assert link_problem(here, "../AGENTS.md#rules") == "" and "no such heading" in link_problem(here, "../AGENTS.md#nope")
    assert "does not exist" in link_problem(here, "gone.md") and link_problem(here, "https://example.com/x") == ""
    assert path_problem(here, "os/api/ui.h") == "" and path_problem(here, "origin/main") == "" and path_problem(here, "build/x.md") == ""
    assert "does not exist" in path_problem(here, "os/gone.h") and "does not exist" in path_problem(here, "tools/covers.py")
    assert path_problem(here, "tools/covers.py", "apps/porthole/games/pets-club/") == ""
    known = targets("check lint: all\n\ttool: x\nrun-%: y\nVAR := z\n")
    assert make_problem("lint", known) == "" and make_problem("run-test_x", known) == ""
    assert make_problem("tool", known) and make_problem("VAR", known)
    assert pin_problems({"a": "x==1.0 y==2", "b": "X==1.0"}) == [] and pin_problems({"a": "x==1.0", "b": "x==1.1"})


def main():
    selftest()
    tracked = subprocess.run(["git", "ls-files"], cwd=ROOT, capture_output=True, text=True, check=True).stdout.splitlines()
    guides = [f for f in tracked if GUIDES.search(f) and not (ROOT / f).is_symlink() and (ROOT / f).exists()]
    known = targets((ROOT / "Makefile").read_text() + "\n" + (ROOT / APP / "Makefile").read_text())
    found = [p for g in guides for p in guide_problems(g, known)] + ignore_problems()
    found += pin_problems({n: (ROOT / n).read_text() for n in PINNED})
    if found:
        sys.exit("\n".join(found))
    print(f"check_harness: {len(guides)} guides match the repository")


if __name__ == "__main__":
    main()
