# Porthole: agent brief

The firmware for the board and every game on it, plus the simulator that runs the same code on a computer. C++, one
image. Paths and commands here are relative to `apps/porthole/`.

## Map

| Path | Holds |
| --- | --- |
| `os/api/` | All a game may use: drawing, input, motion, time, saves, services. Its `README.md` lists it. |
| `os/` | The runtime's own internals. |
| `shell/` | Profiles, launcher, screen time, grown-ups' menu. |
| `games/<game>/` | One game: code, content, art, tools and its own brief. |
| `addons/` | Apps for extra hardware, not games. Rules: `addons/README.md`. |
| `firmware/` | The board layer, the only code with Arduino headers. |
| `host/` | The simulator (`sim.cpp`) and all tests (`test_<name>.cpp`). |
| `tests/playtests/` | Scripted playthroughs. |

**The boundary.** Dependencies point one way. `os/` includes nothing from `shell/`, `games/` or `firmware/`. A game
includes only `os/api/` and its own folder, and calls the device through `AppEnter::svc`. The shell knows a game only as
an `App`, except `shell/migrate.cpp`. `make lint` fails on anything else
(`tools/boundary.py`). A change to `os/api/` follows the version rule in its README.

Read before changing:

| Area | Read |
| --- | --- |
| Any save, namespace or clock rule | `docs/platform/saves.md` |
| Shell, limits, launcher, dimming, touch | `docs/platform/shell.md` |
| Display, memory, radio, updates, battery | `docs/platform/firmware.md` |
| Which deeper test to run | `docs/platform/testing.md` |
| How a game plays and why | `docs/<game>/design.md` |
| [The Wrong Island](games/one-more-night/AGENTS.md) (Island, ID 21) | `docs/one-more-night/native.md` for the board and SD pack, or the standalone HTML game without a card |
| Drawing pixel art | `docs/pixel-art.md` |
| A mechanic that teaches | `docs/design/learning-principles.md`, `docs/design/adaptive-practice.md` |
| A telemetry event | `docs/telemetry-events.md`, kept current with every event |

## Hard constraints

1. **Round glass.** The visible area is the circle of radius 80 around (80,80) in logical px; 1 logical px is 3
   physical px. A target is at least 24x22 logical (8 mm) and entirely inside. Text at row `y` fits the chord,
   `sqrt(80^2 - (y-80)^2)` each side. The grown-ups' menu may use 18 px targets.
2. **Flat colours, own glyphs.** An indexed game uses the 32 colours of `os/api/palette.h` and the shared 8x8 font
   (ASCII and Ukrainian). An RGB565 game uses flat fills, pre-rendered art and only glyphs in its bundled font; no
   blending at runtime except text. A game that is an exception says so in its brief.
3. **Sound** goes through the shell and the game's `Sound` enum, for rare moments only.
4. **Saves are append-only**, and a new namespace goes in `nvs2`. See `docs/platform/saves.md`.
5. **No punishment for absence.** Decay stops at a floor. A floor may move; it may not go.
6. **No dead ends.** Short common words, gentle failure, and one way home: `ui::sign565` at 12 o'clock, a house to the
   launcher or an arrow back, never both.
7. **Played before done**, by an independent `playtester`: `docs/playtesting.md`.

Every game is on every profile, never gated by age, and a new feature is on by default. A game teaches itself with the
shared how-to card (`os/api/howto.h`) when `AppEnter::teach` says so. Stars are earned and spent only through
`os/api/skills.h` and `os/api/stars.h`.

Use [game-review](../../.claude/skills/game-review/SKILL.md) early. Keep the independent `game-continuity`
critique with the playtest evidence. Have a separate player use the final target, including the browser for
browser-only games. Before release, use [game-telemetry](../../.claude/skills/game-telemetry/SKILL.md) to
check questions about actual play against synthetic sessions first.

## Add a game

1. A folder in `games/` with an `App` subclass and an `AGENTS.md` under 40 lines, with its `CLAUDE.md` symlink.
2. `art/launcher.png`, added to `GAMES` in `tools/launcher_icons.py`.
3. An instance appended to `APPS[]` in `games/apps.h`, and the next unused id to `APP_IDS`. An id is never reused.
4. `screenName()` values with the game's own prefix; the playtest runner fails on a clash.
5. `host/test_<name>.cpp` and a `test_<name>_SRC :=` line in the Makefile.
6. A playtest scenario and a Kid news entry.

## Kid news

After an update each kid sees "New for you" with what is new to find, from `news.toml`. A `feat` PR that changes the
firmware adds an entry, or says `none` and why under `## Kid news` in the PR body. The file is append-only: an entry's
place is its number on every board. The `kid-news` skill has the rules for what earns one and how to word it.

## Commands

| Command | Does |
| --- | --- |
| `make check` | Lint and tests, in seconds. |
| `make ci` | Adds sanitizers, coverage and playtests. |
| `make sim` | The device in a window (SDL2); `make webemu` in a browser. |
| `make snap` | The headless simulator for scripts; see the `tour` skill. |
| `make playtest` | Every scenario, with a UI audit. FAIL and WARN both fail. |
| `make art` | Regenerate generated art. Never edit a generated header. |
| `make island-card` | Rebuild Island's art pack after panel or control changes. The board can fetch it to a writable FAT32 microSD over HTTPS. |
| `make same` | Prove a refactor changed no frame, event or saved byte. |
| `make firmware`, `make flash` | Build, and flash safely; see the `flash` skill. |

A gameplay change is not proven by `make test`: most rule tests never draw a frame. The host cannot measure frame rate,
real tilt or touch feel. Say what was not checked on a board.
