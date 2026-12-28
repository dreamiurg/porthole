# Fifty: reviews and plays

Each play was a first play by a fresh, source-free `playtester` acting a child on the simulator, through visible
controls only, in English. The personas are invented. None of this is a study with children or a test on a board.
Input traces are in `inputs/`; run one with `build/host/snap --script FILE` from an empty folder with a `build/host`.
A trace fits its own build only: questions and timing changed since. Plays 2 and 4 start from a save with 40 of the 50
states found (`dbg most` in the game's menu), because the small states come last.

| Play | Persona | `snap` SHA-256 | Verdict |
| --- | --- | --- | --- |
| 1 | Juno, 7, reads short words slowly, knows a few states | `5ca83c3562fd` | 2 majors |
| 2 | Nell, 9, reads well, completes collections, quick | `5ca83c3562fd` | 4 majors |
| 3 | Theo, 6, reads a few words, taps before looking | `8f25d29ecfb6` | 2 majors |
| 4 | Ines, 8, a collector with ten small states to go | `8f25d29ecfb6` | 2 majors |
| 5 | Lumi, 7, reads short words slowly, knows a handful of states | `9d7aebcec976` | 1 major |
| 6 | Kai, 8, likes cars, knows about ten states, skips long text | `3b0b73f7b75a` | no major |
| 7 | Mira, 7, reads short words slowly, a finger that slides 1 to 8 units on nearly every tap | `b547dafa115e` | no major |
| 8 | Benno, 6, reads a few words, wants out halfway | `b394f474d470` | 1 major |
| 9 | Suri, 7, very hasty: presses nearly everything twice, brushes the arrow | `b394f474d470` | 1 major |
| 10 | Otis, 6, a slow reader who wants out untold | `8ab5ba77c744` | no major |

The brief to each: the size of the glass, how to write touches in a script, the persona, fingers that land 2 mm off, and
an ordinary goal ("There's a new game on it called Fifty. Have a go", or "You have ten states left. Get them"). After
the natural play: every entry of the menu, leaving halfway, a restart, clumsy fingers. No solution, no design, no source.

No play had a blocker: nothing crashed, trapped the player or lost a plate.

## The screens, read cold

A `game-critic` got twenty frames in order and the taps between them, without being told the game's rules.

| Major | Now |
| --- | --- |
| "It is east" beside an arrow to the left reads as a contradiction | The words say what the hand does: "Pull the map left!" |
| A shape round never says that the white states are the choices | "Tap a white state!" as it starts |
| A road trip repeats "Trip of the day!" when the kid needs to know what to tap | "Tap a white state!" once the car stands |
| The miss seemed to name the wrong state | No fault: the frames left out that the map had been dragged |

Also changed: the capital's star is hidden while the words say to look in the middle, the sign to the goal sits on the
rim.

## Play 1

![Nothing but sea after Hawaii, "west" beside an arrow to the right, a second road nobody drove](play-1.png)

| Major | Now |
| --- | --- |
| After Hawaii the next question began in empty ocean, with no hint | A question that starts far from the mainland brings the map back there |
| "It is west" beside an arrow to the right | "Pull the map right!" |

Also changed: a tap on the car itself no longer drives, each state driven to is named, the shortest way is drawn only
when it was shorter, the first hint of a trip says what to tap.

## Play 2

![Gold for a tap in Rhode Island, a wall that hides which plates are missing, a fiftieth state like any other](play-2.png)

| Major | Now |
| --- | --- |
| The fiftieth state ended like any other round | "That makes fifty! You found them all!", then "All fifty states!", and a golden 50 on the wall |
| The wall did not say which states are missing | An empty place shows its letters, and its name at a tap |
| States driven through give no plate, and nothing says so | By design: the goal's plate is the prize. The trip opens with "Win the NC plate!" when it is a new one |
| A tap in the middle of Rhode Island won Connecticut in gold | A tap well inside another state is that state |

Also changed: "Look inside the ring!", a new plate is called new, no line break inside a number, five pages of ten
plates.

## Play 3

| Major | Now |
| --- | --- |
| On a road trip, with the map dragged away from the car, a tap found nothing and "Tap a white state!" showed none | Such a tap brings the map back to the car |
| Four green buttons that differ only in words say nothing to a child who does not read yet | A picture on each: a magnifying glass, a shape, a question mark, the car |

Also changed: the capital's star no longer shows while a state is asked. It was tapped as if it were a hint. It stands on
the map once a state is found. Mystery state stays a game for readers.

## Play 4

| Major | Now |
| --- | --- |
| A new state found at the first try said the same as an old one | "A new gold plate!", and the round's end counts the new ones |
| A three-line hint lay over Connecticut while the ring asked to look there | One line for the name, one for the hint, and only the hint once the name has been read |

Also changed: a small state whose shape is asked is seen up close, the fiftieth find stays longer.

## Play 5

A first play from the start on the build with all of the above, then ten states before the end.

| Major | Now |
| --- | --- |
| Mystery state asks for much reading about states never met, and nothing says that a guess is fine | "Not sure? Just guess!" once all three clues were read. It stays the way to play for readers: a picture says so on the menu, and three wrong taps still end at the state |

Also changed: a NEW mark on every new plate, on its card and at the round's end; a question whose state lies under the
green sign moves the map a little; a goal under that sign shows on the rim; a tap on the arrow or just beside the words
is no answer; a trip's end shows the whole way. Kept: a trip left halfway starts again, like a round, and its plates
stay.

The same player went over the fixes on build `9acd4b7c370b`: no major left. Two things they still met are changed since.
A trip's goal that lies under words now has its sign beside them, pointing at it, and Maine and New Hampshire no longer
start a question under the green sign.

## Play 6

The last first play, short: a round, a road trip, a mystery, then a later save. No major. "Find the state on the sign and
you win its number plate. Gold if you get it first go. In the car one, tap white states until you reach the star."

Changed after it: when the state asked is in plain view already, the first miss says "Look to the left!" from where the
finger was, with no arrow. Four players had read the arrow as "it is not on the glass". Kept: a tap while the map still
moves picks nothing.
The same player checked the change on build `60faa06517db` in nine cases: the direction was right in each, and dragging,
the second miss and the glow still followed.

## Play 7

After a tap came to mean the place the finger went down on: a round, a road trip and a mystery with a wobbly finger. No
major. "Pull the map and tap it. If you're wrong, it tells you what you tapped and which way to pull." Then 1,800 pairs
of a still and a slid tap in six views: the 1,188 that began on a state gave the same picture each time, 349 of them
lifted over another state.

Changed after it: a slid tap on the water among the small states looks closer, as a still one does. Kept: a slid tap on
open water says nothing, since it may be a short pull; a ring sometimes holds a bigger neighbour, and the next hint
settles it.

## Plays 8 and 9

After leaving a round or a trip came to take a hold. Benno wanted out four times and got out each time, untold, in two or
three presses. Suri brushed the arrow 26 times and kept the round each time, and pressed 69 things twice.

| Major | Now |
| --- | --- |
| "Hold to leave" at the foot of the glass looked like a button, far from the arrow it is about | Flat words right under the arrow, in the question's place, for two seconds or until the next touch |
| A small state pressed twice: the first press looked closer, the second counted as a wrong answer and cost the gold plate | A press within 0.7 seconds of an answer or a closer look is no other answer |

Also changed: the second press no longer wipes "That is Arizona." from the glass, turns a page of the plate wall, or
leaves the game from the page after a round. Kept: a round left halfway is not kept, and nothing says so; its plates
stay.

## Play 10

The words in their new place. A tap on the arrow by mistake in the middle of a question cost nothing, and he went on. He
got out of a round in six touches and eight seconds, and out of a road trip in two. At first he took the words for
something to press, then for what to do. Kept: two seconds is short for a slow reader, but every tap on the arrow brings
the words back, and they stand where the question does.

## Plays 11 and 12

After the map came to stop at the shores and the two round keys came. Wren (6, big swipes) and Abel (8, clumsy), both
new to the game, on build `0b35d02b`. Both reached Alaska, Hawaii and the way back untold, by the picture on the key;
"dots means Hawaii" was a favourite. Neither lost the map: there was always land in view, and turned back it followed at
once. No press of a key by accident cost anything.

| Major | Now |
| --- | --- |
| The arrow sent big swipes past New York, back, and past it again, with New York in view | No arrow for a state in plain view: the words say where on the glass it is |
| California, touched while the whole country showed, was zoomed off the glass | The map comes closer where the finger was |

Also changed: a sideways flick no longer slides the map far up a slanting shore. Kept: a key covers a bit of the west until the
map is dragged; a tap while the map still flies picks nothing; the ring can hold a bigger neighbour.

## Play 13

Nell (7), new to the game, touches at once, guesses wrong and then does exactly what the screen says, on build `4977400c`.
A touch as a round began, the keys and the edge of the map worked.

| Major | Now |
| --- | --- |
| Right after Florida, "Pull the map right!" did nothing, six times: the Gulf shore caught the map | The limit has no bays, and along a shore the map slides. A test pulls from every state to every other as the arrow says: 5 big pulls at most, and each one moves it |

Also changed: "Pull it the other way!" only beside an arrow that points back; a question no longer starts with its state
behind the sign.

## Play 14

Ivo (7), new to the game, misses once in every question and then obeys, in swipes as long as the glass, on build `e6783068`.
All 15 questions were found and the map always moved as the words said.

| Major | Now |
| --- | --- |
| A long swipe went past the state, so "Pull the map down!" and "Pull the map up!" took turns for good (3 of 15 questions) | Once the arrow has pointed both ways, the map goes there by itself, at no cost |
| "Look to the left!" was read as a swipe; the state left the glass and no help came | The arrow comes back as soon as the state is out of view |

Kept: the ring can hold a bigger neighbour; the next hint settles it.

## Play 15

Mika (6), new to the game, mixes short and long swipes, waits, and presses the wrong key by accident, on build `65930b5e`.
All 15 questions were found, no pull went back and forth, and every key pressed by mistake led on.

| Major | Now |
| --- | --- |
| After the map had brought the state in by itself, "Look in the middle!" left after 3 s and "Drag to move the map" came | The words stay, and an arrow leads back if the state is pulled away. Tested with long waits |

Kept: a tap on the words clears them, since they may hide a state; "Look to the left!" has no picture; a tap 2 mm beside the
state asked counts.

## The code, read cold

A `reviewer` found two majors: the touch that ends the look at the whole country could count as an answer, and a quick
tap on the way home during it left the menu over the close map. Both are fixed and tested in `host/test_fifty_play.cpp`.
Of the keys and the shores it found two more: a key could lie on the state asked as a question started, and the map could
slip from Alaska's south-east into Canada. Fixed and tested there too.

The fixes after Play 13 were read once more. A touch at the start of a round could still lose its place when the state asked
lay far to the north: the map now moves for the sign only when the state really is behind it.
