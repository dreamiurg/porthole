# Tangle: source-free first play, grown-up persona

Emulator roleplay only. This is not a study with a real player, and it was not run on a physical board.

## Persona and brief

**Marta** (invented), 38. Plays casual phone games, has never used a console or this device. She holds the round board upright in two hands like a small steering wheel, or flat-ish in her palms on the sofa. She over-tilts at first, sometimes tilts the wrong way, holds the board a little crooked and taps slightly off target.

Dispatch brief, as given by the coordinator:

> Source-free first-play pass of a NEW game, Tangle, in the Porthole emulator. Do NOT read any source under games/tangle/, its docs, tests, or host/test_tangle.cpp: judge only what you see on screen. Persona: "Marta", 38, a grown-up who plays phone games casually [...] Her inputs are imperfect: she over-tilts at first, sometimes tilts the wrong way, holds the board a bit crooked, taps slightly off target. [...] Change tilt often (every 100-300 ms of game time) [...] No dbg, no app shortcut: start with `reset`, `profile Marta 18` (Adult), find Tangle on the launcher and enter through it. Play at least two full matches (first to 5 rounds) naturally, one held like a wheel and one held flat in the hands, including losing rounds. Also try: tilting during the 3-2-1 count, the hop, leaving mid-round and from the title, mis-taps. Also make a kid profile (`profile Kid 8`) and check whether Tangle shows there. Judge above all the TILT FEEL [...] Also: readability of the neon look on the round screen, pacing of rounds, fun/boredom, any confusing screen.

Why a grown-up persona: Tangle does not appear on a kid's (age 8) launcher, so an adult is the audience. `docs/playtesting.md` says the adult exception does not cover games. Because the game is adult-only, I followed the brief anyway and am flagging the conflict for the coordinator.

The tester read no Tangle source, docs, tests or steering notes. The only files read were the shell's `sim.cpp` header (for the sim command grammar) and the `tour` skill. Near the end, the app brief (`apps/porthole/AGENTS.md`) was loaded into context automatically. Its one-line Tangle summary (rate control, a neutral each round, one hop per round) was seen only after every finding below had been recorded.

## Build

- Repo HEAD `0700c1d`, dirty working tree with uncommitted Tangle work.
- `build/host/snap` sha256 prefix `cf03b1e712db132a`. It was the same before and after `make playtest`.
- Driver: raw `--script` runs, replayed deterministically from `reset`. Each step appended about 250-300 ms of tilt, and I picked the next tilt after looking at the frames from the step before. Wheel angle `t` was sent as `tilt 1000·sin t, 1000·cos t, 0`. Flat tip `t` was sent as `tilt 1000·sin t, 0, -1000·cos t`.

## What was played

| Run | Hold | Result |
| --- | --- | --- |
| Match 1 | wheel (upright) | Amber 5, Pink 1, Lime 1, **You 0**. 7 rounds. I placed 2nd or 3rd twice and was first out 5 times. |
| Match 2 (via AGAIN) | flat in palms | Amber 5, Pink 1, Lime 1, **You 0**. 7 rounds. One flat-specific wrong-way crash. |
| Probes | both | Turn rate at 5/10/12/20/60 degrees, crooked hold, wiggle during the count, hop timing, home tap/hold in play, home from the title, leave and re-enter, `skip 120`, `reboot`, kid profile |

Over 14 rounds Marta won no rounds. Amber (orange) won 10 of the 14. Marta's survival per round was about 4 to 9 s.

Input logs: `playtest-adult/input-match1-wheel.txt` (raw sim script) and `playtest-adult/input-match2-flat-chunks.txt` (driver shorthand: `f DEG MS` means tip flat by DEG for MS; it is appended to match 1 plus `tap 82 118`). Repro scripts: `playtest-adult/repro-*.txt`.

## Qualitative assessment

- **Finding and starting it.** Tangle is the unlabeled neon-cross tile on launcher page 3. Marta guessed it from the art. The title is clear: "TILT TO STEER / TAP TO HOP", PLAY. The home icon is at the top.
- **Tilt feel (main question).**
  - Response is immediate: a turn shows within the next frame step.
  - There is a dead zone of about 5 degrees, so a crooked or shaky hand goes straight.
  - Turning is proportional up to about 20 degrees, then caps at about 100 degrees/s (tight loop, radius about 7 logical px). 12 degrees gives a steady circle, radius about 15 px.
  - No drift or re-centering over a 5 s hold.
  - Wheel and flat behave the same, and a 25-degree crooked hold during the count is absorbed.
  - Turn speed is right for a wheel grip. Over-tilting just means maximum turn, which is twitchy but not wild.
  - Going straight while holding still works.
  - Threading gaps is possible, and so is riding beside a trail. Collisions looked fair: the burst is always at a visible contact.
