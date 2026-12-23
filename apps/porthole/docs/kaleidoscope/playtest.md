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

# Dragging, 2026-12-23

A finger moves the glass as well as a tilt. Two new players, source-free, same emulator; both names are invented. The child
was not told what the toy does, but was asked to try slides, so "found it alone" is a judgement.

- **Oki, 6.** Reads short words slowly, presses for up to 2 s, fingers roll, holds the board crooked. Goal: find out what it
  does, change what is seen, go home.
- **Tamsin, 38.** An eye for touch interfaces. Asked: does the picture follow my finger, and what feels wrong or cheap?

First pass (build `e27e93f1`): not ready.

| Finding | Resolution |
| --- | --- |
| Slides of 3 to 8 units moved the glass, then swapped it on lifting (4 of 32) | A press is a tap or a drag, never both; the line between is the shell's own, 8 logical px |
| Leaning, the glass slid 10 to 30 px off the finger, and flowed on under a stopped one, then froze in one frame | While a finger is down it alone moves the glass; the lean takes over when it lifts |
| A flick braked by three quarters as the finger lifted | The finger's own speed is handed on, at any frame rate |
| A slow slide began with a hop | It starts from where the finger is |

Second pass (build `b8b4bb7a`). Oki: **ready**; 32 slides and 150 very short ones, none changed the glass by accident; 29 of
29 sloppy taps gave new glass; sliding on the card starts the toy. Tamsin: the picture follows the finger in all five sets,
flat and leaning (0.77 to 1.15 of its way, the spread being the glass's own depth), the circle turns it both ways, a flick
leaves at the finger's speed and is at rest in about a second. Left from it:

- 34 of the 150 very short slides did nothing. Fixed: the last build (`5287ad85`) moves the glass from the step that crosses the line.
- Tamsin's one Major, not changed: a finger must go 9 units (3 mm) before the glass moves, and lifting sooner gives new glass,
  however slowly it went. Small children's taps roll that far, and pouring for them matters more than the finest nudge.
- "Tip to start" on the card reads oddly under "Drag or tilt it". The line is every game's card's, so it stays.

Not covered: a real finger's noise, and how it feels at the board's frame rate.

Screens: `drag.png` (the ring marks the finger): a slide in Sunrise, a circle in Lagoon, the card.
