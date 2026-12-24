# porthole: agent brief

## What this is

A monorepo of small apps (so far, games) for one board: the Waveshare
ESP32-S3-Touch-LCD-2.1, a round 480x480 capacitive touchscreen with no physical
buttons. Each app lives in `apps/<name>/` and owns its code, content, tests and
docs. Build, test, release and flashing infrastructure is shared at the root.

| Path | What it holds |
| --- | --- |
| `apps/porthole/` | Porthole: the device firmware (shared runtime in `os/`, board layer in `firmware/`) and its games in `games/`. Profiles (up to four kids) and a launcher in `shell/`: a launcher of every game, six a page, and an Admin switch per game for the device. First game: Pets Club (`games/pets-club/`): pixel dog, tricks, stories, spelling; an old dog can retire to the farm and the next pup comes from a shelter of seven breeds. C++ core + host simulator + browser emulator. A second game, Biscuit (`games/biscuit/`; design: `docs/superpowers/specs/2026-09-25-biscuit-on-porthole-design.md`), is a warm reading-and-discovery companion drawn full-color at native resolution on the same runtime. Two tilt games follow: Marble Kick (`games/marble-kick/`), a labyrinth, and Tilt FC (`games/tilt-fc/`; design: `docs/superpowers/specs/2026-09-27-tilt-fc-design.md`), top-down street football steered by tilt. Pumpkin Hide & Seek (`games/pumpkin-hide-seek/`) is a cozy Halloween hide-and-seek: grab three candies and escape while Grandma searches with a flashlight. Rally (`games/racing/`; design: `docs/superpowers/specs/porthole-racing/`) is an arcade racer steered like a wheel over four tracks. Sand Jar (`games/sand-jar/`) is a tilt toy: sand, water and stars poured by the motion sensor. Times Cards (`games/times-cards/`) is multiplication flash cards with spaced repetition, one deck per kid. Rimshot (`games/rimshot/`) is a paddle on the rim with bricks in rings, steered by tilting the board. Tangle (`games/tangle/`) is light trails on a round arena steered by tilting the board. Kaleidoscope (`games/kaleidoscope/`; design: `docs/specs/2026-12-23-kaleidoscope/`) is a tilt and touch toy of glowing glass and mirrors. Kiwi (`games/kiwi/`) is a parrot that finishes the kid's sentence with a tiny language model on the board. Windup (`games/windup/`; design: `docs/specs/2026-12-23-windup/design.md`) is a first programming puzzle: command tiles on the rim drive a clockwork robot. Dawn (`games/dawn/`) is a two-player forest adventure with a shared camera, steered by touch or tilt. The Wrong Island (`games/one-more-night/`, launcher label Island) is a travel mystery with a rotating globe and an illustrated chapter on microSD. Spools (`addons/spools/`) is a maker add-on, no game (`apps/porthole/addons/README.md`), listed in the launcher's Workshop only on a board with a PN532 NFC reader: it logs Bambu Lab filament spools from their tags and exports the list as JSON or CSV. App brief: `apps/porthole/AGENTS.md`; each game also has its own `AGENTS.md` under `games/<game>/`. |
| `platform/` | Shared PlatformIO base (`waveshare-round.ini`), the factory-image script, pinned PlatformIO requirements. |
| `tools/gallery.py` | Builds the README screenshot strips (`docs/preview.png`, `docs/screenshots.png`) every app ships. |
| `docs/` | `hardware.md` (board, pins, round-screen rules), `new-app.md` (the app contract), `superpowers/specs/` (approved design docs). |
| `.claude/` | Agent roster and skills, generalized across every game under `apps/porthole/games/<game>/`; paths inside them are `apps/porthole/...`. |

When you work inside an app, read that app's brief first, then the specific
game's brief if you're touching one. Their constraints (round-screen geometry,
a flat/limited color and font set, append-only save layout, nothing in the
game ever punishes the kid for being away) are hard rules, not style.

Every brief is an `AGENTS.md`; the `CLAUDE.md` beside it is a symlink to it, so
every agent reads the same file. Edit `AGENTS.md`, and give a new brief the same
symlink (`ln -s AGENTS.md CLAUDE.md`).

