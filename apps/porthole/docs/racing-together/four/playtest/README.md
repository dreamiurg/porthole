# Rally "race with friends", four boards: source-free first play (emulator only)

Emulator roleplay by an AI playtester, not a study with real children and not a test on physical
boards. Four headless sims on one machine stood in for four Portholes in one room.

## Build and setup

- Binary: `snap` from build `c065ffc`, sha256 `974e5c66ae445264410dea4de86d31ec84ea34adc3339e355c6642359d2a68d5` (supplied; not rebuilt).
- Four copies, `snap --serve --fresh`, each in its own empty working dir, paired over UDP on 127.0.0.1.
  Driver: `inputs/driver.py` (one daemon holding the four sims; every command is logged with the sim time
  in `inputs/log.txt.gz`; `tick N` advances all four in step, 66 ms each, A, B, C, D in turn).
- Steering: `inputs/rally4_drive.py` tilts a board toward the grey road it sees in its own rendered frame
  (centre of road pixels on one row), a stand-in for a kid's eyes and hands. A "sloppy" setting
  (low gain, re-steer only every 6th look) played Sam when he was meant to finish last.
- Profiles: A = Sam, B = Zoe, C = Kai, D = Mia, all age 7, made with `do profile <Name> 7`. All four
  got the same default dog face (a fixture limit, see Gaps).
- Wall clock of play: 05:58-06:22 UTC on 2026-12-09.

### Source-free disclosure

