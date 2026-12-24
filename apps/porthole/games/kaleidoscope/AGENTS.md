# Kaleidoscope: agent brief

A tilt and touch toy of mirrored glass: the whole round panel is one rosette of light. Nothing to win or lose, nothing saved, no
sound, no words once it runs. Namespace (store) `kaleido`, game id 19. On every profile's launcher, like every game.
Design and the browser reference it was ported from: `docs/specs/2026-12-23-kaleidoscope/` at the repo root.

Look: glowing glass at native 480x480: every piece a hot spot fading into its colour, smooth edges, overlaps that glow
and deepen but never burn out to white. Drawn from maths each frame, no pictures and no pixel grid: the stated exception to the
app brief's flat colours (blended at runtime; `docs/pixel-art.md`). The bar is beauty: before a change is done, look at
all five sets at full size beside `docs/specs/2026-12-23-kaleidoscope/reference.png`.

## Player contract

- The how-to card (`kaleido_card`, `os/howto.h`, tray pose) over the dimmed glass while a profile is being taught:
  "Drag or tilt it" / "Tap for new glass". A tap or a drag starts it at once and pours nothing, a tip only after 2 s (a board in a kid's
  hands never lies still, and the words must be read first), and by itself it goes after 6 s. Played from then on, so
  that is `teach->done()`.
- `kaleido_glass`, the only other screen. Tilt is a current: the glass drifts the way the board leans, each piece at its
  own pace and spin, out on one side and in on the other, so the picture never empties or piles up. A lean that is held
  settles to 40 % over a few seconds, so a board on a knee flows gently; eased off, it slows, never runs back. The rosette turns slowly by itself.
- A finger that moves takes the glass along: what is under it stays under it, in whichever wedge, across
  the mirrors too. The part of its way that goes round the middle turns the whole rosette, more the further out (`TUBE`).
  Let go in motion, both ease out over about a second; a new touch stops that at once. While it is down the finger alone
  moves the glass, and the lean carries on when it lifts: with both at once the picture slid out from under the finger.
- Flat for 4 s, the current wanders by itself, slowly: a picture stays long enough to be looked at. A shake scatters the glass.
- A tap pours the next of five sets over a 0.4 s cross-fade: Jewels (6 mirrors), Sunrise (8), Lagoon (5), Sweets (6, the
  light one), Aurora (12). A still finger stops everything while it is there; one held 2 s or more was a look,
  not a tap, and pours nothing (small kids tap for up to 2 s). A press is a tap or a drag, never both: one that
  went further than `DRAG` (8 logical px, 3 mm, `InputTracker`'s tap line) from where it began moves the glass from there on
  and pours nothing, wherever it ends.
- Home is the shell's orange sign: full on entry and for 4 s after a touch, then faded to a third (Sweets: two thirds, or it is
  lost on the cream). It works just as well faint (`host/test_kaleidoscope.cpp` `home`).
- No flashing: the cross-fade is the only fast change, and a tap during one waits for its end. The next visit finds the glass as it was left (until a reboot).

## Code

- `glass.*` is the kaleidoscope, with no input or clock in it: `SET` (each set's colours, shapes, mirrors and piece
  count; at most `MAX_PIECES`), `Chamber` (the pieces and their current; `drag` turns a finger's way into theirs by folding both its ends as `fold` does), `Paint` (a set's colours as tables), `Wedge` and
  `drawWedge` (one wedge between two mirrors, drawn upright into an RGB565 texture), `Fan` and `fold` (each panel row
  read out of the wedge, four texels to a pixel, dithered), `crossFade`.
- `game.*` is the app: tilt, touch, the card, the home sign, and `render()`. `finger()` is the drag: the glass catches up with it over `FINGER_TAU`, and what is
  left to go when it lifts is the flick `coast()` spends.
- `debugPrint`: `[kaleido set= pieces= current= frozen= idle= sign= drag= fast=]`; `fast=1` when the wedge is in internal RAM.
  `dbg <set name>` pours that set.

## Speed

The aim is 30 frames a second, 20 at least. The wedge is drawn once and folded 10 to 24 times, both split over the two
cores (`os/both.h`), and the wedge is borrowed into internal RAM (`AppEnter::svc`, `mem_take`), since the fold
reads it out of order.
An even number of mirrors looks the same turned half round, so half the rows are folded and copied to the other half.
Lagoon's five have no such half: it is the dearest set, not Aurora.

- `build/host/test_kaleidoscope --bench` prints each set's milliseconds a frame on this computer. The board is not this
  computer: compare before and after, never read it as a frame rate.
- On the board, the serial frame metrics (app brief, serial commands) with each set open. Not measured yet.
- `fold`'s inner loop runs 115,000 to 181,000 times a frame, about 60 instructions each on the board's compiler. Count
  them again after touching it (`xtensa-esp32s3-elf-objdump -d` on `glass.cpp.o`). If it is too slow, cut pieces first,
  never the smooth motion.

## Checks

`host/test_kaleidoscope.cpp` (the chamber, the fold at every turn, symmetry, every touch above), playtests
`f1_kaleidoscope` and `f2_kaleidoscope_monkey`, the chaos sweeps. Playtest record: `docs/kaleidoscope/playtest.md`.
