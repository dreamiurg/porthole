# Racing and Tangle together: independent playtest

**Final verdict, round 5: PASS for this affected flow, with A and F still open.** No Blocker, no new finding. A is a known Major and F a Minor, both
accepted by the coordinator for one follow-up ticket. `docs/playtesting.md` allows no open Major, so the coordinator and reviewer must justify that exception.

# Round 5

| | |
| --- | --- |
| Build | frozen headless sim, revision as given: final work on top of `6c2e6a7`, sha256 `6e74d319317eff051bb6d815b7052d0b47fb32055eb5f31adf375cf9e852600f` |
| Brief | What a kid who sat a race out sees once the others have finished it; replay of E (a) and a two-board race. Personas, set-up and rules as before; `dbg lastlap` ended the races sooner |
| Repro | `inputs/fixes_repro.py`, step C changed and a two-board race added, played whole on this build |

Juno, on the board switched on last, sits out while Pim (first board) and Oki race again.

| Moment | What happens |
| --- | --- |
| Either friend still racing | "Wait here. You're next!", Again gray, taps do nothing. True. `r5-01-wait-while-racing` |
| Both have finished | The line goes and Again lights up at once. She can ask first: both friends read "Juno wants again!" |
| (a) Both tap Again | "Tap Again! Starting in 28"; she taps, all three race. The same if she tapped before them |
| (b) Only Pim taps, Oki's board is left on Results | "Pim wants again!"; she taps, 30 s count for Oki, then Pim and Juno race. Oki's board says "Wait here. You're next!". In round 4 she had to wait for both. `r5-02-juno-can-join` |
| (b) Only Oki taps, Pim's board is left on Results | The same for Juno and Oki. Pim's board goes to the cards: finding A, no worse |
| (c) Nobody taps for 60 s | Nothing moves, Again stays lit. She taps, the friends read "Juno wants again!", she waits; the arrow takes her to the cards |

- **E (a) again:** good. "Tap Again! Starting in 28", he taps, all three race.
- **Two boards, race, Again, Tracks:** good. Gray face and Replay for the one left, then each sees the other on Race!.

**Open, accepted:** A (Major) and F (Minor) in the follow-up ticket; D (Minor). The Minors listed under rounds 1 and 2 also stay open.

**Fun and stopping.** Juno no longer depends on both friends to get back in: the button she knows works as soon as they are done.

**Not tested in round 5:** the round 4 list, and Tangle.

# Round 4

Verdict then: PASS with A open, one new Minor (F).

| | |
| --- | --- |
| Build | frozen headless sim, revision as given: final work on top of `6c2e6a7`, sha256 `26b22777024c47c02ac09d857248e493d807607694373b61cd68300b3f21ffe5` |
| Brief | Retest of E with the slow kid on each of the three boards, an ordinary three-board race and rematch, one Tangle join and leave. Personas, set-up and rules as before; `dbg lastlap` ended the races sooner |
| Repro | `inputs/fixes_repro.py` as it was then, played whole on this build: A, C, F and the fixes to B and E |

## The slow kid (Pim), still driving 30 s or more after Juno and Oki tapped Again

| Pim's board | While he drives | When he finishes |
| --- | --- | --- |
| Switched on first, taps at once | Juno and Oki: "Waiting for Pim...", both "ok", no seconds | "Tap Again! Starting in 29" on his, "Waiting for Pim 29" on theirs. He taps, reads "Friends are ready! 28", all three race. **E is fixed.** `r4-01-slow-gets-seconds`, `r4-02-all-three-race` |
| The same, taps after 10 s | The same | "Starting in 19", he taps, all three race |
| The same, does nothing | The same | The count runs to zero on all three, then the others race and he is on the cards: finding A, no worse, now with a full warning |
| Second or third | 30 s count, then the two race: "Pim is not ready" | "Wait here. You're next!", Again gray; it lights up when both tap Again, and all three race |

The words and faces on all three boards agreed at every step read.

## Open finding

