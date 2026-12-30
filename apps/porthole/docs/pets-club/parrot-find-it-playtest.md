# Pets Club: the parrot's Find it after a wrong pick (playtest)

One independent, source-free play on the headless simulator by a simulated child, and a short recheck of the final
build. Not a study with real children, and not run on a board.

| Play | `snap` sha256 | Save |
| --- | --- | --- |
| 1 | `d7f6063a3340` | A dog and a parrot, 9 words learned |
| Recheck, the final build | `e3b2a970ad95` | The save play 1 left |

**Who and why.** Marta, 7, a beginner in Ukrainian who guesses often. Play "Find it" for at least ten rounds, wait after
some wrong picks, look at the words list before and after, restart.

**Played.** 12 full rounds, 54 of 72 first picks wrong. After a miss she taps the picture with the orange frame because
it moves, and it still moved eight seconds later. No word was cut or off the glass. Stars and words survived a restart.

| Severity | Finding | What was done |
| --- | --- | --- |
| Minor | The words list opened at the dog's commands, which Find it never asks | Fixed: commands come after every other word |
| Minor | The butterfly is a thin sliver in the middle of a flap | Left, was there before |
| Minor | The star line is missing once the day's stars are earned, with no word why | Left, was there before |
| Minor | A learned word keeps its tick after six misses | As designed: nothing learned is taken away |
| Nit | The longest word's bubble touches the parrot and loses its tip | Left: the word is whole and the parrot in view |

**Recheck.** The words list opened at the food words, which Find it was asking. In three rounds with 11 of 18 first picks
wrong, the marked picture was found every time.

**Not covered.** The end of a day when every word was right ("More tomorrow!"), which a test holds; sound, evening and a
real board.
