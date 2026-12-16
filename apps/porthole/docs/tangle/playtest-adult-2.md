# Tangle: source-free first play, adult persona "Priya" (pass 2)

Emulator roleplay by an independent playtester agent. This is not a study with a real person and not a test on a physical device.

## Setup

- **Persona:** "Priya", 44. A parent who plays a little Wordle and Mario Kart with her family and has never seen this device. She first holds the round board upright in both hands like a small steering wheel, then flat-ish in her lap. She is imperfect: she over-tilts at first, sometimes tilts the wrong way, holds the board a little crooked, taps slightly off target and sometimes wiggles while she waits.
- **Brief (as given):** play a source-free first match of the new game Tangle. Don't read `games/tangle/`, `docs/tangle/` (earlier reports included), tests, `host/test_tangle.cpp` or the game's AGENTS.md. Use `reset`, `profile Priya 18`, find Tangle on the launcher and enter through it, with no `dbg` and no `app` shortcut. Play at least two full matches, one holding it like a wheel and one flat, including rounds you lose. Wiggle during the 3-2-1, try hopping twice, leave mid-round and from the title, and mis-tap. Judge the tilt feel above all: response, turn speed, going straight while still, threading gaps, fair starts, and whether flat steering feels natural when your trail heads toward you or sideways. Also judge scoring, the hop, who you are, when you're out, pacing, fun and the neon look on the round screen.
- **Build:** I played everything in a single `build/host/snap --serve` process. Its executable has sha256 `f2685563da604bf50010d439a1f00e4d110671a53772d984198742765a31293b`, which I hashed from `/proc/<pid>/exe`. Someone rebuilt `build/host/snap` at 22:54 during my session; the new file is `1d60af6abde0a8357ce8e5dd57adadc92362adbfe3069040c4db356e324c9bcc`. That rebuild did not change my session. The one exception is the five turn-angle scripts under "Supplementary QA", which ran on the new binary. **Nothing in this report has been replayed on build 1d60af6.**
- **Saves:** the server ran in its own working directory so its `.sav` files were separate from other agents that were running at the same time.
- **Control rhythm:** game time advances only when I send a step, so my reaction time costs nothing. I changed tilt every 120-150 ms of game time. I saw frames every 120-200 ms, but I made a new steering decision only about every 450-600 ms of game time, after looking at a strip of 4-6 frames. A real hand reacting every 100-150 ms would do better, so my win rate is a lower bound. Tilt values: wheel turned clockwise by t is `1000 sin t, 1000 cos t, 0`, and flat with the right edge tipped down by t is `1000 sin t, 0, -1000 cos t`. I mostly used t = 15-55 degrees and twice over-tilted to 120 degrees.
- **Input trace:** `playtest-adult-2/input-trace.txt`, 1,347 serve commands in order. The `frame` lines name scratch paths.

## What I played

1. Launcher page 3 shows a neon X tile next to another game. The tile has no label until you select it, when the header reads "Tangle". I tapped it slightly off centre (98,79) and it opened. The title reads "TILT TO STEER / TAP TO HOP ONCE" above a PLAY button, with a demo match running behind it.
2. **Match 1, wheel grip:** LIME WINS. Final score You 5, Pink 7, Lime 12, Amber 6, over 5 rounds.
   - My points by round: 0, 3, 1, 0, 1.
   - R1: I steered into Pink's trail during a hard left turn, so I was out first.
   - R2: I won ("ROUND TO YOU, 3 FOR YOU").
   - R3: I hopped once and then crashed into Pink. I had steered right relative to my heading while going down the screen.
   - R4: I looked away (held still), the start heading took me straight into the bottom wall, and I was out first.
   - R5: I hopped over my own trail, landed on its corner and was out.
3. **Match 2, flat in the lap:** LIME WINS. Final score You 5, Pink 5, Lime 11, Amber 9, over 5 rounds.
   - My points by round: 1, 1, 1, 0, 2.
   - R1: I started flat and about 10 degrees crooked. The countdown absorbed this, and the trail ran straight while the board was still. Heading toward myself, I tipped the right edge down to go right on the screen. The trail went screen-left instead. I reversed in confusion and ran into my own corner.
   - R2: I hopped over Lime's line into a pocket and survived to the "WALL IN 5..1" phase. Then I kept the tilt on too long, circled and hit my own loop.
   - R3: I turned too late after the start and hit the very first point of Pink's trail.
   - R4: I idled into the wall.
   - R5: I deliberately steered "like a car", hopped my own trail and came second.