**F. Minor, new. The wait for that one board has no limit and no reason.** "Waiting for Pim..." looks the same whether he is driving,
paused or has put the board down. With the board lying flat the two ready kids were still waiting after 200 s. They are not stuck: the orange arrow
leaves, and once both have left they see each other on Race! and race. If only one leaves, that kid's cards show no friend until the other leaves too.
If Pim leaves his race, the two start within a second. Pim and Oki would ask him out loud; Juno would just wait.
A picture that says "still driving" or "paused" would help. On the other two boards the wait ends after 30 s. `r4-03-wait-without-limit`

## Also played

- **Three-board race and rematch:** good; the same order and times on all boards.
- **Tangle:** join, leave the lobby, rejoin, play, leave the match, rejoin, play. Boards found each other every time; "Pim left, a bot plays" on the other.

## Accepted by the coordinator, not counted

- **A, known open Major:** above, and rounds 2 and 3. **D, Minor:** taps ignored during "In! Go in 5".

The Minors listed under rounds 1 and 2 also stay open.

**Fun and stopping.** Being last no longer costs Pim his place. The weak spot is a fast kid's wait for a slow one on the first board, up to a lap or two of
looking at a ring. Pim, when he is the one waiting, would tap the arrow after about half a minute.

**Not tested in round 4:** four boards, lost radio, real boards (a real screen dims and sleeps, which matters for F), a natural full race on this build. The automated suite was not run.

# Round 3

Verdict then: FAIL, one Major (E).

| | |
| --- | --- |
| Build | frozen headless sim, revision as given: final work on top of `6c2e6a7`, sha256 `abc999350bae93ac618c2c0f9398128d03097d6ebd423a3a14e7e3bb3065f55e` |
| Brief | Short retest of B and C, a normal three-board rematch, one two-board race with Again and then Tracks. Same personas, set-up and rules as round 2; `dbg lastlap` ended the races sooner |
| Repro | `inputs/fixes_repro.py` as it was then, played whole on this build: A, C and E |

## Open finding

**E. Major, new. The slow kid is thrown out as they tap Again.** Pim is on the board switched on first and still driving when the 30 s
run out. Juno and Oki now rightly stay, "Waiting for Pim...". Pim finishes and reads "Oki wants again!", with no seconds. He taps
Again and sees "Friends are ready!" for one frame (33 ms); then the others start, he is on the cards with "They started. Join
the next race!", and they read "Pim left". They waited for him, he came, and the race left without him. It happened on every tap
that registered: 0.6 to 3 s after finishing, about 1 s or 20 s late. A tap in the first 0.3 s is ignored. If he does nothing he
is out after 4.0 s, also with no count. Then, as in A, he is not invited to the next race.
It needs a third kid who finishes more than 30 s after both others tapped Again: about a lap behind. A 7-year-old racing a 9-year-old can be.

## Retested

| | Result |
| --- | --- |
| B Ready kid thrown out | **Fixed.** Tried a few seconds and up to 30 s past zero: both ready kids stay together. What follows is E |
| B, finishing in time | Good. With 11 s left Pim reads "Tap Again! Starting in 11", taps, and all three race |
| C Again dead while others race | **Fixed.** Again is gray and the line is "Wait here. You're next!", true while they race, on their Results and when one waits. Taps on it do nothing, as it looks. When both are in, Again lights up with "Tap Again! Starting in 26"; Juno taps and all three race. If the others go to Tracks instead, their faces go gray and Again becomes Replay. (Changed again in round 5.) |
| Three-board rematch, all tap in time | Good, twice, in different tap orders |
| Two boards: race, Again, Tracks | Good. After both tap Tracks each sees the other on Race! |

## Accepted by the coordinator, not counted

- **A, known open Major:** the kid on the board switched on first who dawdles past zero misses the next race. To get its own ticket. Seen
  again, no worse. `r2-06-first-board-out`, `r2-07-first-board-not-next`
- **D, Minor:** taps ignored during "In! Go in 5". Not replayed beyond the repro's first step.

E is counted because it is not dawdling: he taps at once and does what the screen asks.

**Fun and stopping.** Two kids are well served. With three, Juno's wait is now easy to follow. Pim, last and out in one blink, would hand the board back.

**Not tested in round 3:** the round 2 list, Tangle, and a slow kid on the other two boards on this build (fine in round 2).

**Ready again when** a slow kid who taps Again gets time to fill the ring and joins, with a count on Results.

# Round 2

Verdict then: FAIL, two Majors (A and B).

