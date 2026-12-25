# Whereabouts: reviews and plays

Each play was a first play by a fresh, source-free `playtester` acting a child on the simulator, through visible
controls only, in English. The personas are invented. None of this is a study with children or a test on a board.
Input traces are in `inputs/`; run one with `build/host/snap --script FILE` from an empty folder with a `build/host`.
A trace fits its own build only: questions and timing changed since.

| Play | Persona | Build | `snap` SHA-256 | Verdict |
| --- | --- | --- | --- | --- |
| 1 | Pim, 7, slow reader, imprecise fingers | first complete game | `9e7b8741b07f` | 5 majors |
| 2 | Oki, 9, fast, collects, likes to be right first time | after play 1's fixes | `d46ba1ed716b` | 4 majors |
| 3 | Tavi, 8, careful, does what the words say | after play 2's fixes and a cold review | `d56633fe568d` | 4 majors |
PLAY4ROW

The brief to each: the size of the glass, how to write touches in a script, the persona, "There's a new game with a
globe. Go and see what you can do in it", then coverage: a full round of all four ways to play, the passport, leaving
halfway, a restart, the next day, clumsy fingers. No solution, no design, no source.

No play had a blocker: nothing crashed, trapped the player or lost a stamp.

## Before the first play

A `game-critic` read the pitch, another looked at the screens in order without being told the story. From them: the
arrow points at the place itself, the question stays beside the correction, the end of a trip names its stops, gold is
explained ("First try! Gold stamp!"), words are dark labels and only buttons are bright.

## Play 1

![A fact under its button, an arrow that misled, a badge over the place found](play-1.png)

| Major | Now |
| --- | --- |
| The last line of a long fact ran under Next | The card grows upward |
| A drag along the arrow turned the globe away and removed the arrow | Arrow and words follow the globe until the place is in view |
| A double tap answered with a country nobody tapped | A tap on a moving globe only stops it |
| Tapping the middle five times solves every question | By design: every question ends with the place found. Only a first tap gives gold |
| The trip's number covered the country just found | No number on the place just found |

Also changed: a tap on the question is no answer, touching countries get three colours, a stamp opens the globe at its
place, clues can be read again, a hint comes after 15 seconds without a touch, a swipe turns the globe less far.

## Play 2

![Words over the answer, words and arrow that disagree, a gold stamp shown white](play-2.png)

| Major | Now |
| --- | --- |
| "Try again!" covered the right answer and swallowed taps on it | Words that ask for nothing leave after 3.5 seconds or at a tap, and the three countries of a flag question keep clear of them |
| 20 questions covered 11 of 40 places, one of them in all four rounds | New places come before those of the round just finished. 2,000 simulated runs: 14 on average, 12 at least, none in all four rounds |
| The first hint's words and arrow could disagree | Both come from the same direction, north-east and the like included |
| Taps that were no guesses cost the gold | Taps on the dots and right after Next do not count. A first tap at sea does: that is the approved miss ladder |

Also changed: gold stays gold on every card, the menu ticks off today's trip, the first find counts as having learned
the game, "Find India" never starts with India in the middle.

A cold code review of the same build found two majors: the idle hint was never drawn, and the first drag after the
how-to card could be lost. Its second pass found two more: a finger held through a zoom left the globe at the wrong
zoom, and "You can see it now!" could not be tapped away. All four are fixed and have a test.

## Play 3

![Japan behind a button, words over India, a choice without a ring](play-3.png)

| Major | Now |
| --- | --- |
| "You can see it now!" while the place was behind a button | The hint goes on until the place is clear of question and words |
| A hint covered the place it pointed to | It moves up under the question when the place is down there |
| In a flag question the right country could lack a ring | All three wear one |
| All three could be turned out of sight, with no way back shown | They come back after 5 seconds |

Also changed: after the second miss only the place counts ("Look in the middle!"), a hint survives Zoom out, a finger
that rested over 4 seconds picks nothing.

PLAY4

## Left as it is

- A trip left halfway starts again at stop 1. Its stamps are kept.
- The menu has words and no pictures. The stamps at the end of a round cannot be tapped.
- Some facts use hard words (coastline, canal). They are the words of the sources.
- After the first drag, waiting brings no hint beyond "Drag to turn the globe".

## Not tested

Real fingers and tilt, brightness, frame rate, a full passport played by hand, most of the 40 places in play. A check on
a board follows in its own issue.