## Shared rules for every app

1. **Round screen, no buttons.** Everything tappable and every glyph must sit
   inside the circle. Every screen needs a visible way back. See `docs/hardware.md`.
2. **The buzzer is harsh.** Never beep on routine taps or navigation. Keep sound
   for rare moments. One device-wide switch in the grown-ups' Settings (Device 1/3) turns it off for every app.
3. **Saves survive firmware updates.** Never reorder or resize a persisted
   struct, and never rename an NVS namespace that shipped. Pets Club keeps the
   namespace `"crago"` for exactly this reason.
4. **Kids 5-11 are the audience.** Failure is gentle, nothing dies, nothing is
   lost. No personal data: no real names, no analytics. Nothing sent over the network carries anything
   about the kid. The only traffic is the daily firmware update check, its download, a clock sync, and an optional public-IP time-zone guess to ipapi.co;
   while Radar is open, home rounded to ~1 km goes to adsb.fi every 5 s and the callsigns it sees to
   adsbdb.com; a grown-up's typed address goes once to OpenStreetMap Nominatim when Home is set.
   Opening Island with an empty microSD or damaged art can fetch the matching graphics from GitHub Releases over HTTPS.
   The request includes no player or save data.
   While Spools is open on a board with a reader, the board serves its spool log (what the spools' tags say, nothing
   about anyone) over plain HTTP on the home network; nothing of it leaves the network.
   The one exception, user decisions of 2026-11-15 and 2026-12-09: Rally's race together, and Tangle played together,
   send the player's profile name and avatar over a short-range radio link (ESP-NOW broadcasts, no wifi network, never
   past the room) to Portholes nearby, so the players see who is joining; only while Rally's track cards, Tangle's
   lobby, or a race or match together are open (always on, no switch: a user decision of 2026-12-17), and
   nothing else about the player goes with it (on the cards or in the lobby a broadcast says who is there with only the
   name and avatar; Tangle's how-to card, and the first match after it and its title once a board was heard, say only that a board is there, with no name; in a party, the game itself: Rally's levels and the car's place, Tangle's trail points, seats and
   scores). ESP-NOW broadcasts are not encrypted: any
   radio in range on channel 1 could read them. Dawn uses that transport from
   choosing Tap or Tilt until leaving the pair. The boards exchange game state
   and controls, including the shared quest and collected stamps. Dawn leaves
   the name and avatar fields empty.
   The second exception, a user decision of 2026-11-16: telemetry (`apps/porthole/os/telemetry.h`). "Usage stats" on
   Settings > Device 1/3 (one switch, 2026-11-20) is on by default since 2026-11-21 (opt-out); a grown-up's Off is kept. It sends what was played
   to PostHog, with a public ingest key built in and a board id and a player id
   per kid (made from a salt kept on the board, the profile's slot and its name; renaming gives a new id) (the board id is a one-way hash of the chip's factory id, so a reinstall keeps it; it is not the MAC), and (a user decision of 2026-11-28) the battery's voltage and charge every few minutes and around each sleep. Never a name. An SD file or the serial line can point it at another backend (PostHog or any OpenTelemetry
   collector) or pick the anonymous level. What it sends: `apps/porthole/docs/telemetry-events.md`.
5. **Verify on the host.** The board is often unplugged. That does not exempt a
   change from verification: run the app's `make check`, and `make ci` for
   anything user-visible. Every gameplay or UI change also requires a black-box
   emulator playthrough of the final build: play through ordinary visible inputs,
   inspect the experience, fix observed problems, and replay after changes.
   Automated tests, bots and staged screenshots alone do not satisfy this gate.
6. **Warnings are errors.** Every hook and CI job fails on any warning: `-Werror`
   on host and firmware builds (firmware: our sources via `build_src_flags`),
   biome `--error-on-warnings`, Python `-W error`, and `tools/fail-on-warning.sh`
   for tools with no fail switch. Fix the cause; never silence or skip it.
