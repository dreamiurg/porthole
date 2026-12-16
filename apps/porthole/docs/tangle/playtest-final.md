# Tangle: final independent playtest (teen and grown-up personas)

## Setup

- **Build played:** frozen `snap` at `/tmp/claude-0/t/pt6/snap`, sha256
  `59f7b4f8b278a3d7b34738354fa87e2627dbdf147bcecef6c0be07f1c4b155a6`, run as `snap --serve --fresh`
  from an empty work directory. Not rebuilt.
- **Earlier build, partly played:** `pt5/snap` (sha256 `a825f5d20064...`), three rounds of Maya's first
  match. The coordinator then switched the run to pt6, which has three fixes: a tap while out plays the
  rest of the round fast, steadier bots, and "TIED ON TOP" only for a real tie at 10 or more. All of
  Maya's and Owen's matches below were replayed from a fresh start on pt6. The pt5 observations are used
  only where pt6 showed the same thing.
- **Scope:** emulator roleplay by an AI playtester. It is not a real-player study and not a test on a
  physical device. Tilt was fed as `tilt gx gy gz` in milli-g, screen frame.
- **Input method:** a small driver turned hand poses into serve commands. Each step was 70-150 ms of game
  time, with ±2° noise and lag (each step moves about 60% of the way to the new pose). Taps were down,
  70 ms, up, in logical coordinates (0-160). I chose each move after looking at the last frame, usually
  every 300-700 ms of game time. That reaction time is slower than a real eye on a live screen, so part
  of the early crashing is my harness, not the game. I only blame the controls where I saw a repeatable
  pattern. Input trace:
  [playtest-final/input-trace-pt6.txt](playtest-final/input-trace-pt6.txt) (raw serve commands, about
  5000 lines). `png NAME` lines mark the screenshots.
- **Source exposure:** source-free. I read `apps/porthole/docs/playtesting.md`, the `playtest` skill, and
  in `host/sim.cpp` only the serve and script command parsers (the command list and `profile`). I saw
  the file names in `docs/tangle/` but did not open them. I read nothing under `games/tangle`, no tangle
  tests and no tangle playtest scenarios. I called the `ui` geometry dump three times (title, countdown,
  play, results) during supplementary QA, never to choose a move. I did not use `dbg`, skips or state
  queries.
  At the end of the session, while I was writing this report, the app brief
  (`apps/porthole/AGENTS.md`) was loaded into my context automatically. Its one line on Tangle says
  steering is rate control, with a neutral taken each round and a wheel or hand grip. Every play
  observation above came before I saw it. It confirms what M1 describes and changes no finding.
- **Automated suite:** `make playtest` was **not** run. It rebuilds `snap`, and the coordinator's brief
  said to play the frozen binary and rebuild nothing. That gate is still open for the coordinator.

### Personas and brief (as dispatched)

1. **Maya, 15** (invented). Plays phone games, rough and impatient. Holds the board upright like a
   steering wheel, sometimes wrenches it during the countdown, and taps things to see what they do.
   Asked for at least two full matches (first to 10).
2. **Owen, 45** (invented). Casual and careful. Plays with the board flat in his hands and tips it toward
   where he wants to go. Asked for one full match flat, then one with a wheel grip.

Look at and judge: is it clear from the screens what to do and which trail is yours? How does steering
feel in both grips? What can you do once you are out? Are the round-end and match-end screens clear?
Is the hop discoverable and useful? Is everything inside the glass, with a way home from every screen,
and are wrong taps harmless? Is it fun, is it fair against the three bots, and would each persona play
again?

### Paths played (pt6)

| Who | Grip | Result | Rounds |
| --- | --- | --- | --- |
| Maya | wheel | LIME WINS. You 6, Pink 7, Lime 10, Amber 7 | 5 |
| Maya | wheel | PINK WINS. You 9, Pink 10, Lime 8, Amber 8 (Maya won the last round) | 7 |
| Maya | wheel | 3rd match left mid-round with hold-to-leave, then re-entered (back to the title) | - |
| Owen | flat | PINK WINS. You 2, Pink 11, Lime 5, Amber 6 | about 6 |
| Owen | wheel | PINK WINS. You 4, Pink 10, Lime 9, Amber 7 | 6 |

Also checked: launcher hold-to-name, drag-off cancel, taps on the title, double-tap on PLAY and AGAIN,
stray taps on the results screen, a short tap on home during play, a held home press, re-entry after
leaving, and a touch on the bezel edge during play.

## Verdict: needs another pass

