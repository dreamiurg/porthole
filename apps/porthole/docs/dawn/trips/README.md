# Dawn · six bells together

Tested revision `9f13473c` on top of `9333ee1c`. The design review asked
for both players to make decisions. We split the clues between the boards,
let the digger choose either tunnel and added the antler pull after a hook.

![A split vote, the honey, the house, the shadow, a lift, a ghost, the giant, a landing and the map](pr.png)

Follow the star on foot or open the gold bell in the upper left on both
boards. Pick the same card. A gold fill marks your choice, a blue rim
marks your partner's. Earned bells stay in the book. Replaying a card
trades the opening jobs without trading animals. In the [Bakery](../bun/README.md)
either animal can take the honey.

## Independent play

One independent tester played both sides without source, routes or debug
state. Pia, 7, reads short words and taps early. Bo, 9, rushes and
overshoots. Both are fictional. The brief was “Find Dawn, open the bell
in the top left on both screens and try House, Shadow, Mine, Echo and Giant
together. Can you get five bells and would you carry on?” This tests the
controls and the clues. It cannot establish
how often two children would talk.

The [first visit](first.txt) on host build `c6193c88` earned
[five bells](first-five.png). Different votes waited. Wrong moves cost no
progress. The pair left after Shadow, found [two bells](b_Remap.png)
on reopening and kept going. The giant was the most satisfying rescue,
but a late jump left one player [hanging above the lake](a_G5pair.png).
Freeing the giant felt like a good stopping point because the pair had
finished a rescue. The tester would come back for the missing Bakery bell.
The brief named the bell, so unprompted discovery remains untested.

For the [second visit](second.txt), the tester retried early touches,
changing jobs, an interrupted walk and the last jump. Build `8925ab05`
preserved [both stamps](b_Qmap.png) and [landed both players](a_Gfin.png).
We separated the bell and the words on the pairing card after that pass.
The tester [followed the bell](card.txt) from the [revised card](b_countdown.png)
on the final build, completed House and checked the [first stamp](a_Hmap.png).

## Playing the final build

The [paired run](replay.txt) used host `snap` SHA-256
`862e597f6c95cc545de6ab22ddcf85bb62e33833e7d62c49857d218d19256fbf`.
Two fresh launchers ran over loopback. We [paired](a_pair.png), walked to the Bakery, tried
the wrong gate, brought back the fawn and tried [different votes](a_disagree.png).
We played the other five twice, including opposite tunnels and changing the
order of the tiles. The [six stamps](final-six.png) stayed at [six on replay](a_r_gmap.png).
All [six cards](a_r_m2.png) stayed available.
In the web preview both players also cleared House using keyboard tilt.

The traces use `a` and `b` for one board and `p` for both. Coordinates
use the 160 × 160 game grid. `t N` advances each board N times by 33 ms.
`s name` marks a native screenshot pair. Selected captures are linked here.

| Place | What the two players had to do |
| --- | --- |
| House | Compare the [roof](a_house.png) and [sluice](b_house.png) clues. The pilot [alone](a_halone.png) cannot pass. The pair [trade jobs](a_hthree.png) halfway down the river. |
| Shadow | Call the lamp direction, then walk across the shadow. A [wrong turn](b_swrong.png) used to show an upper target while asking for a lower light. The target now lights only when connected. A mirror reverses the second crossing. [Rabbit freed](a_swin.png). |
| Mine | The digger's [shaft choice](b_mpick.png) changes where the other player must prop the roof. The [lift](a_mlift.png) exchanges levels. We tried the [opposite shaft](b_r_mpick.png) next. |
| Echo | Compare [the caller](a_e3.png) and [the catcher](b_e3.png). The catcher can move while the route is forming. A [miss](b_emiss.png) lets the ghost come around again. Both return to [four plates](a_ewin.png). With just two symbols, guessing still works. |
| Giant | Call height and side. After hooking each antler the guide must now [pull left](a_tug.png) or [right](b_tug2.png). The lilies mark both banks. [One jump](a_galone.png) waits for the other end of the thread. [Both land](b_gwin.png). |

House gives the clearest reason to speak. Mine lets the digger change
the plan. Giant has the clearest payoff. These are short encounters once
the solutions are known. The second run tests exchanging jobs and does
not measure long-term interest. Neither physical tilt nor radio range
was tested.

## Pixel art

Both views use the same host positions and camera. The local arrow and
clues differ. The pixel audit passed all 294 native frames in the paired
run. An independent review of 60 ordered frames checked the pairing card,
directions, job changes, the lake landing and the last map. There was no
blocking visual finding. The small mirror sits close to the lantern during
the swap. We checked timing and controls during play.
