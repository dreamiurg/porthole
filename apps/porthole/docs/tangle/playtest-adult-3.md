# Tangle: source-free adult first play, pass 3

Independent black-box play of the emulator. Emulator roleplay only: no real person and no physical board took part.

## Setup

- **Build:** frozen headless sim `/tmp/claude-0/t/pt3/snap`, sha256 `d8ea7e1a7bf64c2890d2e87b26993f22a7a995d551ea57b153a5f1ee3f0a9afa` (checked before play). Nothing was rebuilt.
- **Harness:** `snap --serve` run from a private working directory, so its saves were kept apart. A small socket wrapper sent serve commands and saved frames (`frame` to PNG). The full input trace is in [`playtest-adult-3/input-trace.txt`](playtest-adult-3/input-trace.txt): every `tilt`, `down`/`up` and `tick` line, with `# png NAME` marking each frame I looked at. The first `profile` line was a no-op in serve mode; `do profile Nadia 18` made the profile.
- **Fixture:** `reset`, then `profile Nadia 18` (an Adult profile). I reached Tangle through the launcher's page arrows (page 3) and tapped its tile.
- **Persona:** "Nadia", 38, an invented casual phone-game player who had never seen Tangle. She mostly holds the board flat in her lap or tilted in two hands, and tries the upright wheel grip a little. Her tilts come in bursts and her taps land a bit off target.
- **Brief (as given):** play at least two full matches flat or in hands and one upright like a wheel; change tilt every 100-150 ms of game time and look at frames often. Focus on: (1) steering in each grip, including toward you and sideways; (2) the countdown, held crooked, wiggled or deliberately tilted and then levelled; (3) whether you can find your own head, read the hop and follow the scores; (4) fun, boredom and replay.
- **Independence:** I read no Tangle source, docs, tests or earlier reports. The app brief `apps/porthole/AGENTS.md` loaded into my context automatically when I worked in the folder. Its one-line Tangle summary says rate control, a neutral taken each round, wheel or hand grip, a one-hop round and first to 10. I did not use it to choose any input. I learned every rule below from the screen.
- **Supplementary QA (separate from first play):** `snap --script` runs in a separate directory for the `ui` geometry dump and a 33 ms step-response capture. These are [`ui-audit-script.txt`](playtest-adult-3/ui-audit-script.txt) and [`step-response-script.txt`](playtest-adult-3/step-response-script.txt). I measured the step response only from rendered pixels: the centroid of the white ring. I did not run `make playtest`, as the brief said not to rebuild under the shared build directory.

## What I played

| # | Grip | Result | Notes |
| --- | --- | --- | --- |
| Match 1 | Flat. Round 2 held crooked (about 15° left and 15° toward me) through the countdown | Lime won 15, Pink 13, Amber 13, **me 0** | I was out first in all 7 rounds: walls twice, pink's line, my own line after a hop, and three rounds where I sat still and drove straight into the wall. |
| Match 2 | Flat; wiggled through one countdown | Lime won 11, Pink 7, **me 6**, Amber 6 | Rounds: +1, 0, +1, **"ROUND TO YOU, 3 FOR YOU"** (I outlasted everyone, under "WALL IN 5"), +1. |
| Match 3 | Upright wheel. One round held 15° crooked until "1" and then levelled | Amber won 12, Pink 6, Lime 5, **me 1** | The wheel steering worked; I crashed from slow reactions and once from the level-out turn. |
| Match 4 | Flat, then held at 45° in two hands | Left part-way with Hold to leave | Used for the double-tap hop, the home button and the 45° hold. |