No source, design docs, tests, git history or earlier playtest reports were opened. One leak: the
runtime brief `apps/porthole/AGENTS.md` (auto-loaded into the agent's context, not opened by choice)
describes the shared lobby in one sentence (four boards, a 5 s gather, a 3 s silence drop, host
election). I did not use it to choose moves; every timing below was measured from frames.
I also read `docs/playtesting.md` (process only).

### Contamination notice (coordinator message mid-run)

The coordinator reported stray sims on the same UDP ports "between about 06:05 and 06:15 UTC".
Screenshots 01-40 were taken 05:59-06:04 (before the window). 41-61 fall inside it. In those frames
I saw nothing strange: no extra face, no party I did not make, every member count matched the boards
I had tapped in. A watcher (`inputs/foreign_sims.log`, sampled every 2 s from 06:05) saw no other
`snap` process in this sandbox (only a compile of `host/sim.cpp` at 06:09). To be safe, the two
findings first seen in the window (slide-off Go, 30 s left-out wait) were replayed after 06:15:
see "Replay after the window". Treat 41-61 as possibly contaminated but consistent.

## Persona and brief (verbatim, as dispatched)

Sam, age 7, reads short words and simple sentences slowly, plays tablet racing games, has three friends
next to him each with their own board. Impatient with waiting more than ~10 s, taps hard and slightly
off-centre, sometimes double-taps when nothing seems to happen, sometimes lets the board go flat on the table.

What to try (in your own order, following curiosity):
1. Find friends: with all four on the racing game's first screen, can Sam tell his friends are there and how to race with them? Get all four into one race.
2. Join late: one friend taps in last, near the end of whatever wait there is.
3. Back out: a kid taps in and then changes their mind before the race; also a kid leaves mid-race (via whatever pause/menu exists) and the rest carry on.
4. Lose the grip: during a race, lay board A flat for a few seconds, then pick it up again.
5. Finish last: Sam finishes the race last among the kids. How does that feel?
6. Left out: at least once, one kid never gets ready on the steering/"ready" page while the others are ready; wait it out (over 30 s) and see what each kid sees.
7. Race again with the same friends from the results.
Also: offset taps around every button you use, double taps, a hold slid off before release, and input during screen changes.

(Setup and protocol paragraphs of the brief are summarised under "Build and setup".)

## Paths played (in order)

Screenshot note (2026-12-09, round 2): to keep the folder under ~2 MB, round-1 PNGs were pruned to the
ones cited for findings. Shot numbers in this narrative that no longer have a file were deleted; the
exact inputs that produced them are in `inputs/log.txt.gz`.


1. Launcher page 1 -> arrow -> red-car tile (Rally) on all four (`01`-`03`).
2. Track cards: a "Race!" pill with three friends' faces at the top (`03`). Sam tapped it off-centre:
   "In!", his face bright, three dim (`04`). Friends' pills started pulsing green (`p1-p4` in log, `07`).
3. Zoe double-tapped "Race!" (132 ms apart): she ended up NOT in, no message (`06`, `07`). A single tap
   later worked: "In! Go in 5" (`08`).
4. Kai tapped in: "Go in 3" on A/B but "Go in 5" on C at the same moment (`09`).
5. Mia tapped in late, at "Go in 2" (`10`): all four locked at once (`11`), on Desert Canyon, a track
   nobody chose.
6. "Hold like a wheel" page: "Hold it steady" bar, then "Ready! Turn to test" (`12`). A board flat or
   sideways says "Lift it up" (`13`). Upright, turning moved the car on the strip (`16`).
7. Sam, Zoe, Kai tapped Go; Mia never did (`17`, `18`). A/B/C showed "Waiting for Mia..." with no
   timer for 30 s (`19`); then the race started without her, Mia was dropped to the track cards with
   "They started. Join the next race!", and the racers got "Mia left" (`20`).
8. Race 1, Desert Canyon (`21`, `22`). Friends' dog faces float over their cars and next to the place.
9. Sam laid the board flat ~4 s: instant pause card titled "Hold like a wheel" (`23`, `24`); the
   others saw "Sam paused" over their HUD. Picked up: "Paused" card, needs Resume (`25`). Resume ->
   "Ready" banner, race continues (`27`, `28`).
10. Kai held "II Hold" -> pause card -> Tracks -> "Pick a new track? This race ends." (`30`-`32`).
    He sat on that card ~35 s: the race froze for Sam and Zoe the whole time ("Kai paused"), taps did
    nothing (`33`-`37`). Kai tapped Yes: "Kai left. Keep racing!" for the others (`38`, `39`).
11. Sloppy Sam finished last of the kids: "Finished! 3rd Zoe 1:34.6 / 4th You 1:36.1 / Kai left /
    +2 stars Races together: 1" with Again, Tracks, Home (`40`).
12. Sam tapped Again: straight to the wheel page; Zoe saw "Sam wants again!" (`41`); her double tap on
    Again went in once, no accidental Go (`42`).
13. Slide-off probe: Sam pressed Go, slid 26 px to the centre, let go: counted as Go ("ok") (`43`).
14. Zoe tapped Back on the wheel page: the two-kid group dissolved, Sam was sent to the cards with
    "Zoe left" (`44`).
15. Curious Sam tapped Snow Track: solo "How to race" card (steer, boosts and rockets, 3 laps, hold 1/3
    to pause) that the together path had never shown (`45`). Back (`46`).
16. All four into one race again: Kai tapped in and out (worked, `47`, `48`), Mia in, Kai back in (`49`):
    Snow Track (Sam's last solo pick, shown to everyone with no explanation).
17. Race 2 with four (`50`, `51`); Mia left via Hold -> Home -> "Go home? This race ends." -> Yes (`52`):
    "Mia left. Keep racing!" (`53`). Finish: 2nd Zoe, 3rd Sam, 4th Kai, Mia left, Races together: 2 (`54`).
18. Mia reopened Rally; Sam, Zoe, Kai tapped Again: rematch of three; Mia's cards show "RALLY Pick a
    track", no sign of the rematch (`55`).
19. Left out, timed: Sam and Zoe ready, Kai never. Race started at 30-32 s, Kai dropped (`56`-`58`).
20. Offset taps around the Race! pill (left, right, just below): none activated anything (`59`-`61`).

## First voluntary stopping point

Sam would most likely have quit (or thrown the board down to shout at Kai) in step 10: a race frozen
for about 35 s because one friend sat on a confirm card, with nothing on his screen to do or to tell
him how long. The first stop he would choose happily is the results card after race 1 ("+2 stars"),
and the Again button pulls him back in: he would have raced again. Everything after race 2 was coverage.

## Findings

### Blocker
None.

### Major

**M1. One kid on the pause/confirm cards freezes everyone's race, with no limit and no way on.**
- Screen: race_play (others) / pause and "Pick a new track?" confirm (leaver).
- Concern: pacing, recovery.
- Repro: four in a race; on C hold "II Hold" (logical 42,45), tap Tracks (50,110), then do nothing.
  A and B freeze under "Kai paused" for as long as C waits (measured ~35 s, `33`-`37`); taps on A do
  nothing. Only when C taps Yes do they get "Kai left. Keep racing!". (Laying a board flat does the same
  for the whole room, `24`.)
- Screenshots: `33_C_yes_A.png`, `35_wait12s_A.png`, `36_wait32s_A.png`, `37_A_tap_frozen_A.png`.
- Impact: the persona's patience is ~10 s; a friend reading "This race ends." slowly, or wandering off,
  stalls the room. Suggest: the race goes on for the others after a few seconds (the paused car parks
  or drops back), or a visible countdown then "Keep racing".

**M2. "Left out": 30 s of a static "Waiting for Kai..." with no timer; the kid not ready gets no nudge.**
- Screen: race_calibrate.
- Concern: pacing, comprehension.
- Repro: two or more in a party; all but one tap Go. Ready kids see "Waiting for <name>..." and a
  greyed Go for 30-32 s, then the race starts and the missing kid is sent to the cards with
  "They started. Join the next race!" and the others see "<name> left" (she did not leave).
  The missing kid's screen still says "Ready! Turn to test" with nothing saying friends are waiting.
- Screenshots: `19_wait10s_A.png` / `_D.png`, `57_C_notready_20s_A.png` / `_C.png`, `20_wait30s_D.png`.
- Impact: three times the persona's patience with no sign anything will happen; Sam would tap Back
  and break the party. Suggest: a visible countdown on the waiting boards, "Friends are waiting! Tap Go"
  (or a pulsing Go) on the late board, and a shorter wait.

### Minor

**m1. A quick double tap on "Race!" cancels itself, silently.**
- Screen: race_tracks (lobby pill). Concern: feedback, recovery.
- Repro: on B tap (75,22), tick 2 (132 ms), tap (77,24): B stays out, no "In!" ever shows, others never
  see B (`06_B_doubletap_*.png`, `07_B_dt_1s_*.png`). A later single tap works (`08`).
- The persona double-taps when unsure; tap-in and tap-out on the same spot within a fraction of a
  second should not undo each other (the Again button already ignores the second tap, `42`).

**m2. Friends cannot see who is already in, or the countdown, until they join.**
- Screen: race_tracks. Concern: comprehension.
- Repro: Sam taps Race!. Zoe's pill only pulses green with three equal faces (`05_after_1s_B.png`,
  `07_B_dt_1s_B.png`); the "Go in N" count shows only to kids already in (`09_C_in_D.png`). Mia nearly
  missed race 1 without knowing it was leaving.

**m3. Pressing Go and sliding off before release still readies.**
- Screen: race_calibrate. Concern: accidental activation.
- Repro: A `down 106 124`, tick 8, `move 100 100`, `move 80 80`, `up`: A shows "ok" / "Waiting for Zoe"
  (`43_A_slideoff_A.png`). Replayed after 06:15 (see below).

**m4. The together path skips "How to race".**
- Screens: lobby -> race_calibrate -> race_play. Concern: comprehension.
- A first-time kid who only races together never sees "Finish 3 laps" or "Hold 1/3 at the top to pause"
  (shown only on the solo path, `45_A_snow_A.png`). The HUD's "II Hold" is the only hint.

**m5. Nobody picks the track; it just appears.**
- Screen: race_calibrate. Concern: meaningful choice, comprehension.
- Race 1 was Desert Canyon with no card tapped (`11`); race 2 was Snow Track because Sam had once
  opened Snow Track solo (`49`). Kids tapping a card in the lobby start a solo race instead (`45`).

**m6. "Mia left" when Mia was dropped for not being ready.**
- Screen: race_play. Concern: feedback.
- `20_wait30s_A.png` says "Mia left" though she never chose to leave; her own screen says "They started".

**m7. Lobby countdown differs between boards.**
- Screen: race_tracks. Concern: consistency.
- Same instant: A/B "In! Go in 3", C "In! Go in 5" (`09_C_in_*.png`).

**m8. Zoe tapping Back on the wheel page sends Sam back to the track cards.**
- Screen: race_calibrate -> race_tracks. Concern: recovery.
- In a two-kid rematch, Zoe's Back dissolves the party and Sam, already "ok", is kicked to the cards
  with "Zoe left" (`44_B_back_A.png`). He must tap Race! again and wait again.

**m9. A kid who left cannot join the rematch.**
- Screen: race_tracks. Concern: recovery.
- Mia back in Rally sees "RALLY Pick a track", nothing about her friends' Again (`55_again_all_D.png`).

**m10. While any party is racing, the other kids in the room cannot start their own.**
- Screen: race_tracks. Concern: recovery, feedback.
- Repro: A and B racing (race 3); on C tap Race! (80,22): no "In!", the line "They started. Join the
  next race!" appears; same on D (`R3_C_in_C.png`, `R4_D_in_C.png`, `R4_D_in_D.png`). After A and B
  left the race, C's tap gave "In!" at once (`R6_C_in_after_C.png`).
- The pill still shows the other free kid's face and pulses as if inviting; Kai and Mia would wait up
  to ~2 min for a race they are not in. Not clear whether this is intended; if it is, the pill should
  say so before the tap.

### Nit

- n1. The "<name> paused" banner covers the HUD's neighbour face (`32_C_left_A.png`).
- n2. Results list only kids' places (3rd, 4th); "who was 1st?" is unanswered (`40`).
- n3. The flat-board pause card is titled "Hold like a wheel" while flat, "Paused" once picked up
  (`23` vs `25`): good hint, but it does not resume by itself when picked up.
- n4. A tap on "II Hold" does nothing visible (`30_C_tap_hold_C.png`); the label says Hold, but a hint
  on a short tap would help the persona.

## Qualitative assessment

- **Goal and actions recognised?** Mostly. The "Race!" pill with friends' faces at the top is
  the most attractive thing on the cards, and tapping it says "In!" with Sam's face lit (`04`).
  Friends' pills pulse, which reads as "something is happening". Weak: Sam cannot tell which face is
  who (faces only; names show only in "Waiting for Zoe..." and on results), cannot see who is in,
  and the countdown appears only after joining.
- **Reading load.** Low and fair for a 7-year-old: "Race!", "In! Go in 5", "Hold like a wheel",
  "Ready! Turn to test", "Waiting for Mia...", "Kai left. Keep racing!", "Finished!". "Pick a new
  track? This race ends." is the hardest and the slowest card, and it is the one that froze the room.
- **Pictures carry it?** Yes on the steering page (the car slides as you turn, `16`) and in the race
  (faces above friends' cars, the face ahead/behind next to the place). The track choice is invisible.
- **Waits.** Lobby: 5 s count, fine. Lock at four: instant, good (late joiner at "Go in 2" made it).
  Steering page: as long as the slowest kid, up to ~30 s static (M2). Pause: unlimited (M1).
  Race: 1:35-1:56 for three laps, right for this age.
- **Fun.** Racing next to friends' faces, passing them, "+2 stars Races together: 2" and "Sam wants
  again!" are the best moments. Finishing last felt fine: "4th You" in yellow, the same +2 stars, no
  red, no "lost" (`40`). Again is one tap and the friend sees the invite.
- **Frustration.** The two waits above; the silent double-tap cancel; being bounced to the cards by
  a friend's Back.
- **Recovery.** Laying the board flat pauses at once and nothing is lost; Resume gives a "Ready" beat
  before driving (good). Leaving mid-race is handled cleanly for the others ("Keep racing!"). Back
  exists on every screen visited.

## Input / gesture / interruption matrix

| Input | Where | Result |
| --- | --- | --- |
| Off-centre tap (4-8 px) | Race!, Go, Again, Tracks, Yes, Home, launcher tiles | works |
| Tap just outside Race! (left, right, below) | race_tracks | nothing, correct (`59`-`61`) |
| Double tap 132 ms | Race! | cancels itself, silent (m1) |
| Double tap | Again | one action, no accidental Go (`42`) |
| Hold slid off before release | Go | still activates (m3) |
| Tap within ~0.4 s of a screen change | "Pick a new track?" Yes | my first two tries missed the button itself (my coordinates), not a gate; gate behaviour untested |
| Short tap on "II Hold" | race | nothing (by design; n4) |
| 1 s hold on "II Hold" | race | pause card |
| Board flat ~4 s mid-race | race | pause for everyone, "Sam paused"; manual Resume |
| Board sideways on wheel page | race_calibrate | "Lift it up" |
| Tap on frozen race | race (other kid paused) | nothing (M1) |
| Leave mid-race via Tracks / Home | race | others "X left. Keep racing!" |
| Back on wheel page | race_calibrate | party dissolves for a 2-kid group (m8) |
| Tap in, tap out | lobby | works, others see the face dim |
| Late join at "Go in 2" | lobby | locks at once with four |
| Never ready | race_calibrate | dropped after 30-32 s (M2) |
| Process restart / reboot mid-party | - | NOT TESTED |
| Board unticked (frozen sim) mid-race | - | NOT TESTED |
| Leave-and-reopen Rally mid-race | - | NOT TESTED (Mia reopened only after the race) |

## Replay after the window (06:15-06:16 UTC, no other sims seen)

- m1 (double tap on Race! cancels itself): replayed on D, D stayed out (`R7_D_doubletap_D.png`). Confirmed.
- m3 (Go pressed and slid off still readies): replayed on A, "ok" shown (`R8_A_slideoff_A.png`). Confirmed.
- M2 (left out): four in, D never ready; the race started 28-30 s after the others were ready and D was
  sent to the cards (`R9_D_notready_20s_*.png`, `R10_after_*.png`). Confirmed.
- New, found while setting up the replay (m10): while Sam and Zoe were still racing, Kai and Mia could
  not start a party of their own (`R3_C_in_C.png`, `R4_D_in_*.png`). The first double-tap replay attempt
  (`R1_D_doubletap_*`) was in this state and is not evidence for m1.

## Gaps

- All four profiles had the same face, so "which dog is Zoe?" was untestable with different faces;
  with real kids picking different faces m2 shrinks, but two kids can still pick the same one.
- Steering was a pixel-reading autopilot, not hand-like tilt noise; tilt over/under-correction and
  boosts/rockets in a party were not exercised.
- No process restart, no frozen (unticked) board, no three-board-only race from cold, no radio loss.
- Night Run and Industrial Ruins not raced together; Car and Rivals settings untouched.
- Emulator only: UDP on localhost, not ESP-NOW; no physical boards, no real children.

## Round 2: build a89b4b2 (retest)

- Binary: `snap2`, commit `a89b4b2`, sha256 `fabec9ef0214ea4b675592cd8b9607b3026fa709b6f7acd0c0787d5e89c5c32e`
  (supplied, not rebuilt). Same persona, brief, protocol, fresh profiles (Sam, Zoe, Kai, Mia, age 7),
  entry through the launcher. `inputs/driver.py` now takes the binary from `SNAP=`; the round-2 commands
  follow the line `# ROUND 2` in `inputs/log.txt.gz`. No other sims ran (coordinator's word; nothing odd seen).
- The coordinator listed what changed before I played; I judged each from frames, not from that list.
  Not retested on purpose (unchanged by design or later work): m3, m4, m5, m7, m8, m9, m10.

### Retest results

| Finding | Round 2 | Evidence |
| --- | --- | --- |
| M1 pause freezes everyone | **Fixed (now a ~10 s hold).** Kai on "Pick a new track? This race ends." froze Sam and Zoe for about 10 s, then "Ready" and their race went on while Kai still sat on the card. Same cap for Zoe laying her board flat. Kai then tapped No, then Resume: "Ready", he raced on from behind and won. | `R2_08_C_confirm_C`, `R2_09_t12_A` (racing again), `R2_14_Bflat_t12_A`, `R2_13_C_back_C`, `R2_17_results1_A` |
| M2 left out, static 30 s wait | **Fixed enough (now Minor).** As soon as 3 were ready, every ready board read "Waiting for Mia 30" counting down, and Mia's read "Friends are ready! 30" in yellow over "Ready! Turn to test". The wait is still 30 s (race started at ~31 s), which is three times Sam's patience, but he can now see it will end, and Mia is told. | `R2_04_three_ready_A`, `R2_04_three_ready_D`, `R2_05_wait5s_D` |
| m1 double tap on Race! cancels | **Fixed.** Sam's double tap (132 ms) left him "In!". A deliberate second tap ~1 s later still takes him out. | `R2_01_A_doubletap_A`, `R2_02_A_tapout_A` |
| m6 "left" for a kid not ready | **Fixed.** Racers see "Mia is not ready"; Mia sees "They started. Join the next race!". | `R2_06_dropped_A`, `R2_06_dropped_D` |

### Fresh race of four and rematch

All four back to the cards, tapped in (Mia first), locked, all Go: a full three-lap race of four
(results consistent on every board: 2nd Mia, 3rd Kai, 4th Zoe, 5th Sam, +2 stars, `R2_21_results4_A`).
Sam double-tapped Again: one action, straight to the wheel page, Zoe saw "Sam wants again!"
(`R2_22_A_again_B`); all four tapped Again, one party of four, all Go, the rematch raced (`R2_23_rematch4_A`,
`R2_24_rematch_racing_A`).

### New or remaining observations (round 2)

- **Minor, M2 residue:** the not-ready wait is still 30 s. With the count it is bearable, but for this
  persona 15 s would match patience better. The bare "30" after "Waiting for Mia" has no "s"; a 7-year-old
  reads it as a countdown, fine.
- **Minor, M1 residue:** during the ~10 s hold the frozen boards still show only "Kai paused", with no count
  or "racing again soon", so Sam does not know it will end. Shorter than his patience, so not Major.
- **Nit:** "Mia is not ready" appears after the race has started; "Mia is not racing" would be truer.
- Nothing new broke: no stuck screen, every board agreed on results, the double tap on Again did not
  reach Go or Back on the next screen.

### Round 2 verdict

**Ready**, with the Minor and Nit items above and the round-1 Minors left by design (m3, m4, m5, m7,
m8, m9, m10) for the coordinator to accept. No Blocker or Major remains on this build. Still emulator
only: no physical boards, no ESP-NOW, no real children; process restart and a frozen board remain gaps.

## Resolutions after round 2 (implementer)

- Minor "no count during the 10 s hold": the boards held by a pause now show "Go again in N" under "<Name> paused"
  (commit after a89b4b2). Checked by `pauseCapped` in `host/test_racing_together.cpp` and the implementer's own run;
  not replayed by the playtester.
- Minor "the not-ready wait is 30 s": kept. 30 s is the approved design's number; the countdown and the nudge now say
  what is happening. Revisit with real kids on the four-board test.
- Nit "is not ready" after the start: kept, the approved mockup's wording.
- m3, m4, m5, m7, m8, m9, m10: by design or later work (no rejoin, track = first kid in's last track, no How to race
  together); listed in the report to the Rally lead.
