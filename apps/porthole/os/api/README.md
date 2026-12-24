# What a game may use

Everything a game or an add-on takes from the device is in this folder: the contract with the shell (`app.h`), drawing,
input and motion, time, save helpers, the how-to card, skills and stars, and the services (`telemetry.h`, `party.h`,
`lan.h`, `air.h`, `lines.h`, `spools.h`, `trace.h`). The rest of `os/` is the runtime's own: the shell, the firmware and
the sim use it, a game never does. `python3 tools/boundary.py` shows what each game includes.

The Makefile's `STRICT` lists the games that already keep to it: each compiles on the host with only this folder and its
own on the include path, and `make lint` fails on anything else it reaches (an include, an `extern`, a call to a global
service). In a strict game a save helper is `#include <save.h>`: quoted, it would find the game's own `save.h`.

`os/<name>.h` is a one-line forward to `os/api/<name>.h`, so the include paths from before the split still work. New
code outside the games may use either; a new public header goes here, with no forward.

## Services

`services.h` is every device service a game may call, as one plain-C table of function pointers: telemetry, the radio
between boards, Radar's aircraft, Kiwi's lines, the spool scanner, the loan of internal RAM and the trace. The shell
hands it to each game as `AppEnter::svc`, and new code calls it there. Two helpers wrap it: `telemetry.h` sends an event
or a round with the usual props (`telemetry::emit(svc, ...)`, `telemetry::roundFinished(svc, ...)`), and `svc.h` is its
radio as the `lan::Radio` that `party.h` takes. Read `abi` and `size` before using an entry added later than the game
was built.

The C++ calls without `svc` in the headers above reach the same services and stay until the last game has moved over.

## Version

`version.h` holds the one number for the folder, `PT_API`.

- Adding is minor and leaves it alone: a new header, function or constant, a new entry at the end of a table, a new
  virtual with a default at the end of a class.
- Removing or reordering anything, or changing a signature, a struct's layout or what a call means, adds one to
  `PT_API`, and needs a design note in `docs/specs/` that says why and how the games move over.

Changes within `PT_API` 1:

- `svc::radio(svc)` is now `svc::Radio::of(svc)`, on an `svc::Radio` the game holds, so several boards in one process
  keep separate radios. No game used the old call.
