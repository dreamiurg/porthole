# Tangle: teen first-play pass (emulator roleplay)

This was an emulator roleplay by an independent playtester agent. No real child played and no physical board was used.
I did not read any Tangle source, docs or tests (`games/tangle/`, `docs/tangle/steering.md`, `host/test_tangle.cpp`,
`tests/playtests/e1_tangle_play.txt`). I played from the launcher through ordinary taps and tilt. After the
first-play pass, supplementary QA read the sim's `debug` line (`steer`, `neutral*`, `grip`, `you_x/y`) to put numbers
on the feel. That probe came after first play and is disclosed here.

## Persona and brief

- **Persona:** "Jonah", 14 (profile `Jonah 13`, Teen). Plays a lot of action games. Impatient, competitive, quick and
  jerky on the controls. Skims text, wants to win fast and gets bored by waits. Holds the board upright like a
  steering wheel, or flat in his hands. Flicks it hard and taps again and again.
- **Brief (coordinator, verbatim in substance):** source-free first play of the new game Tangle. Enter from the launcher
  (`reset`, `profile Jonah 13`, no `dbg`, no `app` shortcut). Play at least two full matches (first to 5) with the wheel
  grip and the hand grip, including losses. Try to break it: spam taps, flick hard, tilt during the count, change grip
  between rounds, leave mid-round. Judge the tilt feel above all: latency, turn speed, straight when still, threading
  gaps, fair starts, bot fairness, usefulness of the hop, pacing (waits, "out" fast-forward), fun, wish to replay and
  screen clarity.
- **Build:** `apps/porthole/build/host/snap`, sha256 `37bcbd60201926cfe0e689543c536ea1efcd2f4de8e407fa95b1f7852bbdbce0`
  (the playtest report labels the tree `0700c1d-dirty`).
- **How it was driven:** `snap --serve` stayed alive behind a socket, with time frozen between my moves. I changed tilt
  every 150 to 450 ms of game time and looked at native 480x480 frames every 200 to 400 ms. A real player corrects
  continuously at 60 Hz, so this rhythm is a real handicap. Treat my win rate as a lower bound.

## What was played

| Match | Grip | Rounds | Result |
| --- | --- | --- | --- |
| 1 | wheel in rounds 1-4, 6-8 and 11-13; flat in 5, 9 and 10 | 13 | **Pink wins 5**, Lime 3, Amber 3, **You 0** (screenshot 6) |
| 2a | wheel, then flat | 2 | Abandoned: in round 2 I held home to leave, and re-entering reset the match to 0-0 |
| 2 | flat in rounds 1-5 and 11, wheel in 6-10 and 12 | 12 | **Amber wins 5**, Pink 4, Lime 3, **You 0** |

About 27 rounds in all, and I won none. Sixteen of my deaths came from hitting bot trails, my own trail or the wall
after a late or wrong turn. Four came right after a hop: three hops were timed early and landed on the line, and one
second tap did nothing. In two rounds the snake circled or pulled because the count had caught a turned grip, and I
died within about 2 s. Twice I came close: a 1-v-1 with Lime and then with Amber after "WALL IN 5", when the ring
turned red and closed in. Those were the most exciting moments.

## Tilt feel (measured after first play)

- **Latency:** steering reaches full value within one 33-40 ms sample of the tilt change. The path visibly bends
  within about 100 ms. It never felt laggy.
- **Response curve:** there is a dead zone of about 3 degrees. Steering is half on at about 15 degrees and fully on at
  about 22 degrees, in both the wheel and the flat grip. For a flicker this is close to on/off, which suits an action
  player.
- **Turn speed:** the fastest turn is about 190 degrees a second, so a U-turn takes about 1 s. Half lock (15 degrees)
  gives about 95 degrees a second. The turn circle at full lock is roughly 4% of the arena width. It is not twitchy, and
  a little slow for this persona: I often saw a trail coming and still could not turn away in the 20-40 px I had.
- **Straight when still:** yes. With the grip held, heading changes only by coordinate rounding (plus or minus 5
  degrees) over 1.5 s, in both grips. Tipping the flat board forward or back does not steer.
- **Starts:** the four snakes start evenly around the ring, heading round it, and the spots rotate between matches.
  The starts are fair. My bottom start runs straight through the score row, though.
- **Bots:** they are beatable in principle. Wins were spread 5/3/3 and 5/4/3, and bots die on walls and on each other
  in most rounds. They rarely die in the first seconds, so a new player is nearly always out first.
