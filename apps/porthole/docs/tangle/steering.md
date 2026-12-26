# Tangle: steering by tilt

Tangle is played with no touch but the hop: the whole game is how the trail answers the board's tilt. This is what
it does, why each number is what it is, and what is still to be checked on a real board. Every number is in
`games/tangle/tune.h`; the filter, grips and axes are `os/api/steer.h`, shared with every game steered by tilt.

## Rate control, one for each grip

The tilt from the round's neutral sets how fast the trail turns; level means straight on. A heading has no end stop
(a trail can circle forever), so a map from tilt angle to heading angle would ask for a full turn of the wrists; a
rate never does. What the rate is measured against differs by grip:

- Wheel: like a car, left and right of the trail's own nose. Turning a wheel is that, and nobody expects otherwise.
- Hand: toward the way the board is tipped, on the screen, as a marble would roll. The first build steered the hand
  like the wheel (the right edge down turned right of the nose), and two playtests, an adult in each pass, found it
  backwards whenever the trail came toward them: right edge down sent a trail coming down the screen to the screen's
  left. Now the size of the tip sets how fast the trail turns toward that way, and it eases off within 25 degrees
  of it (`POINT_EASE_DEG`), so a held tip turns the trail round to that way and runs it on along it.

Evidence (`host/test_tangle.cpp`, tilt bot): a bot that plays through the same input path as a person, reacting 140 ms
late with a 120 ms wrist, wins 30% of rounds on the wheel and 17% in the hand (a fair share against three bots is 25%;
the hand bot tips the board toward where its chosen path leads 40 px ahead). It makes no hard reversals. The controls cost little of what perfect input would give.

## Grips and axes