| | |
| --- | --- |
| Build | frozen headless sim, uncommitted work on top of `6c2e6a7`, sha256 `2b245f43cf687ba0c6e65398c4b54b0c06ebf10642e47876e397f41217332007` |
| Brief revision | The kids have each finished one race, so Rally opens on the track cards. Set-up: one solo race a board, ended with `dbg lastlap` |
| Method | As round 1: same personas, source-free, visible controls. `dbg lastlap` also ended the races together, so lap times mean nothing. No natural whole race was replayed |
| Repro | `SNAP=... unshare -n inputs/fixes_repro.py` (extended in round 3): findings A, B and C and the fixes to 1 and 2, on fresh boards |

This agent had played round 1, so it cannot speak for first-time comprehension.

## Open findings

**A. Major. One board of the three is still thrown out and told to "Join the next race!".** When the kid who dawdles past zero is on
one particular board, that board jumps to the cards with "They started. Join the next race!" and the others read "Pim left". When
the others go again, that kid's cards show nothing and nobody's board mentions them. It followed the board switched on first:
Pim on it in four runs, Juno on it in one, whoever had tapped Race! first. On the other two boards the promise is now kept. To
the kids it is one of them being left out for no reason they could find. A second impatient tap lands on Snow Track, where Again was,
and starts a race alone. `r2-06-first-board-out`, `r2-07-first-board-not-next`

**B. Major, new. A ready kid is thrown out when the slow one is still driving.** Same first board, but Pim is still racing. Juno and
Oki are both "ok" and count down from 30. At zero no race starts: Juno goes to the cards with "Race is off", and Oki goes on
"Waiting for Pim...", now without Juno. Nobody can explain that. Seen in both runs. With the slow kid on another board it is
right: the two start, and the slow one reads "They're racing. You're next!" at the finish.

**C. Minor. Again does nothing while "They're racing. You're next!" shows.** The button looks normal, does not change under the
finger and gives no message. The line also stays when it is no longer true: the friends are on Results, or one has tapped
Again and waits. The tap is not kept; the kid must tap once more when "Tap Again! Starting in 28" comes. Oki reads that. Juno, who
cannot, has learned the button is dead and may miss a second race.

**D. Minor. Track, Times and Car taps are ignored while "In! Go in 5" runs, with no sign why.** They look as bright as ever. It lasts five
seconds and the count is in view, so Pim shrugs. Much better than the split. `r2-01-both-in-taps-ignored`

## Round 1 findings, retested

| Round 1 | Now |
| --- | --- |
| 1 Track tap splits friends who are both in | **Fixed.** Track, Times, Car and repeated Race! taps leave both in, and they race. The orange sign still leaves, on purpose; the friend sees a gray face, then "Race is off" |
| 2 Third kid cannot join the next race | **Partly fixed.** "Tap Again! Starting in 28" is clear, and "You're next!" is true on two boards of three. See A. `r2-03-tap-again`, `r2-04-you-are-next` |
| 4 "Waiting for ......" | **Fixed** in the one frame-by-frame run: "Pim is ready!", then "Get ready!" |
| 6 "Race is off" does not say who left | Open, minor. `06-race-is-off` is from round 1; it looks the same |
| 7 Friend in Car or Times, button vanishes silently | **Better.** Back within about 2 s: the wait is kept. Longer: "Race is off" after a few seconds, then no button until the friend is back, and both must tap again. "Off" is strong for a friend looking at a car. |
| 8 "Pim left" for doing nothing | Open, now part of A |

## What each kid sees

| The third kid taps Again | Last two boards | Board switched on first |
| --- | --- | --- |
| Before zero | Joins, all three race | Joins, all three race (round 1; not repeated) |
| Never, zero passes | "They're racing. You're next!" | A |
| While the others race, or are on Results | Nothing (C) | Already on the cards |
| After both others tap Again | Joins, all three race | No invite (A) |

Each of the three was the one who dawdled. Going to Tracks instead leaves the other two racing, and all three meet again on the cards once everyone is there.

**Two boards, Again on one and Tracks on the other.** Again first: "Oki wants again!" against "Waiting for Pim...". Then Pim taps Tracks,
Oki lands on the cards with "Race is off", and both have Race! with the other's face at once. Tracks first: the leaver goes gray and Again
becomes Replay, a race alone. Both are understandable.

