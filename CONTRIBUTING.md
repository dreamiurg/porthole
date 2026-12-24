# Contributing

Fork it, play with it, send changes back. Here is how the repo expects work to land.

## Setup

You need Python 3.11+, Node 22, a C++ compiler (clang or gcc) and
[pre-commit](https://pre-commit.com). Then:

```sh
pip install -r platform/requirements.txt   # PlatformIO, only needed for firmware
make hooks                                 # install the pre-commit and pre-push hooks
make check                                 # lint + fast tests for every app
```

## Workflow

- `main` is protected. Work on a branch and open a pull request. The hooks refuse
  commits made directly on `main`.
- The pre-commit hook runs formatters, secret scanning, SAST and the changed
  app's `make check`. The pre-push hook runs every
  pre-commit hook again on every file (CI's static job), the complexity gate,
  the changed app's `make ci` (playtests and coverage) and its firmware build.
  Only CI runs `make same`, which compares the PR with its base, and the checks of the PR's own text.
  If a hook fails, fix the cause rather than skipping the hook.
- Pushing needs what CI has: PlatformIO (`pip install -r platform/requirements.txt`),
  Node 22 from `.tool-versions` (for Biscuit's art check; mise picks it up, and a Node built on another
  zlib, such as Homebrew's, packs the art to different bytes and fails the check) and `shellcheck` on PATH (actionlint uses it
  for workflow `run:` blocks and silently skips that part without it). The hooks bring their own
  Python packages.
- CI is a backstop. It runs once per PR, cheapest checks first, and only for the
  apps the PR touches. One aggregate check, **Required Checks**, must pass
  before merging. If CI ever catches something your hooks didn't, that's a bug in
  the hooks: fix them too.
- PRs are squash-merged, so the PR title becomes the commit message. Use
  [Conventional Commits](https://www.conventionalcommits.org) with the types and
  scopes listed under "Commit titles" in `AGENTS.md`, e.g.
  `feat(porthole): add a digging trick`. The **PR title** check goes red on a
  title the release tool cannot read. Releases are automatic: after a merge,
  any app with a new `feat:`, `fix:` or `perf:` commit under its folder (or
  `platform/`) gets a new beta (a patch version), release notes built from these
  titles, and a flashable image; a beta becomes the next minor stable release
  once it is 3 days old.
- A PR with a new game mechanic or new screen, or a visible change to one, shows
  it: screenshots embedded in the description under `## Screenshots`. How to shoot
  and embed them is in the [ship skill](.claude/skills/ship/SKILL.md).

## Where to start

- Each app's `README.md` explains how to play and build it. Its `AGENTS.md`
  lists the constraints its code must respect.
- `docs/hardware.md` covers the board. `docs/new-app.md` explains how to add an app.
- No board yet? Porthole runs on a computer: a host simulator and a browser
  emulator (`make -C apps/porthole webemu`).
