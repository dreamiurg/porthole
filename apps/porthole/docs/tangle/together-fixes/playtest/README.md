# Tangle played together: independent playtest

**Final verdict, round 5: ready, on simulated boards.** No Blocker or Major is open. A, B, C, J, L and M are fixed; the open Minors are listed under round 5.

Round 4 verdict: not ready, one Major (L): AGAIN could take only the waiting kid along and leave the friends who just played behind.

Round 2 verdict: needs another pass, with B (a friend who opens Tangle after the first round) and C (a third kid who comes back while two play) still Major.

Round 1 verdict: needs another pass, with three Majors (A, B, C), all in the older build too.

This is an adult-made roleplay on simulated boards, not a test with children or on real boards.

# Round 1

## Set-up

| | |
| --- | --- |
| Build | frozen headless sim, sha256 `a795f0120b6e5bf2d931bec5a55da8c0f1ea039176ba6408b327ab39e528c93c` |
| Older build, for "was it already so" | sha256 `f1d9a687b0657d9459ffd7d75f579ece5409c0858981cb1da7eb914bf0756b06` |
| Boards | 2, 3 and 4 sims in a private network namespace, fresh saves, profiles made by the script |
| Rules | in through the launcher, then only touch, tilt and time. No Tangle source, tests, brief or diffs were read, and no debug commands used |
| Steering | a script turned the boards a little left and right at random and hopped now and then. It does not look where it goes, so scores say nothing about difficulty |
| Replay | `SNAP=<sim> WORK=<empty dir> unshare -n python3 -B inputs/tangle_play.py [step]`. The whole script was replayed in fresh processes on both builds; `SEASONED=1` for the older one |

**Personas (invented):** Pim, 7, reads short words slowly, impatient. Oki, 9, reads well, wanders off. Juno, 6, hardly reads, goes by pictures.
All have imprecise fingers. Oksana, Marisol, Penelope and Оля were added to try names.

**Brief:** "We each have a board. Play Tangle with each other, then again, then stop." Play it with 2, 3 and 4 boards: opening at the same time and
5-10 s apart, one new beside one waiting, alone, after finished matches, PLAY with a friend near, a hold and a tap on the orange sign at every
moment, short and long names, scores, a friend leaving, the end and playing again. Then follow curiosity. Judge whether they find each other, know who is who, can
leave at will and never by accident, and whether boards agree.

## What happened

- **Finding each other.** Two new kids who open Tangle at the same time both read "A FRIEND IS NEAR". One who comes up to 10 s later
  pulls the first out of the turning lesson and both see it, as long as the first has not turned the board yet (else B). Both tap TOGETHER, see each other's face and
  name, "STARTS IN 5", and play. In the older build new kids only got the lesson, and no way to each other before a whole match alone.
- **Who is who.** YOU with a ring and an arrow at each start, faces in the lobby, whole names under the scores. All of it is clear,
  and better than the older build's three letters, partly under the ring.
- **Playing.** The boards showed the same trails, crashes and scores all along. A match took about 80 s of unskilled play.
- **Again.** Pim's AGAIN starts at once for everyone. Anyone else's says "OKSANA WANTS AGAIN" on the others and "WAITING FOR PIM" on hers.
  If Pim leaves instead, she is taken into a match with bots, so nobody is stuck.
- **Leaving.** A hold of 0.7 s or more on the sign now works at every moment tried. The older build ignored some holds
  that ran across the end of a round or into the next one.

### The orange sign, two boards

| Moment | Tap (0.1 s) | Hold (1.3 s) | Hold, older build |
| --- | --- | --- | --- |
| Playing | stays, "HOLD TO LEAVE" | leaves | leaves |
| Last 0.6 s before the round's result shows | stays, but **leaves** in the last 0.1 s | leaves | often ignored |
| Round's result on screen (about 2 s) | **leaves** (A) | leaves | leaves early on, then ignored |
| Countdown 3-2-1 | stays, ring only, no words | leaves | sometimes ignored |
| Match result | leaves, as expected | not tried | not tried |

