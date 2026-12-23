# Kaleidoscope: a tilt toy of mirrored glass

A beautiful kaleidoscope for the round panel, not pixel art. Built 2026-12-23; how the build differs is at the end.
Moving reference: `index.html` beside this file (open in a browser; pointer = tilt, click = new glass, S = shake).
Stills of the five glass sets: `reference.png`. The reference is the look to match; its constants are the tuning.

## The toy

One screen, the whole round panel a kaleidoscope. Nothing to win or lose, nothing saved, no sound, no text while
it runs. Coloured glass pieces float in a hidden chamber; mirrors fold one wedge of it into a symmetric rosette.

- **Tilt** is a current in the chamber: the glass drifts the way the board leans, each piece at its own pace and
  with its own slow spin, and a piece that leaves one side comes back on the other, so the picture never empties
  or piles up. The whole rosette also turns very slowly by itself.
- **Left alone** for 4 s (flat on a table) the current wanders by itself, so the picture is never still.
- **Drag** (added after the first release, from playtest feedback: a finger is the first thing people try) moves the glass
  with the finger, at its pace. In the wedge under the finger the picture follows it; the other
  wedges mirror that. While a finger is on the glass it alone moves it; on lifting, the lean takes over again (with both at
  once the picture slid out from under the finger). Lifting in motion is a flick that eases out over about a second.
- **Circle** a finger round the middle and the whole rosette turns with it, with the same easing.
- **Shake** scatters the glass.
- **Tap** anywhere pours the next glass set, cross-faded over about 0.4 s. Five sets, each with its own colours,
  background, shape mix and mirror count: Jewels (6 mirrors), Sunrise (8), Lagoon (5), Sweets (6, the one light
  set: stained glass on cream), Aurora (12, thin shards).
- **Hold** a finger on the glass and everything stops while it is held: a picture to look at or show someone.
  A press that has moved more than about 3 mm is a drag: only then does the glass follow, lifting it never pours new
  glass, and a finger that stops keeps the picture as it is.
- **Home:** the shell's orange home sign at 12 o'clock, full on entry and for 4 s after any touch, then fading to a
  quarter strength so it stays findable without sitting on the picture. It is always tappable.
- **How-to card** on the teaching open (tray pose): "DRAG OR TILT IT" / "TAP FOR NEW GLASS".

## Look

Luminous glass on a dark ground: each piece has a white hot spot fading into its colour and a translucent edge,
and overlapping pieces add their light (the Sweets set multiplies on cream instead). Shapes: discs, long shards,
petals, rings. A soft dark vignette melts the rosette into the bezel. Smooth, anti-aliased or at least dithered
edges at native 480x480; no outlines, no pixel grid, no text. Nothing in it borrows from another game.

## What must hold on the board

- At least 20 frames a second with the busiest set (Aurora, 24 sectors, 52 pieces); 30 is the aim. One way: render
  one wedge once per frame into a small buffer, then fill the screen through a precomputed fold table. If native
  resolution cannot hold 20 fps, drop pieces or render the wedge at half resolution with smoothing before giving
  up any smoothness of motion; say what was traded.
- Motion from the accelerometer is filtered so a hand tremor does not jitter the glass.
- No flashing: no full-screen brightness jumps (the cross-fade is the only fast change).

## How we will know it works

- Playtest, source-free: a 6-year-old persona finds tilt, tap and home without being told, and plays more than a
  minute; a grown-up persona is asked only "is it beautiful, and what looks cheap?" and every "cheap" is fixed.
- Side by side with `reference.png`, each set is recognisably the same set.
- After release, aggregates only: time per open from `game_closed`, compared with Sand Jar's.
- Not provable off the board: frame rate and how the tilt feels in the hand.

## How the build differs

- Overlapping glass deepens as well as adding its light: pure adding burnt out to white. Sweets is mostly a mix with a
  little multiply: multiplied pastels went grey, mixed ones looked like stickers.
- The rim dims toward each set's own dark hue, so pale glass never turns brown or grey there.
- The wandering of a board left alone is a third as fast, so a picture stays long enough to be looked at.
- More pieces (62 to 88 a set) in a slightly wider chamber (172 px), so no picture has an empty middle or rim. A piece
  grows in and shrinks out at the chamber's edge instead of popping.
- A lean that is held settles to 40 % of its current over a few seconds, so a tilted board flows instead of racing.
- A finger held 2 s or longer only looks; a shorter press pours, since small kids tap that slowly. The faint home sign
  rests at a third, and at two thirds on the light set, where a quarter was lost.
- A tip starts the glass only once the how-to card has been up 2 s.
- The dearest set to draw is Lagoon, not Aurora: five mirrors have no half-turn to copy (`games/kaleidoscope/AGENTS.md`).
- The way a finger goes is split, so nothing moves twice: far out most of its way round the middle turns the rosette and
  the glass takes the rest, near the middle the glass takes nearly all of it. A straight drag through the middle turns nothing.