**A kid waiting alone** can still tap a track and go off to race alone. The friend's button then disappears without a word. Minor, and it is that kid's own choice.

**Tangle.** Join, leave the lobby, rejoin, play, leave the match, rejoin, play: the boards found each other every time. No change seen.

**Fun and stopping.** Two kids now get from race to race with nothing to puzzle over; Pim and Oki would stop satisfied after two or three. With
three, whoever holds the first board stops the first time they are left out, and in B so does Juno, who did everything right.

## Left open, outside this change

Round 1's 3 (TOGETHER hidden from new Tangle players), 5 (whose track is raced), 9 (first Rally visit), 10 and 11 (Tangle's held sign and text). 3 and 9
were not retested, because the revised brief starts after a first race.

## Not tested in round 2

Four boards, lost radio, sleep or power loss mid-party, real boards, long names, a natural full race. The automated suite was not run.

**Ready again when** A and B are gone: the first board treated like the other two, both when its kid dawdles and when they are still driving.

# Round 1

## Setup

| | |
| --- | --- |
| Build | frozen headless sim, revision `6c2e6a7`, sha256 `ddfb9dc5f0318449f8abf5dc70708470f8fafe59f82c48fb267aac5d99728a27` |
| Personas (invented) | Pim, 7, reads short words slowly, impatient, taps again. Oki, 9, reads well, wanders. Juno, 6, does not read, watches the pictures |
| Goal given | "We are in the same room, each with a board. Race each other in Rally, then again, then stop. Then play Tangle against each other, then stop." |
| Fixtures | Profiles made by script (filler profiles give each kid another face). Everything after that through the launcher, by touch and tilt |
| Method | 2, then 3 sims in a private network namespace, advanced together 33 ms at a time; screenshots of all boards read before each next step |

`dbg lastlap` was used only after one whole natural two-board race (3 laps, about 1:34 each), to reach Results sooner; lap times
in later screenshots are therefore meaningless. Steering read the grey road from the rendered frame. No other `dbg`
and no state queries. Source-free: no game source, tests or diffs were read. The repository's root brief was in the
agent's context from the start, and the app's brief was loaded automatically after play had finished; neither was
used to choose an action.

The round 1 input log and repro were replaced by round 2's `inputs/fixes_repro.py`.

## Findings

### Major

1. **Tapping a track while "In! Go in 5" silently splits the friends.** Both are in, the countdown runs, and Pim taps
   Snow Track because that is the one he wants. His board starts a race alone, with no word that he left. Oki drops
   back to "In!" with a gray Pim, then a few seconds later the whole button disappears, also with no word. Tapping a
   picture is the only visible way to choose a track, so this is a likely tap. `04-track-tap-splits`.
2. **The third kid is told to "Join the next race!" and then cannot.** Pim and Oki want again, Juno stays on Results.
   Her board says "Starting in 28", which reads as if she is in; it never says she must tap or that it starts without
   her. At zero the line just goes away, with both friends' faces still bright and Again still there. Tapping it gives
   "They started. Join the next race!". When the others tap Again after that race, Juno's cards show nothing and their
   boards show nothing about her. She gets back in only when both of the others go to Tracks.
   (Round 2 has the shots.)
3. **New players cannot find Tangle's TOGETHER.** Tangle opens on the how-to card and then a solo match. TOGETHER is on
   the title page, which first showed only after a whole solo match to 10 (under a minute here, mostly spent out).
   Leaving earlier, even after several rounds, brings the how-to card back every time (3 of 3 tries). Two kids who sit
   down to play each other see no sign that they can. `11-tangle-howto-again`.

### Minor

4. "Waiting for ......" (no name) while both faces say "ok", for about 0.1 s as the last kid's ring fills; seen in
   three runs.
5. The race is on the last track of whoever tapped Race! first, but no board says so before the wheel page names it.
   Oki, who last drove Night Run, was taken to Snow Track with only the words "Snow Track" to explain it. Juno cannot read them.
6. When the friend goes to Tracks, the kid waiting for Again is moved to the cards with "Race is off". It does not say who
   left, and it covers two track names. `06-race-is-off`.