Probes: a tap on PLAY's edge (hit) and just below it (ignored); a tap on AGAIN's lower-left (hit); a quick tap on the house during play, which showed "HOLD TO LEAVE" and did not hop; a hold of about 0.7 s (left to the launcher on Tangle's page); a re-entry (title screen, no resume); a double-tap hop (one hop, "HOP USED"); taps while out (nothing happens, no skip); the house on the title and end screens (one tap leaves); a 45° hold.

## Answers to the brief

### 1. Steering in each grip

- **Flat:** the trail turns toward the side you tip down, in screen terms, whichever way it is heading. Tipping right turned a south-heading trail east ([04](playtest-adult-3/04_flat_tilt_right_turns_east.png)), and tipping the top down turned an east-heading trail north. Once I saw it, it felt like rolling a marble, and nothing felt backwards, toward me or sideways. Level and still, the trail goes straight. Step response from pixels: the turn starts about 70-100 ms after a tilt of about 24°, runs at roughly 190°/s, and carries on about 130 ms after levelling. That is responsive, not mushy. The speed is about 26 logical px/s, so the arena is about 6 s across.
- **Upright wheel:** turning the wheel clockwise turns the trail clockwise. With the trail coming toward me, wheel right sent it to the **screen-left**, which is the car's own right ([18](playtest-adult-3/18_wheel_right_turns_clockwise.png)). Going away, wheel right is screen-right. Nadia got this in one try because the trail turns the same way as the board. A player who thinks in screen directions would be surprised once when the trail is heading down. Not a defect, but the two grips use different mental models (tip toward a place vs. rotate the heading), and nothing on screen says which one is active.
- **45° in two hands:** turning in the screen's plane turned the trail clockwise, the same as the wheel ([22](playtest-adult-3/22_45deg_hold_head_in_hud.png)). I could not confirm from the screen which model a 45° hold uses. I list it as a gap.

### 2. The countdown

- **Held crooked and steady through it:** the trail went straight while I kept holding crooked. Good.
- **Held crooked, then levelled:** the trail turns, flat and upright alike ([07](playtest-adult-3/07_crooked_hold_then_level_turns.png)). Upright, the level-out turn put me into the wall within a second. The screen says "Hold it like you play, then keep still", so this is by design. But the first-round hint disappears after round 1, and later rounds only say "HOLD STILL". A player who "holds still" in a stiff, careful pose and then relaxes is now steering. See Minor M4.
- **Wiggled:** the "1" waits, its ring vanishing while the board moves ([09](playtest-adult-3/09_wiggle_countdown_waits.png)). Good, it noticed. After about 1.5 s of wiggling the round started anyway. When I then held level and still, the trail **curved for about 1.2 s and then went straight** ([10](playtest-adult-3/10_after_wiggle_level_curves.png)). Recoverable, but the first second is spent fighting a drift the player did not ask for.

### 3. Identity, hop, scores

- **Your head:** the white ring with a direction arrow at the countdown is clear on open ground. It is lost in three places: under the in-arena hint text ("TAP TO HOP", "WALL IN N", "HOP USED", "OUT"), on the score row, and under the house button. See Major 1.
- **Your colour:** the legend's dot for you is cyan, your trail is near-white cyan, and the end table says "YOU". That is fine.
- **Hop:** clear. The ring grows, the trail leaves a gap, and the hint changes to "HOP USED" ([08](playtest-adult-3/08_hop.png)). A double tap spends only one hop. A tap on the house never hops. The hop is short (about 7 px), so it clears a line you meet head on, not one you meet at a glancing angle. I learned that by dying once ([r2](playtest-adult-3/input-trace.txt)), which is fair.
- **Scores while losing:** the chips dim when a trail is out, and the round banner names the winner ("AMBER TAKES IT"). "1 FOR YOU" or "3 FOR YOU" shows only when you scored. A 0 round says nothing about you, which is gentle. I understood "a point for each trail you outlast" after two rounds, from the numbers alone.
- **Match end:** "LIME WINS" with a table and AGAIN ([17](playtest-adult-3/17_match_end.png)) is clear. **"FIRST TO 10" is not the rule:** the match went on at Pink 10 / Amber 10, then 12 / 12, and ended at 15 / 13. See Minor M1.

### 4. Fun, boredom, replay

- **Positive:** the neon look is striking, and the steering is tight once understood. Watching bots box each other in is fun, and the hop is a satisfying save. "WALL IN 5" builds tension. The one round I won ([14](playtest-adult-3/14_round_to_you.png)) was a real moment, and Nadia would play again after that.
- **Friction:** a new player is out first most rounds. In match 1 I scored 0 in 7 rounds, and was often out within 3 s on a start near the rim. Every early out means 7-12 s of spectating, which taps cannot skip, plus about 3 s of banner and 2.5 s of countdown. In match 1 that was roughly 75% of the time watching. **Where Nadia would stop:** after match 1. "0 against 15, and I mostly watched." She would only come back because the steering felt good when she paid attention. Match 2's 6 points and one round win would keep her for another match or two.
- **Natural stopping point:** the end screen waits with AGAIN and the house. Good.

## Findings

### Major

**1. Your head disappears under the in-arena hint text, the score row and the house button**
- **Screen:** `tangle_play`
- **Concern:** overlap / comprehension
- **Issue:** the hint line (logical y 109-117) and the score row (y 132-140) are drawn inside the arena, on top of the trails. Starts often head through them, because the start heading runs along the rim. In match 4 my start at the bottom right drove straight through the chips. When I crashed I could not see the line I hit, or my own head, at the moment I needed it most. The house circle (68,6, 24x24) also hides trails and crashes under it.
- **Repro:** match 2 round 1, step frames `st5`-`st15` in the trace. My head went under "TAP TO HOP" and died on pink's line, which the letters covered ([11](playtest-adult-3/11_tap_to_hop_hides_pink_line.png)). Match 2's winning round: the head sits under "WALL IN 5" / "WALL IN 4" ([12](playtest-adult-3/12_wall_in_text_over_head.png), [13](playtest-adult-3/13_wall_in_text_over_head_2.png)). Match 4: the head is on the pink chip and then on my own cyan dot ([19](playtest-adult-3/19_head_in_score_row.png), [20](playtest-adult-3/20_head_on_own_score_dot.png), [22](playtest-adult-3/22_45deg_hold_head_in_hud.png)).
- **Ask:** keep hint and score text out of play, or draw trails and heads over it (dim the text where a trail passes). At minimum, never draw text over the player's head. Consider starts that point inward, away from the HUD.

### Minor

**M1. "FIRST TO 10" is not what ends the match**
- **Screen:** round banner and match end
- **Concern:** comprehension
- **Issue:** at Pink 10 / Amber 10 the banner said "PINK TAKES IT" with an empty second line, and play went on ([15](playtest-adult-3/15_tie_at_10_banner_blank_line.png)). Scores climbed to 13 / 15 / 13 ([16](playtest-adult-3/16_scores_past_10.png)) before "LIME WINS". From the screen it looks like a sole leader at 10 or more, but nothing says so, and the blank line reads like a missing message.
- **Repro:** match 1, frames `r4_e6`, `m1_w1`-`m1_w9`.
- **Ask:** say it: "TIED AT 10: NEXT ROUND DECIDES", "LEAD TO WIN" or similar.

**M2. Spectating after an early out is long and cannot be skipped**
- **Concern:** boredom / pacing
- **Issue:** out at 3 s means 7-12 s of watching bots, and a tap does nothing ([trace](playtest-adult-3/input-trace.txt), "tap while out"). For a losing beginner, most of a match is watching.
- **Ask:** speed up the rest of the round once the player is out (for example 2-3x with "OUT" visible), or let a tap fast-forward.

**M3. New players are out first almost every round; nothing helps them**
- **Concern:** challenge / onboarding
- **Issue:** 0 points in a 7-round first match. Starts are near the rim with the heading along it, so doing nothing hits the wall in about 3 s. The bots seem to play the same from the first round.
- **Ask:** consider gentler bots in a player's first match or rounds, or starts aimed toward the centre.

**M4. Levelling after a careful countdown hold steers, and later countdowns say only "HOLD STILL"**
- **Concern:** comprehension / recovery
- **Issue:** see 2 above. Upright, it sent me into the wall ([07](playtest-adult-3/07_crooked_hold_then_level_turns.png); match 3 round 2, `w21`-`w33`).
- **Ask:** keep "Hold it like you play" on every countdown, or show a small heading arrow that bends with the tilt during the countdown, so a crooked hold shows before the round starts.

**M5. After a wiggled countdown, a level, still board curves for about 1 s**
- **Concern:** recovery / feedback
- **Issue:** see 2 above ([10](playtest-adult-3/10_after_wiggle_level_curves.png); match 2 round 1, `m2_c`-`m2_o`). It settles on its own, but a player blames themselves.
- **Ask:** if the countdown times out without a still hold, take the neutral from the first still moment of the round, or extend "HOLD STILL".

**M6. The end screen's black panel is a rectangle on the round arena**
- **Concern:** round edge / consistency
- **Issue:** the panel cuts the trails off along straight edges and hides the arena ring, so it looks unfinished on round glass ([17](playtest-adult-3/17_match_end.png)).
- **Ask:** use a round or arena-shaped panel, or dim the whole arena.

### Nit

- **N1:** the arena grows a red arc around its rim late in a round, before any "WALL IN N" text, with no explanation. It reads as a timer only after you have seen the wall warning once ([06](playtest-adult-3/06_round_banner.png)).
- **N2:** bot names mix colours and words (Amber, Lime, Pink). They are readable, since each name is in its own colour.
- **N3:** the `ui` audit logs no hit region for the house on `tangle_title` and `tangle_win`, though one tap leaves (verified). The automated target-size audit cannot see it there. QA note for the owner.
- **N4:** the end table's names and scores are 7 logical px tall (about 2.3 mm). Fine for an adult, small at arm's length upright.

## What worked

- Launcher, caption "Tangle", title "TILT TO STEER / TAP TO HOP ONCE", and one-tap PLAY or AGAIN. Off-target taps outside PLAY are ignored.
- The play-time house needs a hold and says "HOLD TO LEAVE" on a tap, so a hand on the case does not quit. The title and end screens leave with one tap.
- Flat steering is tight and predictable once seen. The wheel steering is intuitive, and the hop and its "HOP USED" state are clear.
- The countdown waits for stillness and shows it with a ring. A steady crooked hold goes straight.
- Round banners ("AMBER TAKES IT", "1 FOR YOU", "ROUND TO YOU") and the end table are clear and kind.

## Gaps

- I did not run `make playtest`, as the brief said not to touch the shared build. No automated FAIL/WARN counts.
- Emulator cadence: I looked at frames every 150-300 ms of game time, slower than a human watching continuously. Some of my crashes are reaction-time artefacts, so the "out first" rate overstates difficulty somewhat. The challenge finding (M3) still holds for the passive and early rounds.
- 45° two-hand hold: the steering model is unconfirmed (one clockwise observation).
- Process restart and resume mid-match: not applicable on screen (nothing is saved; re-entry shows the title). Not tested beyond that.
- Shake, a second finger, and a long press during play were not tried.
- No physical board or real person.

## Verdict

**Needs another pass.** Major 1 (your head, and the lines you crash into, hidden under in-arena text, the score row and the house) caused at least one of my outs and blurs "which head is mine" exactly in the tense moments. Fix it and replay a flat match from a bottom start. M1-M3 are worth addressing in the same pass because they shape a first match. M4-M6 and the nits can be deferred with the stated impact.
