# Tangle: teen first-play, pass 2 (emulator roleplay)

This is roleplay by an independent agent in the host emulator (`snap --serve`). It is not a study with a real teen, and nothing ran on a physical board or a wheel puck. I read no Tangle source, docs, tests or earlier reports. I did see the one-line Tangle entry in `apps/porthole/AGENTS.md`, which the harness shows every agent ("rate control, a neutral taken each round, wheel or hand grip"). It gave no solutions.

## Persona and brief

- **Persona:** "Jonah", 15. Plays competitive mobile and console games every day. Impatient, skims text, quick jerky hands, wants to win and hates waiting. Holds the board upright like a steering wheel or flat in his hands, flicks hard, spams taps and changes grip.
- **Brief (as dispatched):** a source-free first play of the new game Tangle. Use a persistent `build/host/snap --serve` session with `reset`, `profile Jonah 13` and the launcher, with no dbg and no app shortcut. Tilt is in milli-g: wheel `tilt 1000*sin(t) 1000*cos(t) 0`, flat with the right edge tipped down `tilt 1000*sin(t) 0 -1000*cos(t)`. React fast. Play at least two full matches (wheel and flat), losses included. Try to break it: spam taps, flick hard, tilt during the count, change grip mid-round and between rounds, and leave mid-round. Judge the tilt feel above all. Write this report with at most six screenshots.

## Builds

- **Main session:** `build/host/snap` sha256 `f2685563da604bf50010d439a1f00e4d110671a53772d984198742765a31293b`, built 22:39. It was used for matches 1 to 3, the break tests and the steering measurements.
- **The build changed during the session.** `make playtest` rebuilt `snap`, and `os/steer.h`, `host/grip.h` and other sources had changed while I played (someone else is editing). The new sha256 is `1d60af6abde0a8357ce8e5dd57adadc92362adbfe3069040c4db356e324c9bcc`, and `report.md` says `57273e2-dirty`. On the new build I re-entered through the launcher and re-checked only the steering numbers and the crooked-count calibration (finding 1). Nothing else was replayed on it.

## Control rhythm

A socket broker sat in front of one `--serve` process. Each input step set the tilt and then ran `tick 90`, so the tilt changed every 90 ms of game time. I looked at a frame every 2 to 3 steps (180 to 270 ms), and at every 33 ms frame for the steering measurements. A hop is `down` then `up` at about (80,100). The input traces are in `playtest-teen-2/input-trace-*.log`. Each line gives the game time in ms and the command.

My decision rhythm (a look every 180 to 270 ms) is slower and choppier than a real teen's continuous hands. This probably made me die more often than Jonah would.

## What I played

| Match | Grip | Rounds and my points per round | Result |
| --- | --- | --- | --- |
| 1 | Wheel; I held about 45° during round 4's count | 1, 0, 2, 0, 1 | Amber 10, Pink 9, Lime 7, **me 4** |
| 2 | Flat; changed from wheel during the first count | 0, 0, 1, 0 | Lime 11, Amber 9, Pink 3, **me 1** |
| (left) | Wheel | Left mid-round (hold Home), re-entered: the title screen, so the match was dropped. Played again, then `reboot` mid-round: the profile picker, the launcher back on page 1 | n/a |
| 3 | Wheel | 0, 0 (AFK: drove straight into the wall), 2, 2 | Amber 11, Pink 5, Lime 4, **me 4** |
| 4 | Wheel, with a crooked count | Calibration probes only | Abandoned |

I won no round. I was first out in about 7 of 13 rounds. My best was second to last. Nearly every death was me against a line within 30 to 60 px, at a heading I chose a beat too late. Two hops landed short (screenshot 4) and one landed on a trail drawn while I was in the air.

## Tilt feel: measured (head tracked frame by frame)

