# Add-ons

Add-ons are platform builds for makers, not games. Each one needs extra hardware wired to the board and does
something a grown-up who built that hardware wants, using the same runtime, shell and build as the games.

- An add-on lives in `addons/<name>/`, with its own `AGENTS.md` (and the `CLAUDE.md` symlink), like a game.
- Its `App` returns `addon()` true. It is listed only on a board where its hardware answered at boot
  (`boardApps` in `games/apps.h`), on the launcher's Workshop pages after the games. A board without that hardware
  never sees it.
- It is open to every profile: no profile gate, no settings switch.
- It is not a game: it does not count toward the game count, has no Kid news entry (`news.toml`), is never in demo
  mode, and is not shown on porthole.games, whose players have no such hardware.
- Printed parts for the hardware (lids, mounts) are not in this repository.

| Add-on | Hardware | Does |
| --- | --- | --- |
| [Spools](spools/AGENTS.md) | PN532 NFC reader on the I2C header | Logs Bambu Lab filament spools from their tags and exports the list as JSON or CSV. |
