# porthole: agent brief

Open-source firmware and kids' games for one board: the Waveshare ESP32-S3-Touch-LCD-2.1, a round 480x480 touchscreen
with no physical buttons. Players are kids of 5 to 11.

| Path | Holds |
| --- | --- |
| `apps/porthole/` | The firmware, its simulator and every game. Read its `AGENTS.md`, then the game's own. |
| `platform/` | The PlatformIO base every app builds on. A change here affects all of them. |
| `hardware/` | Printed case and wheel. |
| `accessories/` | Programs for boards that plug into the puck, on chips of their own. |
| `docs/` | `architecture.md` (the layers), `hardware.md` (board, pins, round glass), `new-app.md`, approved designs. |
| `tools/` | Repo tooling: release, flashing, privacy check, screenshot gallery. |

Each brief is an `AGENTS.md` with a `CLAUDE.md` symlink beside it (`ln -s AGENTS.md CLAUDE.md`). A brief holds only
what the code cannot tell you. How-to steps go in a skill, design reasons in `docs/`. Keep this file and the app's under
100 lines, a game's under 40.

## Rules

1. **Round screen, no buttons.** Everything tappable and every glyph sits inside the circle. Every screen has a visible
   way back.
2. **The buzzer is harsh.** Keep sound for rare moments, never for taps or navigation. One device-wide switch.
3. **Saves survive every update.** Never reorder or resize a persisted struct, and never rename a namespace that
   shipped (Pets Club is `crago` for that reason). Read `apps/porthole/docs/platform/saves.md` before touching one.
4. **No personal data.** A kid's name never goes to a server. Everything the board may send, and to whom, is listed in
   `docs/network.md`. A request, field or event that is not in it needs the maintainer's approval first.
   Opening Island can fetch missing or damaged art from GitHub Releases over HTTPS, with no player or save data.
5. **Gentle.** Nothing dies, nothing is lost, being away is never punished, a wrong answer
   is met kindly and costs nothing. Each game's brief says whether it shows the right one or lets the kid try again.
6. **Warnings are errors**, in every build, linter and script. Fix the cause; never silence, skip or lower a gate, and
   never use `--no-verify`.
7. **Every game looks like itself.** Its own palette, type, art and characters. Share runtime and tools, never a look.
8. **This repository is public.** Write every file, commit, PR and issue for a stranger. Keep out the maintainer's
   family (names, ages, places, quotes), private conversations and plans, real usage numbers, analytics or hosting ids,
   links to private pages, and secrets. Give the product reason, not the personal one: "playtest feedback". Call a
   playtester by role ("a child of 8"), never by a name, invented or not. `tools/privacy_check.py` checks files, added
   lines and PR text; it does not catch everything.
9. **No Russia in the content.** No mentions, places, flags, people, facts or trivia, in any game or in the shell. On a
   map its land has no name and cannot be picked. `tools/check_content.py` knows the common words; the rest is on you.

## Commands

| Command | Does |
| --- | --- |
| `make check` | Lint and tests, as pre-commit runs them. |
| `make ci` | Everything CI runs except firmware builds. The PR runs it for you; use it here to reproduce a failure. |
| `make firmware APP=porthole` | Build for the board. |
| `make complexity` | Function size gate. |
| `make hooks` | Install the hooks. Do this once per clone. |

## Shipping

- `main` is protected. Branch, open a PR, squash-merge once **Required Checks** is green.
- Releases are automatic: a `feat`, `fix`, `perf` or `revert` that touches an app or `platform/` cuts a beta, and a
  beta becomes stable after three days. Never tag firmware by hand.
- The hooks do the quick checks; the full suite and the firmware build run on the PR. If CI catches what a hook should
  have (formatting, lint, `make check`, function size), fix the hook too.
- Do not add to `whitelizard.txt`. When you touch a function listed there, split it and remove its line.

### Done means reviewed, played and shown

The `ship` skill has the steps. The gates:

- **Done means reviewed.** One code review of the finished change, by an agent that did not write it, every real finding
  fixed. The `reviewer` agent takes saves, screen flow, time, radio, layout and large changes; `/code-review` the rest.
  `/simplify` is optional. Green CI is not a review.
- **A new game, a new mechanic or a story** also follows the `game-review` skill at the idea, the playable sequence and
  the final build, with separate critics for the idea and for what players see. Other changes need no critic.
- **Done means played.** Any change to gameplay or UI is played on the final build by an independent `playtester`, as
  its audience would, through visible controls only. Keep first play independent of any critique. New games and
  major changes require a fresh, source-free first play. Bots, scripts and your own run do not count.
- **Done means shown.** A PR that adds or visibly changes a screen carries screenshots in its description.

## Commit titles

`type(scope): what changed`, in words a player would use. The PR title becomes the commit and the release note.

- Types: `feat`, `fix`, `perf`, `revert` release; `refactor`, `test`, `docs`, `build`, `ci`, `chore` do not.
  A test or doc change inside an app is `test` or `docs`.
- Scopes: `porthole`, `platform`, `hardware`, `site`, `deps`. None for a repo-wide change. Name the game in the words.

## Skills and agents

Skills in `.claude/skills/` hold the procedures; each one's description says when to use it.

Each agent needs a fresh perspective. The `game-critic` reviews the idea or visible sequence, the `playtester`
plays without knowing the design, and the `reviewer` reads the diff cold and cannot edit.
