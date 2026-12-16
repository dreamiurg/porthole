# Tangle: agent brief

A grown-up's game: up to four light trails on a round arena, each steered by tilting the board. A trail that runs
into any line or the wall is out. A round pays a point for each trail you outlast (the last one left gets 3), and the
first to 10 alone takes the match, so a player who never wins a round still sees the score move.
Solo against three bots. Namespace (store) `tangle`, game id 15. Only on the launcher of a Teen or Adult profile
(`App::minAge()` 13); demo mode shows it to the guest.

Look: Phosphor, neon vector lines on black (`render.*`). It is the flat vector exception in `docs/pixel-art.md`: no
pixel grid, no sprites, no bitmap font. Each line is a core and two flat glow bands written only where brighter
(no runtime blending); text is a stroke font on a 4x6 grid drawn with the same pens.

## Player contract

- Title: four bots play a round behind the name; PLAY starts a match. The home sign is a tap there.
- Count (1.5 s, `COUNT_MS`): "hold it like you play, then keep still", a ring, and an arrow on your head for the way
  you will go (players start on the diagonals, clear of the score row and the home sign). Straight ahead for the round
  is the hold of the count's last half second, still held at GO, if it is within 18 degrees of level on the steering
  axis (`controls::Stick`, `nearLevel`): a crooked hold is taken as it is; a board tilted further at GO is steering, so
  level is straight ahead. A board never held still starts at 3 s from where it is. A grip changed mid-round and held
  there (a wheel laid flat) becomes the new straight ahead.
- Play: tilt steers (rate control: the tilt sets how fast the trail turns), a tap anywhere but the home sign is the
  round's one hop (500 ms over any line, no trail). Your head's ring is white while the hop is yours and grey once it is
  used; a tap then says "HOP USED". "TAP TO HOP" shows for the first 6 s of a match's first round.
  The wall starts closing at 15 s ("WALL IN N") and stops at 70 px at 35 s, so no round stalls. Once you are out the
  bots finish three times faster, and a tap plays the rest at twelve times ("OUT   TAP TO SKIP"). The home sign needs a hold here (a hand on the case may brush it; a tap says
  "HOLD TO LEAVE"), and it lies under the trails, so nothing on the arena is hidden by it.
- The hints and the score row lie under the heads, in a dim grey every trail's core outshines, so a line is never
  hidden by words.
- Over (2.6 s: the crash alone for 0.6 s, then a card with "+N FOR YOU" and "FIRST TO 10", "TIED ON TOP" once a tie at 10 or more plays on, or "PINK HAS 10" on the round that ends the match), then the
  next round; Win: every player's points, tap to play again.
- Grips: held upright or in the wheel puck (os/steer.h's WHEEL), turning the board about the glass steers like a car,
  right of the nose; held in the hands or lying flatter, the trail turns toward the way the board is tipped, on the
  screen (`controls::pointTo`), as a marble would roll. Why each number:
  `docs/tangle/steering.md`.
- Nothing saved (the device's `nvs` partition is nearly full and `nvs2` is not yet board-checked), no sound, no stars.
  Telemetry: one `round_finished` per match (won/lost, seconds, your points, `rounds` played).

## Code

- `tune.h`: every number, steering included.
- `rules.*`: the simulation, a fixed 20 ms step, deterministic from a seed: a 4 px cell grid for collisions (`own`,
  `at`), a grace for your own newest line, random holes in every trail, the closing wall, and the bots (every 80 ms
  each looks seven ways for the longest clear run). Ink and effect rings feed the renderer.
- `controls.h`: the steer from gravity (grip, axis or way on the screen, dead zone, curve) and `Stick` (filter plus the round's neutral).
- `render.*`: a 480x480 layer holds the backdrop and every trail drawn so far; `canvas::Frames` repaints only the heads
  and effects that moved, and a `look` hash the rest. `host/test_tangle.cpp` checks every incremental frame equals a
  full repaint.
- `game.*`: the pages. `debugCmd`: `title`, `play`, `out`, `win`, `lose`, `won`, `wall`. `debug` prints `[tangle ...]` and
  the neutral and grip.

## Tests

`host/test_tangle.cpp`: the rules; the steering from IMU traces (a still hand on noisy sensors from the chaos rooms,
spikes, slow drift, a flick); a tilt bot that plays through the same input path with a human's reaction lag, on both
grips; and the renderer. `host/test_chaos_imu.cpp` holds Tangle to zero twitches of a still hand and plays it seeded.
Playtests: `tests/playtests/e*_tangle_*.txt`.
