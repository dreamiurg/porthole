# Dawn · Mine

![The story, digging, a small gap, a tall gap, a stack too short, trading places, three stacks, and the badger free](pr.png)

The badger is stuck behind three piles of fallen rocks. One player is in the tunnel and digs. Every dig makes the roof
sag, and only the digger can see how big the gap under it is. The other player is up on the grass with stacks of boxes
and can see where the hole is. The rule is one sentence: **as many boxes as the gap is high.** After the second pile the
animals trade places on a card. The spec and its reasons are in [quests.md](../quests.md).

To see it in two simulators: both pick Tap, then the gold bell in the village, then **Mine**. Hold the arrow at the top
to leave.

It replaced a mine where one screen printed the word the other player needed ("dig left") and waited for it.

## How it was played

Two pairs of independent playtesters, each on a fresh pair of simulators. Two separate agents played each pair. Each one
saw only its own screen and passed the other nothing but short spoken lines, which are in [said.txt](said.txt). They got
no source, design or hints beyond "do the quest called Mine". Every name is an invented persona.

| Pair | Finished | Console time | Wrong drops | The rule, in their words |
| --- | --- | --- | --- | --- |
| Lola, 7, fox. Finn, 6, mole | yes | about 135 s | 0 | "The one in the tunnel counts the gap, and the one on top sends the post with that many boxes." |
| Remy, 6, fox. Ada, 8, mole | yes | about 105 s | 0 | "The boxes have to be as tall as the hole, or the roof falls. The one underneath says how many." |

- **Could the digger name the gap at the first try?** Yes, all four. A gap of one was "a little hole" and "a small gap".
  Bigger ones were counted: "One, two, three boxes!", "Three boxes this time", "Two! Two boxes!".
- **Were words needed?** Not at the first pile, which has one box. After that, yes. The player on the grass cannot see
  the gap, so without words it is a guess. Remy guessed once, before listening, and was right.
- **Nobody dropped a wrong stack**, so no playtester has seen one come back up. Host tests cover it.

The simulator's clock moves only while a player acts, so these times are not real playing times.

## What changed because of them

| Finding | Change |
| --- | --- |
| Falling dust hid the size of the smallest gap, the first one a pair meets. | The dust falls beside the gap. |
| The boxes vanished into the dark. "Did it go in? I can't see!" | The player on the grass sees them hold the roof, and earlier ones stay in sight. |
| Lola never saw the badger come free: her friend tapped first. | The badger waves until both players have tapped. |
| The first pair said "box" and the screen said "post". | The screen says "box". |
| Three of four tapped a box before there was a hole for it, and nothing happened. | Boxes are dull until they can be taken. |
| The lit gap looked like a button. | It counts itself out in white. Yellow is only for what can be tapped. |
| Both diggers of the third pair tapped the gap and nothing happened. | The line also says "Pal has boxes". |

The last three changed after the play that found them. A third pair played the released code: Noor, 7, and Sami, 5. They
freed the badger in about 90 s without a wrong stack.

## Known and left as it is

- The digger waits while the other player fetches the boxes.
- It is short: three gaps, and counting to three is easy at eight.
- Real children on two boards have not played this version yet. The simulator cannot show touch feel or frame rate.