Taps behave the same in the older build. A finger beside the sign or sliding off it stays. A 0.5 s press stays. A hold a finger's width below the sign counts as on it.

## Findings

### Blocker

None.

### Major

**A. A short tap on the orange sign throws the kid out while a round's result shows.** The same sign, looking the same, says "HOLD TO LEAVE" when tapped
two seconds earlier. Now one tap puts Pim in the launcher, and Oki reads "PIM LEFT A BOT PLAYS". If he opens Tangle again at once, he gets the lesson and a
match alone, not his friend (C). Rounds end every 10-25 s, so an impatient child will meet this.
Older build: the same. Repro: steps `sign` and `back`. `01-tap-on-result-leaves.png` (before, after; Pim left, Oki right)

**B. If the first kid does what the lesson says, both end up alone.** Pim opens Tangle, reads "TURN TO START" and turns, about 3 s in. Oki opens his a
few seconds later: no "A FRIEND IS NEAR", only the same lesson, then his own match with bots. Neither board ever says the other is there, and the names CYAN, PINK, LIME and AMBER look
as if they could be the friend. Pim and Juno would believe they are playing each other. To meet, both must leave and find TOGETHER.
Older build: the same, and it happened every time there. Repro: step `find`. `02-turned-first-both-alone.png`

**C. Once one kid has left, the boards do not find each other until both have left.** Oki leaves the match result, comes back and taps TOGETHER: "LOOKING FOR BOARDS", with
Pim's board beside him on the result. Pim taps AGAIN and plays bots while Oki waits. No word on either board. It works at once
when Pim leaves too, but nothing suggests it. The same if he comes back in the middle of a match.
Older build: the same. Repro: step `again`. `04-left-not-found-again.png` (Pim left, Oki right)

### Minor

**D. "A FRIEND IS NEAR" is only for new players.** After one finished match the title says "TAP TO HOP ONCE" instead, even with both boards on it, and even while
the friend waits in the lobby. The waiting kid reads "LOOKING FOR BOARDS", also when the friend's title does say a friend is near. The TOGETHER button is there, so readers manage; Juno would not.
Older build: never says it to anyone. Repro: step `seasoned`. `03-friend-near-only-for-new.png` (left pair: new; right pair: one match later)

**E. A Ukrainian name is not shown.** Оля is a face with nothing under it in the lobby, a score with no name in play, and CYAN or AMBER in the results, like a bot. Friends
read "WAITING FOR CYAN". Older build: the same, with an empty line in the lobby. Repro: step `names`. `05-ukrainian-name-missing.png`

**F. When the last two crash almost together, boards name different winners.** Oksana's board says "AMBER TAKES IT", Оля's says "OKSANA TAKES IT", each
told the other won. The scores agree, but the winner's "+2 FOR YOU" does not match the 3 points added. Rare: 1 of 5 rounds with four boards and nobody steering, 0 of 120
rounds with steering. Older build: the same, seen once with three boards. Repro: step `rounds` (and `leaves` on the older build). `06-two-winners.png`

**G. When the first board's kid leaves, the round is cut short and points are given away.** Pim leaves in the countdown: Oki reads "A BOT PLAYS", nothing moves, then
"ROUND TO YOU, +3". With three boards it also ends the round for the two still playing. When another kid leaves, the round goes on.
Older build: the same. Repro: steps `sign` and `leaves`. `07-free-round.png`

**H. Pim alone decides about playing again.** His AGAIN takes everyone along at once, before they have read the scores: tapping on where the button appears, as a child who
is still hopping would, ended the result 0.7 s after it showed. Everyone else's AGAIN waits for him: 30 s and still waiting when the test moved on. It goes with the first
board (first switched on and first to tap TOGETHER; the two were not separated), and no kid could tell why. Older build: the same. Repro: steps `again`, `names`.

**I. Out means watching bots.** With both kids out, two bots played on for 11 and 14 s in the two rounds timed. Alone there is "TAP TO SKIP"; together there is not, even when
no kid is left in. Not compared with the older build.

### Nit