The neutral is taken at the end of each round's count (`COUNT_MS` 1.5 s): os/api/steer.h's `Neutral` over the count's
last half second (300 ms held still), and the board must still be there at GO. It counts only within 18 degrees of level
on the steering axis (`NEUTRAL_MAX_DEG`); a hold further over is a steer, and level is taken instead. So a change of grip or posture between rounds is never a turn, a crooked
hold (up to 15 degrees in the chaos harness) is absorbed, a board wobbled in the count is never straight ahead (a
playtest finding: the first build took the first still moment, and a snake then circled for the whole round), and
one still turned further than 18 degrees at GO drives straight once it is held level (a second playtest: a wheel
wrenched to 30 degrees through the count, kept as an 18-degree neutral, curled the whole round once held upright). A
board held still and tilted at GO cannot be told from a crooked hold, so the count says "then keep still". A grip
changed mid-round and held there (under 350 mg in the glass's plane from a wheel, over 940 mg from the hands) becomes
the new straight ahead. Through the round, straight ahead also creeps onto any hold within 4 degrees of it
(`FOLLOW_DEG`, over `FOLLOW_SEC` 6 s): the count's half second can catch the hand's sway and the sensor's slow bias
together a few degrees off, just past the 2.5-degree dead zone, and a still hand then turned the trail by itself (the
chaos "hand" room, seeds 1610174 and 1611947). A real steer is further off and is left alone.

- Wheel (screen-plane gravity of 650 mg or more: held upright, or in the wheel puck): turning the board about the
  glass steers (`steer::roll`), clockwise turns right. A wheel laid down (under 350 mg in the glass's plane) reads no
  turn rather than a noisy angle.
- Hand (anything flatter): the trail heads the way the board is tipped from the round's neutral
  (`steer::hand()`, both axes): right edge down, toward the screen's right; the near edge down, toward the screen's
  bottom. Leaning back on a sofa before the count is absorbed by the neutral.

## The numbers

The 2026-12-17 retune (speed, turn and holes) is a starting point after the first real-board play, not a final
answer: the Lab (below) turns every one of them live on a board, and a session there is the next step.


| Value | Number | Why |
| --- | --- | --- |
| Dead zone | 2.5 degrees | Over a filtered still hand on every ordinary sensor in the chaos rooms (noise up to 8 mg, bias drift up to 40 mg) no frame turns: 0 twitches over 400 seeds each of `clean`, `table`, `hand`, `drift`, within a round. |
| Full turn | 22 degrees | A comfortable wrist, half of what it gives each way, so full turn is reached without a strain and held. |
| Expo | 0.35 | Fine control near straight for lining up a gap; quick near full for a tight escape. |
| Turn at full | 2.1 rad/s | A circle about 48 px across (2 x speed / turn): a full-tilt U-turn fits between two trails. Slowed with the speed so the circle stays the same. |
| Speed | 50 px/s | The arena's width in about 9 s: rounds of 17.2 s median among four bots, 90% within 22.5 s. Was 62 px/s: on a real board an adult found the game almost unplayable (too little time to line up a hole). |
| Holes | 36 px (720 ms at 50 px/s), one every 2.4 to 3.6 s | First 12 px (200 ms at 62 px/s), about 1.4 mm on the glass: too small to thread by tilt. Then 32 px: solo rounds still ended too soon, most on another trail, with about half the holes tried passed. 36 px is about 4 mm, nine trail widths. How often holes come is unchanged. |
| Filter | median of 3, then One Euro: 1.5 Hz still, +0.006 Hz per mg/s | The median throws out a single spike (and its return); the One Euro filter is calm while the board is still and opens for a quick turn. |

## The Lab: tuning on a board

An Adult's title has LAB (the brief: `games/tangle/AGENTS.md`). Its knobs are the numbers above, live; the defaults are
`tune.h`'s, and RESET brings them back. How each one maps:

| Knob | Range, step | What it moves |
| --- | --- | --- |
| CONTROL | BY GRIP, TILT POINT, TILT WHEEL, TILT SPEED, TILT ROLL, TOUCH | BY GRIP is the game's way (the count's grip picks the wheel's roll or the hand's tip). TILT POINT always reads the hand's tip toward a way on the screen (`controls::pointTo`), TILT WHEEL always the wheel's roll (`steer::roll`), whatever the grip. TILT SPEED and TILT ROLL make the tip set the speed too (games/tangle/AGENTS.md). TOUCH: a drag from where the finger went down steers like the hand's tip, no hop: the baseline that says how much is the tilt. |
| SPEED | 30-80 px/s, 2 | `Round::speed`: how fast every trail goes, bots too. |
| HOLE LENGTH | 12-60 px, 2 | The holes in every trail (`Round::gapMs` = length / speed, whole 20 ms steps) and in the practice's walls. |
| TURN AT FULL | 1.5-4 rad/s, 0.1 | `Round::turn`: the turn at full steer; with SPEED it sets the tightest circle, 2 x speed / turn across. |
| FULL TILT | 10-35 degrees, 1 | `steer::Feel::full`: the tilt that reaches full steer. |
| DEAD ZONE | 0-6 degrees, 0.5 | `steer::Feel::dead`: the tilt that steers nothing (a still hand's tremor and the sensor's noise stay under it). Under 2.5 a still hand may twitch: the chaos test's guarantee is for 2.5. |
| EXPO | 0-0.7, 0.05 | `steer::Feel::expo`: 0 a straight line from the dead zone to full; higher is finer near straight and quicker near full. |
| SMOOTHING | 0.5-6 Hz, 0.5 | `steer::Feel::minHz`: the One Euro filter's cutoff while the board is still. Lower is calmer and later; higher follows a slow tilt sooner and lets more tremor through. A flick opens it either way (beta 0.006 Hz per mg/s, not a knob). |
| BOTS | none, three | The practice's only. |

USE THESE keeps the knobs for an Adult's solo rounds on the board (RAM only, until RESET, a hold, or a restart; a
teen plays the defaults); rounds together
always run at the defaults, on every board. The practice arena is crossed by chords 100 px apart with a hole of the set
length midway between each two crossings, so a head going on meets a hole every two seconds at 50 px/s; "HOLES n/m"
counts the ones passed of those tried (a head within 20 px of a hole's line tried it).

What to record in a session: every round sends `tangle_round` (`docs/telemetry-events.md`: knobs, control, time alive,
holes tried and passed, full-steer share, reversals, frame rate), and serial `V` turns on the `TT` trace, one line a
frame; `tools/tangle_trace.py record PORT OUT.txt` keeps it and `draw OUT.txt DIR` draws each round's path and its
steer and tilt in time. A suggested order: TOUCH first (how good the holes are with a perfect stick), then BY GRIP at
the defaults, then one knob at a time (SMOOTHING and DEAD ZONE for a twitchy or late trail, FULL TILT and EXPO for
reach, SPEED and HOLE LENGTH for time to line up), comparing holes passed of tried.

## Latency

The sensor is read once a frame. A flick to 30 degrees passes half the turn within one 16 ms frame (the median's
frame included) and stops within two frames of the board coming back, never swinging the other way. Then one 20 ms
simulation step and the frame's present: about 50 ms from the wrist to the glass at 60 frames a second. A slower
frame rate on the board adds a frame for each step of the chain.

## What the tests cover

- IMU traces through the whole game (`host/test_tangle.cpp`): a still hand on noisy sensors, single spikes, slow
  drift, a slow tilt (no jumps in the steer), a flick, both grips, the hand's tip toward a way on the screen whatever the
  trail's heading.
- The chaos sensor (`host/test_chaos_imu.cpp`): a still hand through Tangle's own filter and neutral moves nothing
  in the ordinary rooms (a hard check); the faulty rooms are counted. A drifting bias, or a neutral caught a little
  off, is followed back within the round (`FOLLOW_DEG`).
- The emulator (`make webemu`): Upright, then the Left and Right arrows, turn the board like a wheel; dragging the
  pad's ball tips it for the hand grip. The sim's `tilt X Y Z` does both in scripts.

## Board checklist

On a flashed board, a grown-up, ten minutes:

1. Open Tangle on an Adult profile. Hold the board in two hands, flat-ish, through the count. The trail goes straight
   while you hold still (look for drift over a whole round).
2. Tip the board toward where you want the trail to go: it turns there and runs on that way, a little tip gently, a
   big one quickly. Try it with the trail coming toward you: right edge down still sends it to the screen's right.
3. Put it in the wheel puck, upright. Through the count hold still, then turn the wheel: right turns right.
4. A fast flick and back: the trail jinks and goes straight again with no swing back.
5. Tap anywhere: the hop. Hold the home sign: home.
6. Serial `M` during play: the frame rate (report it; under 30 fps doubles the latency above).
