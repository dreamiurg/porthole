# Every game on every profile: black-box playtest

The change: Tangle and Rimshot used to show only on Teen and Adult profiles. Now they show on every profile's launcher,
young kids' included. Nothing inside either game changed. A grown-up can still switch any game off in Settings > Games.

This was emulator roleplay by an independent playtester agent, not a study with real children and not a physical
device test.

## Setup

- Build: the working tree on branch `claude/project-thread-m9pp0s` at `07be22f` (feature commit `74c68a7`). The headless
  sim `build/host/snap` has sha256 prefix `45a3b342ddd7b048`. It stayed the same for the whole session.
- Input: raw `snap --script` files with ordinary `tap`, `tilt` (milli-g) and `wait`. There was no `dbg`, no `app` shortcut and
  no hidden-state query when choosing moves. `screen` and `ui` were used only after the fact, to check hit boxes.
  The scripts are in [`blackbox/inputs/`](blackbox/inputs/).
- Fixtures: `reset`, `profile Ivy 6`; then `reset`, `profile Max 9`.
- The playtester had not seen the source of either game. It got no solutions or winning moves.

## Personas and brief

- **Ivy, 6** (invented). Reads a few short words ("PLAY" maybe, not "TILT LEFT AND RIGHT"). Has never seen either game.
  Curious and impatient. Imprecise fingers. Holds and tilts the board loosely, wobbles, and taps at random.
- **Max, 9** (invented). Reads short instructions. Tries to work out the controls on purpose.

The brief, as dispatched: from the launcher, find both new games (page 3), open each, and try to play by tilting as a
kid would (wrong grips, wobbly tilts, random taps). Then get back to the launcher. Judge: can she find and open them;
does she understand what to do in each within a minute; is anything scary, punishing or a dead end for a
6-year-old; can she always get home; is there boredom or frustration; does anything suggest a game is unsuitable for
young kids?

## What happened

**Finding them.** Page 1 has one big yellow arrow, and Ivy taps it. A second arrow tap less than about 0.5 s after the first
is ignored, so Ivy taps again and gets page 3. There, the two new tiles are a ring of bright bricks and two crossing
neon trails. Both are inviting. Off-centre taps on each tile opened the right game. ([launcher page 3](blackbox/ivy_l3.png))

**Rimshot, Ivy.** The title says RIMSHOT / BREAK THE RING / TILT LEFT AND RIGHT, with a PLAY box and a home button
([title](blackbox/ivy_r_b.png)). She can't read the small lines, but PLAY is clear. A short "HOLD STILL" step comes next
([hold](blackbox/ivy_r_p1.png)). Wobbling through it does not block the game. With the board held flat and no input,
the ball bounces and the score climbs (0 to 80 in about 20 s). So something good happens right away. A wobbly left and right tilt
moves the paddle the same way, so it reads as "tip toward the ball". She loses three balls in about 25-60 s. The
end card is gentle: score, "NEW BEST!", WAVE 1, AGAIN and home ([over](blackbox/ivy_r_over.png)). Nothing is scary.
Tapping the score in the middle pauses the game, and the pause card has a home button ([pause](blackbox/ivy_r_pause.png)).
Home goes back to launcher page 3. Opening the game again shows the title.
Wobble sequence: [rimshot_ivy_wobble.png](blackbox/rimshot_ivy_wobble.png).
*Where she would stop:* after 2-3 games, about 3 minutes in. She has the idea, and "NEW BEST!" keeps her going a little.

**Tangle, Ivy.** The title says TILT TO STEER / TAP TO HOP ONCE / PLAY, with a home icon at the top ([title](blackbox/ivy_t_title.png)).
The countdown adds "HOLD IT LIKE YOU PLAY THEN KEEP STILL", which is too much reading for her. Held flat, her cyan trail
starts in the bottom HUD cluster, right among the score dots and "TAP TO HOP", and drives into the wall within about 5 s.
A wobbly grip does the same. Over a full match (about 2 minutes, around 9 rounds) she scored 0 in every round. Bots
reached 6-11 of "FIRST TO 10". Round banners name colours ("PINK TAKES IT") and never say "you". When she is out,
"OUT / TAP TO SKIP" shows in dim grey that is easy to miss. Only the final table ([win](blackbox/ivy_t_win.png)) tells
her she was cyan ("YOU 0", last place). Nothing is gory or scary: there is a small spark, a red ring at the end of a
round, and AGAIN. The home icon at the top worked on the title (4 offset taps) and stays drawn during play.
Rounds: [tangle_ivy_rounds.png](blackbox/tangle_ivy_rounds.png).
*Where she would stop:* after the first or second round, about 10-20 s in. She dies almost at once and doesn't know which line was hers.