4. **Match 3 (probes):**
   - I wiggled all through the countdown.
   - I tapped just below and then on the home button during a round, then held it to leave.
   - I re-entered the game.
   - I dragged off PLAY.
   - I tapped home on the title.
   - I started a fourth match for jitter and over-tilt probes.

## Qualitative assessment

- **Who am I?**
  - Hard to tell at first. My head carries a yellow-green ring, the same colour as the Lime opponent (and the PLAY button), while my own trail is cyan. On the first frames I thought I might be Lime.
  - The score row has no "you" label. "YOU" first appears on the final scoreboard, and once in "3 FOR YOU".
  - After hopping, the ring turns into a faint grey circle, so the marker for "me" nearly disappears.
- **Steering feel:**
  - Response is immediate and smooth, with no lag I could see.
  - Turn rate is about 150 degrees a second at a 50-degree tilt, giving a turn radius of roughly 25 px on the 480-px screen. That's enough to dodge when you see danger 40 px ahead.
  - With the board still (±30-40 mg jitter) the trail goes straight. The calibration absorbed a crooked flat hold.
  - Over-tilting to 120 degrees did not reverse the steering. It still turned right, somewhat weaker.
  - Speed is gentle: about 65 px a second, or 7 seconds to cross the arena.
- **Wheel grip:** steering is relative to the trail's heading, like a car. For a wheel that is natural while the trail heads up the screen. When the trail heads down toward me, "turn right" sends it screen-left. I lost Match 1 Round 3 to exactly that.
- **Flat grip:** this is the main problem.
  - With the board in my lap, my instinct was marble-like: tip the right edge down and the trail goes right on screen. That works only while the trail heads away from me.
  - When it heads toward me, the trail goes the opposite way on screen. When it heads sideways (east), tipping the left edge down sends it up the screen.
  - I lost Match 2 Round 1 to this and needed a full match to adopt "it's a car, think from the trail's seat".
  - Nothing on screen tells you this.
- **Fair starts:**
  - The four starts are symmetric: all clockwise along the edge.
  - In my session I started from the same spot every round, bottom-right, heading west-southwest along the bottom wall.
  - My head then runs through the score row for the first 2-3 seconds, half-hidden by the chips (screenshot 3).
  - If you don't steer within about 4 seconds you hit the wall. That is fair but punishing for someone still finding the controls, and it happened to me 3 times.
  - Turning hard right out of the start leads straight into the first point of Pink's trail.
- **The hop:**
  - "TAP TO HOP" and "HOP USED" are clear, and the expanding ring and gap in the trail show what happened.
  - The hop is short, about 20 px. I hopped too early once and landed on the trail I was jumping.
  - "Once" means once per round. The title's "TAP TO HOP ONCE" was enough for me to understand that.
- **Am I out?**
  - The crash burst is small and lasts about 0.3 s.
  - "OUT" is small grey text and easy to miss. It does pass contrast: 8A9AA0 on 03040A.
  - Twice my crash happened under the score chips at the bottom, so I couldn't see where I'd hit.
- **Scoring:**
  - Points for outlasting others are clear once you see "3 FOR YOU" or "1 FOR YOU", along with "FIRST TO 10".
  - "LIME TAKES IT" in the middle of a match briefly made me think the whole game was over.
  - "WALL IN 5" is understandable after you see the red ring close in.
- **Pacing:**
  - A round lasts 8-25 s and a match about 1.5-2 min, which is good for a parent playing a quick game.
  - Waiting out a round after I'm out takes up to about 15 s with nothing to do. I would have tapped something to skip.
  - The countdown restarts at every round, about 2.5 s each time.
- **Challenge:**
  - Lime won all three matches I saw finish (12, 11, and a lead in Match 3). I won 1 round in 10.
  - The bots hop and dodge sensibly. For an adult novice that feels a bit stiff but not unfair; part of my loss was the control mapping.
- **Fun and replay:**
  - Yes. Threading a gap and hopping a line felt good, and "ROUND TO YOU" landed.
  - Priya would play 2-3 matches. After the flat-mode surprise she would switch back to the wheel grip, which made more sense to her.
  - She would stop when Lime keeps winning and she can't tell why her flat steering is "backwards".
- **Look:**
  - The neon look is clear on the round screen, and the four colours are distinct.
  - The grid stays out of the way, and the home button and HUD sit inside the circle.
  - Trails pass under the home button.
  - The title demo's crash burst is drawn across the outer ring.

## Findings (prioritized)

**Major**

