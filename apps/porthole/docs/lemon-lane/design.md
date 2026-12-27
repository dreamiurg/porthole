# Lemon Lane

A beginning reader can count the coins above a guest or tap them to see the pile. Picking a price places an empty
cup only where someone can pay it. The player can change their mind with Back. The pour fills the cups and splits
the coins into costs and what the shop keeps. The receipt is a stopping point. A different crowd gives a reason to
try the other price next time.

## Decisions

- A plain cup costs one. Four budgets of 2, 2, 2, 3 favor a price of two. A group with 2, 3, 3, 3 favors three.
  School and pier start on opposite sides of this decision. A tied result lets the player serve more friends for
  the same profit. The three groups and alternating sign offers repeat after six sales.
- At 12 coins a player can open the shop. Try the table at the park or the press at the pier.
  Switching is free so a player can experiment without selling the shop. Another 16 buys room for both.
- Two coins buy two berries. One guest orders the four-coin drink if it is on the menu. That sale uses one prepaid
  berry. Profit includes its cost. Cash only changes hands once. The poster has a fixed cost and shows the offers
  and remaining capacity before a decision. It can pay, break even or waste coins.
- The square is an activity with the till closed. A book picnic and a dog walk each have four endings. Opening the
  other neighbor keeps every stamp. There is no destructive reset in the game. Players have separate profiles.
- A profile stores 32 bytes. An interrupted preview can be poured again safely. A completed sale reopens on the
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