- **Start fairness.** Your snake always starts low, just above the score row, heading left. Holding still reaches the wall in about 2.5 to 3 s. That is enough time once you know which snake is yours and which way it is heading, but the countdown shows neither clearly (see findings). Spawns are the same every round, apart from small jitter.
- **Which way to tilt.** With a wheel grip it is natural: clockwise turns the snake to its right. Held flat, steering is relative to the snake's nose, so when the snake comes toward you, tipping the right edge down sends it to the left of the screen. Marta crashed that way in match 2. Nothing on screen explains this.
- **Neon readability.** Good. There are four distinct hues on near-black. Text is chunky and high-contrast, and the win banner is in the winner's color. Clutter shows at the bottom, where the hint text, the score row and your own spawn share a band about 15 px tall.
- **Pacing.**
  - First count about 3 s, later counts about 1.5 s.
  - Rounds last 5 to 15 s. After you are out you watch the bots for up to about 8 s, then a banner for about 2.5 s.
  - A match takes about 2 to 2.5 minutes.
  - Spectating dominates a losing player's time.
- **Fun or boredom, and where Marta stops.** The first two rounds were intriguing: the hop is satisfying and the trails look great. By round 5 of match 1, at 0 points, it felt like the bots always win. She would try AGAIN once. In match 2 the flat-grip wrong-way crash plus continued losses would make her stop around round 3 or 4. I kept playing only to cover the brief. No round win in 14 means the persona gets no reward at all.
- **Caveat on difficulty.** I steered from still frames 250-300 ms apart. A real hand with live motion should do better. The repeated 0-5 losses and Amber's 10 of 14 wins still deserve a real-time or human check before the bot level is accepted.

## Findings (prioritized)

### Major

1. **Countdown: tilting during "3-2-1" sets a wrong neutral, and the snake then spins on its own.**
   - **Screen:** `tangle_count`, then `tangle_play`.
   - **Concern:** recovery / comprehension. "TILT TO TURN" is printed on the countdown itself, which invites trying it.
   - **Detail:** Neutral seems to be sampled in the middle of the count, not at GO. Tilt -30 degrees for the first 2.0 s and then upright for the last 1.0 s, and the snake loops at full rate and dies in about 2 s. Tilt for only the first 1.0 s, and it goes straight. Nothing shows the captured "straight".
   - **Repro:** `docs/tangle/playtest-adult/repro-countdown-tilt.txt`.
   - **Screenshot:** `docs/tangle/playtest-adult/03-countdown-wiggle-spin.png`.
   - **Suggestion:** capture at GO (average of the last 300 ms) or reject a moving board, and show a live "straight" indicator during the count.
2. **A second hop is silently ignored, and nothing shows whether the hop is used.** (Disclosure: after this finding was recorded, the app brief, loaded into my context automatically, says the game gives "the round's one hop". The one-per-round limit is by design. The finding stands as a feedback and comprehension problem: nothing on screen says "one hop per round" or shows it is used.)
   - **Screen:** `tangle_play`.
   - **Concern:** feedback / recovery.
   - **Detail:** After the first hop, taps 0.8 to 4.9 s later do nothing: no ring and no gap. The snake head looks the same whether a hop is available or not. A tap at 4.4 s works if no hop was used before it. Marta taps at the critical moment, nothing happens, and she crashes without knowing why.
   - **Repro:** `docs/tangle/playtest-adult/repro-second-hop.txt`. Hop at 0.3 s, steer 12 degrees, tap at about 4.4 s, no hop, crash on her own loop.
   - **Screenshot:** sim output `build/host/tangle_hop2_ignored.bmp` and `tangle_hop2_after.bmp`. These are not in the 6-shot set.
3. **Flat grip: steering is relative to the nose, and nothing explains it.**
   - **Screen:** `tangle_play`.
   - **Concern:** comprehension.
   - **Detail:** When the snake heads down the screen, tipping the right edge down turns it toward screen-left. The text "HOLD IT LIKE YOU PLAY / TILT TO TURN" doesn't say the turn follows the snake's nose. It caused a wrong-way crash in match 2, round 1.
   - **Repro:** flat grip (`tilt 0 0 -1000` during the count), tip 12 degrees for about 4 s until heading down, then tip right 25 degrees.
   - **Screenshot:** `docs/tangle/playtest-adult/04-flat-heading-down-tip-right.png`.
   - **Suggestion:** a one-time wheel or arrow diagram, or an on-head left/right cue.
4. **Challenge: a first-timer can't win, and there is nothing for doing well.**
   - **Screen:** match flow.
   - **Concern:** challenge / boredom.
   - **Detail:** 0 of 14 rounds won. The bots survive by spiralling. Outlasting two bots earns nothing. There is no difficulty choice, and Amber won 10 of 14 rounds, which suggests a spawn or AI imbalance.
   - **Repro:** `docs/tangle/playtest-adult/input-match1-wheel.txt`.
   - **Screenshot:** `docs/tangle/playtest-adult/06-match-end.png`.
   - **Caveat:** still-frame control (see above). Needs a real-time check.

