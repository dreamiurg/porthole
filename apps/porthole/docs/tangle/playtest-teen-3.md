# Tangle: source-free teen first play, round 3

Emulator roleplay by an independent agent, not a real teen and not a physical board.

## Setup

- **Build:** a frozen `snap` copy, sha256 `d8ea7e1a7bf64c2890d2e87b26993f22a7a995d551ea57b153a5f1ee3f0a9afa`, run as `snap --serve` from a private working directory (saves kept apart). Nothing was rebuilt.
- **Persona:** "Theo", 14 (an invented name). Plays a lot of console racing games. Impatient and competitive. Rough with the controls: yanks the board, holds it upright like a steering wheel, wrenches it during the countdown and tries to break things. Plays one match with the board flat.
- **Brief (as dispatched):** play a source-free first match of Tangle as Theo. Setup: `reset`, `profile Theo 13`, find the game on the launcher and tap its tile. Play at least three full matches, two holding the board like a wheel and one flat, changing tilt every 90-150 ms of game time. Focus areas: (1) how the wheel steering feels; (2) a 30-45° wrench through 3-2-1 and then upright, and a slight crooked grip through the count; (3) whether a flat tip sends the trail where you expect; (4) whether you can tell which head is yours, how clear the round and match ends are, and boredom, fairness and the urge to play again.
- **Source exposure, disclosed:** I read nothing under `games/tangle`, `docs/tangle`, `host/test_tangle.cpp` or the earlier playtests. Before play I did read the repository brief, which describes Tangle in one paragraph: rate control, a neutral taken each round, wheel or hand grip, one hop a round, a point for each trail you outlast, first to 10. I also read the sim's `--serve` protocol. During play, `do screen` only confirmed which screen I was on after an action. It never chose an action. `do debug` was used once, after play, on a replay (see Info).
- **Input method:** wheel angle θ is sent as `tilt 1000·sinθ 1000·cosθ 0`, where positive θ turns clockwise (right). A flat tip is gx/gy = sin(tip). The board is stepped with `tick` and hands change position every 66-132 ms. Frames were inspected every 150-500 ms (66 ms for the probes). A tap is `down`, 66 ms, then `up`.
- **Paths played:** launcher (page 3), title, then Play. Match 1 (wheel) ended in a loss, me 3, Lime won 12. I double-tapped Again. Match 2 (wheel, slight crooked grip) ended in a loss, me 2, Lime won 12. Home took me to the launcher, then I reopened the game. Match 3 (flat) ended in a loss, me 1, Lime won 13. Match 4 (wheel) was probes only, left with a held Home, then the game was reopened. Match 5 was probes only.
- **Evidence:** screenshots and input traces are in `playtest-teen-3/`.

## Verdict: needs another pass

Steering feel (focus 1) is the open issue. The wrench, crooked grip and flat direction behaviour all worked as a player would hope (focus 2 and 3).

## First-play story (Theo's view)

- **Launcher:** Theo pages to the third launcher page and sees the neon X tile. A held finger shows "Tangle" in the caption (`01`, `02`). He taps it.
- **Title:** "Tilt to steer / Tap to hop once" and a big Play button (`03`). It is clear at a glance and there is nothing to read past it.
- **Countdown:** it says "Hold it like you play, then keep still" while a ring fills on 1 (`04`). Theo gets it. A white ring and an arrow at one spawn point show him which head is his and which way it starts. At about 1.5 s it is quick, which suits him.
- **Round end:** "LIME TAKES IT / 2 FOR YOU / FIRST TO 10" is clear. He understood "2 for you" as the two trails he outlasted.
- **Match end:** "LIME WINS", a four-row table and Again. Clear.
- **His results:** last in all three matches (3, 2, 1 points). Lime won all three. He was out first in most rounds.
- **Why he lost, in his words:** "It's laggy, then it spins." Several of the deaths were mine: hops timed too early, and twice I let a round start without steering (see Limitations). Even so, the step probes below show a real lag before a turn starts and an overshoot after release.
- **Where he would stop:** after match 2. Two last places, the same bot winning, and steering he doesn't trust. He might play one more match to try flat, which is what happened, and would stop after it. Rounds are short (a few seconds of play, about 2.4 s banner, about 1.5 s countdown) and Again is one tap, so boredom is not the problem. Frustration is.

## Focus results

