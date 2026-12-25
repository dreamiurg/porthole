# Times Cards: playtest of slow days

One agent acting two invented children on the simulator; no real children, no board. Build: `snap`, sha256
`a26a6ffee2b9`. **Verdict: Ready**, with the Minors below to fix or defer. The agent had played earlier builds and seen
the design doc, so this says nothing new about first-time understanding.

**Earlier builds:** `796138d432af` dealt 2x in table order (Major); `8995551b5a46` and `0f658d35f635` still ran down it.

**Brief.** Pim, 6, just starting, 8 to 9 s on every card: seven days, two rounds a day at about 2:15 and 5:20 PM, one
miss on day 1 and one on day 3. Oki, 8, about 2.5 s a card: three days, one round and one miss a day. List every
question and the daily deck page. Can green be earned by counting on? Is slow and right ever treated as wrong? Is
anything marked done too soon?

**How.** `--serve`, from the launcher, ordinary taps, no `dbg`: launcher arrow (96,135) twice, card icon (35,72), Go
(80,132), card (80,70) after 8.0 s (Oki 1.7 s), answer 0.8 s later at (52,73) (108,73) (52,104) or (108,104). `skip`
passes the hours; the kid is then picked again from the player list, so play time refills as after a real break. A
script read the sum off the frame; all 141 answered frames were checked by eye on contact sheets.

## Questions in order (`!` = missed on purpose, `r` = its "One more try", `/` = next round)

| Pim | Two rounds a day |
| --- | --- |
| Day 1 | 2x2 2x3 2x4 2x5 2x4! 2x2 2x3 2x5 2x4r / 2x2 2x3 2x6 2x4 2x5 2x7 2x8 2x9 |
| Day 2 | 2x2 2x4 2x6 2x8 2x3 2x5 2x7 2x9 / 2x6 2x5 2x7 2x4 2x8 2x2 2x3 2x9 |
| Day 3 | 2x8 2x6 2x3 2x5 2x2 2x10! 2x4 2x9 2x10r / 2x7 2x10 3x2 2x4 2x5 3x3 2x8 2x3 |
| Day 4 | 2x10 3x2 3x4 3x3 2x5 3x5 2x8 2x3 / 2x4 3x4 3x6 3x5 3x3 2x10 3x2 2x9 |
| Day 5 | 3x6 3x4 3x5 3x3 3x2 3x7 2x10 2x9 / 3x7 3x6 3x8 3x4 3x5 3x9 2x6 2x7 |
| Day 6 | 3x9 3x7 3x8 3x4 3x5 3x10 3x6 2x7 / 2x6 3x10 4x2 3x8 3x7 4x3 3x9 2x2 |
| Day 7 | 3x10 4x2 4x3 3x7 3x9 4x4 3x8 2x2 / 4x4 4x2 4x5 3x10 4x3 4x6 2x10 3x2 |

| Oki | One round a day |
| --- | --- |
| Day 1 | 3x9 3x10 2x2! 2x3 2x4 6÷2 2x2r 2x5 4x2 |
| Day 2 | 2x2 4x3 3x9 5x6 5x7! 6÷2 4x2 6÷3 5x7r |
| Day 3 | 3x10 8÷2! 5x7 4x3 4x4 8÷2r 6÷3 8÷4 5x6 |

## Deck page (green / brown / pale) and stars

| | Day 1 | Day 2 | Day 3 | Day 4 | Day 5 | Day 6 | Day 7 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Pim | 2x 1/8/1 | 2x 1/8/1 | 2x 9/1/0 | 2x 9/1/0 | 3x 3/6/1 | 3x 6/4/0 | 3x 9/1/0 |
| Pim's stars | 2, 4 | 4, 2 | 6, 4 | 6, 4 | 6, 4 | 4, 4 | 6, 4 |
| Oki (stars) | 4x 1/1/8 (0) | 4x 2/1/7 (4) | 4x 3/1/6 (4) | | | | |

## Steps along the table (Pim, from round 2 of day 1)

| One up / one down | `796138d432af` | `8995551b5a46` | `0f658d35f635` | This build |
| --- | --- | --- | --- | --- |
| Until the 2x row went green, 29 steps | 23 / 0 | 4 / 10 | 6 / 1 | 6 / 1 |
| To the end of day 5, 64 steps | 32 / 2 | 4 / 22 | 7 / 9 | 10 / 6 |
| Longest run of cards | 8 up | 5 down | 5 down | 3 up |

## Findings

1. **Gone, was Major, then Minor: runs along the table.** The longest is 2x7 2x8 2x9, when Pim first meets them; to day
   7 it is 13 up and 7 down of 92 steps. Every fact that went green had also been right away from its neighbours.
2. **Minor, remains: day 2 shows no progress.** New order, but the same eight cards twice; no dot changes. 2x10 waits.
3. **Minor, remains: stars look unfair.** Pim's perfect round paid 2 (day 2), one with a miss 6 (day 3). Oki's day 1,
   8 right and 1 missed, paid nothing: "Almost a star!"
4. **Minor, remains: questions leave the page.** Oki gets 5x6 on day 2 under a 4x page, before 5x2. His 4x2 is green
   after two four-way picks. Pim's 3x work on days 3 and 4 does not show; nor does his 4x on days 6 and 7.
5. **Nit, remains:** nothing says what green and brown mean; "0 Missed" is red; "8 of 8" ends as 8 right, 1 missed.

**Does Pim move on?** Yes: 3x cards on day 3, "Next up: 3 x!" on day 5, 4x cards on day 6. **Slow and right:** never a
wrong-answer word or colour; only a chosen wrong answer was red. **Where they stop:** Pim in the second round of day 2;
Oki after day 1, with no star.

![Row 1: first build, day 2. Rows 2 and 3: this build, days 3 and 5. Row 4: end cards, last deck](slow-days.png)

**Not covered:** days away on this build, a slow child often wrong, off-target taps, sound, a reboot, the automated
suite, a board.
