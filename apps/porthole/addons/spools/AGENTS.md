# Spools: agent brief

A grown-up's tool, not a game: scan a shelf of Bambu Lab filament spools by touching each spool's tag to the reader
under the board, then take the list to a computer. The screen only says what the last tag did; the list itself goes
out over the home network (while the app is open) or the USB serial line (any time). Formats: `export.md`.

An add-on (`../README.md`): `addon()` is true, so the launcher lists it in its Workshop, after the games, and only on a board where a PN532 NFC reader answered at boot (`pn532::probe()` in
`firmware/main.cpp`); every other board never lists it, and nothing else changes there. No profile gate, no switch.

## Hardware

A PN532 module (the common red or blue V3 boards; set its switches to I2C) on the board's I2C header: SDA GPIO15,
SCL GPIO7, 3V3, GND, address 0x24, the bus the touch panel, the IMU, the RTC and the expander already share.
`firmware/pn532.cpp` sends at most one short transfer a call and collects an answer on a later call, so no frame
waits on the reader; it polls only while the app is open and turns the field off when it closes.

## Files

| File | Holds |
| --- | --- |
| `os/bambu.h` / `.cpp` | SHA-256, HMAC, HKDF; the sixteen key A's of a Bambu tag from its UID and the salt; the tag's blocks decoded (`Info`). |
| `os/spool_scanner.h` / `.cpp` (the app sees `os/api/spools.h`) | The log (`Log`, 128 spools), its chunks in nvs2, the JSON and CSV writers, the reader and server interfaces, and `Scanner` (`Station` to the app): one tag read a step a frame. |
| `firmware/pn532.h` / `.cpp` | The reader over I2C (`spool::Reader`) and the boot probe. |
| `firmware/net.cpp` | `net::SpoolServer`: the LAN export, one more radio job like Radar's feed. |
| `game.h` / `game.cpp` | The `App`: one page, the shell's one way home at 12 o'clock (`ui::sign565`, a tap), the station opened on enter and closed on leave. |
| `render.cpp` | The page. Its own look: graphite field, a paper-white IBM Plex Mono, the spool drawn as a ring in its own colours. |
| `fonts/`, `generated/fonts.h` | IBM Plex Mono SemiBold (SIL OFL) at 24 and 32 px, from `tools/fontconv.py --game spools`. |
| `art/launcher.png`, `launcher_icon.h` | The launcher picture (`tools/launcher_icons.py`). |
| `host/test_spools.cpp`, `host/spool_tags.h` | Key derivation against published vectors, decoding, the station's flow, the log's cap and damaged chunks, both exports. Synthetic tags only, made with a test salt. |

## Tags

Bambu Lab spools carry a MIFARE Classic 1K tag. Each sector's key A is derived with HKDF-SHA256 from the tag's
4-byte UID and a 16-byte salt (info `"RFID-A\0"`). The salt is not in this repository, in any fixture or in any log line:
the public build ships without it, and a grown-up sets it once over serial (`spoolkey`, below), into nvs2 namespace
`spoolkey`. Without it a Bambu-looking tag (MIFARE Classic, 4-byte UID) is logged by its UID with state `key_missing`
and the screen says "Logged, no key"; once the key is set, scanning it again replaces that entry. Anything else (an
NTAG sticker, a card whose keys refuse) says "Not a Bambu tag" and logs nothing. A tag lifted mid-read says "Hold still"
and is read again from the start.

Blocks read: 1 (variant and material ids), 2 (material), 4 (detailed type), 5 (colour RGBA, weight, diameter), 6 (bed
and nozzle temperatures), 9 (tray UID), 12 (production date), 16 (a second colour). The same spool has two tags with
the same tray UID; a rescan of either updates the one entry (new `seq` and time), it never adds a second. A tag logged
without the key is merged into its spool's entry once that tag is read whole, and a decoded spool scanned again
without the key keeps its data (only `seq` and the time change).

## The log

`spool::Log` in nvs2 namespace `spools` (the app's `store()`), as eight chunks `c0`..`c7` of 16 spools (`spool::Chunk`,
1808 bytes, os/save.h's envelope, 59 NVS entries each), so a scan rewrites one chunk. `Spool` is persisted (112 bytes):
append only, before `reserved` runs out, with a new chunk version. At 128 spools a new spool takes the place of the one
scanned longest ago, and the screen says "Saved, oldest out" and "128 spools (full)". A chunk that does not read is
skipped and the rest packed; the next save then writes every chunk, as it does after a write that failed. RESET (it erases every app's namespace) clears the log; the salt, in its own
namespace, stays. Telemetry: only the shell's usual events (`game_opened`, `screen`, `game_closed`); never a tag, a
UID or the log.

## Serial

`spoolkey <32 hex digits>` sets the salt (never printed back). `spools json` and `spools csv` print the log,
`spools clear` empties it (the salt stays). They work with or without a reader.

## Sim

`spool reader | noreader` (reboots with or without one; no reader is the default, as on most boards), `spool tag N`
(the canned shelf in `host/spool_tags.h`: 0-4 Bambu spools, two of them the same spool's two tags, 5 a blank card,
6 an NTAG sticker), `spool lift`, `spool key` / `nokey` (the test salt), `spool json` / `csv` / `clear`, `spool lan
serving | joining | nowifi | off`. The web emulator has no reader, so it never lists the app. Playtest:
`tests/playtests/e7_spools.txt`.