1. **Wheel feel: needs work** (Major below).
   - A 30° step shows no visible turn for about 330-400 ms (`24`), and then the turn rate climbs fast.
   - After returning to upright it keeps turning for about 200-300 ms, roughly 45° (`25`).
   - The response is steeply non-linear: 10° gives a gentle curve (about 40° in 1.5 s), 20° is still slow, 25-30° gives about a half-turn in 0.6 s, and full lock at 60° is about 180°/s with a turning circle about 10 logical px in radius (`27`).
   - Together this reads as "floaty, then twitchy", which makes threading gaps hard.
2. **Wrench and crooked grip: good.**
   - I held 38-42° through 3-2-1 (`20`). The game did not take that as straight: while still wrenched after Go it turned right, and once I went upright it ran dead straight.
   - An 8° crooked grip held through the count and after was taken as straight (`21`).
3. **Flat: correct direction.**
   - A flat tip steers by absolute direction, the way a marble rolls: tip right and it goes right, tip down and it goes down, whatever the current heading (`22`).
   - A tip opposite to the heading makes a smooth U-turn (`23`).
   - Onset is about 400 ms (`26`), slightly slower than the wheel. Two of my flat deaths were "tipped away and it kept going".
4. **Identity, clarity and fairness.**
   - Which head is mine: clear at the start (bright ring, spawn arrow, cyan trail). After the hop the ring dims (`13`). Mine is then known only by trail colour, since every head is a white dot.
   - Round and match text: clear, apart from the tie case and the banner covering the crash spot (below).
   - Fairness: Lime won 3/3 matches. That is a small sample and my reaction granularity adds to it, so it needs a human check.

## Findings

### Major

**M1. Steering has a long dead time and overshoots, in both grips.**
- **Screen:** `tangle_play`.
- **Concern:** challenge, feedback.
- **Repro:** mid-round, step the wheel from 0 to 30° and hold. Frames every 66 ms show the first visible bend at about 330-400 ms. Step back to 0: it keeps curving about 200-300 ms. Flat: step a 15° tip; the first bend is at about 400 ms. Inputs are in `input-trace-part2-replay-then-continue.txt` (the `lagw`, `relw` and `lagf` sections).
- **Screenshots:** `playtest-teen-3/24_wheel_step_30deg_66ms_frames.png`, `25_wheel_release_66ms_frames.png`, `26_flat_step_15deg_66ms_frames.png`.
- **Impact:** a racing-game player corrects late and then over-rotates. About 6 of my 13 eliminations were turns that started late or kept going past where I let go.
- **Caveat:** my decisions came in 150-300 ms steps, so absolute death counts overstate this. The step-response lag is measured directly.

### Minor

**m1. The round-end banner covers where my crash happened.**
- **Screen:** `tangle_play` (round end).
- **Concern:** feedback.
- **Repro:** match 1, round 1. I died just under the banner band, and the banner appeared within one 330 ms frame of my death. I could not see what I hit.
- **Screenshot:** `05_banner_covers_my_crash.png`.

**m2. The match-end screen leaves stale arena trails, cut off at hard rectangle edges.**
- **Screen:** `tangle_win`.
- **Concern:** consistency (it looks glitchy).
- **Repro:** finish any match. There is an orange arc cut off top-left in match 1, and trail pieces around the edges in matches 2 and 3. They stay as long as the screen is open.
- **Screenshots:** `07_match1_end_stale_arc.png`, `08_match2_end_stale_trails.png`, `10_match3_flat_end.png`.

**m3. A three-way tie at 10 shows a blank banner subtitle, and play continues unexplained.**
- **Screen:** `tangle_play` (round end).
- **Concern:** comprehension.
- **Repro:** flat match, the round that made the score 0-10-10-10. The banner read "AMBER TAKES IT" with an empty second line, and the next round started even though three players had reached "first to 10". Final scores of 12-13 also overshoot "first to 10" with no explanation.
- **Screenshot:** `09_tie_10_10_10_blank_subtitle.png`.

**m4. HUD text and Home sit inside the arena, and trails run through them.**
- **Screen:** `tangle_play`.
- **Concern:** overlap.
- **Repro:** these all appear in ordinary play:
  - Lime's trail strikes through "TAP TO HOP" (`16`).
  - "WALL IN 5" is drawn right beside my head in a tight pocket (`14`).
  - "OUT" lands on trails (`06`).
  - Trails, and my own head, pass under the Home button (`15`).
  - The score row sits on the bottom lane.
