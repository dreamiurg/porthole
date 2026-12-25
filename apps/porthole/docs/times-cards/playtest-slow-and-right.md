# Times Cards: slow and right, and the "Math quiz" card between rounds

One playtester acting two children on the headless simulator. Not a study with children, not a board test.
Builds: A = `snap` sha256 `17657bfe5bac…` (first play); B = `42173e86cb34…` (retest, same playtester, not fresh).
Both ran as copies with `--serve` on fresh saves, no source read, no `dbg`. Setup fixture: profiles made with
`profile Pim 6` and `profile Oki 8`; "Math quiz" switched on by a grown-up's taps.

## Brief

- **Pim, 6**, just starting tables: about 8 s a card, almost always right. **Oki, 8**, knows 2x and 3x, about 3 s a
  card, misses 5x-and-up facts.
- A: (1) Pim plays two Times Cards rounds, all right, then one wrong. (2) Pim answers 36 cards between Pumpkin
  Hide & Seek rounds, wrong first on 3, 9, 16, 24, 31. (3) Oki the same, 20 cards. (4) Switch kids and back.
- B: (1) repeat the switch (6, 2, 3, 3 cards). (2) Swap after every card, 10 each, all right. (3) One more Pim round.

A script read the sum and the answers off the rendered frame.
Thrown away on A: one start, where I mis-tapped wrong answers;
and a first full pass whose harness lost simulator hours near its end. The lists for A are from the clean pass.

## Every first question, in order (`*` = missed, then asked again)

| Build, kid, where | Questions |
| --- | --- |
| A Pim, Times Cards 1 | 2x2 2x3 2x4 2x5 2x2 2x3 2x4 2x5 (4 different of 8; B the same) |
| A Pim, Times Cards 2 | 2x2 2x3 2x6* 2x4 2x5 2x7 (2x6 "One more try") 2x8 2x9 (8 of 8; B the same) |
| A Pim, quiz 1-18 | 2x10 2x6 2x7* 2x8 2x9 2x2 3x2 2x6 2x7* 2x8 2x9 2x10 3x3 3x2 2x7 3x4* 2x2 2x10 |
| A Pim, quiz 19-35 | 3x5 3x2 2x7 3x6 3x3 3x4* 3x5 2x2 2x7 3x7 3x3 3x4 3x8* 3x5 3x6 3x9 3x7 (14 of 35) |
| A Oki, quiz 1-20 | 3x9 3x10 2x2 4x2 2x3 5x6* 2x4 4÷2 2x5 4x3 6÷2 4x4 5x6* 4x2 4÷2 4x3 6÷2 4x4 5x6* 4x2 (12 of 20) |
| A switching | Pim 2x2 2x3 2x4 2x5 2x6 2x7, Oki 5x6* 4x2, Pim **2x2 2x3 2x4**, Oki **5x6 4x2** 4x3 |
| B switching | Pim 2x10 2x6 2x7 3x2 2x8 2x9, Oki 3x9 3x10, Pim 2x10 2x6 2x7, Oki 2x2 4x2 2x3 |
| B swap each card, Pim | 3x3 2x8 2x9 3x4 2x10 3x2 3x5 3x3 2x2 3x6 |
| B swap each card, Oki | 5x6 5x7 5x8 6x6 6x7 6x8 7x6 7x7 7x8 8x6 |
| B Pim, Times Cards 3 | 3x2 3x3 3x7 3x4 3x5 3x8 3x6 2x2 (8 of 8, "1 of 8" to "8 of 8") |

Control on B: the same answers with no switching gave Pim the same 19 questions and Oki the same 15, in the same order.
Oki missing 5x6, swapped after each of his first 14 cards, met A's 20-card list exactly.

## Answers

- **Words.** On both builds "One more try" appeared only after a real miss, never after a right first answer.
- **Level.** Right for Pim: 2x grows into 3x. For Oki 2x to 4x is right to easy; 5x6 comes with no 5x2 or 5x3 first.
- **Repeats.** In A's quiz a fact came back 6 cards later at the soonest, except a miss, and except after a switch.
- **Where they stop.** Pim happily at a round's end; in the quiz around card 9. Oki at about card 15.
- **Mistakes.** A tap between answers or off the card, a press slid off, and a double tap on the question do nothing.

## Findings

1. **Major, gone on B: switching kids started each kid's cards over** (A: 2x2 or 5x6 again at every return). On B a
   switch changes nothing, even after every card.
2. **Minor, remains: Oki's quiz loops six facts** from card 13, missing 5x6 each lap with no easier 5x fact. If he gets
   5x6 right once, ten new facts up to 8x6 follow, each seen once.
3. **Minor, remains: a quick "Try again" costs an extra tap.** The button is drawn 1.0 s after the round ends; a tap in
   the next 0.25 s opens the card, then "Caught!" is back. From 0.5 s it works.
4. **Minor, remains: ÷ arrives unannounced** in "Times Cards" for Oki (4÷2, card 8).
5. **Minor, remains: the right answer after a miss stays about 2.1 s**, short for Pim. (I first wrote 1.6 s, wrongly.)
6. **Nit, remains:** round 1 is four facts twice; a quiz-only first day gives Pim six facts twice before a new one; an
   8-card round ends "8 Right, 1 Missed"; "Warm-up" comes after a round; the round of 3x facts still shows the "2x" row.

## Not covered

Days passing, a power cycle, bedtime, Oki inside Times Cards, other games' round ends, sound, a board, the test suite.

## Verdict

**Ready** on B: the Major is gone and no Blocker or Major remains. Findings 2 to 6 need a fix or a stated deferral.