- Scores and names lie in the playing field, gray, with trails drawn through them. YOU can be hard to spot there. Older build: the same.
- Two kids can have the same face, such as two bunnies or two foxes in the lobby. Only the name tells them apart. New with the faces.
- "PENELOPE" is much smaller than the names beside it, and long names nearly touch. No name was cut or off the glass.
- A tap on the sign in the countdown shows the start of the ring but not "HOLD TO LEAVE". Older build: not checked.

## Is it fun

**Goal and actions.** Tilting and YOU are clear, and "+1 FOR YOU, FIRST TO 10" tells a reader where things stand. Kids who go straight to TOGETHER skip the
turning lesson and get "TILT TO STEER", "HOLD IT LIKE YOU PLAY" and "TAP TO HOP"; that is enough for Oki, thin for Juno, who has only the arrow.

**Good.** Short rounds, points even when you lose, everyone starts afresh within seconds. The faces and "WANTS AGAIN" make it feel shared.

**Less good.** With two kids, half the players are always bots, and here the bots won most matches. The waits in I are the dull part.

**Where they would stop.** Pim after the second match, or at once if A throws him out. Oki after two or three. Juno in the first long wait after going out. The match
result is a good place to stop, and a tap on the sign does it.

**Mistakes.** Slips beside the sign, PLAY instead of TOGETHER and leaving the lobby lose nothing. A and C are the ones a child could not undo alone.

## Not tested

- Real boards, real radio, lost or weak signal, a board switched off or restarted in a match, screen sleep.
- Skilled steering, so fairness and difficulty against the bots.
- A fourth kid joining late, two pairs in one room, LAB, sound, renaming, sticky or two-finger touches.
- AGAIN from two waiting kids at once, and the first board leaving the result with three or more boards.
- The automated suite. This was a frozen build.

The script's author saw every screen while writing it, so the first-play judgments come from the first runs, before the script existed.

## Round 2

| | |
| --- | --- |
| Build | frozen headless sim, sha256 `286e929be6211fc483b313f16ea18e0d4e4896e689fe0e1c6858365811d6d4be` |
| Compared with | the round 1 build |
| Brief | Retest A, B, C and E as the same kids, and what such changes could break: the sign at every moment, a friend opening early and late, leaving and coming back with two and three boards, AGAIN with and without someone waiting. The rest was left alone on purpose: report only if worse |
| Rules | as round 1. The tester knew the round 1 findings, so this says nothing about first-time understanding |
| Script | nine steps added: `early`, `two_back`, `three_back`, `again_near`, `late`, `pulled`, `left_again`, `last_result`, `skips`. The round 1 steps are unchanged and were run again. `SEASONED=1` for `two_back` and `three_back` gives kids who have finished a match |

### Round 1 findings now

| | Status | What was seen |
| --- | --- | --- |
| A. Tap on the sign leaves | **Fixed** | A tap stays at all 14 moments, also on a round's result and on the last one, and now says "HOLD TO LEAVE" there and in the countdown. A 1.3 s hold leaves at all 14. `r2-01-tap-stays.png` |
| B. Both alone after the lesson | **Partly fixed, still Major** | See below |
| C. Not found after leaving | **Fixed for two boards, still Major for three** | See below |
| E. Ukrainian name | **Partly fixed, Minor** | The lobby says FRIEND. In play the score still has no name, and the results still say CYAN and "WAITING FOR CYAN", like a bot. `r2-05-friend-in-lobby-only.png` |
| D | A little better | A new kid waiting in the lobby now reads "A FRIEND IS NEAR" while the friend is on the title. Kids who have finished a match still get no word on the title |
| F, G, H | No worse | F again in 1 of 5 rounds with nobody steering, 0 of 120 with steering |
| I, nits | No worse | The countdown nit is fixed by A |

**B. Major. A friend who opens Tangle after the first round still ends up alone.** If Oki opens it 1 or 4 s after Pim starts playing, it now works well: Pim's
round ends, then both have the title with "A FRIEND IS NEAR". From 8 s on (tried 8, 12, 16, 20, 30 and 60 s) his first round was over.
Oki gets only the lesson, turns, and plays bots. Neither board says a word, not even on Pim's match result with Oki beside him. Kids rarely open a game within
10 s of each other, so this is the ordinary case. The same happens to a new kid who leaves a first match together halfway and comes back: the
lesson again, then alone. Round 1 build: the same.
Repro: steps `late`, `early`, `two_back`. `r2-02-late-friend-both-alone.png` (top left pair: 4 s; the others: 20 s, at the start, 15 s and 30 s later)