7. Going to Car or Times while a friend waits: after a few seconds the friend's button vanishes without a word.
   It comes back when the wanderer returns, and the wait is kept.
8. The same dawdling is described two ways. If Pim dawdles, his board jumps to the cards by itself and the others read
   "Pim left"; for Juno it is "Juno is not ready". (Round 1 blamed tapping Race! first. Round 2 showed that is wrong: it is the board switched on first.) Pim did nothing, so "left" is unfair.
9. First time in Rally, the how-to leads straight into a solo race, so neither kid sees the other. The way to the cards
   is a hold on the home sign; a tap does nothing and says nothing (Tangle says "Hold to leave").
10. In Tangle, a hold on the home sign that begins between rounds is ignored through the countdown, with no hint
    (1.8 s tried). The next hold, in play, works.
11. Tangle text: the rim line runs through the leftmost name under the scores, "Juno" is cut to "JUN", and "YOU" can sit on
    "TAP TO HOP". The lobby is words only, no faces, so Juno cannot tell who is there.

## What was asked

1. **Who is there, who is waiting?** Yes. The friend's face appears on Race! within a moment; once they tap, a green
   tick lands on it and the button pulses green. Juno could follow this without reading. `01-friend-waiting`.
2. **Re-tapping.** Two, three and five taps, quick and slow, never took Pim out or changed anything.
   The same on Results and on Tangle's Again and lobby.
3. **Changing one's mind.** Car, Times and back keeps the friend's wait (finding 7). The orange sign leaves; the friend goes gray, then the button
   goes. Tapping a track is the bad case (finding 1).
4. **Different tracks.** First tapper's last track, in both orders. Consistent, not explained (finding 5).
5. **Again against Tracks.** "Pim wants again!" and "Waiting for Oki..." match the faces. After Tracks the leaver's face goes gray
   and Again becomes Replay, which is honest. "Race is off" is vague (finding 6).
6. **Three, one dawdles.** Tried with Juno and with Pim. A tap at 2 s left gets in and all three race. A tap just after
   the page changes is safely ignored. Doing nothing: finding 2 and 8. One of three going to Tracks lets the other two race.
7. **Tangle.** One whole two-board match and one three-board match (one kid left early, "Pim left, a bot plays").
   Boards found each other every time after leaving the lobby (including at 1 s left) and after leaving a match, three cycles with either kid
   leaving first. Both boards agreed on every score seen.
8. **Imprecise fingers.** Below.

| Gesture | Rally Race! | Tangle TOGETHER |
| --- | --- | --- |
| Off-centre, inside | joins | joins |
| In the gap | nothing just under it; a tap slightly above it goes home to the launcher | not tried |
| Drag off | cancels | cancels |
| Long press | joins | joins |
| Double / many taps | joins once | joins once |

## Experience

- **Understanding:** the cards and the wheel page are clear, and ticks, gray faces and "ok" carry them for a non-reader. Results rests on reading.
- **Fun and fairness:** the friend's face over their car and the arrow to them make it feel like a race against a person. Pausing is
  fair: the friend reads "Pim paused, go again in 8". In Tangle the bots won every match, and a beginner spends most of a round out, watching.
- **Boredom:** the 30 s wait for a dawdler is long for Pim, who can only look at the ring. With two boards there was still no limit
  after 65 s, though the arrow leaves.
- **Voluntary stop:** Pim and Oki after the second Rally race, satisfied. Juno the first time she is left on the cards (finding 2). In
  Tangle, Pim would stop during the solo match, before ever seeing TOGETHER (finding 3).

## Not tested

Four boards; weak or lost radio; a board sleeping, losing power or running out of play time mid-party; same faces or same names; long or
Ukrainian names; the hold on a real board; a natural full race with three boards; Tangle's LAB; Rally's Power and Looks pages with a friend waiting.
The automated suite was not run (nothing was to be built).

For the next brief: say whether kids are new to each game or have played before. Findings 3 and 9 exist only for new players.

## After the playtest

- A and F are tracked in issue #491: one board starts every race, so both need the start of a race to move to a board that is ready.
  Accepted here because, against the version before, the other kids now get their race instead of "Race is off".
- The committed build differs from the Round 5 build in one source comment only. After the last round `inputs/` was turned from a small server into this one script, with the same steps.
