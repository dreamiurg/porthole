#!/usr/bin/env python3
"""Keep private details out of this public repository.

Two kinds of check:
- Patterns that never belong here (links to private design pages, analytics project or dashboard URLs, hosting
  team/project ids, paths and thread names from the maintainers' private workspace). Checked on whole files.
- A denylist of words (names and the like) that is itself private, so it never lives in the repo: one entry a line
  (or comma-separated) in $PRIVACY_DENYLIST (CI secret) or in the file $PRIVACY_DENYLIST_FILE, default
  ~/.config/porthole/privacy-denylist.txt. Checked only on added lines and on PR text, so older records stay as they
  are. With no denylist, this part does nothing.

  privacy_check.py files PATH...      patterns, whole files (pre-commit)
  privacy_check.py diff [BASE]        patterns + denylist on lines added since BASE (default: the staged change)
  privacy_check.py text < PR.txt      patterns + denylist on a PR's title and body

A finding prints where it is, never the matched word: CI logs are public too.
"""

import os
import re
import subprocess
import sys
from pathlib import Path

PATTERNS = {
    "analytics project or dashboard URL": r"posthog\.com/project/\d+",
    "hosting team or project id": r"\b(?:team|prj)_[A-Za-z0-9]{20,}\b",
    "private design page link": r"claude\.ai/(?:artifact|chat|share|public)/",
    "private file link": r"(?:drive|docs)\.google\.com/",
    "private workspace path": r"/mnt/project-files",
    "private thread name": r"\bLead · ",
}
RULES = [(why, re.compile(rx)) for why, rx in PATTERNS.items()]


def denylist() -> list[re.Pattern[str]]:
    raw = os.environ.get("PRIVACY_DENYLIST", "")
    path = Path(os.environ.get("PRIVACY_DENYLIST_FILE", "~/.config/porthole/privacy-denylist.txt")).expanduser()
    if path.is_file():
        raw += "\n" + path.read_text(encoding="utf-8")
    words = {w.strip() for w in re.split(r"[\n,]", raw) if w.strip() and not w.strip().startswith("#")}
    return [re.compile(rf"(?<!\w){re.escape(w)}(?!\w)", re.IGNORECASE) for w in sorted(words)]


def scan(where: str, lines: list[tuple[int, str]], words: list[re.Pattern[str]]) -> list[str]:
    found = []
    for n, line in lines:
        found += [f"{where}:{n}: {why}" for why, rx in RULES if rx.search(line)]
        found += [f"{where}:{n}: a word on the private denylist" for rx in words if rx.search(line)]
    return found


def numbered(text: str) -> list[tuple[int, str]]:
    return list(enumerate(text.splitlines(), 1))


def added_lines(base: str | None) -> dict[str, list[tuple[int, str]]]:
    args = ["git", "diff", "-U0", "--no-color", "--no-ext-diff"]
    args += [f"{base}...HEAD"] if base else ["--cached"]
    # Committing a merge of main: its lines are public already; check what this side adds to it. Any other merge is
    # checked whole.
    if not base and not subprocess.run(["git", "merge-base", "--is-ancestor", "MERGE_HEAD", "origin/main"], capture_output=True).returncode:
        args.append("MERGE_HEAD")
    # errors="replace": a small binary fixture has no NUL byte, so git diffs it as text.
    out = subprocess.run(args, check=True, capture_output=True, text=True, errors="replace").stdout
    added: dict[str, list[tuple[int, str]]] = {}
    path, n = "", 0
    for line in out.splitlines():
        if line.startswith("+++ "):
            path = line[6:] if line.startswith("+++ b/") else ""
        elif line.startswith("@@"):
            n = int(re.search(r"\+(\d+)", line).group(1))  # type: ignore[union-attr]
        elif line.startswith("+") and path and path != "tools/privacy_check.py":  # the patterns themselves
            added.setdefault(path, []).append((n, line[1:]))
            n += 1
    return added


def main(argv: list[str]) -> int:
    mode, rest = (argv[0], argv[1:]) if argv else ("", [])
    found: list[str] = []
    if mode == "files":
        for name in rest:
            if Path(name).resolve() == Path(__file__).resolve():
                continue  # the patterns themselves
            text = Path(name).read_text(encoding="utf-8", errors="ignore")
            found += scan(name, numbered(text), [])
    elif mode == "diff":
        words = denylist()
        for name, lines in added_lines(rest[0] if rest else None).items():
            found += scan(name, lines, words)
    elif mode == "text":
        found = scan("PR title/body", numbered(sys.stdin.read()), denylist())
    else:
        print(__doc__)
        return 2
    for f in found:
        print(f)
    if found:
        print("This repository is public: write the product reason, not the private one (AGENTS.md rule 8).")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