- **Hop:** it is useful when it fires. I cleared a bot line about four times. It lasts about 0.33 s, which covers
  about 20 px of the 480 px screen, or about 2.5 trail widths. See finding 1.
- **Pacing:** a round lasts 10-20 s. From my death to my next control takes 7.2 s with no taps: the "OUT >>"
  fast-forward plays for 3.6 s, the banner for 2.2 s and the count for 1.4 s. Tapping cuts this to about 2.8 s, and the
  tap during the count does not use up the hop. The wait is acceptable, but nothing on screen says that a tap speeds
  it up.

## Qualitative assessment

- **Goal and actions:** clear within seconds. The title says "TILT TO STEER / TAP TO HOP". The cyan head with its ring
  is mine (I got this from the ring, and the result screen confirms "YOU" is cyan). Who scored is plain from "PINK TAKES
  IT / FIRST TO 5". "WALL IN 5" was self-explanatory. Reading load is small: three-word lines that a skimmer gets. The
  one miss is that "HOLD STILL" does not tell you that this pose becomes straight ahead (finding 2).
- **Decisions and skill:** there are real decisions: claim open space, keep away from the bots' arc, and pick the
  moment to hop. The 1-v-1 endings with the shrinking ring were fun. The skill gap between a new player and the bots is
  large, though. Only the last survivor scores, so outliving two of three bots earns nothing visible.
- **Where it becomes frustrating:** the hop that does nothing (finding 1), the round that starts circling (finding 2)
  and the head lost under the home button (finding 3). Jonah would stop **after about 5 or 6 rounds of match 1
  (around 3-4 minutes)**: 0 points, two "I hopped and still died" moments and one circling start. He would call it
  "rigged" or say the hop is broken. Everything after that was coverage, not voluntary play. The natural stopping point
  is the result screen. "AGAIN" is one tap, and a winning player would press it.
- **Recovery:** losing costs nothing and the next round comes fast. Leaving needs a held home button, which shows a
  ring as it fills, so flicks and taps never leave by accident. Re-entering starts a fresh match. That is fine for a
  short match, but nothing says so.

## Findings (prioritized)

### Major

1. **Screen:** tangle_play. **Issue:** after the first hop of a round, later taps did nothing for at least 5 s, with no
   feedback and no sign of when a hop is ready. After the play, the app brief that loads automatically showed me that
   the design allows one hop per round. So this is a visibility and feedback problem, not a bug: nothing on screen
   says "one hop", and nothing shows that it has been used. The hop is also short (about 0.33 s, about 2.5 trail widths), so a tap
   a head-length early lands on the line. **Concern:** feedback / challenge. **Repro:** wheel grip, PLAY, wait 2.7 s,
   `tap 80 80`, then `tap 80 80` again at 1.0, 1.6, 1.8, 2.4, 3.0, 4.3 or 5.1 s. Each time, no hop ring shows 66-100 ms
   later (the first tap shows one). A single tap at 3.0 s with no earlier hop does hop. In live play: match 1 round 12,
   a second tap about 0.6 s after a good hop; match 1 rounds 3, 7 and 9, early hops that died on the line. **Screenshot:**
   `apps/porthole/docs/tangle/playtest-teen/4-hop-lands-on-trail.png`.
2. **Screen:** tangle_count to tangle_play. **Issue:** the straight-ahead pose is taken silently during the count,
   about 1.2 s in (earlier if taps shorten the count), and is never re-centred during the round. Wobbling, or starting
   to steer on "1" as an impatient player does, makes the snake pull or circle at full lock all round. A pose held over
   from the last round also sticks. **Concern:** comprehension / recovery. **Repro:** PLAY, then alternate
   `tilt 600 800 0` and `tilt -600 800 0` every 300 ms through the count, then hold `tilt 0 1000 0`. The snake circles
   (steer -1000 one second later) and dies in about 2 s. Live: match 1 rounds 6 and 8, match 2 round 6.
   **Screenshot:** `apps/porthole/docs/tangle/playtest-teen/3-count-wobble-circles.png`.
3. **Screen:** tangle_play. **Issue:** the home button covers the top of the arena. My own head vanished under it for
   more than 1 s while I was alive, and bot trails and heads pass under it too. **Concern:** overlap / feedback.
   **Repro:** match 2 round 5 (left start), steer up to the top centre. Any snake that runs along the top edge shows it.
   **Screenshots:** `apps/porthole/docs/tangle/playtest-teen/5-head-under-home-button.png` and
   `apps/porthole/docs/tangle/playtest-teen/2-out-fastforward-home-overlap.png` (the pink trail under the button).
