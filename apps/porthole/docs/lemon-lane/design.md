# Lemon Lane

## Cart

Dad gives the player five lemons. Make a drink for Mouse, then choose a price for each guest. A guest
waits as long as the player needs. The same guest sees one offer, then the price and reply stay on screen
until the player taps Next. A refusal leaves the ingredients and cash alone and uses one visit. Price and recipe
changes never reroll budgets. A short line or a nearly empty purse makes unsold cups matter.

- **Day 1.** Learn from changing the price while the fruit is free. Five lemons, ten chances including Mouse.
- **Day 2.** Buy lemons for one coin each. Make a batch small enough to sell. Uncut fruit keeps. At closing
  pour out unsold cups once, then show the day's cash. Dad can give one lemon to a player with no stock or coins.
- **Days 3 and 4.** Mouse tries a free strawberry drink. The following morning a berry costs one coin. Tap
  its picture at the counter to buy, add or remove it. The sale shows the price less each fruit's cost.
- **Day 5.** Blueberries arrive. Three early guests are followed by three to five thirsty soccer players,
  then three guests on smaller budgets. Headbands and coins give clues. The price that sells on the field
  can be too high after the match. The same prices and fruit cost the same regardless of earlier taps.
- **Day 6.** Visitors might have brought juice, be on a school trip or be looking for berry drinks at the beach.
  Only six more lemons are available at the shop. Both berries can go in a cup. A guest may want only lemon.

## Building at the cart

After day six the player can open as usual or spend part of the morning budget. A purchase leaves at least
one coin if the player has no lemons. The receipt separates improvements, fruit and sales. Once paid for,
a project stays available. Each morning is a fresh chance to choose how to use it.

- **Day 7.** A sign costs 24. Choose a drink to bring two extra visitors asking for it. They can still walk away.
- **Day 10.** A spot at the pier costs 48. Choose a full day at the park or a boat rush with only six to eight
  visitors. The earliest travelers have the most to spend. Nobody leaves on a timer.
- **Day 15.** A bench starts a yard for 30 coins. Add a bookshelf with a picture story or a goal, 30 each.
  Kick past Cat to bring the team to the park. A save by Cat costs nothing. Try the other side.

Next day on the receipt or the closed cart starts another morning immediately. Home leaves the day
where it is, including across a change of date. Money, uncut fruit and purchases carry over.
An unfinished trade, a reply and the closing account wait for the player. The guest queue is reconstructed
from the seed, event and sign. The last mix and cost stay with the reply even when the last berry sold.

## Cart records

Tap the trophy at the stand, on a receipt or at the closed cart. Each local profile gets one row per
board. Equal scores share a place. Back returns to the same step, with the same balance and guests.

- **Best day** compares how much the cart's balance grew in one full day. Subtract opening coins from
  closing coins, so buying fruit or building something counts on the day it was paid for.
- **First 5 days** compares total earnings through the soccer match, before the changing events and
  building choices. Everyone starts at zero, so this is the closing balance on day five. Until then,
  show progress. Later sales and purchases at the original cart leave this result alone.

After day five, **Play again** on the five-day board offers a fresh try with five lemons and no coins.
Use the same line of guests so a player can try another price against the same budgets. Mouse still
comes first, but the player names the price right away instead of repeating the lesson. The original
cart keeps its money, stock, projects and place in line. Both records can improve. A tie keeps the
earlier record.

Back from a sale or Pause on the receipt saves the try. The play badge on the trophy leads to
**Resume**. The fifth receipt leads to a comparison with the player's best, then **My cart** returns
to the original stall. Players can try again as often as they like.

Save both results with the last guest's reply, even if the guest says no. Older profiles can recover
the last full receipt and, on mornings two and six, the previous balance gives the day-one or day-five
result. Leave unknown results blank. An older group lesson that repeated a day has no comparable
five-day total until the player completes a replay. Town's separate wallet never counts.

## Town

Town keeps its own wallet, equipment, map and stories. Returning players can reach it from the first gift.
New players can try Town on any closing screen. Once they visit, a shortcut also appears when preparing a batch.
Cart returns to the daily game. A new date opens Cart unless there is unfinished Town business.

A beginning reader can count the coins above a guest or tap them to see the pile. Picking a price places an empty
cup only where someone can pay it. The player can change their mind with Back. The pour fills the cups and splits
the coins into costs and what the shop keeps. The receipt is a stopping point. A different crowd gives a reason to
try the other price next time.

## Decisions

- A plain cup costs one. Four budgets of 2, 2, 2, 3 favor a price of two. A group with 2, 3, 3, 3 favors three.
  School and pier start on opposite sides of this decision. A tied result lets the player serve more guests for
  the same profit. The three groups and alternating sign offers repeat after six sales.
- At 12 coins a player can open the shop. Try the table at the park or the press at the pier.
  Switching is free so a player can experiment without selling the shop. Another 16 buys room for both.
- Two coins buy two berries. One guest orders the four-coin drink if it is on the menu. That sale uses one prepaid
  berry. Profit includes its cost. Cash only changes hands once. The poster has a fixed cost and shows the offers
  and remaining capacity before a decision. It can pay, break even or waste coins.
- The square is an activity with the till closed. A book picnic and a dog walk each have four endings. Opening the
  other neighbor keeps every stamp. There is no destructive reset in the game. Players have separate profiles.
- The 176-byte v5 profile adds a replay after v1 Town, v2 group Cart, the v3 live counter and v4 records.
  Old group sales, partial orders and comparisons keep their original terms until the stand. At handoff
  each unused cube becomes one strawberry. On an already closed day only the last sale is known, so show
  that receipt. A mid-day handoff starts the new account from the transferred balance.
- The shell's existing open, screen and close events can distinguish visits to the counter and square. They cannot
  say why a player left or whether a price was understood. Compare those choices in visible play.

## Art and type

Run `python3 games/lemon-lane/tools/lemon_art.py --check` from the app directory. See
[illustration sources](../../games/lemon-lane/art/prompts.md). The park group's scene uses a close view of the
readers from the square. The game retains one 57,600-byte index buffer, with a 960-byte expansion row on the stack.
The platform owns both 460,800-byte framebuffers. The firmware decoder temporarily allocates one tinfl state during
scene changes. The game needs no SD card.

Nunito Black is the weight 900 instance of [Nunito](https://github.com/google/fonts/tree/main/ofl/nunito)
under the [SIL Open Font License](../../games/lemon-lane/art/fonts/OFL.txt). From the app directory, with
`lv_font_conv` 1.5.3 installed, regenerate the 4-bit ASCII tables with

```sh
mkdir -p build
for n in 22 28 36; do
  lv_font_conv --font games/lemon-lane/art/fonts/Nunito-Black.ttf --range 0x20-0x7e --size "$n" --bpp 4 \
    --format lvgl --no-compress --force-fast-kern-format --lv-include lvgl.h \
    --lv-font-name "lemon_font_$n" --output "build/lemon$n.c"
done
python3 tools/fontconv.py --game lemon build/lemon22.c build/lemon28.c build/lemon36.c
```
