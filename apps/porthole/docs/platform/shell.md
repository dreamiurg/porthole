# The shell: decisions worth knowing before changing it

The shell (`shell/`) is everything around the games: profiles, launcher, limits, grown-ups' menu, first run, demo mode.
This page records what was decided and why. The code and `host/test_shell.cpp` hold the details.

## Contents

- [Profiles and codes](#profiles-and-codes)
- [Screen time](#screen-time)
- [Launcher and brightness](#launcher-and-brightness)
- [Grown-ups' menu](#grown-ups-menu)
- [First run](#first-run)
- [Demo mode](#demo-mode)
- [Math quiz between rounds](#math-quiz-between-rounds)
- [Teaching a game](#teaching-a-game)
- [Touch](#touch)

## Profiles and codes

- Up to four profiles, each with its own save in every game. Creating or deleting one erases `s<id>` in every store.
- Deleting always takes a code: the profile's own, else the grown-up's. With neither set nobody can delete, and the
  hold shows a card saying to ask a grown-up. Two long presses by a small kid once deleted a profile. A press on a
  name shorter than 3 s opens it, because young kids hold their own name for 1 to 3 s to play.
- With a grown-up code set, New asks for it too, so a fresh profile cannot dodge the limits.
- Wrong codes get a few free tries, then growing waits that stop at a minute: enough to stop guessing, short enough for
  a grown-up who forgot. The wait survives unplugging.
- Renaming a profile changes its telemetry player id, which is derived from the name.
- Names are UTF-8 (English and Ukrainian). `os/api/utf8.h` cuts them only between letters.
- A page of a player edits one field on the record as it is then, reads it back, and never touches saves or stars.

## Screen time

- It holds kids, teens only if a grown-up chooses so, never a grown-up. Usage counts even when limits are off, so
  turning them on starts from the truth.
- Activity is a touch or a deliberate move of the board, so hands-off tilt play counts and a board
  lying still does not. A car ride counts too, on purpose: more time counted, never less.
- Limits are kept as a day and an amount, not a deadline. A guessed clock lifts every cap; a clock set back or forward
  moves the stamps with it. A kid must never lose time to a clock change.
- On a board's first day the play window waits, so a board set up in the evening can be played at once.
- "Allow 30 min" lives in RAM; it never survives a reboot. Contract: `docs/design/family-screen-time.md`.

## Launcher and brightness

- Every game is on every profile's launcher. Nothing is gated or hidden by age. A grown-up can switch a game off for
  the whole device; its saves stay, and the last game on cannot go off.
- No favorites, no per-kid lists. They were built once and removed.
- Six games surround the player's portrait. The center opens the log, where the sun controls brightness.
  Demo mode keeps the original tile grid and press captions. Round illustrations use permanent game IDs.
- The picker follows the local clock. Pictures and scarf colors are packed into flash at build time. The two
  panel buffers keep their last frame. Changing screens, pages and toasts invalidates both.
- The avatar byte holds a species plus twelve times the scarf color. Earlier IDs keep their slots. The puffin and
  turtle take the owl and frog slots. The local play log in `nvs2` stores active seconds and seven dated buckets.
  Upgrades carry forward the one saved day. Resetting limits leaves history intact. Deleting a player clears it.
- `Light` values are saved: append before `LIGHT_COUNT`.
- **Every dimming path must still end fully dark.** Wireless updates run only in the dark, so a board that never goes
  dark never updates itself.
- Laid face down and still for 2 s the board sleeps; only a touch, or a computer on its USB, wakes it. It is on by
  default.

## Grown-ups' menu

- Adult typography (Atkinson Hyperlegible at native resolution) and 18 px targets instead of the kids' 24x22; its
  keyboards may use 12 px keys. `tools/playtest.py` lists these screens in `GROWN_UPS` and `KEYBOARDS`: add a new one.
- Each write to flash is read back. One that did not land says "Could not save" and changes nothing.
- When a game's save fails, only the grown-ups' page says so. A kid sees nothing.
- The typed home address goes to the geocoder once and is never kept. Coordinates and town, region and country are.
- Sound is one device-wide switch. Usage stats is one switch, on by default; a grown-up's Off is kept for good.

## First run

A new board asks the grown-up first who plays, then Wi-Fi, limits and a code; design:
`docs/specs/2026-12-09-first-run-setup/design.md` at the repo root. A board that had profiles before the wizard existed
never sees it. Setup does not mention usage stats.

## Demo mode

For a table of strangers: one guest, everything but `"sys"` in RAM (`DemoStore`), so no kid's profile or save can be
touched. The guest starts over after a reboot or an idle spell. The order of games is fixed. A game that gets
`AppEnter::demo` skips its setup: fewest taps to play.

## Math quiz between rounds

Off by default. After a round the shell opens the quiz app for one card, never over the round's result. It cannot be
skipped; leaving for the launcher only defers it to the next game. The game underneath is not updated and its clock
stops. A round that must not be interrupted reports `pause = false` (Rally together).

## Teaching a game

`AppEnter::teach` says when to teach: every open in demo mode, and for a profile until it finishes a first round, then
again after 14 days away. No switch, no age. The game calls `done()` after the first finished round. The how-to card
(`os/api/howto.h`) is the one way a game teaches itself, on the page that already waits for a steady grip. A button
the card does not mention is taught by a `Callout` the first time it can be used.

## Touch

- A tap is a press lifted near where it began, however long it was held: kids press for up to 3 s, and buttons that
  ignored that looked broken to them. `ui::clicked` for keypads, `ui::pressing` for a held way out.
- `ui::FreshGate` ignores touches for 450 ms after every screen change. `shownAlone` is for a page that came up by
  itself: a press where the last page had a button counts only after the finger has rested.
- A finger already down when a screen appears never answers it.
