# Kaleidoscope playtest, 2026-12-23

Two independent players, neither shown the source, on the emulator (`snap`, 480x480 stills and scripted touch, tilt and
shake). Motion was judged from runs of stills; nobody has yet held it on a board. Both names are invented.

## Pim, 6

Brief: just reads short words, has never seen the game, presses for up to two seconds, holds the board crooked, wants to
find out what it does. Goal: play for as long as it is fun, change the glass, get home.

First pass (build `ede63e78`): not ready, close. "That one, shiny!" Tilt, tap and shake were all found without help.

| Finding | Resolution |
| --- | --- |
| Slow presses (over 0.6 s) gave no new glass | A press shorter than 2 s pours; longer only holds the picture |
| The faded home sign was lost on the cream glass | It rests at two thirds there, a third on the dark sets |
| A small tilt could close the card within a second | A tilt counts only after 2 s; the card stays 6 s |
| A slide gives nothing; the card's "Tip to start" looks like a button | Left: a tap there works, and the card is every game's |

Second pass (build `54741ac8`): **ready**. Presses of 0.5 to 1.9 s all poured, the sign was found on every glass, home
worked while faded and mid-change, no strobing when mashing (at most 20 of 255 between frames). Expected play: two to
three minutes a visit, which suits a toy.

Third pass (final build `3a0e66de`, after the code review's fixes): **ready**. Quick double and triple taps never feel
ignored, a long lean laid flat settles without running back, the card's own press changes nothing. The largest step in
brightness between two frames was 20 of 255.

## Maren, 41

Brief: an adult with an eye for objects, handed the board at a table. Asked: is it beautiful, and what looks cheap?

First pass (build `ede63e78`): nearly.

| Looked cheap | Resolution |
| --- | --- |
| At rest the glass rushed by | The wandering is a third as strong |
| Overlaps burnt out to white | Glass also takes some of the light behind it |
| The cream set was flat and milky | Stronger colours, darker edges, a little multiply |
| A dirty brown rim | Each set dims toward its own dark hue |
| Every highlight the same | Hot spots differ from piece to piece |

Second pass (build `54741ac8`): **beautiful** on four sets, the cream one "pretty". Then: olive overlaps and sparse frames
on cream (less multiply, more pieces) and milky pale pieces (more tint in Aurora's mint and Lagoon's ice).

Third pass (build `d79c3e05`, the final look): **beautiful, all five; nothing left that looks cheap.** Cross-fade, shake, card and
home rechecked. Improvable, left: gold over blue on cream is a little dull, and a night picture can have a wide dark band.

## Not covered

A real board: its colours, its frame rate and how the tilt feels in the hand. Two fingers, a second profile and sleep in
the middle of a visit were left to the automated sweeps.

Screens: `pr.png` and `screens.png` beside this file; the inputs behind them are `tests/playtests/f1_kaleidoscope.txt`.
