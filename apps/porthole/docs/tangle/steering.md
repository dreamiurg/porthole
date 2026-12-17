# Tangle: steering by tilt

Tangle is played with no touch but the hop: the whole game is how the trail answers the board's tilt. This is what
it does, why each number is what it is, and what is still to be checked on a real board. Every number is in
`games/tangle/tune.h`; the filter, grips and axes are `os/steer.h`, shared with every game steered by tilt.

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
late with a 120 ms wrist, wins 24% of rounds on the wheel and 21% in the hand (a fair share against three bots is 25%;
the hand bot tips the board toward where its chosen path leads 40 px ahead). It makes no hard reversals. The controls cost little of what perfect input would give.

## Grips and axes

The neutral is taken at the end of each round's count (`COUNT_MS` 1.5 s): os/steer.h's `Neutral` over the count's
last half second (300 ms held still), and the board must still be there at GO. It counts only within 18 degrees of level
on the steering axis (`NEUTRAL_MAX_DEG`); a hold further over is a steer, and level is taken instead. So a change of grip or posture between rounds is never a turn, a crooked
hold (up to 15 degrees in the chaos harness) is absorbed, a board wobbled in the count is never straight ahead (a
playtest finding: the first build took the first still moment, and a snake then circled for the whole round), and
one still turned further than 18 degrees at GO drives straight once it is held level (a second playtest: a wheel
wrenched to 30 degrees through the count, kept as an 18-degree neutral, curled the whole round once held upright). A
board held still and tilted at GO cannot be told from a crooked hold, so the count says "then keep still". A grip
changed mid-round and held there (under 350 mg in the glass's plane from a wheel, over 940 mg from the hands) becomes
the new straight ahead.

- Wheel (screen-plane gravity of 650 mg or more: held upright, or in the wheel puck): turning the board about the
  glass steers (`steer::roll`), clockwise turns right. A wheel laid down (under 350 mg in the glass's plane) reads no
  turn rather than a noisy angle.
- Hand (anything flatter): the trail heads the way the board is tipped from the round's neutral
  (`steer::hand()`, both axes): right edge down, toward the screen's right; the near edge down, toward the screen's
  bottom. Leaning back on a sofa before the count is absorbed by the neutral.

## The numbers

The 2026-12-17 retune (speed, turn and holes) is a starting point after the first real-board play, not a final
answer: the next step is a lab in the game with live knobs, and a session on a board.


| Value | Number | Why |
| --- | --- | --- |
| Dead zone | 2.5 degrees | Over a filtered still hand on every ordinary sensor in the chaos rooms (noise up to 8 mg, bias drift up to 40 mg) no frame turns: 0 twitches over 400 seeds each of `clean`, `table`, `hand`, `drift`, within a round. |
| Full turn | 22 degrees | A comfortable wrist, half of what it gives each way, so full turn is reached without a strain and held. |
| Expo | 0.35 | Fine control near straight for lining up a gap; quick near full for a tight escape. |
| Turn at full | 2.1 rad/s | A circle about 48 px across (2 x speed / turn): a full-tilt U-turn fits between two trails. Slowed with the speed so the circle stays the same. |
| Speed | 50 px/s | The arena's width in about 9 s: rounds of 17.4 s median among four bots, 90% within 21.9 s. Was 62 px/s: on a real board an adult found the game almost unplayable (too little time to line up a hole). |
| Holes | 32 px (640 ms at 50 px/s), one every 2.4 to 3.6 s | Was 12 px (200 ms at 62 px/s), about 1.4 mm on the glass: too small to thread by tilt. 32 px is about 3.5 mm, eight trail widths. How often holes come is unchanged. |
| Filter | median of 3, then One Euro: 1.5 Hz still, +0.006 Hz per mg/s | The median throws out a single spike (and its return); the One Euro filter is calm while the board is still and opens for a quick turn. |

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
  in the ordinary rooms (a hard check); the faulty rooms are counted. A drifting bias reaches the dead zone only after
  more than a round's 35 s, which the next round's neutral takes back.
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