4. **Screen:** tangle_play / tangle_win. **Issue:** there is no sense of progress for a losing player. Only the last
   survivor scores, so I finished two matches at 0 even when I outlived two bots (match 2, rounds 4 and 6). A
   competitive 14-year-old quits. **Concern:** challenge / boredom. **Repro:** play any match as a first-timer.
   **Screenshot:** `apps/porthole/docs/tangle/playtest-teen/6-match-result.png`. My coarse control rhythm exaggerates
   this, so a fresh rerun with a faster-reacting player should confirm it before tuning.

### Minor

5. **Screen:** tangle_play. **Issue:** if the grip changes in the middle of a round from wheel to flat, steering is
   dead until the next count. Tipping the right edge down by 17 degrees gives steer 0. Turning an upright board upside
   down gives full right lock. **Concern:** recovery. **Repro:** wheel grip at the count, then `tilt 0 0 -1000` and
   `tilt 300 0 -954` during play. **Screenshot:** none, because the snake just runs straight. Repro by script.
6. **Screen:** tangle_play / tangle_count. **Issue:** the snakes' path runs through the score row (my bottom start
   heads straight through it), and "TAP TO HOP", "WALL IN N" and "OUT >>" sit over live play. **Concern:** overlap.
   **Repro:** match 1 round 1, bottom start. **Screenshot:** `apps/porthole/docs/tangle/playtest-teen/1-count-hold-it.png`
   (my start ring sits in the score row).
7. **Screen:** tangle_play. **Issue:** the burst where a snake dies is drawn at the spot it hit, often right on another
   snake's head, so it is unclear who died. I read Lime's death as mine and stopped steering. **Concern:** feedback.
   **Repro:** match 2 round 1, the lime burst at my head. **Screenshot:** `apps/porthole/docs/tangle/playtest-teen/2-out-fastforward-home-overlap.png`
   shows the same kind of burst.

### Nit

8. Holding home to leave does not pause the round, and leaving throws away the match score without saying so.
9. "NOBODY" on a draw reads as a fragment ("NOBODY TAKES IT" would match the other banners).
10. Nothing on screen tells you that a tap speeds up the "OUT >>" fast-forward, the banner and the count.

## Supplementary QA

- **Gesture and interruption matrix:**

  | Tested, and fine | Tested, with a finding |
  | --- | --- |
  | Off-centre and double tap on PLAY/AGAIN | Spam taps in play: only the first hops (finding 1) |
  | Drag off PLAY cancels | Wobble during the count (finding 2) |
  | Holding PLAY starts | Grip change mid-round (finding 5) |
  | Taps outside PLAY do nothing | |
  | Spam taps during the count (shorten it, keep the hop) | |
  | Grip change between rounds (the count re-centres) | |
  | Quick tap on home during play does nothing | |
  | Held home leaves the game | |
  | Single tap on home on the title leaves | |
  | Re-entry starts a fresh match | |
  | `skip 3600` mid-round, then `shake` | |
  | Process restart (`reboot`) mid-match: back to the profile picker, as expected | |

  **Gaps:** real touch noise, two-finger input, long sessions, and a Tangle-focused monkey run. An ad hoc
  `snap-asan` monkey of 8000 gestures produced no sanitizer report, but it left Tangle within about 100 gestures, so
  Tangle coverage there is thin.
- **Automated suite:** `make -C apps/porthole playtest`: **126 of 126 pass, UI 0 FAIL / 0 WARN**, including
  `e1_tangle_play` (19 checks). The pixel-art table has no Tangle row.

## Judgment

**Needs another pass.** The tilt response itself is good: instant, straight when still, and both grips work. The
remaining Majors are the silent hop limit with its very tight window, the silent mid-count calibration, the home button
hiding the arena top, and no progress for a losing teen. All four push this persona to quit early. Rerun with a fresh
agent once they are fixed.

## Suggested brief improvements

- Give the playtester a faster control loop than 300 ms looks: for example, more frequent, smaller tilt corrections,
  or say outright that the measured win rate is a lower bound. Otherwise difficulty findings mix game tuning with the
  harness handicap.
- Ask for a count of "rounds outlived N bots" as well as wins, so progress for a losing player can be judged.
