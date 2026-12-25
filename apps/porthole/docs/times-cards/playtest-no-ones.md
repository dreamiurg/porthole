# Times Cards: playtest of "no ones", three passes

Independent play by agents acting two children on the simulator. Not a study with children, not a test on a board.

| Pass | Build (`snap`, sha256) | Verdict |
| --- | --- | --- |
| 1 | `7b60fba84ead` | Needs another pass: between games, one question came back every time |
| 2 | `3f349978d322` | Needs another pass: a kid could be held on the same four |
| 3 | `0f9c39f7961c` | Needs another pass: a slow kid, or one after a miss, is held on the same six |

- **Pim, 6:** just starting times tables, about 8 s a card, taps a bit off-centre.
- **Oki, 8:** knows 2x and 3x, about 3 s a card.
- **Brief, pass 3:** Pim plays one round of Times Cards with one miss. Each kid then plays a short game and answers
  the card after each round, 20 cards: Pim misses the first, Oki the eighth. Leave one card by the house and meet it
  again. Try off-target taps, a double tap, a slide-off. List every question.
- **Fixture:** a profile, then "Math quiz" switched on as in `tests/playtests/c7_times_warmup.txt`. The short game is
  Pumpkin Hide & Seek: do nothing and the round is lost.
- **How:** `--serve`, ordinary taps, no `dbg`. A script read each sum off the frame; all 40 between-games cards were
  checked by eye on a contact sheet. Source and earlier passes were read only after the listed play.

![A card, its answers, a miss, the round's end, a between-games card, back in the game](no-ones.png)

## Every question, pass 3

`x` = wrong on purpose. Between games it is asked again at once, then answered right. In a round it comes back later.

| Kid, place | Questions |
| --- | --- |
| Pim, round | 2x2, 2x3 x, 2x4, 2x5, 2x4, 2x3, 2x2, 2x5, 2x4 |
| Pim, games, 1-10 | 2x2 x, 2x3, 2x5, 2x4, 2x6, 2x7, 2x2, 2x3, 2x5, 2x4 |
| Pim, games, 11-20 | 2x6, 2x7, 2x2, 2x3, 2x5, 2x4, 2x6, 2x7, 2x2, 2x3 |
| Oki, games, 1-10 | 3x9, 3x10, 2x2, 4x2, 2x3, 5x6, 5x7, 5x8 x, 2x4, 4÷2 |
| Oki, games, 11-20 | 4x2, 6÷2, 5x6, 5x8, 5x7, 4÷2, 4x2, 6÷2, 5x6, 5x8 |

No question had a 1 in it or divided by 1. A 1 appears only as a wrong answer to pick (4÷2, 6÷2).

**Longer sittings, played afterwards:**

| Kid | What came |
| --- | --- |
| Pim, 14 more | The same six to the end. 2x8, 2x9 and 2x10 never came in 36 cards between games |
| Oki, 14 more | 4÷2, 4x2, 6÷2, 5x6, 5x8, 5x7 in that order to the end. No 3x since card 2 |
| Lumi, 6, new, 2 s a card, no miss | Climbs: 2x2 to 2x7, 2x2 to 2x5, 3x6 to 3x8, 4x6 to 4x8, 5x6 to 5x8, 6x6 |

**For comparison, pass 2 between games** (14 cards; Pim slower, Oki quicker than in pass 3):

- Pim: 2x2 x, 2x3, 2x4, 2x5, then the same four in that order to the end.
- Oki: 3x9, 3x10, 2x2, 4x2, 2x3, 5x6, 5x7, 5x8 x, 4x2, 4÷2, 5x6, 6÷2, 5x8, 4x2.

## Earlier findings on `0f9c39f7961c`

| Earlier | Now |
| --- | --- |
| Pass 1, Major: one question without end | Gone. Five others come between; after switching kids and back, three |
| Pass 2, Major: the same four go round | Better, not gone: six go round. See 1 |
| Pass 2, Major: a slow right answer is treated as a miss | Remains. See 2 |
| Minor: a quick beginner jumps from 2x to 3x6 | Remains: Lumi met 3x6 at card 11 before any easy 3x. See 3 |
| Nit: the count skips | Remains: a round "of 8" had nine cards, then "8 Right, 1 Missed" |
| Place lost on leaving a round; the house on "Caught!" | Not checked in pass 3 |

## Findings that remain

1. **Major: between games, six questions go round for the rest of the sitting,** in nearly the same order. Pim got 34
   of 36 cards right first time and Oki 34 of 35, and neither got out. *By reading `deck.h`:* six facts being learned is
   the cap, no new one is dealt until one is known, and right but slow answers do not get it there.
2. **Major: a slow right answer is treated as a miss.** Pim had 2x2 right in the round, yet it came back under "One
   more try", the words a wrong answer gets. The same judgement holds him in finding 1.
3. **Minor: a quick beginner jumps** from 2x7 to 3x6, 3x7, 3x8, 4x6. For a real beginner these are guesses.
4. **Minor: a first round repeats itself.** Pim's nine cards held four facts, 2x4 three times.
5. **Minor: a hurried finger gets no answer.** Between games, a tap within about half a second of the answers
   appearing is ignored, and quick repeated taps keep it so: eight right taps in two seconds did nothing. One tap
   after a pause works. It protects against stray taps, but nothing on the screen says so.

## How it felt

- **Difficulty.** Pim: right on the first lap, too easy from the second. Oki: 3x9, 5x6, 5x7, 5x8 right; 2x2, 2x3,
  2x4, 4x2, 4÷2, 6÷2 too easy. The deck never goes back to the 3x he knows, nor on to 4x6.
- **A miss is clear.** The pick turns red, the right one green, the rest fade, for two seconds. Then it is asked again.
- **Where they stop.** Pim: content after the round, done between games at the third 2x2 (card 13). Oki: about
  card 17, when 4x2 comes a third time.
- **Fingers.** Taps below the card or between answers do nothing. A double tap opens the answers and picks none, and
  on an answer counts once. A slide off an answer cancels. Off-centre taps count.
- **A card left by the house** waits: Pim left 2x5, opened another game and met 2x5 first, with its answers shuffled.

## Not covered

A second day or week, other games' round ends, the automated suite, real touch and tilt on a board.