| | Build f268 | Build 1d60 |
| --- | --- | --- |
| Straight when held still (upright or flat) | Yes, dead straight | Yes |
| Turn rate at 45° (wheel or flat) | ~140°/s | ~130°/s |
| Turn rate at 90° (it is capped) | ~150°/s | ~140°/s |
| Turn rate at 30° flat tip | ~95°/s | n/a |
| Lag from a tilt step to a heading change | ~70 to 100 ms; stops within ~100 ms of centering | Same; stops at once |
| Speed | ~75 px/s physical (~25 logical/s) | ~60 px/s |
| Turning radius at full lock | ~30 px physical (~10 logical) | Similar |

- A jerky ±40° wobble every 90 ms gave a straight line. The filter absorbs it, so the steering is never twitchy.
- Hard flicks (1.5 to 1.9 g spikes) and `shake` changed nothing: no stray hop, no glitch.
- Changing grip mid-round (upright, then 45°, then flat) kept the heading. Steering then worked from the new grip at once, both ways.
- **Verdict on feel:** responsive and predictable. Not twitchy, and not sluggish at the input. What does feel sluggish is the *turning circle* compared with the gaps. Once the arena fills (about 10 s in), the full-lock radius of ~30 px makes most "dodge now" moments unwinnable unless I planned them half a second ahead. Jonah would call it "wide", not "laggy".

## Prioritized findings

### Major

1. **Holding the board crooked during the count bends every straight in that round.**
   - Screen: count, then play.
   - Concern: recovery, comprehension.
   - Repro (both builds): wheel grip; hold `tilt 500 866 0` (30°) or `707 707 0` (45°) through "3 2 1" until the ring fills, then go back to upright `0 1000 0`. The trail curls left at ~75 to 100°/s the whole round, and only about 20° held to the right drives straight. On build f268 a 90° hold gave about the same offset, so the neutral seems capped near 20 to 25°.
   - The count says HOLD STILL and the ring restarts while you move, which helps. But a 15-year-old wrenches the wheel during "3 2 1". The result looks like broken steering with no on-screen cause, and it lasts the whole round.
   - For a wheel (and the puck), upright is a physical neutral, so the roll should not be taken from the hold. Or show the measured lean and ask to straighten up.
   - Screenshot: `playtest-teen-2/5-crooked-count-pulls-left.png` (round 4 of match 1: the trail keeps curling left at upright).

### Minor

2. **The score row and "TAP TO HOP" sit inside the arena and cover the player.**
   - Screen: play.
   - Concern: overlap, readability.
   - Every spawn I got heads along the bottom edge. My head and trail ran under the score digits (`1-head-under-score-row.png`, match 2 round 4, head at (117,412) on top of the cyan "1"). Orange later looped under the row too.
   - "TAP TO HOP" stays at y≈338 until you hop. It covered my trail in match 1 round 1.
   - Repro: start any round on wheel or flat and hold straight for 1.5 s.
3. **The Home button covers trails at the top of the arena.**
   - Screen: play.
   - Concern: overlap.
   - Bots drive under it, and their trail ends and heads are hidden (`2-trail-under-home-button.png`, lime in match 2 round 3).
   - A quick tap on it does not leave, which is good: "HOLD TO LEAVE" shows and no hop is spent. But the part of the arena under it cannot be seen.
4. **The player's ring is the same yellow-green as the Lime bot.**
   - Screen: play.
   - Concern: comprehension.
   - In a pile-up near Lime's hop shadow I could not tell which head was mine (`3-pileup-lime-ring-vs-player-ring.png`, match 1 round 4). The ring stays yellow-green while the hop is available, and it is the only thing marking me apart from my cyan trail.
5. **The hop is short and hard to time; a miss teaches nothing.**
   - Screen: play.
   - Concern: challenge, feedback.
   - The hop lasts ~400 ms and covers ~30 to 40 px. Tapped 45 px before a line, I landed short and crashed (`4-hop-landed-short.png`, match 1 round 2). A second time I landed on a trail drawn while I was in the air.
   - It did work once over Pink's line (match 1 round 3), and the white head, expanding rings and the gap in the trail make it clear it was used. A second tap says "HOP USED", which is good, and a tap during the count does not spend it, also good.
   - With one hop a round and no shadow or landing marker, Jonah would mostly treat it as a panic button. A landing marker would make it a skill.
