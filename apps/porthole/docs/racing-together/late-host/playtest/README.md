# Rally together, the late kid on the first board: independent playtest

**Verdict: PASS** for this flow against `docs/playtesting.md`: no Blocker, no Major, three Minors. The procedure wants each Minor fixed or
deferred with a reason before the change is accepted: see [After the playtest](#after-the-playtest). The automated suite and code review are separate.

The two earlier findings this change was meant to remove (A and F in [the previous record](../../fixes/playtest/README.md)) are gone:
the kid on the board switched on first is no longer thrown out for being late, and nobody waits for that board without an end.

Emulator roleplay by an agent. Not a test with real children, real radios or a physical board.

## Setup

| | |
| --- | --- |
| Build | frozen headless sim, uncommitted work for issue #491, sha256 `0c1042bcbf0e6b826ed0c9f9baa886f25a72ec5f4c96f7ab1c3596c08f5f7742` |
| Personas (invented) | Pim, 7, reads short words slowly, impatient, taps again. Oki, 9, reads well, wanders. Juno, 6, does not read, watches the pictures |
| Goal | "We are in the same room, each with a board. Race each other in Rally, then again, then stop." |
| Brief | On three boards, the kid on the board switched on first is late in four ways: does nothing; taps Again but does not hold the board up; leaves by the orange sign; puts the board down mid-race. Then the first of these on another board, an ordinary race and rematch, and two boards. Does anyone wait without knowing why, get thrown out, miss an invite, or see boards that disagree? What the screens should say was not told |
| Fixture | Profiles made by script. Each board finishes one solo race first, so Rally opens on the track cards |

**Method.** Two or three sims in a private network namespace, advanced together 33 ms at a time, driven by touch and tilt. Every picture of every
board was read. `dbg lastlap` ended races sooner, so lap times mean nothing; no other `dbg`, no state queries. No game source, tests or
diffs were read; the repository's and the app's briefs were in context. The agent had played earlier builds of this flow, so this is no
evidence of first-time comprehension.

**Replay.** `SNAP=... WORK=... unshare -n inputs/late_host_repro.py`, or with scenario names. A second full run in fresh processes gave the same
73 pictures, pixel for pixel. Pictures show the boards side by side, the first switched on at the left.

## What happened

| Pim, late on the first board | What the boards say | Gets back in? |
| --- | --- | --- |
| Does nothing (`dawdle_first`) | "Tap Again! Starting in 28" against "Waiting for Pim 28". At zero "Wait here. You're next!", Again gray, against "Pim is not ready". When both friends finish, Again lights up; he taps, they read "Pim wants again!" | Yes, all three race. `01-first-board-is-next`, `02-first-board-asks` |
| Taps Again, board flat (`not_held`) | "Friends are ready! 20" over an empty ring. At zero he is back on Results: "Wait here. You're next!" | Yes. `04-not-held-up` |
| Leaves by the orange sign (`walks_off_first`) | The launcher, then empty track cards. The friends' race goes on undisturbed | Not while they keep tapping Again. As soon as one goes to Tracks he sees that face on Race!, and all three race once both have |
| Puts the board down mid-race (`puts_it_down`) | "Pim paused, go again in 8" in the race. Then "Waiting for Pim 28", which now runs out: the two race. He picks it up, resumes, finishes: "Wait here. You're next!" | Yes. `06-board-put-down`, `07-friends-have-seconds` |
| Leaves it down through a whole rematch (`stays_down`) | He finishes while they wait again: "Tap Again! Starting in 17" against "Waiting for Pim 17" | Yes. `08-late-but-in-time` |
| Misses two starts, then both go to Tracks (`misses_two`) | Their faces go gray one by one, then Again becomes Replay | Yes, on the cards |

**The same on another board** (`dawdle_last`, `walks_off_last`): the same words and faces at the same moments. Pim could not tell which
board he has. `03-last-board-is-next`

**Everyone on time** (`three_boards`): a race and two rematches, the same order and times on all three boards.
**Two boards** (`two_boards`): race, Again, Tracks; "Oki wants again!", then a gray face and Replay, then each other on Race!.

## Findings

No Blocker or Major.

1. **Minor. The page does not say how to hold the board to the kid who needs it.** Pim taps Again with the board on the table. With friends
   waiting the line is "Friends are ready! 20"; the ring stays empty and only the drawing of hands on a wheel hints at why. Pim would tap or
   wait until zero. He loses one race and is told he is next. "Hold like a wheel", which the pause page says, would tell him.
   Repro: `not_held`. `04-not-held-up`
2. **Minor. A kid who left sees no sign of the friends.** Back on the cards, nothing says that they are racing, on any board. The friends
   finish, tap Again and go off once more, not knowing he is back. He left by himself and gets back as soon as one goes to Tracks, but until then
   he waits without knowing why. The same on the first and the last board. Repro: `walks_off_first`, `walks_off_last`. `05-walked-off`
3. **Minor. "Pim racing..." while his board lies on the table.** The friends' Results say he is racing; his board says "Hold like a wheel" with Resume gray.
   In the race the friends did read "Pim paused". The wait now ends by itself, so it costs at most 30 s. Repro: `puts_it_down`. `06-board-put-down`

## The questions

- **Waits without knowing why?** Only finding 2. Once two are ready, the wait shows the late kid's name and seconds. Before that, one kid alone reads "Waiting for Juno..." with no
  seconds, with a back arrow on the page (not tried here).
- **Thrown out?** Nobody. A late kid stays on Results.
- **Misses an invite?** Only after leaving by the orange sign (finding 2).
- **Boards that disagree?** Names, faces, seconds, places and times agreed in every picture. The one mismatch is finding 3. "Races together" differs
  between boards after someone sat out, rightly: it counts each kid's own races.

## Experience

- **Understanding:** Again going gray and lighting up works without reading, so Juno can follow it. "Wait here. You're next!" is short enough for Pim, and it is kept.
- **Fairness:** being late costs one race, never the place. The two who are ready lose at most 30 s.
- **Boredom:** 30 s of looking at a full ring is long for Pim when he is one of the two waiting; the falling number helps.
- **Recovery:** every late start was recovered from with the buttons on the screen, without an adult.
- **Stopping:** Pim and Oki after the second or third race, satisfied. Pim would also stop if he came back to empty cards (finding 2).

| Gesture or interruption | Tried here |
| --- | --- |
| Tap on gray Again | Nothing happens, as it looks |
| Board flat before the start; flat mid-race, then resumed | Yes |
| Leave to the launcher and come back | Yes |
| Off-centre taps, drags, long presses, double taps | No, see the previous record |

## Not tested

Four boards; weak or lost radio; a board going dark, sleeping, restarting or losing power while its friends wait; a real board; long or
Ukrainian names; tracks other than Desert Canyon; a whole race without `dbg lastlap` on this build; Tangle; the automated suite.

## After the playtest

Code review then changed three things no picture here shows: boards on an older version no longer pair with this one, a timer left over from a missed
start is cleared, and a board out of reach for a moment no longer makes its friends read "Lost". The replay on the final
build (sha256 `b7a1085a9f2c6850d3811d87a06471217c4c47c4e9fd1f9fdd22c1a17f291537`) gives the same 73 pictures, pixel for pixel, so the verdict stands for it.

The three Minors are deferred:

1. **How to hold the board:** the line belongs to the how-to card every game shares; changing it is a change to all of them. It costs one race and the drawing shows the hold.
2. **A kid who left sees no sign of the friends:** joining a party that has started is not built, by design. The kid left by choice and is back in once a friend opens the cards.
3. **"Pim racing..." while his board lies flat:** the wait ends by itself within 30 s.