1. **Flat steering is backwards from instinct when the trail comes toward you or goes sideways.**
   - **Screen:** Tangle play.
   - **Concern:** comprehension, and losses the player can't trace to a cause.
   - **Repro:** hold the board flat (`tilt 0 0 -1000`) through the countdown. Steer so the trail heads down the screen, then tip the right edge down (`tilt 450 0 -880`). The trail swings screen-left. Match 2 Round 1, trace lines around `f2-*`.
   - **Screenshot:** `playtest-adult-2/4-flat-toward-you-right-tip-goes-left.png`.
   - The wheel grip has the same reversal in milder form; it cost me Match 1 Round 3.
   - **Options:** screen-relative steering when held flat, or a one-line hint ("steer like a car: think from your line's seat"), or a short practice arrow.

**Minor**

2. **The "you" marker uses Lime's colour and fades after a hop.**
   - **Concern:** comprehension.
   - **Repro:** any round start, then any hop.
   - **Screenshots:** `2-countdown.png`, `5-hop-used.png`.
   - **Suggestion:** a cyan marker and a "YOU" chip or label at the countdown.
3. **The start runs along the bottom edge, through the score chips.**
   - **Concern:** overlap and fair start.
   - **Repro:** start any round in my session and don't steer.
   - **Screenshot:** `3-head-in-score-row.png`.
   - My head is hidden among the score chips for 2-3 s. Crashes there are hidden as well (trace step `V2`, scratch frame).
4. **Doing nothing hits the wall in about 4 s, and every round started from the same spot.**
   - **Concern:** fair start and pacing for novices.
   - **Repro:** match 1 R4 and match 2 R4: hold still after GO.
5. **"OUT" and the crash burst are small and brief.**
   - **Concern:** feedback.
   - **Repro:** any crash.
   - **Suggestion:** a bigger "OUT" or a dimmed trail, and a short pause on your own crash.
6. **Nothing to do after you're out.**
   - **Concern:** pacing and boredom.
   - **Repro:** go out first; you spectate for up to about 15 s.
   - **Suggestion:** fast-forward, or tap to skip.
7. **The hop is short with no hint of where you'll land.**
   - **Concern:** challenge readability.
   - **Repro:** Match 1 R5: hop just before a corner of your own trail and you land on it.
   - **Screenshot:** scratch `keep_hop_land` (not copied).

**Nit**

8. "LIME TAKES IT" mid-match reads like the match is over. "ROUND: LIME" would read better.
9. The title demo's crash burst draws across the outer ring at the right edge (title frames `d3-*`).
10. Leaving mid-match and re-entering starts a new match from the title. That is acceptable for a 2-minute game but unstated.

## Checks that went well

- Wiggling through the countdown holds at "1", and the dotted ring shows "keep still". After about 2.7 s it starts anyway; it doesn't hang.
- A second tap shows "HOP USED".
- A tap just below home (80,32) hops.
- A tap on home mid-round shows "HOLD TO LEAVE"; holding it leaves.
- The held finger carried into the launcher does not trigger the launcher's back arrow.
- Dragging off PLAY cancels it.
- Home on the title leaves at once.
- The home hit region is 24x24 at (68,6).

## Gesture and interruption matrix

| Check | Result |
| --- | --- |
| Tap / off-centre tap | ok |
| Double hop | "HOP USED" |
| Drag off PLAY | cancels |
| Tap home mid-round | "HOLD TO LEAVE" |
| Hold home to leave | ok |
| Leave from title | ok |
| Leave and re-enter | Fresh title; the match is lost |
| Long-press for a hop | **not tested** |
| Process restart / reboot mid-match | **not tested** |
| `skip` (clock jump) | **not tested** |
| Shake | **not tested** |

## Supplementary QA

- Five fresh `--script` runs tested the turn at wheel angles of 30, 60, 90, 120 and 150 degrees (`run2/t*.txt`, scratch). In those runs the seat layout was rotated (I started top-right), so starts vary by process. The tight hook looked similar from 90 to 150 degrees. Not conclusive; these ran on the rebuilt binary.
- **Not run:** `make -C apps/porthole playtest`. Another agent was using and rebuilding `build/host` at the same time, so a full rebuild would have raced with it. No automated FAIL/WARN counts are claimed.

## Verdict

**Needs another pass.** The game is readable, responsive and fun in short bursts. The flat-grip steering mapping (finding 1) is a Major comprehension issue: a first-time player can't work out why her flat-lap tilt goes the wrong way. Retest on the current build after a fix, with a fresh agent, in both grips.