**C. Two boards: fixed.** For kids who have finished a match, whichever leaves, in a round, on its result or on the match result, reads "PIM IS PLAYING" in the lobby. The friend's match result says
"A FRIEND IS NEAR", and AGAIN brings both into the lobby and a new match. All six cases worked. `r2-03-two-boards-meet-again.png`

**C. Three boards: Major. The third kid is left out and her friends are not told.** Marisol leaves a round and comes back. She reads "PIM IS PLAYING", which is
better than "LOOKING FOR BOARDS". But Pim's and Oksana's match result says nothing about her, and AGAIN starts the next match without her. The same when Pim is the one who left. She can wait match after
match; it ends only if both friends leave too, and nothing tells them so. Round 1 build: the same, without the words.
Repro: `SEASONED=1`, step `three_back`. `r2-04-third-kid-left-out.png` (her board on the right)

### New findings

**J. Minor, new in this build. "A FRIEND IS NEAR" just after the friend has gone.** Oki leaves the match result for the launcher. For 2 to 3 s Pim reads "A FRIEND IS NEAR"
where the round 1 build said "OKI LEFT A BOT PLAYS". If he taps AGAIN then, he sits alone in the lobby, "LOOKING FOR BOARDS", instead of playing.
The arrow leads out. After 3 s AGAIN starts a match with bots as before. Repro: step `left_again`. `r2-06-near-but-gone.png`

**K. Minor, new in this build. "TAP TO SKIP" sits where PLAY comes up.** When Oki's arrival ends Pim's match, a Pim who keeps tapping those words hits PLAY as the title appears and is
back with the bots. One tap, or tapping the middle of the screen, is safe. Repro: step `skips`, case `keeps-tapping`.

**Nit, in both builds.** A hold on the sign that starts in the last 0.6 s before the match result, or in its first 0.2 s, does nothing. The next tap leaves. Repro: step `last_result`.

### Also played

- Oki taps TOGETHER while Pim is still in his first round: she waits with "A FRIEND IS NEAR" and he gets the title when the round is over. In the runs
  watched his round was always finished, never cut off.
- AGAIN when the friend is only on the title, in the launcher or in another game: a match with bots, no word. On the title that is D.
- The first match together, rematches and four boards: as in round 1.

**Fun and stopping.** Two kids who start close together are now well served, and Pim is no longer thrown out by a tap. Oki, who wanders off, can come back. With
three, whoever wanders off sits and watches a line of text; Juno would put the board down within half a minute.

### Not tested in round 2

- The round 1 list, including real boards and radio, and the automated suite.
- Coming back with four boards, or two kids coming back while two play.
- A new kid coming back to three boards after turning again by hand; the script taps through the lesson.
- Whether Pim's first round could be cut off while he is still in it.

## Round 3

| | |
| --- | --- |
| Build | frozen headless sim, sha256 `55f902c3f159866bc850f699e91ee280f84ae5d501670ad5f06fb6b4cb74ed8f`, compared with the round 2 build |
| Brief | B, C with three boards, and J are fixed: replay them, with four boards too, and check that nothing else changed |

A newer build came before this round was finished, so round 4 has the details. B, C and J were fixed here. L, below, was found here and is new since round 2.

## Round 4

| | |
| --- | --- |
| Build | frozen headless sim, sha256 `f4035f985fb9f306127e1c553aacde3b3c5c6aee36a3b6132a0288fbbbd0676f` |
| Compared with | the builds of rounds 2 and 3 |
| Brief | (1) A friend opens Tangle on the card of the very last round of a first match. (2) Tap on where "TAP TO SKIP" is until the title comes up. (3) A third kid waits in the lobby and the kid who decides taps AGAIN; also the third leaving at that moment. (4) The two-board flow once more. The round 3 brief was played on this build too |
| Rules | as before. The tester knows the earlier findings, so this says nothing about first-time understanding |
| Script | steps added: `on_win`, `new_back`, `four_back`, `one_of_four`, `second_again`, `too_late`, `split`, `mixed`, `lobby_left`, `chose_play`, `last_card`, `impatient`, `third`, `behind`, `stops`, `skips_last`. `three_back` now has each kid leave and each friend tap first. All steps but `one_of_four`, `second_again` and `pulled` were run on this build; those two new ones ran on the round 3 build |

