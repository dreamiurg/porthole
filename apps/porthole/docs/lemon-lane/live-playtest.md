# Lemon Lane live cart playtest

Independent agents used the host simulator through the launcher, with only the screen, taps, waiting
and restarts. Bo and Kit are invented playtest personas. A fresh profile covered the first morning.
Later starts used separate prepared saves so the player could try each decision in isolation.
[Sales and closing](live.png) and [Projects and the yard](yard.png) show the round display.

The original live cart simulator had SHA-256 `799438085f157abbee5102d39982a663f9f394d543271b77e004d5c0f809292f`.
The review set covered 70 ordered frames across the routes. Some are separate runs of the same day.

## Choices and outcomes

| Start | What happened |
| --- | --- |
| Bo, 7, first morning | Raising the price to five got a refusal. The next guest bought at two. Reopening the closed cart kept ten coins. |
| Paid lemons | Asking six through eight visits left four prepared cups. The waste screen came before the receipt. Buying four lemons took ten coins down to six. |
| First berries | The tasting introduced strawberry. A separate fourth-day regression sold below cost and switched back to plain lemonade. |
| Match | Bo changed the offer as the team came and went. The receipt showed 24 at opening, 8 for lemons, 6 for berries and 28 from sales. Closing with 38 survived reentry. |
| Limited stock | Bo mixed a purple drink. A guest who wanted plain lemonade declined blue without taking any fruit. The next guest accepted red. Six new lemons were available. The balance rose from 38 to 45. |
| Kit, 9, sign | Kit cancelled, bought, hid and restored a sign. Two guests requested the advertised mix. One refused five and the next paid four. The balance went from 50 to 36 including the sign. |
| Pier | Buying the pier and sign left four of 76 coins. Changing venue was free. A plain sale funded a berry. Kit finished with 18. |
| Yard | Kit bought a bench, goal and books, read the boat story, missed a shot, then scored. The team came to the park. The receipt showed 50 coins left from 126. |

On the final replay Bo sold out for 11 on day one. The next prepared start let Bo buy five lemons,
mix three and keep two for a refill. Overpricing the refill wasted two cups and the screen suggested
a lower price. The third morning's free taste prompted a search for a berry button. The shop starts
selling berries the following morning, when Bo freely switched from red to plain and back.

## Findings and retests

- **Major, counter controls.** With two guests left, a second lemon purchase could take the place of Make
  drinks under the player's finger. Keeping Make drinks centered and moving Buy more above it let the
  same taps buy two lemons once and prepare two drinks. The match replay closed with 38 instead of 36.
- **Minor, ownership and aim.** The sign preview looked tappable. It now opens the picker. Changing the
  picture brought two matching orders for free. Purchase buttons say Buy for and show the amount. A line
  down the net now shows the two targets. On the final replay Cat saved a shot at (76,59) and the retry
  at (82,60) scored. The pier switch preserved the remaining 28 coins.
- **Minor, pacing.** Repeated shopping felt slow on a twelve-guest day. Retain explicit quantities for now.
  Buying too much can tie up money needed for berries.

## Checks and limits

For plain lemonade in batches of up to four, the host comparison tried all six fixed prices on each of
500 match queues. Charging three, then five during the match, then two beat the best fixed price on 487.
Mean net coins were 20.014 with that change and 11.314 at a constant three. This measures the opportunity
to respond to the crowd. It does not measure how often a player will find it.

The original four-morning test used clock jumps. The layout
audit reported zero failures or warnings. The pixel report flagged off-grid pixels on all 40 Lemon Lane
captures. The screens use 2x scenes, a 3x front guest and native controls.

The host tests load older saves, restore unpaid and settled offers and check the ledger. An immediate
power cut after picking a new sign picture reopened the picker with the sign still owned. Waiting five
seconds preserved the picture. Normal exit and return worked. Town keeps its separate wallet.

No children or physical boards took part. Touch feel, frame rate and interest over real weeks remain untested.

## Playing more than one day

A fresh independent simulator player, Bo, 7, used only visible controls from the launcher. Receipts
showed 11, 15 and 25 coins on the first three days. Bo would have stopped at the second receipt.
The strawberry tasting gave a reason to keep playing. Reopening kept the current guest, the chosen Town
view and the completed third day. Next day opened day four with 25 coins. The final simulator matched
all 114 frames on replay. Its SHA-256 was
`2b99dbbdeb8f40019717ae1fabc390449ff7b38d184b5ccc178c5c0d2e0c9ac6`.

| Choice | Result |
| --- | --- |
| My cart at closing, then Next day | The [four-morning scenario](../../tests/playtests/g3_lemon_cart.txt) kept all ten coins for day two without changing the clock. |
| Next day directly after a loss | After four unsold drinks the player started the tasting with six coins. See the [two routes](next-day.png). |
| Resume after updating | A closed cart saved by the previous beta reopened with Next day. A tap began the second morning. |
| Visit Town after midnight | Reentry initially went back to the closed cart. Recording the date on choosing Town fixed it. The host test reopens Town, returns to the cart and advances once after a clock reset. |

A separate simulator run alternated the two routes through 15 closings without a date change.
Every new morning through day 16 kept the preceding balance. The single-day spending and supply limits
still apply. Two older counter issues remain outside this transition. A last refusal can show zero cups
before the waste message, and two separate taps can confirm the default quantity when buying lemons.

## Cart records

The first review found a confusing difference between the balance, today's earnings and the best
day. The receipt now gives today's gain or loss. The board says which day earned the most.
The final simulator had SHA-256 `f6e79f00ec3d1b55c6040685f11b2812b6c7398c2448e8d8f7b1f602873c10d5`.
The visual review covered 23 frames, including an empty board, long names and tied scores on a full board.

An independent player started as Bo with one guest left at the match. From 22 coins, Bo spent 8 on
lemons and 1 on berries, sold 23 coins' worth of drinks and closed with 36. The trophy showed a
three-way tie for first at 14 earned. Switching boards put Bo alone in first at 36.

The [two receipts and rankings](scores.png) come from separate simulator runs with four pricing
strategies. In this run Bo earned 8 on day two and had 18 coins. The best day was still day one
with 10. At the match Bo finished third for a single day with 12 and first over five days with 34.
Another run checked the saved results at each of 15 closings. The best rose from 11 to 12 on day
seven. The five-day score stayed at 33 while the balance grew to 106.

## Playing the first five days again

The first simulator player found Play again, but the results trophy opened the single-day score.
Returning to the shop also took two taps. The final build opens the five-day board from the results
and returns directly to the stall. A separate visual review covered 38 frames.
The [replay screens](replay.png) show the start, a pause and a return to the original cart.

| Choice | Result |
| --- | --- |
| Cancel before Start | The original day-five receipt still had 22 coins. |
| Change a price, pause and come back | The trophy gained a play badge. Resume kept the same guest and price. |
| Finish three tries in one profile | Scores of 34, 5 and 34 raised the original 22 to 34 only once. The best single day stayed at 14. The original cart still had 22 on day six. |
| Leave a later cart | The host test returned to the same day-ten line, sign, berries, lemons and balance after a profile switch, a date change and a replay. |

In the independent retest Bo resumed a sale after rebooting with two coins, four cups and nine guests
left. From a separate last-guest checkpoint Bo reached 36, saw first place and returned to the original
22-coin cart in one tap. An older profile without a day-five total could also replay and return
to day seven with all 51 coins. These were simulator runs. The final host build had SHA-256
`9ced1d48443819352d0fbaefb4234a177480a21555fd3ec6e60ecf80b8881744`.
