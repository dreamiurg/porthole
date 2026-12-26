# Dawn · the map

![The opening card, the star by the bakery, the star near the beavers, the river's story, the list with one gold rim, the star near the badger, the list with two gold rims, and all done](pr.png)

The star carries a picture of whoever is waiting, and that animal stands where the star leads. A tap on the star walks
the traveler along the path to the next door. The bell opens a list of pictures: a bell on a picture is a bell rung, and
a gold rim is a rebuilt adventure finished. The opening card stays until both players tap it. The spec and its reasons
are in [quests.md](../quests.md).

It replaced a star with nobody in it, a list of seven words and an opening text on a four second countdown.

## How it was played

Six pairs, each on a fresh pair of simulators. Two separate agents played each pair. Each one saw only its own screen
and passed the other nothing but short spoken lines, which are in [said.txt](said.txt). They got no source, design or
hints, only "play Dawn together and see what there is to do". Every name is an
invented persona.

| Pair | Walk to the beavers | Walk to the badger | Finished both |
| --- | --- | --- | --- |
| Tess, 8. Jun, 6 | about 65 s | about 240 s | yes |
| Nia, 7. Theo, 6 | about 57 s | about 225 s | yes |
| Ravi, 8. Elsie, 5 | about 40 s | about 180 s | yes |
| Oscar, 8. Mabel, 6 | about 40 s | about 60 s | yes |
| Lena, 9. Kofi, 6 | about 40 s | about 95 s | yes |
| Ines, 7. Hugo, 8, on the released code | about 25 s | about 100 s | yes |

All twelve could say who needed them, and all twelve could read in the list what was left to do.

The simulator's clock moves only while a player acts, so these times are not real playing times.

## What changed because of them

| Finding | Change |
| --- | --- |
| The star jumped from side to side and hid under the buttons. | It stays on one side, clear of the buttons, and holds still over the goal. |
| Every bend took another tap. The walk to the badger lasted four minutes. | One tap on the star walks the whole room. |
| The two took different ways around a wall and pulled the rope tight. | Whoever is behind follows the one in front, who waits. The line says "Catch up!" or "Wait for pal". |
| Every new room named another room, as if it were a new errand. | The line says "To the beavers" through every door. |
| A tap meant for the path closed the story before one player saw it. | A story takes no tap until the fingers have rested. |
| Tapping on the beavers did not go to the beavers. | They count as the star. |

After the fifth pair a code review found that two followers could wait for each other, and that a follower shook beside a
friend who stood still. Host tests now cover both, and the
sixth pair played the result.

## Known and left as it is

- The walk to the badger crosses two rooms and feels long. Both players of the sixth pair said so, and nothing shows how
  far is left.
- House shows a bell that River trip earned, and the list has seven pictures for six bells.
- The star can cover part of what it points at.
- In the fifth pair one player again closed the badger's story unread, with a tap aimed more than a second after it
  opened. A playtester acts on its last picture, so a child watching the screen may not do this. Real play will tell.
- The hedgehog, the chick and the rabbit do nothing when tapped.
- The dots on the map don't say which one is you.
- Real children on two boards have not played this version yet. The simulator cannot show touch feel or frame rate.
