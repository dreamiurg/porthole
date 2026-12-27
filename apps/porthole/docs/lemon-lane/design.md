# Lemon Lane

## Cart

Dad gives the player five lemons. Serve the first drink to Mouse, then change the price to see who stays.
Everyone in the first group can afford two coins. Three will pay three, one will pay four. After this group,
each visitor has a budget and a taste for sugar. Those stay fixed until the group leaves. A new group can
have different preferences. High prices can empty the line. An offer only covers cups the player can make.

- **Day 1** ends when the free lemons run out. One empty cup and a lemon make a drink.
- **Day 2** introduces buying lemons for a coin each. Two profitable groups unlock the next lesson.
- **Day 3** offers a free taste. Try sugar on the same group at the same price, then serve Mouse.
- **Day 4** adds the sugar shop. A cube costs one extra coin per drink. Sweet can attract more guests but
  it can also cost more than the player charges. The first loss each day pauses after one cup. The player
  can change the price or recipe for the rest of that group. This market continues on later days.

Each local date gives up to four groups. Missing a date never skips a lesson. An unfinished purchase or
receipt can be resumed before changing lessons. Only Buy charges for ingredients and only Sell pays out,
before the animation. A receipt subtracts the cost of ingredients used to show the margin. What if?
tries another choice with the same stock and visitors, without changing money or stock.

## Town

Town keeps its own wallet, equipment, map and stories. Returning players can reach it from the first gift.
New players can try Town on any closing screen. Once they visit, a shortcut also appears on the open stand.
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
- A v2 profile stores 80 bytes. It keeps all fields from the 32-byte v1 Town save and appends the Cart
  before the checksum. An interrupted preview can be poured again safely. A completed sale reopens on the
  receipt. An interrupted story resumes on its current page. The clock never changes earnings or stock.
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
