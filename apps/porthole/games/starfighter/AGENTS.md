# Starfighter: agent brief

A short, silent space arcade run for the round 480x480 Porthole. The launcher
name is **Star Fighter**, which wraps inside its tile; the title art says
**STARFIGHTER**. Namespace `starfighter`; design and visual storyboard live in
`docs/superpowers/specs/2026-10-17-starfighter-hybrid-game-design.md` and
`starfighter-storyboard.svg` at the repository root.

## Player contract

- The grip page is the how-to card (`os/howto.h`, pose WHEEL, lines "Lean to fly." / "Tap to fire."): a ring fills
  while the puck is held upright and still (a flat or implausible reading never feeds it, so it cannot fill), and the
  ring's grip is the run's neutral. While the game teaches (`AppEnter::teach` due, nullptr, or demo mode) an entry
  skips Title and Brief: the card shows its two lines and "Turn to start", and a turn starts the run. A mission played
  to its end, won or lost (`telemetry::roundFinished`), calls `teach->done()`. Once learned: Title, Start, the card's
  ring alone (a full ring goes on), the short mission brief, FLY, a fresh three-life run. Flat tabletop yaw cannot be
  measured by the current accelerometer-only firmware.
- Rotate the upright puck clockwise to bank right, counterclockwise to bank
  left. Calibration subtracts the comfortable neutral screen-plane gravity
  angle. A 3-degree dead zone rejects wobble, 20 degrees gives full steering,
  larger banks are capped, and a 100-ms filter smooths changes. Pitch is not a
  second required control. Flat or invalid readings during flight give zero
  steering rather than an unstable gravity angle.
- One short tap anywhere on usable glass fires one paired red volley. It fires
  on release; a held finger does not autofire. Events survive render frames
  shorter than the fixed simulation step. Even a short tap on the exit sign
  fires during flight; only a deliberate 600-ms hold on that sign exits.
- One way home: the shell's orange sign at 12 o'clock (`ui::sign565`) on every
  page. A tap on Title, the card, Brief and both results; a hold during the other
  flight stages. The press must begin inside it and remain inside; drifting off
  resets the hold, and dragging in from elsewhere cannot leave. FreshGate protects every page or stage change
  from carried touches and rapid double taps.
- Four enemy waves lead through a brief entrance to a trench, then a generous
  final targeting opportunity. A missed final shot offers another pass. The
  torpedo and explosion lead to Victory; zero lives leads to SHOT DOWN, with the
  score, or with no hits at all the card's two lines ("LEAN TO FLY" / "TAP TO FIRE") in its
  place: a first try never ends on "SCORE 0" (playtest feedback).
  Play Again/Try Again returns to the card and starts a complete fresh run; it is unlit and takes no press for
  `END_READY_MS`, so a kid still tapping to fire sees the result (playtest finding).
- The first run teaches and cannot be lost before it is understood. A run started while the card teaches (the same
  rule as the card's; `Run::teach`) costs no lives in wave one: a hit flashes the ship as ever and says "LEAN!"
  (`sheltered`), and from wave two the rules are the usual ones. Its first hit on a fighter pays double, on the hit
  itself, so one tap that connects ends the run above 0 (a heavy takes two hits). A kid who never fires stays in wave
  one. Every other run is unchanged. Telemetry sends `teach` = 1.
- No saves, collectibles, daily progression, personal data, network or sound.
  Leaving and returning starts again at Title. Wall-clock changes do not
  change a run. Large frame gaps are capped at 100 ms; backward monotonic-clock
  jumps advance nothing. The shell's daylight setting and tint are respected.

## Module map

- `tune.h`: allocation and difficulty bounds, fixed 20-ms simulation step.
- `rules.h` / `rules.cpp`: bounded, deterministic `Run`, seeded `restart`,
  normalized-bank / tap `step`, stage progression and collisions. Native panel
  coordinates, positive y downward. No input or drawing dependencies.
- `controls.h`: validated upright calibration and direct gravity-angle banking.
  `tilt::Steady` supplies the recent average; elapsed coverage and a stable
  anchor also reject an isolated sample or moving grip. Generic `tilt::from`
  flattens gravity for two-axis tilt games; this game explicitly measures
  rotation in the screen plane for a steering-wheel gesture.
- `game.h` / `game.cpp`: App contract, four menu/flight pages (the card on Calibrate), fresh touches,
  hold exit, queued taps, elapsed-time safety, no persistence.
- `render.h` / `render.cpp`: full-frame RGB565 pixel-art rendering and shared
  logical-pixel hit boxes. `assets.h` and `tools/` own the original sprite art.
- `host/test_starfighter.cpp`: control, calibration and app-flow proof.
- `host/test_starfighter_rules.cpp`: pure-rule collisions and natural run proof.

Every text and hit-box corner must stay inside the round glass. Main is
`{43,106,74,24}` in logical 160x160 pixels, the home sign the shell's; every
target is at least 72 physical pixels in each dimension. Flight objects use
native 480x480 pixels. The card is drawn on the panel after the scene's 3x
expansion, its text in the game's own instrument alphabet (capitals, with a `.`
glyph added) at 3 (lines) and 4 (the hold line) panel px a dot.

## The teaching round's numbers

`teachingBalance` in `host/test_starfighter_rules.cpp`: scripted first-timers, thirty seeds each, five minutes at most.
Still does nothing, Random leans and taps at random, Chaser leans away from fire and toward a ship and taps twice a
second. Counts are runs of 30.

| First-timer | Teaching: three lives through wave one | Score above 0 | Wave three | Mean length | Ordinary: three lives | Wave three | Mean length |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Still | 30 | 0 | 0 | never ends | 0 | 0 | 16 s |
| Random | 30 | 30 | 6 | 165 s | 0 | 1 | 59 s |
| Chaser | 30 | 30 | 30 | 134 s | 30 | 30 | 134 s |

## Simulator and test hooks

Screens: `sf_title`, `sf_calibrate`, `sf_brief`, `sf_squadron`, `sf_waveclear`,
`sf_entry`, `sf_trench`, `sf_target`, `sf_torpedo`, `sf_explosion`,
`sf_victory`, `sf_defeat`.

`dbg title|calibrate|brief` opens a teaching/menu page.
`dbg start|squadron|waveclear|entry|trench|target|torpedo|explosion|victory|defeat`
starts a deterministic fresh fixture at that stage, using the current upright
grip when valid. These are reachability fixtures, not evidence of natural
progression. `dbg hit` applies one life loss only outside invulnerability.
`dbg lastwave` sets up the last wave-clear transition; `dbg trench-end` opens
the final 100 ms of the trench, exercising the normal stage transitions.
`debug` reports stage, lives, score, wave, volley count, player x, bank in
thousandths, invulnerability ms, target passes, run clock, `teach`, calibrated gravity,
the card's phase (`card=` 0 hold, 1 lines) and ring (`ring=` percent), target x
and alignment.

## Hardware validation still required

The host can prove the sensor geometry and bounded response. A child holding
the printed case must still validate the 20-degree banking range, steering
feel, difficulty, and the real device's frame rate before those are treated as
final tuning.
