# Tangle and Rally together, the leftovers: independent playtest

**Verdict: READY, on simulated boards.** No Critical or Major finding. Four Minors and two Nits are open; one of them (finding 1)
misses the 1.5 s target of the playtest brief. It was accepted: by then the cards have been in view for a second, and a longer
wait would make finding 2 worse.

| | |
| --- | --- |
| Build | `snap502`, md5 `1946eea6f7e2d0d6455c2fb9ba830e97`. The first runs were on `snap501` (`ac9d025d777b811ae4bc2c48b3a47dc0`); everything below was run again on `snap502` |
| Older build | `snap13`, md5 `e9944612ed15b4ebc33df96ffd97edba`, for comparison |
| Kids | Pim, 7, impatient, reads slowly. Oki, 9, wanders off. Juno, 6, hardly reads. Imprecise fingers. Oksana, Marisol, Mia, Оля and Тарас fill up to four boards. All invented |
| Brief | "We each have a board. Play Tangle, then Rally, with each other." |
| Added to it | What changed and where to look, so this is not a first-play test of whether a child understands the games |
| Method | Two to four simulators on one private network, touch, tilt and time only. Scripted fingers; the pictures were looked at afterwards. `dbg lastlap` shortens the races of row 4 and the Rally name pages, not the normal pass |

## The four changes

| Change | Result | What the kids see |
| --- | --- | --- |
| 1. The first board leaves Tangle | **Works** | 54 leaves: 2, 3 and 4 boards, six moments from the start of 3-2-1 to 5.5 s after it, new and experienced kids. Each time the friends read "PIM LEFT  A BOT PLAYS", the bots went on, all boards had the same totals, and the next rounds and the next match came. In the older build a two-board round ended at once and gave Oki the points. (`01`) |
| 1b. Three leave one by one | **Works** | The fourth kid finishes with three bots and gets another match |
| 1c. The first board goes dark without a word | **Works** | 12 runs, 2 to 4 boards. The bots stand still for about 3 s, then go on. A board that wakes up after about 8 s is back in the next round. (`02`) |
| 2. Taps that never stop | **Works, see 2** | Gaps of 0.1 to 0.8 s for 25 s never started a match. PLAY works after about 1 s of rest. TOGETHER and the sign work 0.4 s after the title comes, even straight after fast taps |
| 2b. Holding the sign as the title comes | **Works, see 5** | A hold of 0.7 or 1.3 s that began 0.1 to 1.5 s before the title leaves the game |
| 3. Ukrainian names in Tangle | **Works, see 4** | Drawn in the lobby, score row, round card, match result, "WAITING FOR" and "LEFT"; nothing cut or off the glass. (`05`) |
| 3b. Ukrainian names in Rally | **Works** | "Waiting for Тарас", results and "wants again!" are clear, all look-alike letters too. The cards show faces, not names |
| 4. A tap meant for Again in Rally | **Partly, see 1** | Ignored up to 0.9 s after Oki leaves. From 1.1 s on it opens Snow Track. Taps that never stop (four speeds, 12 s) open nothing. Race! and the upper cards work from 0.6 s, the lower ones from 1.1 s. (`06`) |

## Findings

No finding is Critical or Major.

1. **Minor. A tap 1.1 to 1.5 s after the last friend leaves still opens Snow Track.** The target was no track up to 1.5 s. Juno, who hardly
   reads, is then alone on "Hold it like this". One tap on the arrow brings her back. It is better than before: the older build opened it from 0.6 s.
   Repro: step `late_tap`, or `late_taps_as_they_leave` at 1500 ms. (`06`, middle)
2. **Minor. PLAY can feel broken to a child who taps it fast on purpose.** If Pim was tapping when the title came and taps PLAY again within about
   0.9 s, every tap is ignored for as long as he goes on (40 taps tried). PLAY does not light up either, though it does when it works, so nothing tells him to wait.
   A pause of one second fixes it, and TOGETHER, which he needs for his friend, works at once. Repro: steps `on_purpose`, `rest`. (`04`: ignored, then working)
3. **Minor, known. Boards can name different winners of a round** when the last two crash almost together: one says "ОЛЯ TAKES IT", the other
   "ИЙШЩ TAKES IT". The totals agree. In 271 rounds of `first_leaves` and `goes_dark` it was counted twice, both with four
   boards; it was also seen in one round of `ukrainian`, in one more of `goes_dark`, and in 1 of 5 rounds of `rounds` where nobody steers (0 of 120 with steering). (`03`)
4. **Minor. Look-alike letters are hard to tell apart in the small score row.** Ш and Щ differ by one small tail, Ґ and Г by one small tick, and gray
   makes it worse for a kid who is out. In the lobby and on the cards they can be told apart. Color and place still say who is who. Repro: step `ukrainian`. (`05`, middle)
5. **Nit. A hold on the sign that begins in the first 0.3 s of the title does nothing**, even when held 1.3 s. A second try leaves. Repro: step `held_over`.
6. **Nit, known. "PIM LEFT  A BOT PLAYS" is gray, with trails drawn through it.** Juno will not read it, but she needs nothing from it. (`01`)

**Do Rally's cards feel dead?** Hardly. The wait is short, the yellow "Oki left the race" fills it, and Race!, the button Juno needs, is awake first.
A card never lights up under a finger, awake or not, so an ignored tap looks like a missed one.

## One normal evening (step `evening`, three boards, no shortcuts)

- **Tangle** took 43 s for the first match. All three found each other, and every board gave the same result: a bot won, 12 to 5, 5 and 2. One round of AGAIN taps
  brought the next match. Short rounds suit Pim. A kid who is out early only watches, but for seconds. Losing to a bot each time would tire Oki first;
  these scripted kids steer without looking, so this says little about how often that happens.
- **Rally** took 106 s from Race! to Results, three laps. Places and times agreed on all boards: Pim 2nd, Juno 4th, Oki 5th, the last two in the same tenth of a second.
  The friends' faces over their cars make it easy to see whom to chase. Again brought all three into the next race. This is the stronger of the two games together.
- **Where they would stop:** Pim after two or three Tangle matches, Oki after a race or two. Both have a clear end page. This is a judgment, not a measurement.

## Not tested

- Real boards, real radio and real children. Lost messages and weak signal.
- A first play without knowing what changed.
- A board that freezes or loses power in Rally. A first board going dark on the round card or the match result.
- After a frozen board woke up, the match was played to its end, but AGAIN was tapped only by the others, who then waited for it.
- Names in other alphabets, or of more than five Ukrainian letters.
- The automated suite (`make playtest`): this pass played a frozen build and did not build one.

## Run it again

`SNAP=<headless sim> WORK=<empty dir> unshare -n python3 -B inputs/leftovers_play.py STEP`. Steps: `first_leaves` (`SEEDS=2` for more runs,
`SEASONED=1` for experienced kids, which the older build needs), `one_by_one`, `goes_dark`, `rest`, `at_once`, `held_over`, `on_purpose`, `late_tap`, `ukrainian`, `evening`.

Also run from the earlier playtests: `title_up`, `impatient`, `stops`, `skips`, `rounds`, `two_back`, `three_back`, `new_back`, `four_back`
([Tangle](../../../tangle/together-fixes/playtest/README.md)); `late_taps_as_they_leave`, `late_they_leave`, `late_they_leave_four`, `natural_race`
([Rally](../../messages/playtest/README.md)).

Pictures: `01-first-board-left.png`, `02-board-went-dark.png`, `03-two-winners.png`, `04-play-does-not-light-up.png`, `05-look-alike-letters.png`, `06-tap-meant-for-again.png`.
