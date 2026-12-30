# Pets Club: 48 more parrot words (playtest)

Four independent, source-free plays on the headless simulator by simulated children. Not a study with real children,
and not run on a board.

## Builds and saves

| Play | `snap` sha256 | Save |
| --- | --- | --- |
| 1 | `3a90b25e4df3` | Written by the release before, with 48 words learned and a named parrot |
| 2 | `fa97021ce420` | The same |
| 3 | `7a08ae65f134` | The same |
| 4, with the clearer Find it from main | `e98bb0e22c28` | The same |

After play 4 only the pictures for train and snow changed (`94fb31a9d603`).

## Who played, and the brief

1. Pim, 7. Find what is new, play "Find it" with some wrong picks, look through the words, leave, restart, come back.
2. Noor, 6, reads slowly and guesses. At least five rounds of "Find it" with many wrong picks, every page of the words
   list, talk to the parrot, restart.
3. Noor again, so not a first sight: at least ten rounds with a wrong pick first, and a close look at the longest word
   and the two redrawn pictures.
4. Theo, 8, quick, about a third of the answers wrong. Find what is new, the words list, ten rounds, restart.

## Played

Play 1: four full rounds judged by eye, one left half way, about nine more tapping everything. Play 2: 20 rounds and all
24 pages of words. Play 3: 27 rounds. Play 4: 13
rounds, with 54 different words in the first 66 questions, repeating only missed ones. In all four, every learned word, the new dots and
the stars were there after a restart.

## Findings

| Severity | Finding | What was done |
| --- | --- | --- |
| Major, play 1 | After a wrong pick the word is said twice, and long ones left the glass and covered the parrot | Fixed; play 3 saw no word cut and the parrot never covered. `parrot-words-2/after-a-miss.png` |
| Major, play 1 | The squirrel, a picture from the first pack, looks like a dinosaur | Redrawn; "clearly a squirrel" in play 3 |
| Major, play 2 | After a wrong pick the right picture only shakes for half a second, easy to miss | Fixed apart from the words: it keeps an orange frame. `parrot-find-it-playtest.md` |
| Minor, both | The leg looks like a pipe | Redrawn; then named from the picture alone, and clearer in play 3 |
| Minor, play 4 | The train looks like the tractor, and the snow like a jellyfish | Redrawn as a steam engine and a snowflake; then named from the picture alone |
| Minor, play 4 | "48 words" on the parrot's screen stays while the new words gain dots | Left: it counts learned words, which take three days |
| Minor, play 2 | The tail looks like an animal without a head | Left: named "tail" from the picture alone |
| Minor, both | "More tomorrow!" shows while rounds still give stars | Fixed the same way |
| Minor, both | Some words come back round after round | Fixed the same way |
| Minor, play 1 | The new words start on page 13 of the list, with no mark | Fixed the same way: the list opens at the first word to learn |
| Minor, both | The news card shows the dog, and another game has a parrot too | Left for design |

Where they stop: around the fourth round, or a few pages into the list. Both are fine places to stop.

## Not covered

A later day, sound and a real board. The new train and snow were seen in frames and named alone, not in a full round.