**Tangle, Max.** A steady tilt to one side curls the trail into a loop, and it hits itself in about 3 s. So tilt turns the
trail; it does not point it. Max worked this out by watching. Then, by looking at each frame and correcting
([start](blackbox/max_c0.png), [mid](blackbox/max_c3.png)), he steered from the edge to the middle and tried a hop over
pink ([hop](blackbox/tangle_max_hop.png)). He was out after about 6 s. That is playable and has a real skill to learn for
a 9-year-old, but the first rounds are short.

**Rimshot, Max.** It opened and played the same way. A restart mid-game returns to the profile picker, as normal.

## Findings

1. **Major (persona fit, comprehension and challenge): Tangle is not playable for a 6-year-old without coaching.** Tilt
   turns the trail instead of pointing it. The player's own trail is not marked as "you" until the end of the match. Rounds end
   in 3-5 s, and a whole match ends at 0 points. Not scary, not punishing, no lost progress: just discouraging. Per
   the product decision, the game stays on and a grown-up can switch it off in Settings > Games. Options for the owners:
   a "YOU" marker or label on the cyan head before each round, slower or softer bots on young profiles, and a start position
   away from the HUD. Repro: `blackbox/inputs/ivy_t4.txt`; evidence `blackbox/ivy_t_win.png`, `blackbox/tangle_ivy_rounds.png`.
2. **Minor (overlap): Tangle's player starts inside the HUD.** The cyan head and the start of its trail sit among the score dots
   and "TAP TO HOP", so a child cannot pick out her own line. Repro: `blackbox/inputs/max_t1.txt` (first 11 lines),
   then flat for 300 ms; `blackbox/max_c0.png`.
3. **Minor (feedback and contrast): Tangle's "OUT / TAP TO SKIP" and "TAP TO HOP" are dim.** They are drawn in `4A5A64` on `03040A`, about
   2.9:1, so a young player may not notice she is out. The automated audit does not flag it. Repro:
   `blackbox/inputs/ivy_t3.txt`; frame 3 of `blackbox/tangle_ivy_rounds.png`.
4. **Minor (comprehension): Tangle's round banners name colours only.** "PINK TAKES IT" never tells the player which colour she
   is until the final table. Repro: as in finding 1.
5. **Nit (dead-screen perception): Rimshot shows no pause or home button during play.** Tapping the score in the middle pauses
   the game, and that gives a home button. A child poking the middle will find it, but it is not shown. Repro:
   `blackbox/inputs/ivy_r4.txt`; `blackbox/ivy_r_pause.png`.
6. **Nit (reading burden): Both games put their instructions in text.** That includes Rimshot's "TILT LEFT AND RIGHT", "HOLD STILL AS YOU
   WILL PLAY", "WHEEL" and "TAP OR WAIT", and Tangle's three-line instructions. This is fine for Max, but Ivy can't read them. Rimshot gets by
   because it plays itself well enough. Tangle does not.
7. **Nit (shell, not this change): a second page-arrow tap within about 0.5 s is ignored.** It is safe, with no misfire. Repro:
   `blackbox/inputs/ivy2.txt` with `wait 400` between the arrow taps.

No Blocker. Every screen reached had a working way home: both titles, Rimshot pause and game over, and Tangle during
play and at match end.

## Automated suite

`make -C apps/porthole playtest` at `07be22f`: 131 of 131 scenarios pass, with 0 UI FAIL and 0 WARN. That includes
`e0_rimshot`, `e1_rimshot_monkey`, `e1_tangle_play`, `e2_tangle_together` and `e3_tangle_lab`. An earlier run that
overlapped the fixture commit showed `b3_admin_games` line 68 failing (`expect home_pages=1`, got 2). It passed on the
committed tree.

## Gaps

- A physical board and real children were not tested.
- Rimshot with the board held upright, facing the child: the paddle moved the opposite way from the flat grip in the sim.
  It is unclear whether that is the intended "WHEEL" mode or a sim sign convention. Check it on a device.
- Tangle "together" over the radio, sound, and Settings > Games switch-off were not played by hand. `b3_admin_games`
  covers the switch automatically.
- Leaving and coming back mid-game always lands on the game's title, as expected for an arcade game. A process restart
  lands on the profile picker.

## Verdict

**Needs a product decision, not another code pass.** Rimshot is fine for a 6-year-old: she gets something happening right away,
the ending is gentle, and home is always one or two taps away. Tangle is safe and has clear exits, but a 6-year-old
would quit within a round or two. It suits about 9 and up. If Tangle stays on young profiles, findings 1-4 are the
work that would make it fair.