### The four changes

| | Result |
| --- | --- |
| 1. Friend opens on the last card | **Good.** Oki opened at seven moments in the last 6 s of the match. Pim always got the match result with "A FRIEND IS NEAR", and AGAIN took him to the lobby. `r4-03-last-round-friend-near.png` |
| 2. Tapping on "TAP TO SKIP" | **Partly.** Fast taps no longer hit PLAY, but they hold the round card (M). Slower taps still hit PLAY (K) |
| 3. Third kid waiting, AGAIN | **Fails in some matches (L).** When it works, all three are in the lobby together at once: `r4-02-third-kid-joins.png`. If Marisol leaves around that tap, Pim and Oki play on together in all seven moments tried |
| 4. Two boards | **Good.** Finding each other, playing, the sign, leaving, coming back and AGAIN all worked |

### Findings now

| | Status |
| --- | --- |
| A. Tap on the sign | Fixed. At all 14 moments a tap stays and a 1.3 s hold leaves |
| B. Both alone after the lesson | **Fixed.** A friend who opens 4, 8, 20 or 60 s in, or on the match result, is noticed on both boards |
| C. Coming back | **Fixed for being noticed.** With two boards all six cases end in a new match together. With three, both friends read "A FRIEND IS NEAR", whoever left. What AGAIN then does is L |
| D. Only new players are told on the title | Open, Minor. It also leaves two kids alone when Pim, who has finished a match, sits on the title or plays alone and Oki, new, does the lesson. One tap on TOGETHER by Pim before she starts fixes it. A new kid who comes back but stays on the title is not announced on her friends' match result either. Steps `mixed`, `new_back` |
| E. Ukrainian name | Open, Minor: FRIEND in the lobby, no name under the score, CYAN in the results |
| F, G, H, I, nits | No worse. F again in 1 of 5 rounds with nobody steering, 0 of 120 with steering |
| J. Friend near just after she left | **Fixed.** "OKI LEFT A BOT PLAYS" at once, also when she leaves from the lobby. AGAIN plays on |
| K. Taps that hit PLAY | Partly fixed, Minor. A tap every 0.8 s still hit PLAY in all three rounds tried, and Pim was back with the bots. Step `impatient` |

None of D to I or K is graded Major now.

### New findings