- **Screenshots:** `16_tap_to_hop_struck_by_trail.png`, `14_wall_in_text_by_head.png`, `06_out_label_hud_over_trails.png`, `15_head_under_home_button.png`.

**m5. Bot strength and fairness are unverified: Lime won every match.**
- **Screen:** `tangle_win`.
- **Concern:** challenge.
- **Repro:** three matches, Lime winning 12, 12 and 13. Theo finished last each time. This needs a human or real-time check before it can be called a finding about the bots.
- **Screenshots:** `07`, `08`, `10`.

**m6. The hop's reach is not shown, and the ring that means "hop ready" is never explained.**
- **Screen:** `tangle_play`.
- **Concern:** comprehension.
- **Repro:** tap about 20-25 logical px before a line. The hop (about 0.4 s) ends short and you die on the line. 3 of my 6 hops were early. After a hop the head's ring dims, and the first time I read that as "am I out?".
- **Screenshots:** `28_hop_on_press.png`, `13_ring_faint_after_hop.png`.

### Nit

**n1. Home on the title and match-end screens is not a logged hit region.**
- **Screen:** `tangle_title`, `tangle_win`.
- **Concern:** target size (an audit gap, not a usability problem).
- **Repro:** `ui` on these screens lists only Play or Again. The button works with a plain tap, so the UI audit cannot measure it.
- **Screenshot:** `03_title.png`.

**n2. Bot names appear only at match end.**
- **Screen:** `tangle_play`, `tangle_win`.
- **Concern:** consistency.
- **Repro:** during play there are only coloured dots, but the banner says "AMBER", which Theo called "orange". Harmless.
- **Screenshot:** `07`.

### Info

**The sim process exited once.** In session 1 the `--serve` process died during a round-end banner, at about 220 s of game time, just before the match-3 win screen.
- An exact replay of the logged inputs in a fresh process completed and reached "LIME WINS" twice, with no sanitizer build available.
- No kernel OOM was logged. It is probably an external kill.
- Logged here because the timing coincides with a match-end transition. A `snap-asan` replay of `input-trace-part1.txt` (keep the `do ui` lines: they step a frame and change the game) would settle it.

## What worked

- Clear title, countdown instruction and round and match messages.
- The countdown neutral handled a wrench and a crooked grip as hoped.
- Flat steering by absolute direction, in every direction.
- One-frame 80° spikes and a shake were ignored (`29`).
- Laying the board flat mid-round made no wild turn: it just went straight.
- The hop fires on finger-down, within one frame.
- Taps during the countdown do not spend the hop.
- A Home tap in play shows "HOLD TO LEAVE", does not hop, and a hold of about 0.5 s leaves (`11`, `12`).
- A double tap on Again starts one match.
- Short spectating after you are out.
- The "WALL IN N" warning and the red rim make an understandable endgame.

## Gesture and interruption matrix

| Case | Result |
| --- | --- |
| Tap tile, Play, Again | ok |
| Double tap Again | ok, one match |
| Tap during countdown | ignored, hop kept |
| Tap Home in play | hint only |
| Hold Home in play | leaves to launcher |
| Tap Home on match end | leaves at once |
| Leave mid-match, reopen | title, match gone (acceptable for 1-2 min matches) |
| Spike, shake, grip change mid-round | ok |
| **Gaps (untested)** | off-centre and edge taps on Play/Again, drag-off, long press on Play; reboot or process restart mid-match; sleep/wake; screen-time rest with Teens too; the blank-subtitle `ui` dump; `make playtest` (not run: told not to build) |

## Limitations

- These are emulator snapshots, not continuous vision. My reaction time was coarse, so death counts and the win rate are pessimistic.
- Twice (match 2 round 2, flat round 2) I let a round start during a long wait without steering, and the trail ran into the wall. That was my error, not the game's.
- I made no judgement of how the countdown neutral feels on the board's real sensor.

## Suggested brief improvements

- Ask the coordinator for a frame-every-33-ms "watch" helper, or a recorded clip, so a playtester can judge collisions and feel at real-time granularity.
- State the expected flat steering model (absolute or relative) only after first play, so a comparison can be made against it.
- Include a short "find the hop reach" probe.
