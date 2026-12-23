# Rally together, what each kid is told: independent playtest

**Verdict after round 3: READY.** The Major is fixed; no Blocker or Major is left, some Minors are open. See [Round 2](#round-2) and [Round 3](#round-3).

Everything from here to Round 2 is the first round, on the build before the fixes.

**Round 1: NEEDS ANOTHER PASS** against `docs/playtesting.md`: no Blocker, one Major, six Minors, two Nits. The Major is not new: the older build
does the same. The pages this build changed are better in every situation played: who left, whose track, how to hold the board, who is paused, who is racing.

Emulator roleplay by an agent. Not a test with real children, real radios or a physical board.

## Setup

| | |
| --- | --- |
| Build | frozen headless sim, sha256 `9ca8b5f230ab2681acb1e63bc5ff3c3bed10ca3557ef7d19538d3f816851d090` |
| Older build, for comparison only | the final build of [the previous record](../../late-host/playtest/README.md), sha256 `b7a1085a9f2c6850d3811d87a06471217c4c47c4e9fd1f9fdd22c1a17f291537` |
| Personas (invented) | Pim, 7, reads short words slowly, impatient, taps again. Oki, 9, reads well, wanders off. Juno, 6, hardly reads, looks at the pictures. Bo, 8, only makes up the fourth board. Imprecise fingers |
| Goal | "We're in the same room, each with a board. Race each other in Rally, then again, then stop." |
| Brief | On 2 to 4 boards: a first visit in four ways; a friend who walks away before the start; a board flat on the table before the race; kids who last played different tracks; leaving mid-race; a board laid down while a friend is on Results; Again against Tracks; four boards to a rematch. Then follow curiosity. Does each kid know what is happening, do boards contradict each other, is anyone stuck, is text cut or overlapping? What the screens should say was not told |
| Fixture | Profiles made by script. No race before the first visit, except where the table says so |

**Method.** Sims in a private network namespace, advanced together 33 ms at a time, driven by touch and tilt from the launcher. Pictures were judged at native size: most of the 147, at least one from every step; near-identical ones in a series were skipped.
`dbg lastlap` ended most races sooner, so those times mean nothing; `natural_race` is three whole laps without it. No other `dbg`, no state
queries. No game source, tests, diffs or Rally's own brief were read. The app's general brief and earlier playtest records were in context,
so this is weak evidence of first-time comprehension.

**Replay.** `SNAP=... WORK=... unshare -n inputs/messages_repro.py`, or with scenario names. Two full runs in fresh processes gave the same 147
pictures, byte for byte. Round 2 changed the script: Round 2 says how. Pictures show the boards side by side, the first switched on at the left.

## What happened

| Situation | What the boards say | Good? |
| --- | --- | --- |
| New kids open Rally together (`first_together`) | Both on the track cards, each with the other's face on Race! | Yes, but see finding 6 |
| Oki opens it while new Pim sits on "Turn to start" (`first_late`) | Pim's page turns into the cards; both have Race! (older build: both stay on "Turn to start", apart) | Yes |
| New Oki beside Pim, who has raced and is on the cards (`first_beside_cards`) | Both have Race! | Yes |
| New and alone (`first_alone`) | "Turn to steer. It drives itself.", then a normal solo race and its results | Yes |
| New Oki while Pim races alone (`first_while_racing`) | Oki gets the solo first page. When Pim comes to the cards, both have Race! | Yes |
| Oki walks off by the sign (`walks_off`) | On the cards, about 3 s later: "Race is off: Oki left". On the wheel page, at once: "Oki left the race", and both have Race! again | Yes |
| Oki's board flat before the race (`keeps_it_flat`) | "Pim is ready! Hold like a wheel" against "Waiting for Oki...". Picked up, it starts | Yes |
| Pim last on Snow Track, Oki on Night Run (`tracks`) | The first to tap Race! brings the track: a small face beside its name on every board. Still so after leaving Rally. (`track_1_page`) | Yes, but see finding 3 |
| Pim leaves mid-race (`leaves_mid_race`) | "Pim left. Keep racing!"; Pim's cards show the friends' gray faces, "Racing now". (`mid_4_cards`) All three meet once the others go to Tracks | Yes, but see finding 4 |
| Pim lays his board down (`down_mid_race`) | "Pim paused, Go again in 8", then "Pim paused" on Oki's Results (older build: "Pim racing..."). (`down_2_results`) | Yes |
| Again and Tracks (`again_or_tracks`) | Again first: "Pim wants again!", then "Oki left the race" and both have Race!. Tracks first: a gray face, and Again becomes Replay | Yes |
| Four boards, race and rematch (`four_boards`) | The same order and times on all four. "Tap Again! Starting in 28" against "Waiting for Pim 28"; three race, then all four meet on the cards | Yes |
| Four and three boards, Juno's flat at the first start (`late_four`, `late_first_start`, `late_juno_first_board`) | Findings 1 and 2 | No |

## Findings

No Blocker.

1. **Major. "Join the next race!" is not true.** Three or four kids tap Race!; Juno's board lies flat and the 30 s run out. She lands on the cards with
   "They started. Join the next race!". The friends finish and tap Again: her cards are empty, then "Racing now", then empty again. There is nothing to tap, for
   as many rematches as they like (two played), and the friends' Results do not list her at all, so nobody sees that she waits. She gets in only when a
   friend goes to Tracks. In a rematch the same mistake costs one race and the kid is told "You're next!" (the previous record; not replayed here). At the
   first start, where a new kid is likeliest to make it, there is no way back in. The same with Juno's board switched on first or second, and with four boards. **Already so in the older build.** `01-join-the-next-race`
2. **Minor. Two boards tell the same thing differently.** At that moment one board says "Juno is not ready", the other or others "Juno left". She did not
   leave: her board is on the table beside them. With Juno's board switched on first, both say "Juno left". Already so in the older build.
   Repro: `late_first_start`, `late_four`, `late_juno_first_board`. `03-not-ready-or-left`
3. **Minor. A tap on a track still goes off alone, without a word.** Pim is "In!" and taps Night Run, the track he wants. He is on a solo page; Oki's Race!
   button goes away about 3 s later and nothing says why. Nothing on the cards says that the first to tap Race! brings the track he played last,
   or which that is. Going back by the arrow does bring Night Run to the next race together, but no kid would guess it. Already so in the older build.
   Repro: `taps_a_track`. `04-track-tap-goes-alone`
4. **Minor. The cards go empty just when the friends are free.** "Racing now" is shown while they race, and also while they only wait on the wheel page. Once they
   are on Results it goes away, so to Pim they look gone. They in turn read "Pim left" while he is back on the cards. In the older build the cards were empty all along.
   Repro: `leaves_mid_race`, `four_boards`. (`mid_6_all_done`)
5. **Minor. "Race is off: Oki left" when Oki is only looking at the car.** He is one tap away and comes back; Pim must tap Race! again. The older
   build says "Race is off" at the same moment; the name is new, and "left" makes it sound like Oki's fault. Repro: `looks_at_car` (`car_1_away_3`).
6. **Minor. Kids whose first race is together are never told how to play.** Alone, a new kid reads "Turn to steer. It drives itself." and gets "Tap to boost!"
   with a ring round the button. Together, neither appeared in any picture of the first race. "Hold like a wheel" and the drawing are all they get. Pim would find
   steering by himself; Boost and Rocket perhaps not. Already so in the older build when both open Rally at once; new for a kid whose first page
   turns into the cards. Repro: `first_together` against `first_while_racing`.
7. **Minor. A paused kid does not see that the friend is done.** Oki finished and waits for the rematch; Pim's page still says only "Hold like a wheel",
   and Oki's wheel page says "Waiting for Pim..." without "paused" and, with two boards, without seconds. Oki can leave by the arrow. Repro: `down_mid_race`.
8. **Nit. Side by side, both boards can say "4th"** and that the friend is behind. Brief, while the cars are level. Results agreed every time. Repro: `natural_race` (`whole_4`), `leaves_mid_race` (`mid_1_short_tap`).
9. **Nit. "Ready" and "Lap 2" touch the friend's face** under the place number. Both stay readable. "Ready" shows after a pause, "Lap 2" in a whole race.

## The questions

- **Who is ready?** Yes: gray and colored faces, "ok", and the name in "Waiting for". Juno can follow the faces.
- **Who left?** Yes, by name, in every case but findings 2, 3 and 5.
- **Which track, whose choice?** On the wheel page, yes. On the cards, no (finding 3). Whether Juno reads the small face as "his choice" is a guess.
- **Boards that disagree?** Finding 2, and the passing Nit 8. Seconds were at most one apart.
- **Stuck?** Juno in finding 1. Nobody else.
- **Cut, overlapping, off the glass?** Nothing cut or off the glass. Yellow notices cover part of the track names for a few seconds; then Nit 9.

## Experience

- **Understanding:** the new wheel page is the best of it: one line says who waits, one says what to do.
- **Decisions and skill:** the race itself is close; in `natural_race` the two kids finished 0.2 s apart behind two rivals. Choosing the track is the decision that is missing.
- **Boredom:** two ready kids look at a full ring for 30 s. The falling number helps. With two boards there is no number, and no end but the arrow.
- **Recovery:** every wrong turn but finding 1 was undone with the buttons on the screen.
- **Stopping:** Pim and Oki after the second or third race, satisfied. Juno during the first rematch she cannot join.

The hold ring and the ignored track tap below were seen in a trial run before the script was written; the script does not picture them.

| Gesture or interruption | Tried here |
| --- | --- |
| Three quick taps on Race!, off-centre; a slow 0.9 s press near its edge | Both count once |
| Short tap on the sign mid-race | Nothing happens; held about a second, a ring fills and the race pauses |
| Track tapped during "In! Go in 4" | Ignored, no sign why (known, see [an earlier record](../../fixes/playtest/README.md)) |
| Board flat before and during a race | Yes |
| Leave to the launcher and come back | Yes |
| Drags off a button; a board restarted or asleep | No |

## Round 2

**Verdict: READY.** Findings 1 and 2 are fixed, 5 is fixed, 4 mostly. Nothing got worse. Two small new findings, both on the new waiting page.

| | |
| --- | --- |
| Build | frozen headless sim, sha256 `38989640db7bf4fe38cbf69ce578e5bf10166e26d19ee400665e1aaa2e8bd026` |
| Brief | Retest findings 1, 2, 4 and 5. Replay everything, judge each difference as the same kids would. By hand: Juno's board flat at the first start, then she waits and taps Again with the others; never taps; taps too early; everyone else leaves; three and four boards. Findings 3, 6, 7, 8 and 9 were not changed |
| Tester | The same agent as round 1, so not a first-time view. No source, tests or diffs read |

**Script.** `finish` now waits for the race before `dbg lastlap`: friends may wait 30 s for Juno first. `late_first_start` now leaves her board on the table to
the end, so its round 1 pictures from the first Results on are not repeated. Six scenarios for the waiting page are new, one of them also with four boards and with Juno's board
first. Two full runs gave the same 329 pictures, byte for byte.

**Compared with round 1's build.** The 18 old scenarios, run with the new script on both builds, give 189 pictures; 100 differ. All are Juno's late start,
the notice "Race is off", or the cards while friends are on Results. All five first-visit scenarios (`first_...`) are the same to the pixel.
At least one picture of every changed step was looked at.

| Finding | Now |
| --- | --- |
| 1 Major, no way in | **Fixed.** Juno sees the friends' faces, "They started without you. Wait here. You're next!" and a gray Again. `05-wait-here` When all have finished, Again lights up; she can tap first ("Juno wants again!" on every board, `07-juno-wants-again`) or last. She was in the next race, the results and the one after, with three and four boards, her board first or second |
| 2 Minor, two stories | **Fixed.** Every board says "Juno is not ready" |
| 3 Minor, track tap goes alone | Open, unchanged |
| 4 Minor, empty cards | **Mostly fixed.** "At the finish" with gray faces. `09-at-the-finish` "Racing now" still shows while they only wait on the wheel page (`mid_7_again`, `four_4_mixed`, `pair_3_asked`) |
| 5 Minor, "Oki left" | **Fixed.** "Race is off: Oki is out". True for the Car page and for the launcher. Pim must still tap Race! again |
| 6, 7 Minor; 8, 9 Nit | Open, unchanged |

| Juno's board flat at the first start, then | What happens | Good? |
| --- | --- | --- |
| Never taps (`late_first_start`, `late_four`, `late_juno_first_board`) | "Tap Again! Starting in 21" against "Waiting for Juno 21"; they start without her, she is asked again after each race | Yes |
| Taps the gray Again three times, and again when one friend is done (`late_taps_along`, `_four`, `_first_board`) | Nothing happens and nothing breaks; "Wait here" stays | Yes |
| One friend goes to Tracks, one taps Again (`late_one_leaves`) | "Oki wants again!"; she taps 26 s later and the two race | Yes |
| All go to Tracks (`late_they_leave`) | Again becomes Replay. By Tracks she meets them, and all three race | Yes, but finding 10 |
| All go home in mid-race (`late_they_go_home`) | Again becomes Replay | Yes, but finding 10 |
| She goes to Tracks while they race (`late_juno_leaves`) | "Racing now", "At the finish", "Racing now"; no way in until they come to the cards. Her own choice, and the friends' faces explain it | Yes |

New findings:

10. **Minor. The waiting page does not say that the friends have gone.** Both went to Tracks, or home: their faces stay in full color over "They started without
    you", and only the word Again turns into Replay. On Results a friend who left turns gray. Juno, who looks at pictures, taps the same button and
    races alone, while the friends on the cards have Race! with each other and not with her. She is not stuck: Tracks brings her to them.
    Repro: `late_they_go_home`, and `late_plays_alone`, which round 3 dropped.
11. **Nit. Between "Wait here" and "Pim wants again!" the page has no hint.** The friends are done and Again is lit, but the only words are still "They started
    without you" (`late_3_results`). The friends' Results do not list her either, so nobody is told she can play until someone taps.

**Experience.** Juno now has a reason to stay: faces, a clear line, a button that lights up. A whole race is long to look at a still page, and she would probably look over
Pim's shoulder; the page is still right when she looks back. Pim and Oki would stop as before.

**Not tested in round 2:** the list below still holds; also a waiting board that goes dark or restarts, Juno's board laid flat again after she taps Again, and two late kids at once.

## Round 3

**Verdict: READY.** Findings 10 and 11 are fixed. One new Minor. Only the waiting page was played by hand.

Build: frozen headless sim, sha256 `4433b86e2ad102ed13c48bee913f9a34ed9dc0db3b2d25900c27fdaceabe8e91`. Same agent, same limits.

| Juno waits, and | What happens | Good? |
| --- | --- | --- |
| Nobody leaves (`late_first_start`, `late_taps_along` and their variants) | "Tap Again to race!" as soon as all have finished | Yes, finding 11 fixed |
| One of two, or two of three friends leave (`late_one_leaves`, `late_they_leave`, `_four`) | Their faces turn gray at once; Again still works with whoever stays. `02-gray-when-gone` | Yes |
| All go to Tracks (`late_they_leave`, `_four`) | Her board follows to the cards: "Oki left the race", and everyone has Race! with everyone. All three, or all four, race. `06-her-board-follows` | Yes, finding 10 fixed |
| All go home, from Results or in mid-race (`late_home_from_results`, `late_they_go_home`) | Her board goes to the cards. Race! with Oki's face stays up to 4 s after he is gone, then goes | Yes |
| She taps Again just as the last friend goes to Tracks (`late_taps_as_they_leave`) | Up to 0.3 s after him nothing happens, and she is on the cards with them. From 0.45 s on: finding 12 | Partly |

12. **Minor. A tap meant for Again can start Snow Track alone.** The cards come up under her finger, with Snow Track where Again was. Tapped 0.45 s or more after
    the last friend left, it opens the solo page; her face then leaves the friends' Race!. Rare, and the arrow is there, but she
    did what the page asked. It needs a friend leaving at that moment, so it is not graded higher. `08-tapped-as-they-left`

**Script.** `late_plays_alone` is dropped: there is no Replay on her page any more. `late_they_leave` no longer taps Tracks for her. New: `late_taps_as_they_leave`,
`late_home_from_results`, and four boards for one or all leaving. **Compared with round 2's build:** of 309 pictures with the same name, 35 differ, all on Juno's waiting page or
what follows from it. Everything else is the same to the pixel. One full run, 391 pictures; those of the waiting page were looked at, at least one from every step.

**Not tested in round 3:** the way back from finding 12 by the arrow, the tap at that moment with four boards or when the last friend goes home, and what round 2 lists.

## Not tested

Weak or lost radio; a board going dark, restarting or losing power; a real board; long or Ukrainian names; Industrial Ruins; Rally's Times page with a friend
waiting; two boards on different versions; Tangle; the automated suite (`make playtest`), which this frozen build does not cover.

## After the playtest

Fixed before this change landed: findings 1, 2, 5, 10 and 11, and most of 4. Left as they are, for Rally's next round of design: 3 (a tap on a
track goes off alone), 6 (no "how to play" when the first race is together), 7 (a paused kid does not see that the friend is done), 8 and 9 (nits),
12 (a tap meant for Again on the cards that came up under it), and the rest of 4 ("Racing now" while the friends only wait on the wheel page).
