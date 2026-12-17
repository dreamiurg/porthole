# Tangle retune playtest (wider holes, slower trails)

- **Build**: commit `653d466`, host sim `build/host/snap` (`make -s snap`), headless emulator.
- **Persona**: "Quillon", an invented adult with steady hands. Plays solo against three bots, sometimes holding the board flat in two hands (gravity 0,0,-1000) and sometimes upright like a wheel (0,1000,0).
- **Brief**: judge whether a player can steer through a hole in a trail on purpose with modest tilts now that holes are about 32 px (were about 12) and trails move at 50 px/s (was 62); say whether the pace is too slow and whether anything looks wrong. Play at least 5 rounds. No source was read. Play used only visible inputs (tilt, tap) and the screenshots.
- **Method**: scripted sim runs with a frame every 250 ms. I chose each next tilt from the frames seen so far, which is a reaction time of about 0.25-0.5 s. The sim is deterministic, so I could replay a run from its start. I counted only a first try as an attempt and mark the one replay-assisted retry as one.
- **This is emulator roleplay**, not a physical board or a real player. The tilt values are exact and do not shake.

## What I learned about the controls (from play)

- **Flat grip**: tilt points the trail. The head turns toward the direction you tilt, and level means go straight. This was easy to read and aim.
- **Wheel grip**: tilting left or right turns the head left or right, and the turn rate grows with the tilt. About 60 mg did nothing (a dead zone). About 150 mg gives a gentle arc and about 300 mg a medium one. At 500 mg or more you circle tightly into your own trail.
- **Round flow**: a round lasts about 6-10 s, then 2.25 s of results and a 1.25 s count. A match is first to 10 points, about 4 rounds when bots win, and ends on "X WINS" with an AGAIN button. From about 9 s into a round, a red ring shrinks the arena.

## Hole attempts

| # | Grip | Target | Result |
| --- | --- | --- | --- |
| 1 | flat | lime bot's trail | **through**, first try (`hole-flat-success.png`) |
| 2 | flat | amber bot's trail, then turned along the wall | **through**, first try. Pink then crashed into my trail. |
| 3 | flat | my own trail: drew a line, then looped back across its hole | **through**, first try (`hole-own-trail-loop.png`) |
| 4 | wheel | pink bot's trail | miss. I planned with a tilt inside the dead zone and never reached the hole. Hit the wall. |
| 5 | wheel | lime bot's trail, hard left turn | miss by about 5 px. I turned about 0.25 s late and clipped the end of the trail. Out. |
| 5r | wheel | same, replayed turning 0.25 s earlier | **through** (`hole-wheel-success.png`). Needs a replay, which a real player cannot do. |

First tries: **3 of 3 flat, 0 of 2 wheel** (4 of 6 if the replay counts).

In both through cases the head ring overlapped the end of the trail and I was not out. Collision is forgiving at the edge, and that feels fair.

Other rounds: I was out three times by bots cutting across my path (rounds 2 and 3 of a flat match, and one wheel round). I came last in every round I played. The final score of one match was me 0, PINK 11, LIME 6, AMBER 7.

## Judgement

- **Can you thread a hole on purpose?** Yes, in the flat grip. With the point-to-steer control, a 32 px hole is a fair target, and I made every flat attempt first time. In the wheel grip it can be done, but it is tight. A full turn takes room, about a 25 px radius, so you have to start turning 0.5-1 s before the hole. My one late reaction missed by a few pixels. That is a real skill test, not a broken one.
- **Pace**: 50 px/s does not feel slow. Crossing the arena takes about 8 s, a round lasts 6-10 s, and there is always something to watch, because three bots are cutting across. The slower speed is what makes aiming at a hole possible. I would not lower it further, and I would not raise it back.
- **Difficulty for a solo adult**: the bots out-survived me in every round. Some of that is my laggy scripted play, but a newcomer will likely come last for several matches. Check this on the real board.

## Findings (none Blocker or Major)

1. **Minor, overlap**: the score row ("• 0" for each player) and the "TAP TO HOP" / "OUT  TAP TO SKIP" text sit inside the arena. Trails and the head pass under them, and the score digits draw over the head ring (`hud-over-head.png`). The player always starts in the bottom-right heading WSW, straight at the score row.
   Repro: wheel grip, `tilt -100` for 1.5 s, then 0 for 0.5 s, then `tilt 260`. About 3.75 s into play, the head is under the cyan "0".
2. **Minor, spawn**: every round the player starts at the same spot near the bottom-right wall, heading toward the wall and the score row. With no input you are out in about 4 s. Seen in all rounds, at the first frame of play.
3. **Nit, overlap**: late in a round, bot trails draw over the home button at the top (seen around 9-10 s in a flat round). The button still works (`e1_tangle_play` passes).
4. **Nit, dead zone**: in the wheel grip, a 60 mg tilt does nothing. This is fine, and it keeps the board stable, but it is the first thing a careful player tries.

## Supplementary QA

`python3 tools/playtest.py e1_tangle_play e2_tangle_together`: both PASS, UI 0 FAIL / 0 WARN. The full `make playtest` suite was not run.

## Evidence

Screenshots in `docs/tangle/playtest-retune/`: `hole-flat-success.png`, `hole-own-trail-loop.png`, `hole-wheel-success.png`, `hud-over-head.png`.

## Verdict

Ready from the retune's point of view. Holes can be threaded on purpose, and the pace is calm but not boring. The overlap of the score row and the spawn is worth a follow-up. Confirm on a physical board, where the hand shakes and there is real latency.