7. **Every game looks like itself.** The device's limits are shared, the look is
   not. Each game gets its own palette, art style, typography and characters,
   and never borrows another game's sprites, palette, colors or visual idiom,
   even when reuse would be faster. Two games side by side in the launcher must
   never look like twins. Reusing runtime, shell widgets and tooling is fine;
   what the kid sees inside a game is not shared. How a pixel-art game keeps its grid, palette, outlines, light and
   animation, and how to check it: `apps/porthole/docs/pixel-art.md`.
8. **This repository is public; strangers read it.** Everything that lands here (code, comments, docs, specs,
   playtest records, fixtures, screenshots, commit messages, PR titles and bodies, issues, release notes) is written
   for a stranger. Keep out the maintainer's family (names, ages, schools, places, routines, quotes), private
   conversations and plans, real usage numbers or per-board data, analytics project or dashboard ids and URLs,
   hosting team or project ids, links to private pages, files or threads, and secrets. Write the product reason, not
   the personal one: "playtest feedback", not who said it. Playtest personas get invented names. The telemetry ingest
   key in the firmware is public by design. `tools/privacy_check.py` runs in the hooks and CI (rules on every file;
   a private denylist on added lines and PR text).

## Commands

From the repository root:

| Command | Does |
| --- | --- |
| `make check` | Every app's `lint` + `test`. Same as the pre-commit gate. |
| `make ci` | Every app's full CI suite, minus firmware builds. |
| `make complexity` | Lizard gate (CCN 15, 60 lines, 5 params). |
| `make firmware APP=<app>` / `make flash APP=<app> [PORT=...]` | Build or flash one app. |
| `make hooks` | Install pre-commit and pre-push hooks. |

Per-app targets are listed in `docs/new-app.md`.

## Workflow

- `main` is protected: branch, open a PR, squash-merge after **Required
  Checks** passes. Hooks block commits on `main`. Never skip hooks with `--no-verify`.
- Conventional commit titles, `type(scope): what changed`; see Commit titles below.
  After each merge, `.github/workflows/release.yml` runs `tools/release.py`: every
  app with new `feat`/`fix` commits under its folder (or `platform/`) gets the
  next patch `<app>-vX.Y.Z` tag, a beta (pre-release) with generated notes and a
  flashable `factory.bin`. `promote.yml` rebuilds a beta as the next minor,
  stable: daily once a beta is 3 days old and not yanked (`yank.yml`), or by
  hand. No one merges anything to release.
- Shift left. The hooks run everything CI runs for what you changed; CI is a
  backstop that runs once per PR and only for touched apps. If CI catches
  something a hook missed, fix the hook, not just the code.
- Complexity is ratcheted. `whitelizard.txt` lists functions that were already
  over the thresholds when the gate was added. Don't add entries to it. When you
  touch a listed function, split it up and delete its line.
- Coverage thresholds live in each app's Makefile. Don't lower them. Raise them
  when coverage grows.
- For new games and changes to play, story or visuals, run
  [game-review](.claude/skills/game-review/SKILL.md) at the idea, playable
  sequence and final build stages as applicable. Dispatch independent creative
  critics for the design and the visible sequence. Give the latter only
  [game-continuity](.claude/skills/game-continuity/SKILL.md), the audience and
  ordered player-visible evidence. Fix and retest before handing work back.
  Keep the first-play agent independent of these reviews. This is an agent
  workflow separate from build CI.
- Done means reviewed. Before calling any change done, marking a PR ready or
  merging it, run `/simplify` on the diff and apply its cleanups, then
  `/code-review` on the diff (or the PR); fix every real finding or say why it
  is skipped, then re-run `make check` (and `make ci` for anything
  user-visible). Green hooks and CI are not a review.
- Done means played. Before calling gameplay or UI work done, marking its PR
  ready or merging it, dispatch an independent `playtester` agent to play the
  final emulator build as its representative audience: a target-age child for
  every game and child-facing flow, a grown-up for adult-only settings. New
  games and major changes require a source-free first-play pass.
  Test curiosity, plausible wrong choices and imprecise fingers, and assess
  boredom, comprehension and playability as well as correctness. Iterate on
  mechanics, controls, player-facing instructions and the playtester's brief;
  fix findings and retest until the final affected experience is satisfactory.
  Record the persona/brief, build, findings, resolutions and screenshot/input
  evidence. Follow `apps/porthole/docs/playtesting.md` for scope and acceptance.
  An implementer's own run is useful but does not replace the independent pass.
  Documentation-only and non-player-visible changes do not require a new run.
