# What a game may use

Everything a game or an add-on takes from the device is in this folder: the contract with the shell (`app.h`), drawing,
input and motion, time, save helpers, the globe with its countries (`earth.h`), the how-to card, skills and stars, and the services (`telemetry.h`, `party.h`,
`lan.h`, `air.h`, `lines.h`, `spools.h`, `island.h`). The rest of `os/` is the runtime's own: the shell, the firmware and
the sim use it, a game never does. `python3 tools/boundary.py` shows what each game includes.

Every folder of `games/` and `addons/` is held to it: each compiles on the host with only this folder and its own on the
include path, and `make lint` fails on anything else it reaches (an include, an `extern`, a call into the internals). In a
game a save helper is `#include <save.h>`: quoted, it would find the game's own `save.h`.

## Services

`services.h` is every device service a game may call, as one plain-C table of function pointers: telemetry, the radio
between boards, Radar's aircraft, Kiwi's lines, the spool scanner, the loan of internal RAM, the trace and Island’s read-only art pack. The shell
hands it to each game as `AppEnter::svc`, the only way a game reaches them. Two helpers wrap it: `telemetry.h` sends an event
or a round with the usual props (`telemetry::emit(svc, ...)`, `telemetry::roundFinished(svc, ...)`), and `svc.h` is its
radio as the `lan::Radio` that `party.h` takes. Read `abi` and `size` before using an entry added later than the game
was built.

## Version

`version.h` holds the one number for the folder, `PT_API`.

- Adding is minor and leaves it alone: a new header, function or constant, a new entry at the end of a table, a new
  virtual with a default at the end of a class.
- Removing or reordering anything, or changing a signature, a struct's layout or what a call means, adds one to
  `PT_API`, and needs a design note in `docs/specs/` that says why and how the games move over.

Changes within `PT_API` 1:

- `earth.h`, `earth_data.h` and `ground.h` came from The Wrong Island, so another game can turn the same globe in its own
  colors. The country data is still generated from that game's `land.js`, which its browser version reads too.
- `Earth::open` takes a finer map of a part of the world (`earth::Fine`), for a globe seen close: Fifty's states.
  `earth::Glide` turns it on a very little after a flick.
- `canvas::raised` draws a button built like `ui::drawButton` in a game's own colors.
- `spin.h` is a globe under a finger: `earth::Spin` drags it and brings it to a place, `earth::Lead` helps after a miss
  with one arrow and then a ring. A game brings the words. `Spin::within` takes a limit: how far a finger may turn it.
- `Earth::open` takes a finer map of a part of the world (`earth::Fine`), for a globe seen close: Fifty's states.
- `packed_image.h` also unpacks plain bytes (`packed565::unpack`), and `packed565::Kept` holds a picture from its first
  draw until the game drops it, so palette art can be stored packed.
- `font.h` also draws a font whose bitmap is a zlib stream, unpacked at its first use; the shell frees it when the game
  closes (`font::dropKept`).
- Island reads the installed pack through `island_*` services. File paths, card mounts and downloads stay on the device
  side. A reader closes on `App::suspend()`. The shell passes exit time and reason to `App::leaveAt()`, which calls
  `leave()` by default.

- `svc::radio(svc)` is now `svc::Radio::of(svc)`, on an `svc::Radio` the game holds, so several boards in one process
  keep separate radios. No game used the old call.
- The C++ calls that reached a service without `svc` are gone, once every game had moved to the table: `lan::radio()`,
  `air::feed()`, `spool::station()`, `trace.h`, `fastmem.h`, `lines::ask()` and the rest of that writer, and
  `telemetry::emit()` and `roundFinished()` without `svc`. `both::run()` takes the game's `svc` first.
