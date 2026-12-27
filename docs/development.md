# Build, test and make your own app

## Setup

You need macOS or Linux, Python 3.11+, Node 22, a C++23 compiler (GCC 11 or Clang 12 and newer, for `-std=c++2b`), and PlatformIO for firmware. Host builds also need zlib
(`zlib1g-dev` on Debian/Ubuntu, included in the macOS SDK).

```sh
git clone https://github.com/dreamiurg/porthole.git
cd porthole
python3 -m venv .venv && . .venv/bin/activate     # again in each new terminal: . .venv/bin/activate
pip install -r platform/requirements.txt          # PlatformIO Core and pinned builder deps
pip install pre-commit pillow==13.0.0 fonttools==4.61.1 gcovr==8.8  # hooks, art and font checks, coverage
make hooks                                        # the quick checks, run on commit and push
make check                                        # lint and tests for every app
```

No board? `make -C apps/porthole webemu` runs the firmware in your browser, and `make -C apps/porthole sim`
opens it in a window (needs SDL2). [apps/porthole/README.md](../apps/porthole/README.md) has the details.

## Flash from source

Connect the board over USB-C. PlatformIO finds the port when you connect one board.

`make flash` first copies the board's saves to `local/nvs/<mac>/` (gitignored). It then stops if your checkout is older than
the release the board last ran or downloaded, because older firmware cannot read newer saves. Rebase on `main`, or
set `ALLOW_OLDER=1` if the board holds nothing you need.

```sh
make flash APP=porthole
make flash APP=porthole PORT=/dev/ttyUSB0
make monitor
```

A board flashed from source stops updating over Wi-Fi. `make -C apps/porthole flash-release` puts the newest beta back
and keeps the saves; after that the board updates itself again.

## Make a game

A game is one folder in [`apps/porthole/games/`](../apps/porthole/games/), built into the same firmware as the others.
The steps are in [Add a game](../apps/porthole/AGENTS.md#add-a-game). Play it with `make -C apps/porthole webemu`.

## Make your own app

You need this only for a separate firmware, not for a game.

Copy the shape of an existing app into `apps/<your-app>/`. An app needs:

- a `Makefile` with the shared targets (`lint`, `test`, `check`, `coverage`, `ci`, `firmware`, `flash`,
  `factory`),
- a PlatformIO project that extends the shared board config,
- a README,
- two screenshot strips made with `tools/gallery.py`.

The full checklist is in [new-app.md](new-app.md).

What you get:

- **Pinned board config.** [`platform/waveshare-round.ini`](../platform/waveshare-round.ini) sets the
  PlatformIO platform, PSRAM and flash. [`platform/requirements.txt`](../platform/requirements.txt) pins
  PlatformIO.
- **The same commands for each app:** `make check`, `make ci`, `make firmware APP=...` and
  `make flash APP=...`.
- **Early checks.** Pre-commit hooks check formatting, secrets, SAST, mypy and the changed app's tests.
  Pre-push repeats them on every file, without the app's tests and gitleaks, and adds the complexity limit. CI adds playtests,
  coverage and the firmware build on each PR, only for the apps it changes, and runs the full suite on each push to
  `main`.
- **Automatic releases.** Each merged `feat:` or `fix:` ships a beta; see [releases.md](releases.md).

## Layout

```
apps/<app>/         one complete project per directory
platform/           shared PlatformIO base, pinned requirements, factory-image script
hardware/           the 3D-printed case and the steering-wheel grip
tools/gallery.py    README screenshot strips from panel captures
docs/               hardware, install, releases, this page, new-app.md (the app contract), README images
.github/            CI, releases, site refresh, Dependabot
.claude/            agents and skills for AI-assisted work (see AGENTS.md)
```

Contributing: [CONTRIBUTING.md](../CONTRIBUTING.md).

The public website is [porthole.games](https://porthole.games/). This repository supplies its firmware, browser release assets and printable hardware.
