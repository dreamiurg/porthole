# Pets Club: 48 more parrot words (playtest)

Two independent, source-free plays on the headless simulator by simulated children. Not a study with real children, and
not run on a board.

## Builds and saves

| Play | Commit | `snap` sha256 | Save |
| --- | --- | --- | --- |
| 1 | `6acb0b8` | `3a90b25e4df3` | Written by the release before, with 48 words learned and a named parrot |
| 2 | `989c92e` | `fa97021ce420` | The same |

After play 2 only the picture for "leg" changed (`5e477382f498`).

## Who played, and the brief

1. Pim, 7. Find what is new, play "Find it" with some wrong picks, look through the words, leave, restart, come back.
2. Noor, 6, reads slowly and guesses. At least five rounds of "Find it" with many wrong picks, every page of the words
   list, talk to the parrot, restart.

## Played

Play 1: four full rounds judged by eye, one left half way, about nine more tapping everything. Play 2: 20 rounds and all
24 pages of words. In both, every learned word, the new dots and the stars were there after a restart.

## Findings

| Severity | Finding | What was done |
| --- | --- | --- |
| Major, play 1 | After a wrong pick the word is said twice, and long ones left the glass and covered the parrot | Fixed; play 2 saw no cut text. `parrot-words-2/after-a-miss.png` |
| Major, play 1 | The squirrel, a picture from the first pack, looks like a dinosaur | Redrawn |
| Major, play 2 | After a wrong pick the right picture only shakes for half a second, easy to miss | Left: it was there before, and changing it is a design decision |
| Minor, both | The leg looks like a pipe | Redrawn; then named from the picture alone |
| Minor, play 2 | The tail looks like an animal without a head | Left: named "tail" from the picture alone |
| Minor, both | "More tomorrow!" shows while rounds still give stars | Left, was there before |
| Minor, both | Some words come back round after round | Left, how words are picked did not change |
| Minor, play 1 | The new words start on page 13 of the list, with no mark | Left for design |
| Minor, both | The news card shows the dog, and another game has a parrot too | Left for design |

Where they stop: around the fourth round, or a few pages into the list. Both are fine places to stop.

## Not covered

A later day, sound, a real board, and the redrawn leg inside a full round.
