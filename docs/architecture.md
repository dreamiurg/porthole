# Architecture

One firmware image holds the runtime, the shell and every game. The same code runs on the board, in the simulator and in
a browser. This page has the shape and the reasons; the code has the rest.

```mermaid
flowchart TD
    board["firmware/<br>board layer, the only Arduino code"] --> apps
    sim["host/<br>simulator and tests"] --> apps
    apps["games/apps.h<br>the list of games"] --> shell
    apps --> games["games/ and addons/"]
    board --> shell["shell/<br>profiles, launcher, limits"]
    sim --> shell
    shell --> os["os/<br>the runtime's internals"]
    shell --> api["os/api/<br>all a game may use"]
    games --> api
    os --> api
```

An arrow means "includes". `firmware/` and `host/` start everything, so they may also include what is further down.
Everything is under `apps/porthole/`. `platform/` is the build base below it.

## Rules a check holds

`make lint` fails on these (`apps/porthole/tools/boundary.py`):

- **A game or add-on includes only `os/api/` and its own folder**, and links to nothing else of ours. One game can
  change without reading another, and the runtime can change behind `os/api/`.
- **Its Python tools import only their own folder and `apps/porthole/tools/`**, for the same reason. What two games share
  moves to `tools/`.
- **`os/api/` includes only itself, and `os/` only that and the language model in `llm/`.** The
  runtime then builds and tests without a game.
- **`shell/` includes no game.** It knows each one as an `App`. The exception is `migrate.cpp`, which moves saves from
  the time when two games were firmware of their own.
- **Arduino and board library headers stay in `firmware/`**, or the simulator could not build the rest.

`tools/names.py`, a pre-commit hook and part of CI's static checks, holds **one word for each thing** in the whole
repository. When a second word turns up in a name, rename it and add the pair to `WORDS` there.

`make complexity` limits the size of a function.

## Rules only a reader can hold

- **The device's services go through one table.** A game calls the radio, telemetry and the rest through `AppEnter::svc`,
  a plain C table with a version, never through a global. A test can then give each simulated board its own.
- **`games/apps.h` is the only place that knows every game.** Anything else that needs a list of games asks the `App`.
- **A new name takes the word already in use**, so look for one first. The check knows only the pairs that went
  wrong before.
- **`os/api/` is a shared interface.** What counts as a breaking change: `apps/porthole/os/api/README.md`.

## Where the reasons are

| Part | Page |
| --- | --- |
| Saves | `apps/porthole/docs/platform/saves.md` |
| Shell | `apps/porthole/docs/platform/shell.md` |
| Board layer, memory, radio, updates | `apps/porthole/docs/platform/firmware.md` |
| What leaves the board | `docs/network.md` |
| A game | `apps/porthole/docs/<game>/design.md` |
| How a change ships | `docs/releases.md` |
