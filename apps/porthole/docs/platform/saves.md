# Saves: how they are stored and what may never change

A mistake here loses a child's progress on every board that updates, silently. Read this before touching a `Save`, a
namespace, `shell/profiles.*`, `os/nvs_stores.h` or the partition table.

## The layout

Each game's `Save` and the shell's profile `Record` are raw bytes: magic, version and size first, crc32 last
(`os/api/save.h`). One per profile, under the game's namespace (`App::store()`), key `s<profile id>`.

To add a field:

1. Put it immediately before `crc`. Never reorder, resize or reuse an existing field.
2. Bump the version. Write down the old size as a frozen `SAVE_V<n>_SIZE`.
3. Extend the loader so every older version still loads, with a sensible value for the new field.
4. Test the migration with bytes built by hand or a real old save in `host/fixtures/`, not by round-tripping the new
   struct, which would pass even if the old size were wrong.
5. Run `host/test_nvs_budget.cpp`, `host/test_saves.cpp` and the game's own test.

Kingdom and Times Cards store their struct bit-packed (`os/api/bits.h`). The struct is still append-only, and a new field
also joins the pack.

Use `os::save::seal` and `os::save::mine`. Include the header as `<save.h>` in a game
(`"os/api/save.h"` elsewhere): quoted `"save.h"` finds the game's own file.

## The two stores

- `nvs`, 20 KB, holds every namespace that shipped before the split. It is full: the budget test keeps only a few
  entries spare, so an existing save there cannot grow.
- `nvs2`, 32 KB, holds every new namespace. Append the namespace to `stores::NVS2` in the change that adds it.
- A namespace that shipped is never renamed and never moves between the stores: its saves would stay behind.
- Serial `N` checks `nvs2` on a real board.

## Never

- Never add a path that erases a whole store. `firmware/board.cpp` refuses such an erase, including the one the
  Arduino core tries at boot. A store that does not open stays shut with its bytes kept, and the shell shows a notice.
- Never write over a whole save from a newer firmware. The shell keeps it (`Shell::flushApp`) and the kid plays on
  unsaved until the next update. An empty `takeSave()` writes nothing.
- Never let a save fail quietly in a test. `make chaos` cuts the power during writes.

## Time

The wall clock jumps: set by hand, corrected over wifi, guessed after a flat battery. Daily rules use `os/api/day.h`
(`newDay`, `elapsed`), never `>` on days, or a clock that once ran ahead blocks a reward for good. Deadlines in
`millis()` use `os/api/ticks.h`, never `ms < until`, because `millis()` wraps after 49.7 days.