- Done means shown. A PR that adds a game mechanic or a new screen, or visibly
  changes one, carries screenshots in its description under `## Screenshots`
  (`.github/pull_request_template.md`). Shoot them with the sim (`tour` skill:
  `snap NAME` writes `apps/porthole/build/host/NAME.bmp`), compose them with
  `python3 tools/gallery.py --cols 3 apps/porthole/docs/<feature>/pr.png a.bmp b.bmp c.bmp`
  (`--pixel` for pixel-art games), commit the PNG, and embed it by commit SHA so it
  renders: `![what it shows](https://raw.githubusercontent.com/dreamiurg/porthole/<sha>/apps/porthole/docs/<feature>/pr.png)`.
  A repo-relative path or a link alone does not render in a PR body. Re-shoot after
  changing the screen; no screenshots, no merge.

## Commit titles

PRs are squash-merged, so the PR title is the commit on `main` and a line in the
release notes. Write it as `type(scope): what changed`, in words a player or a
grown-up would use ("Rally rivals vary every race", not "add rivals() shuffle").
The **PR title** check (`tools/release.py title`) fails a title the release tool cannot read.

**Type** says what kind of change it is, and it decides releases: a `feat`, `fix`,
`perf` or `revert` commit that touches `apps/<app>/` or `platform/` cuts a new
beta (`tools/release.py` picks commits by path, never by scope).

| Type | Use for |
| --- | --- |
| `feat` | Something new a player or grown-up can see or do: a game, a page, a setting, a mechanic. |
| `fix` | Behavior that was wrong and now is right, including balance a playtest proved off. |
| `perf` | Faster, smaller or lighter on the board, same behavior. Releases like `fix`. |
| `refactor` | Code restructured with no behavior change (complexity splits included). |
| `test` | Tests, chaos runs, playtest scripts and harnesses only. |
| `docs` | Briefs, READMEs, specs, playtest write-ups. |
| `build` | Makefiles, PlatformIO config, generators and dev tooling that build or check code. |
| `ci` | `.github/` workflows and the scripts they run. |
| `chore` | Housekeeping that fits nothing above: dependency bumps, gitignore, renames. |
| `revert` | Undoing an earlier commit; name it in the title. |

So a test or doc change inside `apps/porthole/` is `test` or `docs`, not `feat`:
it must not cut a release.

**Scope** says which top-level area the change lands in. Name the game or screen
in the description instead (`fix(porthole): Rally's race together stays off until a grown-up turns it on`).

| Scope | Covers |
| --- | --- |
| `porthole` | `apps/porthole/`: firmware, runtime, shell, simulator and every game. |
| `platform` | `platform/`: the shared PlatformIO base and factory image. |
| `hardware` | `hardware/`: the printed case and wheel models. |
| `site` | `site/`: the public website. |
| `deps` | Dependency bumps (with `chore`, `build` or `ci`). |

Leave the scope out for a repo-wide change (root docs, hooks, `tools/`, the root
Makefile, CI). Examples: `feat(porthole): Rally rivals vary every race`,
`test(porthole): seeded power cuts during saves`, `feat(hardware): adult wheel, one piece`,
`ci: release only after CI passes on main`, `docs: commit title guidance`.

## Delegation

| Task | Agent | Model |
| --- | --- | --- |
| Mechanics, progression, tuning numbers | `game-designer` | opus |
| Implement a screen or mechanic | `game-engineer` | opus |
| Board bring-up, pins, PlatformIO, flashing | `firmware-engineer` | opus |
| Pixel art, icons, sprite poses | `pixel-artist` | opus |
| New stories, spelling words, or (Biscuit) discoveries | `story-writer` | sonnet |
| Game idea, picture and story continuity review | `game-critic` | opus |
| UX/QA pass on a screen or flow | `playtester` | opus |
| Review before a push | `reviewer` | opus |