**L. Major, new since round 2. AGAIN takes the waiting kid along and leaves the friends behind.** Pim and Oki finish a match and Marisol waits in the lobby. Pim taps AGAIN. He and Marisol are
in the lobby, "STARTS IN 5", and Oki still has the old result with "A FRIEND IS NEAR". Nobody's board says what happened. If she taps AGAIN within about 3 s she joins them. If
she is still reading the scores, they start without her, the line under her button goes, and her AGAIN then starts a match with bots. The same with
four boards: two play and two are left behind. Without a waiting kid, that same tap takes everyone along, so she has no reason to hurry.
It happened in 9 of 15 matches, 3 of 5 with three boards and 6 of 10 with four. It seems to depend on the match, not on when he taps: in one match it happened at all 12 moments
tried, and in others never. Round 2 build: 0 of 15; there the friends stayed together and the waiting kid was left out. Repro: steps `behind`, `split`, `too_late`.
`r4-01-friend-left-behind.png` (Pim, Oki, Marisol: the tap; 12 s later; after Oki's own AGAIN)

**M. Minor, new in this build. Tapping holds the round card.** With Oki near, a Pim who taps every 0.7 s or faster keeps "AMBER TAKES IT" on his board for as long as he taps: 15 s here, until the
script stopped. Then the title comes up as it should. In round 3 it went after 2 s. A child whose screen does not move taps more.
Repro: steps `stops`, `impatient`. `r4-04-taps-hold-the-card.png` (left pair: a tap every 0.4 s, M; right pair: every 0.8 s, K)

### Also seen

- With four boards, two kids who leave and come back at once find each other in the lobby and play their own match. The other two play on. Nobody is alone, but the four are not told either.
- A new kid who chooses PLAY although a friend is near keeps her match. A friend waiting in the lobby then reads "LOOKING FOR BOARDS". As in round 2.

**Fun and stopping.** Two kids can now find each other, wander off and come back without help. With three, L undoes that at the moment they all want the same thing. Oki would call out
and might be fast enough; Juno would be left with bots and think the others did it on purpose.

**Ready again when** one AGAIN brings everyone who was in the match, and whoever waits, into the same lobby in every match.

### Not tested in round 4

- Real boards and radio, lost signal, a restart in a match, screen sleep, and the automated suite.
- Steering with skill, so fairness against the bots.
- What makes L happen in one match and not in another.
- Three or four kids where one opens Tangle for the first time during the others' first match alone.

## Round 5

| | |
| --- | --- |
| Build | frozen headless sim, sha256 `a801d0285fa1ce5d5c7f45a635e234e2395c42f6520c77e5ea3668d3498723ea`, compared with the round 4 build |
| Brief | Replay what changed: L over the same matches with three and four boards, M and K, and one two-board pass |
| Script | step `title_up` added. Also run again: `third`, `three_back`, `four_back`, `two_back`, `find`, `again`, `seasoned`, `sign`, `skips`, `skips_last`, `last_card`, `late`, `left_again` |

| | Result |
| --- | --- |
| L. Friends left behind | **Fixed.** 0 of the same 15 matches (9 in round 4), 0 of 15 more with new players, and 0 of 12 tap moments in the match that failed every time. With three boards all meet in the lobby; with four all are in the next countdown within 2 s. `r5-01-all-four-again.png` (Pim, Oksana, Penelope, Marisol) |
| M. Taps hold the round card | **Fixed.** However fast Pim taps, the card goes 4 to 5 s after it came. Without taps it takes about 2 s |
| K. Taps that hit PLAY | **Open, Minor.** A Pim who stops within those seconds gets the title and "A FRIEND IS NEAR". One who never stops still hits PLAY, at all six speeds tried, 0.6 to 1.4 s after the title came up, and is back with the bots |
| Two boards | **Good.** They find each other, play, and AGAIN takes both along. All six ways of leaving and coming back end in a new match together. On the sign a tap stays and a hold leaves at all 14 moments |

No new finding.

**Open Minors and what they cost a child**

- D: a kid who has finished a match is not told on the title that a friend is near. He has to tap TOGETHER by himself; Juno would need a friend to show her.
- E: a kid with a Ukrainian name is FRIEND in the lobby and a color in the results. She can play, but it is not her name.
- F: rarely, boards name different winners of a round. The scores agree.
- G: when the kid on one particular board leaves, the round ends early with free points.
- H: that same kid's AGAIN decides for everyone, and the others wait for it.
- I: kids who are out watch the bots finish.
- K: as above. The way back is the sign, then Tangle again.

None of them stops kids from playing together, and none loses anything they had.

**Would they play it?** Yes. Pim and Oki get from two boards to a shared match, play again and stop when they like. With three or four, one AGAIN now keeps everyone together, which was the
last thing that would have ended in a quarrel. Boredom is still the long wait after going out (I).

**Not tested in round 5:** the round 4 list (real boards and radio, the automated suite, skilled steering), and D to I again beyond what the pictures showed.

## After the playtest

Fixed before this change landed: A, B, C, J, L and M. K is mostly gone: a kid who stops tapping gets the title, one who never stops can still hit
PLAY. Left as they are, for Tangle's next round of design: D (the title tells only new players that a friend is near), E (a Ukrainian name is not
drawn by the game's font), F (two winners when the last two crash together), G (a round cut short when the first board leaves), H (one kid's AGAIN
decides for all), I (no skip together), K's rest and the nits.