6. **There is no sense of progress when you lose.**
   - Screen: result.
   - Concern: boredom, meaningful progress.
   - The result screen shows only the four totals (`6-match-1-result.png`). There is no best placing, rounds survived, longest run or bot level. After matches of 4, 1 and 4 points, Jonah has nothing that shows he is improving.
   - The final round's banner still says "FIRST TO 10" after someone has passed 10.
7. **Being out early means 2 to 8 s of watching, with no skip.**
   - Screen: play after OUT.
   - Concern: pacing.
   - Taps do nothing while you are out. Rounds where I died early had the longest waits (match 3 round 1 about 8 s; mostly 2 to 4 s).
   - The other transitions are quick and fine: the banner ~1.8 s and the count ~1.5 s, plus about 0.5 s while the ring settles.

### Nit

8. **Leaving mid-match throws the match away.** Re-entering shows the title. It is fine for a match of about a minute, but there is no warning.
9. **The launcher puts Tangle on page 3** (two arrow taps every time), and it returns to page 1 after a reboot. This is a shell thing, not Tangle's.

## Qualitative assessment

- **Goal and actions.** The title's two lines ("TILT TO STEER / TAP TO HOP ONCE") were enough for Jonah to skim. Light cycles need no explanation. "OUT", "PINK TAKES IT / 1 FOR YOU / FIRST TO 10" and the final table make the scoring clear (a point for each trail outlasted) by the second round.
- **Skill and fairness.** The bots are competent: they hug the walls clockwise, hop and pile into each other. They are not cheaty, since each lost rounds to walls and to each other. Starts looked fair, with four spawns spread around the ring. The spawn heading usually points along the edge, though, and in my spawns toward the score row.
- **Where it gets frustrating.** It is crowded by 10 s and the turning circle is wide. In my 13 rounds most deaths came from one late decision.
- **Where Jonah would stop.** Jonah would play a second match for revenge and probably stop after the third (1 and 4 points, no round won, no visible improvement). The loop is fast enough that waiting is not the problem. The problem is losing with no progress marker.
- **Recovery and robustness.** A tap on Home cannot exit by accident, and a hold exits in ~0.5 s. Spam taps, taps during the count, flicks, shakes and grip changes broke nothing.

### Gesture and interruption matrix

| Probe | Result |
| --- | --- |
| Tap just outside AGAIN | Ignored |
| Tap inside AGAIN | Works |
| Taps during the count | No hop spent |
| Double tap to hop | Second tap shows "HOP USED" |
| Long press | Hops on touch down |
| Tap on Home | Shows "HOLD TO LEAVE"; no hop spent |
| Hold Home | Leaves for the launcher |
| Re-enter after leaving | Title; the match is lost |
| `reboot` mid-round | Picker |
| Tap while out | Nothing |
| Flick and shake | Nothing stray |
| Grip change mid-round and between rounds | Fine |
| Crooked hold during the count | Finding 1 |
| Not tested | Leaving from the result screen through Home (it is not listed as a region there); real-time SDL hands; the physical puck |

## Automated suite

I ran `make -C apps/porthole playtest` (it rebuilt to 1d60). 126 of 126 scenarios passed, including `e1_tangle_play` (19 checks). There were 0 UI FAIL and 0 UI WARN overall and nothing for Tangle in the Pixel art section. `ui` dumps from the session: Home on play is 24x24 at (68,6); Play and Again are 68x26; all text sits inside the circle.

## Verdict

**Needs another pass.** The steering itself feels good: straight when still, ~100 ms response, no jitter. Fix finding 1 (crooked-count neutral) first, then replay on a frozen build, because the build changed under this session. The overlap findings (2 to 4) and the no-progress-on-loss finding (6) are what would make Jonah quit early.