The wheel grip (Maya, and Owen's second match) is understandable, quick to start and pleasant. The
round and match screens are clear, and the "tap while out" fix works well. **Flat play does not do what
a flat-holding player expects**: tipping the board toward or away from you does nothing, and tipping
left or right turns the trail relative to where it is heading. Owen was out at the rim in 1.5-3 s in
three of his first four flat rounds and finished the match with 2 points. Nothing on screen explains
this. That is a Major comprehension and control finding for one of the two grips the brief asks about.
Either flat steering changes or the game shows how to steer. A fresh flat-grip pass is needed after
that.

## First-play story

### Maya (wheel)

- **Launcher.** A held finger shows "Tangle" on the neon crossing-trails tile. Sliding off before release
  cancels. ([01-title](playtest-final/01-title.png)) The title reads "TANGLE / TILT TO STEER / TAP TO
  HOP ONCE / PLAY". The goal is implied: survive, don't crash. "Once" is understood only after playing.
  A tap on the title text does nothing. A double tap on PLAY starts once.
- **Countdown.** A big 3-2-1 and four coloured dots, mine a white ring with an arrow. "HOLD IT LIKE YOU
  PLAY / THEN KEEP STILL", and a dotted ring fills while you keep still
  ([02](playtest-final/02-countdown-keep-still.png)). Maya wrenched to 30° and held it into the start.
  The trail kept turning right, and going back upright drove straight. So a tilted hold is not taken
  as the new neutral in the wheel grip, which the wording suggests it might be. Rough handling during
  the countdown did not break anything.
- **Which trail is mine.** Cyan, with a ring on its head. The score row lists cyan first, and the
  results screen says "YOU" next to the cyan dot. This was always clear.
- **First round.** "TAP TO HOP" sits under my start ([03](playtest-final/03-first-round-tap-to-hop.png)).
  Steering responds at once: about 30° of wheel gives a U-turn in about 0.6 s. My early crashes
  (three rounds in a row, out within 3-5 s) were all oversteer into my own loop. An impatient player
  wrenches, and a wrench is a hairpin. Smaller angles (10-20°) gave controllable sweeps, and by round 4
  I could thread the middle and outlast two bots. Out first in the first round:
  "OUT    TAP TO SKIP" ([04](playtest-final/04-out-tap-to-skip.png)). One tap plays the rest of the
  round fast but visibly (fix verified). The wait after going out was always 1-2 s, never dull.
- **Round end.** "LIME TAKES IT / 1 FOR YOU / FIRST TO 10" over the frozen field
  ([05](playtest-final/05-round-banner-1-for-you.png)). It is readable and the scores are in the row
  below. "FIRST TO 10" answers what the numbers are for. Late in long rounds, "WALL IN 5…4" counts down
  ([06](playtest-final/06-wall-in-5.png)). It is clear that something is coming, though not what.
- **Hop.** Discovered from the hint, and it works: rings around the head, a gap in the trail, and you
  cross a line ([19](playtest-final/19-hop-rings.png)). It clears a line crossed head-on. Crossing at a
  shallow angle, or landing inside a tight pocket, usually still ended in a crash. Useful as a
  last-moment escape. Over seven hops I saved myself about three times.
- **Match 1** went to Lime 10, me 6, in about 1.5 minutes. **Match 2:** "ROUND TO YOU / 3 FOR YOU"
  felt great ([07](playtest-final/07-round-to-you.png)). Then, in the last round, I won again ("ROUND TO
  YOU") and the next screen said "PINK WINS" 10-9
  ([08a](playtest-final/08a-final-round-to-you.png), [08b](playtest-final/08b-then-pink-wins-10-9.png)).
  That is a confusing sting (finding m1).
- **Voluntary stop.** After match 2, a close 9-10 loss, Maya would press AGAIN once or twice. Matches
  are short and the scores were close, so she feels she can win. She would stop after a third match
  without a win. There is nothing to unlock and no streak to chase, and the board shows the same start
  layout within a match. Match 3 was played only to test the leave path.
- **Leaving.** A short tap on home during play shows "HOLD TO LEAVE" and does not hop. A held press
  fills a ring and returns to the launcher in about 1.5 s ([10](playtest-final/10-hold-to-leave.png)).
  Re-entering starts from the title, and the abandoned match is gone. That is fine for 2-minute
  matches.

### Owen (flat, then wheel)

- **Flat, rounds 1-4.** Owen held flat through "keep still" and started at the 10 o'clock spot, heading
  roughly toward the home button and the top rim. He tipped toward the lower right to come into the
  middle, and the trail went straight on into the rim. He was out in about 1.5 s
  ([11](playtest-final/11-owen-flat-out-at-rim.png)). In the next rounds, tipping toward himself bent
  the trail the wrong way or not at all, and he hit the rim twice more. As Owen, I would have put it
  down here, after about four rounds and 10 seconds of actual play.
- **Supplementary check (no longer first-play), done to understand what Owen felt.** Holding a 20° tip
  toward the bottom edge for 1.6 s left the heading unchanged
  ([12](playtest-final/12-flat-tip-toward-you-holds-heading.png)). Holding a 20° tip to the right turned
  the trail clockwise ([13](playtest-final/13-flat-tip-right-turns-clockwise.png)). Holding 20° to the
  left kept circling counter-clockwise ([14](playtest-final/14-flat-tip-left-circles-left.png)). So flat
  steering is the same relative "left/right turns the trail" control as the wheel, read from side tilt
  only. Once he knew, Owen could steer flat, but the match was gone: 2 points to Pink's 11
  ([16a](playtest-final/16a-amber-takes-it.png), [16b](playtest-final/16b-then-pink-wins.png)).
- **Wheel match.** Much better. He held upright and made small steering inputs. He scored 2nd places,
  hopped over a bot trail once to survive, and lost 4-10. He would play the wheel grip again on a
  sofa. He would not play flat again without being told how it steers.

## Findings

### Major

**M1. Flat grip: tipping toward or away from you does nothing, and side tilt turns the trail relative
to its heading. Nothing on screen says so.**
- **Screen:** Tangle play (flat grip).
- **Concern:** comprehension / control.
- **Repro:** Reset, create profile Owen 18, open Tangle, hold `tilt 0 0 1000` through the countdown.
  1. Once moving, hold `tilt 0 342 940` (bottom edge down 20°) for 1.6 s. The heading does not change.
  2. Hold `tilt 342 0 940`. The trail turns clockwise whatever its heading.
  3. While heading down the screen, tip right to go right. The trail turns toward the screen's left.
- **Impact:** Owen was out within 1.5-3 s in 3 of his first 4 flat rounds (at the rim, near the home
  button) and would stop playing. "TILT TO STEER" and "HOLD IT LIKE YOU PLAY" suggest the flat hold is
  supported, but its mapping is the wheel's.
- **Screenshot:** `docs/tangle/playtest-final/11-owen-flat-out-at-rim.png`, `12-…`, `13-…`, `14-…`.
- **Fix options for the owner:** either steer flat toward the tipped direction, or keep relative
  steering and show it before the first round (a tiny "tip left = turn left" picture on the title or
  countdown, for both grips).

### Minor

**m1. The round banner celebrates one player, then the match goes to another, with no hint that
someone reached 10.**
- **Screen:** round banner, then match results.
- **Concern:** comprehension / feedback.
- **Repro:** Maya's 2nd match, last round. "ROUND TO YOU / 3 FOR YOU" with Pink at 10 and me at 9 is
  followed by "PINK WINS". Owen's flat match does the same with "AMBER TAKES IT" followed by "PINK WINS".
- **Screenshot:** `playtest-final/08a-final-round-to-you.png`, `08b-then-pink-wins-10-9.png`,
  `16a-amber-takes-it.png`, `16b-then-pink-wins.png`.
- **Suggested fix:** on the deciding round, the banner names the match winner ("PINK REACHES 10").

**m2. Any touch anywhere hops, including a thumb brushing the bezel edge. The hop is easy to waste, and
whether it is still available is hard to read.**
- **Screen:** play.
- **Concern:** feedback / input.
- **Repro:** During a round, `down 3 80`, 70 ms, `up` (the left bezel). Hop rings appear and the hop is
  spent. With a wheel grip, thumbs rest near the rim. Afterwards the only cue is a dimmer ring on the
  head.
- **Screenshot:** `playtest-final/15-edge-brush-triggers-hop.png`.

**m3. Wheel steering is twitchy for a rough player: about 30° of wheel gives a U-turn in about 0.6 s,
and wrenches become hairpins into your own trail.**
- **Screen:** play (wheel).
- **Concern:** challenge / control.
- **Repro:** Maya, rounds 1-3 of match 1 (trace `m05`-`m33`), out within 3-5 s each time by oversteer.
  Careful 10-20° inputs were fine.
- **Caveat:** my sampling lag makes this worse than a live player would see. Recheck it on the device.
- **Screenshot:** `playtest-final/04-out-tap-to-skip.png`.

**m4. The home button sits inside the arena. Trails, including your own head, run under it and are
hidden, and one start position heads straight at it.**
- **Screen:** play.
- **Concern:** overlap.
- **Repro:** Owen's starts at the 10 o'clock spot, heading ENE. In several rounds the trails pass beneath
  the button.
- **Screenshot:** `playtest-final/17-trail-under-home-button.png`, `15-edge-brush-triggers-hop.png`
  (the cyan trail runs under the button).

**m5. HUD text and the score row sit on the play field, and trails draw over them.**
- **Screen:** play.
- **Concern:** overlap.
- **Detail:** "TAP TO HOP", "OUT TAP TO SKIP" and "WALL IN 5" sit mid-field over trails and heads, and
  bot trails cross the score digits (for example Amber over "0" and "4"). The text is dim and passes
  under the action. It never hid my own head for long, but it is visual clutter exactly where the late
  game is played.
- **Screenshot:** `playtest-final/06-wall-in-5.png`, `04-out-tap-to-skip.png`.

### Nit

- **n1.** Crash bursts at the rim are drawn past the arena ring and clipped by the glass. Screenshot:
  `playtest-final/18-burst-past-arena-edge.png` (left edge).
- **n2.** "OUT    TAP TO SKIP" has a wide gap and reads as two fragments. It is dim grey (#8090A0) on
  near-black. The contrast is fine, but it looks disabled. Screenshot: `04-out-tap-to-skip.png`.
- **n3.** In a head-on crash where you and a bot die together, only one burst shows, so you can't see
  that you died. Both scored +1, which is correct. The round ended at once, so "OUT" never shows. Trace
  around `n24`.
- **n4.** "HOLD IT LIKE YOU PLAY" in the wheel grip: holding a 30° tilt through "keep still" did not
  become the neutral; upright stays straight. Either the wording or the calibration is misleading.
  Unclear, because Maya moved at "2". Screenshot: `02-countdown-keep-still.png`.

## What worked

- The title, countdown and "which one is me" are clear without reading much. Cyan ring, "YOU" on the
  results screen.
- Matches are short (about 1.5-2.5 minutes, 5-7 rounds), and close scores make AGAIN tempting.
- **Fix verified:** a tap while out plays the round on fast and visibly, with no jump to the end. The
  wait after going out is 1-2 s.
- Round banners are legible and centred, inside the glass, and leave the trails visible above and
  below. "1 FOR YOU / FIRST TO 10" explains the scoring.
- The hop is discoverable and gives a real "saved it" moment. The one-per-round limit keeps it tactical.
- Way home: a short tap shows "HOLD TO LEAVE" (no hop, no exit), and a hold fills a ring and exits.
  Re-entry is clean. Stray taps on the title and results screens, a double tap on PLAY or AGAIN, and
  dragging off a launcher tile were all harmless.
- Fairness: bots crash into each other, the rim and your trail; they use gaps and hops too. Over four
  matches the winners were Lime, Pink, Pink and Pink, with my scores 6, 9, 2 and 4. Winnable with
  practice in the wheel grip. Pink won three of four, which could be chance; worth a look.
- **Fix 2 (bots steadier):** bots drove long smooth lines on pt6. I have no measured baseline to
  compare, so this is plausible, not verified.

## Gesture and interruption matrix

| Case | Result |
| --- | --- |
| Launcher hold to see the name, drag off | Name shown, cancelled, OK |
| Tap on title text | Nothing, OK |
| Double tap PLAY / AGAIN | One start, OK |
| Wrench during countdown | Game starts normally. Neutral stays upright (n4) |
| Tap during play | Hop (by design) |
| Bezel-edge brush during play | Hop spent (m2) |
| Tap home during play | "HOLD TO LEAVE", no hop, play continues, OK |
| Hold home 1.5 s | Exits to launcher, OK |
| Re-enter after leaving | Title. The abandoned match is discarded |
| Tap while out | Fast-forward, OK (fix) |
| Stray taps on results screen | Harmless, OK |
| Long press in the field during play | **Gap**: not separated from the hop |
| Tie at 10+ ("TIED ON TOP", fix 3) | **Gap**: no tie happened in 4 matches |
| Process restart or power cut mid-match | **Gap**: not tested |
| Physical device, real hands | **Gap**: emulator only |

## Suggested brief improvements

- For a twitch game, say which input sampling is acceptable. Deciding every 300-700 ms of game time is
  slower than a live eye, and that inflates crash counts. A future pass could use a smaller step
  budget, or the browser emulator with real-time input.
- Ask the flat-grip persona to describe their expectation before the first round, then test it with a
  fixed held tip. This found M1 quickly.
- Include a tie probe or fixture when a fix concerns ties, since natural play may never produce one.

## Retest (pt7)

- **Build:** `/tmp/claude-0/t/pt7/snap`, sha256
  `4e10fe1ec23ae27993569f8e87b68687d1f3059aeb7ed6206cfc14f5051e2d2f`, `--serve --fresh`, in a fresh
  work directory.
- **Cause of M1:** the coordinator traced M1 to my brief, not the game. In this sim's screen frame,
  `gz` near +1000 is the board lying face **down**. That mirrors the toward/away axis, which is what I
  felt as "tipping toward you does nothing". This pass holds the board face up in the hands:
  `gz = -1000*cos(tip)`, with `gx`/`gy` = `1000*sin(tip)` in the direction tipped. pt7 also adds the
  winner's score ("AMBER HAS 11") to the deciding round's card (m1).
- **Persona:** Owen, 45, face up in his hands. One full match, first-play style, with the same driver
  as before.
- **Trace:** [playtest-final/input-trace-pt7.txt](playtest-final/input-trace-pt7.txt).

**What Owen expected before round 1:** "Tip it toward where I want the line to go: lower the right edge
to go right, the far edge to go up."

**What happened.** It does that.
- From the start at 5 o'clock, heading west along the rim, tipping the far edge down swung the trail
  north within about 0.5-0.8 s. A held tip leaves the trail on that heading.
  ([pt7-01](playtest-final/pt7-01-tip-away-turns-up.png))
- Left, down and right tips sent it left, down and right in the next rounds
  ([pt7-02](playtest-final/pt7-02-tip-left-down-go-there.png)).
- Owen never had to think about which way the trail was facing.

**The match.** Owen still lost, 2 points to Amber's 11, over six rounds.
- Most of his crashes were his own choices: steering into a pink line, and twice boxing himself in
  inside his own S-curve.
- The swing to a new heading takes about half a second. With my coarse sampling (one look every
  400-500 ms) that made tight spaces hard. On a live screen this should be easier. It is not a
  direction problem.
- Owen understands the control now and would try one more match.

**The deciding round's card** read "AMBER TAKES IT / AMBER HAS 11" over the scores, and then
"AMBER WINS" ([pt7-03](playtest-final/pt7-03-deciding-card-amber-has-11.png),
[pt7-04](playtest-final/pt7-04-amber-wins.png)). The total on the card makes the match end make sense.
In this match the round winner and the match winner were the same, so the case behind m1 (one
player takes the round, another reaches 10) did not come up. "PINK HAS 10" / "YOU HAVE 10" for that
case was not seen in play: still a gap.

**Retest verdict: pass for M1.**
- Face-up flat steering goes where you tip, as a flat-holding grown-up expects. M1 was a brief error
  and is withdrawn.
- m1 is improved, but its exact case is unverified.
- m2-m5 and the nits are unchanged and not retested.
- With M1 withdrawn, no Blocker or Major remains in what I played.
- Still open:
  - `make playtest` was not run (no rebuild allowed).
  - Ties were not seen.
  - Nothing was tested on a physical board.

**Brief fix to keep:** state face-up flat as `tilt 0 0 -1000` (tipped: `gx`/`gy` = `1000*sin(tip)`,
`gz = -1000*cos(tip)`) in future Tangle and other tilt-game briefs.

## Resolutions

- **M1 (flat grip):** not a game fault. The first brief described a flat hold with the screen facing the floor
  (gravity +1 g on z); face up, the trail goes where the board is tipped. Withdrawn after the pt7 retest above.
- **m1 (who reached 10):** fixed. The card of the round that ends the match now says who got there ("PINK HAS 10",
  "YOU HAVE 11"), then the Win page names them.
- **m2 (any tap hops):** kept. One tap anywhere is the hop by design; a tap on the home sign never hops, and "HOP USED"
  shows on a tap after it is spent.
- **m3 (wheel twitchy for a rough hand):** on the board checklist (`steering.md`); the emulated driver reacted every
  300-700 ms, much slower than a live eye.
- **m4, m5 (home sign and hints under the trails):** kept: both were moved under the trails after the third round of
  playtests so nothing on the arena is ever hidden.
- **Nits:** left as they are.