### Minor

5. **You don't know which snake is yours, or which way it will go, until it moves.**
   - **Screen:** `tangle_count`.
   - **Concern:** comprehension.
   - **Detail:** In round 1 your cyan start ring sits on the instruction panel's bottom rule, partly hidden. There is no heading arrow and no "YOU" label. "YOU" first appears on the match-end screen.
   - **Repro:** tap PLAY, snap at 300 ms.
   - **Screenshot:** `docs/tangle/playtest-adult/02-countdown-start-hidden.png`.
6. **Your spawn lane overlaps the HUD.**
   - **Screen:** `tangle_play`.
   - **Concern:** overlap.
   - **Detail:** The spawn is about 5 px above the score row, and "TAP TO HOP" sits right above it. Your head and trail draw through the hint and the score digits at the most important moment, the first second.
   - **Repro:** flat grip, tip -20 degrees from GO.
   - **Screenshot:** `docs/tangle/playtest-adult/05-loop-over-score-row.png` (also visible in 03).
7. **Home in play needs a hold of about 0.5 s; a tap does nothing and there is no hint.**
   - **Screen:** `tangle_play`.
   - **Concern:** consistency / feedback.
   - **Detail:** On the title a tap exits. In play, a fill arc appears only once you are already holding. It is a good guard against hop taps, but Marta taps two or three times first.
   - **Repro:** `tap 80 18` mid-round keeps `tangle_play`; `hold 80 18` goes to the launcher.
   - **Screenshot:** none saved; sim `build/host/hA.bmp` (arc while holding).
8. **Spectating after you are out is long, and ">>" next to OUT looks tappable but does nothing visible.**
   - **Screen:** `tangle_play`, after a crash.
   - **Concern:** pacing.
   - **Repro:** crash early, then `tap 100 113` on ">>". The round continues for about 1 to 8 s.
   - **Screenshot:** `docs/tangle/playtest-adult/03-countdown-wiggle-spin.png` shows the OUT ">>" label.

### Nit

9. **Text boxes hide the background trails.**
   - **Screen:** title and win screens.
   - **Concern:** consistency.
   - **Detail:** Opaque black boxes behind the text cut off the attract-mode trails, so the snakes vanish behind invisible rectangles.
   - **Screenshot:** `docs/tangle/playtest-adult/01-title.png`, `06-match-end.png`.
10. **Leaving mid-match, or a reboot, drops the match.** Re-entering goes to the title. This is acceptable for an arcade game, and no one is punished.
    - **Repro:** `hold 80 18` mid-round, then tap the Tangle tile; the screen is `tangle_title`.
11. **The crash burst draws over the "OUT ›" label** when you die near the bottom.
    - **Screenshot:** `03-countdown-wiggle-spin.png`.
12. **Launcher (shell, not Tangle).** The tile has no name. A second page-arrow tap within about 400 ms of the first is dropped.
    - **Repro:** `tap 96 135; wait 400; tap 96 135` stays on page 2.

## Gesture and interruption matrix

| Input or event | Result |
| --- | --- |
| Tap PLAY or AGAIN | Starts a match |
| Tap home on the title | Launcher |
| Tap home in play | Ignored (finding 7) |
| Hold home in play | Launcher after about 0.5 s, with a fill arc |
| Tap during the count | No visible effect |
| Tilt during the count | Wrong neutral (finding 1) |
| Double tap to hop | One hop |
| Repeat hop within 4.9 s | Ignored (finding 2) |
| Crooked hold of 25 degrees | Absorbed |
| `skip 120` mid-round | No stale state |
| `reboot` mid-round | Profile picker; match lost |
| Leave and re-enter | Title; match lost |
| Kid profile, age 8 | Tangle hidden |

**Gaps (not tested):**
- Long-press during play (the probe was inconclusive because the snake was already out).
- Drag off a button.
- Real-time continuous steering.
- Real accelerometer noise on the board.
- Sound.

## Automated suite

`make -C apps/porthole playtest` ran 126 of 126 scenarios, all PASS, with 0 UI FAIL and 0 UI WARN. That includes `e1_tangle_play` (19 checks). I read the report in full. Tangle has no entries in the UI findings or in the pixel-art table.

## Judgment

**Needs another pass.**
- Findings 1-3 are fixable feel and clarity defects.
- Finding 4 needs a real-time or human check of bot strength.
- After fixes, replay the countdown, hop, flat-grip and full-match flows. A fresh source-free tester should do it, because this tester now has hop and calibration timings in mind.

**Suggested brief improvements:** state whether a real-time driver is available, because still-frame steering biases difficulty upward. Ask for a "best effort" round alongside the naive persona, to separate control limits from bot strength.
