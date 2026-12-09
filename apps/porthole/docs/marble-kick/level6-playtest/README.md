# Marble Kick: level 6 slower upper defender, child-perspective playtest

Independent black-box emulator pass by the `playtester` agent (did not implement the change).
I did not read game source, `levels.h`, tests or recorded solutions, and used no `dbg`, `app`,
`skip` or level jumps. I chose every tilt from rendered frames.

## Build

- Revision: `ed612e6` (branch `claude/project-thread-f9zhom`, "fix(porthole): Marble Kick level 6's upper defender paces slower")
- `sha256sum build/host/snap`: `4b28f59804084b971c7e5310bda6f3d31850e425b90d54d8d783171ad42e4b26`
- Driven over `build/host/snap --serve` (stdin protocol) through `driver-server.py` / `driver-client.py` in this folder.

## Persona and brief (exact, as dispatched)

> You are the independent child-perspective playtester for a small difficulty change in Marble Kick (a tilt labyrinth/football game on a round 480x480 touchscreen, apps/porthole). Follow apps/porthole/docs/playtesting.md (black-box rules, report contents). You did not implement this change.
>
> Repo: /home/user/porthole, branch claude/project-thread-f9zhom (HEAD ed612e6). Build: `make -C /home/user/porthole/apps/porthole build/host/snap` then run `/home/user/porthole/apps/porthole/build/host/snap --serve` and drive it over stdin (write a small Python driver). Protocol, one command per line, one reply each: `reset`, `down X Y`, `move X Y`, `up` (logical touch px 0-160, circle radius 80 around 80,80), `tick MS` (advance time), `tilt X Y Z` (motion sensor gravity in milli-g, ~1000 total; e.g. `tilt 0 707 -707` = device leaned back 45 degrees, the usual way to hold it; lean it the way you want the ball to roll by changing X and Y a bit, as a child's wrist would), `frame` (replies `PPM <bytes>` then a binary P6 of the 480x480 screen; save PNGs and LOOK at them). The raw script command `profile NAME AGE` can be sent as `do profile Sam 7` to create a kid profile after `reset` (that is the disclosed setup fixture; it lands on the launcher). Do not use `dbg`, `app`, `skip`, level jumps, source code, levels.h, test files or recorded solutions in tests/playtests to decide what to do. Decide every tilt from the frames you see.
>
> Persona: a 7-year-old who has played tilt games a little, reads short words slowly, wants to score, and has imprecise wrists: tilts too hard or too soft, overshoots, reacts late (look at the screen only every ~250-500 ms of game time), sometimes gets impatient.
>
> Goal and scope: from the launcher, open Marble Kick by tapping it, get through its calibration/instructions as shown, then play naturally from level 1 through level 7 (levels 1-4 are warm-up; the change is on level 6: its upper defender, the moving figure near the top on the left, now paces slower). Focus on levels 5, 6 and 7: how many tries/how long each took, whether the level 6 top defender is readable and passable with kid timing, whether 6 now feels like a smooth step between 5 and 7 rather than a spike, frustration or boredom, any time the ball gets knocked back repeatedly, recovery after falling in the hole, and the way back out of the game (exit to the launcher at the end). Note anything confusing on screen.

No brief revisions were made.

## Setup

- `reset`, `do profile Sam 7` (disclosed fixture), launcher. Held at `tilt 0 707 -707` before the game opened.
- How I played: a tilt held for 0.75 to 3 s while I looked at a frame every 250 ms (500 ms in one case) as a strip, then chose the next tilt.
  That is the persona's late reaction. Tilts were coarse: 250 to 700 mg sideways, with up and down shifts of 150 to 300 mg, often overshooting.
- The `play TX TY TZ MS STEP NAME` macro in the driver expands into `tilt`, then repeated `tick STEP` and `frame`. `input-trace.txt` holds the expanded commands exactly as sent.
- **Run 1** (Sam): levels 1 to 8, then exit, reopen and exit again.
- **Run 2** (Mia): `reset`, `do profile Mia 7`, my own run 1 inputs for levels 1-4 replayed to get there quickly. That replay is deterministic, from my session, and is not a recorded solution. Then I played levels 5, 6 and 7 fresh, from frames.
  Run 2 is **not first-time play**, because I had already seen level 6. Treat it as a second sample of kid-precision play, not a comprehension check.
- Trace note: lines 488-594 of `input-trace.txt` (`do_profile_Mia_7`, `tick_250`, ...) are a driver mistake: underscores were sent instead of spaces.
  The sim does not know those commands, and the `reset` on line 595 starts run 2 clean.

## What happened

### Entry and levels 1-4 (warm-up)
- Launcher: I recognized the green tray with a ball as the football game. One tap opened a start screen with the ball on a sand disc, a red play button and the level badge "1". A kid knows the play button. Tapping it starts level 1.
  The screen has no words, so a slow reader has nothing to read.
- Leaning "up" (away) rolls the ball up. I learned it within a second. Each level moves to the next one by itself about 2 s after "GOAL!" and its stars.
- On level 4 I tilted straight up into the hole on purpose. It respawned at the start after about 0.75 s. Because I was still tilting, it fell in again. Two falls in 2 s, still without frustration: the respawn is fast and the cause is obvious.

### Level 5 (one defender, wall)
| Run | Tries | Game time | Stars | Notes |
| --- | --- | --- | --- | --- |
| 1 | 1 | ~4 s | 2 | Right, up, then up-left past the defender, which slid the ball sideways rather than blocking it |
| 2 | 1 | ~4 s | 2 | Over-tilted right (700 mg), then up, then up-left; touched the defender, no knock-back |

Easy for the persona. The defender is a red ball on a visible dark track, so you can read that it moves.

### Level 6 (the changed level)
Layout: two red defenders on dark tracks (upper left, lower middle), a U-shaped wall open at the bottom in the middle, a hole top right, three stars, and the goal at the top.

| Run | Tries (hole falls) | Game time to goal | Upper-defender knock-backs | Stars | Notes |
| --- | --- | --- | --- | --- | --- |
| 1 | 2 (1 fall) | ~20 s | 4 | 2 | The lower defender kicked the ball right and it rolled into the hole (03). On the left-rim route, the upper defender pushed the ball back down about every 2.5-3 s (04). I passed it by leaning right as it came back to its left end (05) |
| 2 | 2 (1 fall) | ~13.5 s | 2 | 1 | Went for the right star; leaning up-left from there dropped it in the hole. Collected stars come back after a fall. The lower defender then kicked the ball up into the U and trapped it (06), and leaning toward myself got it out. Knocked back twice at the top left, then a firm right-up lean scored |

- **Readability:** the upper defender's short track is visible. Its pace is slow enough to see the back-and-forth in 250-500 ms glances. The pass is when it moves right and away from the top-left corner, or when it has just come back to its left end. A 7-year-old can see "wait till it goes, then go" without words.
- **Passability with kid timing:** yes. In both runs I got past it with coarse 1-1.5 s tilts and no precise timing.
  The ball does get knocked back repeatedly: 4 times in about 11 s in run 1. Pushing up into the corner beside the defender just loops.
  This persona would mutter "it keeps pushing me" but was not near quitting. Every loop ended within about 3 s, and the ball was never lost.
- **Hole recovery:** quick (about 0.75 s to respawn at the start) and clear. The only cost is going back to the start and the stars collected so far.

### Level 7 (keeper)
| Run | Tries | Game time | Stars | Notes |
| --- | --- | --- | --- | --- |
| 1 | 1 | ~2.5 s | 1 | Right around the wall, then up-left; the keeper was away |
| 2 | 1 | ~4 s | 1 | Straight up into the wall, then left around it, then up-right; the keeper was beside the ball but did not block it |

### Exit
- In play, a **tap** on the home button does nothing visible: no hint at 100, 300 or 900 ms (08, first panel).
- A **hold** of about 1 s fills a dotted ring around the button and returns to the launcher (08). Checked twice, once per run.
- Reopening resumes at the reached level, 8, behind the same play button. The level badge is not a button: tapping it does nothing, and there is no way to replay level 6.

## Findings (prioritized)

No Blocker or Major.

1. **Minor: difficulty order 5 < 7 < 6 (pacing/challenge).** In both samples, level 6 took 3-8x as long as its neighbours (13.5-20 s against 2.5-4 s), with 1 fall and 2-4 knock-backs each run. Levels 5 and 7 took one try each.
   After the change, 6 is a bump, not a frustrating spike, for this persona: nothing went over about 20 s and nothing felt hopeless. It is still clearly the hardest of the three, and 7 felt like a breather after it.
   Repro: run 1 or run 2 in `input-trace.txt`. Screenshots: `02-level6-start.png`, `04-level6-run1-knockback-loop.png`.
2. **Minor: knock-back loop in the top-left corner on level 6 (challenge/feedback).** Leaning up along the left rim puts the ball beside the upper defender's left end. The defender pushes it down and the up-tilt brings it straight back: a 2.5-3 s cycle (4 times in run 1).
   Nothing on screen suggests waiting or going around. The kid finds it by trial.
   Repro: run 1, level 6, after the left-side climb (`play 80 450 -870 ...` / `play 200 450 -870 3000 250`). Screenshot: `04-level6-run1-knockback-loop.png`.
3. **Minor: the lower defender can kick the ball into the U-trap or toward the hole (recovery/fairness).** In run 1 it sent the ball into the hole. In run 2 it popped the ball up into the U, where an up-tilt keeps it stuck, and the kid has to tilt toward themselves to escape.
   This is understandable, but it is a second way to lose time that the player did not choose.
   Repro: run 1, first level 6 `play 40 500 -866 2000 250`; run 2 `play -300 480 -820 2000 250`. Screenshots: `03-level6-run1-kicked-into-hole.png`, `06-level6-run2-trapped-in-cup.png`.
4. **Minor (pre-existing, outside the change): a tap on the in-game home button gives no feedback.** Only a hold of about 1 s leaves, and the ring appears only while holding.
   A 7-year-old who taps may think home is broken. Other games show "Hold to go home" on a tap.
   Repro: in play, `down 80 146`, `tick 150`, `up`, frames at +100/300/900 ms. Screenshot: `08-home-tap-vs-hold-exit.png`.
5. **Nit: no replay of a finished level.** The level badge looks like a coin but is not a button. A kid who wants 3 stars on level 6 cannot go back. That is a design choice, noted only for the persona's "wants to score".

## Qualitative assessment

- **Comprehension:** good. With no words to read, the play button, the ball, the goal net, the stars and "GOAL!" carry everything.
  The defenders' dark tracks show that they move and how far. Falling in the hole is clear: the ball shrinks into it and comes back at the start.
  The one thing never shown is the in-game home button's hold requirement (finding 4).
- **Fun and skill:** levels 5 and 7 feel like quick wins. Level 6 gives the most "I did it!" because the persona has to notice the top defender's rhythm. The obstacles respond visibly and stars add a small goal.
- **Boredom and pacing:** no waits besides the roughly 2 s between levels. The only repetition is the knock-back loop on 6, up to about 11 s of the same push-back. That is the closest the persona came to impatience, but not to stopping.
  The persona would happily continue to level 8. The first natural stopping point is any "GOAL!", since progress is kept.
- **Challenge:** after the change, level 6 is passable with late, coarse tilts in 13-20 s. It is a bump above 5 and 7 rather than a wall.
- **Recovery:** hole falls and knock-backs cost seconds, never progress. The cup trap is escapable with an obvious tilt toward yourself. Exit works by hold, and reopening resumes at the reached level.

## Gesture and interruption matrix

| Case | Result |
| --- | --- |
| Tap tile on launcher | Opens the start screen |
| Tap play button | Starts the level |
| Tap level badge | Nothing (not a button) |
| Tap home in play | Nothing visible (finding 4) |
| Hold home ~1.2 s in play | Ring fills, back to launcher |
| Leave and reopen (same process) | Resumes at level 8 |
| Process restart / power cycle | **Not tested** |
| Touch during play other than home | **Not tested** |
| Tilt during the GOAL transition | Tested: held tilts carry into the next level harmlessly |

## Limitations

- This was emulator roleplay by an AI agent with synthetic gravity vectors, not a real child or a physical device. Real wrist noise, sensor jitter and hand fatigue were not modeled beyond coarse held tilts.
- Two samples of level 6, and the second was not first-time play. Timings are approximate game time from the tick counts.
- I did not compare against the build before the change, so "slower than before" is not something I measured. I only judged that the current pace is readable and passable.
- `make playtest` was not run in this pass (out of the dispatched scope).

## Files

- `01`-`08` PNGs: native frames or strips of frames (each strip panel is a 480 frame scaled down), quantized to keep them small.
- `input-trace.txt`: every command sent, in order.
- `driver-server.py`, `driver-client.py`: the driver.
