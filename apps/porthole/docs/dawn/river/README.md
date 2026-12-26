# Dawn · River trip

![The story, the jobs, sand, a bridge, the fork and the way home](pr.png)

The dam broke and the beavers' house is floating away with nobody at the wheel. Two players bring it to the new pond and
pick up three baby beavers on the way. One steers, the other has the gate that raises and lowers the river. The rule is
one sentence: **high water floats the house over sand, low water gets it under a bridge.** The spec and its reasons are
in [quests.md](../quests.md).

To see it in two simulators: both pick Tap, then the gold bell in the village, then **River trip**. Hold the arrow at the
top to leave. The next visit starts at the last board that was not finished.

It replaced a longer trip of about twelve boards with six rules. A real pair on two consoles could not work that one out.

## How it was played

Three pairs of independent playtesters, each on a fresh pair of simulators. Two separate agents played each pair. Each
one saw only its own screen and passed the other nothing but short spoken lines, which are in [said.txt](said.txt). They
got no source, design or hints beyond "do the River trip, it is behind the bell". Every name is an invented persona.

| Pair | Finished | Console time | Wrong tries | The rule, in their words |
| --- | --- | --- | --- | --- |
| Pim, 7, steers. Oki, 9, water | yes | about 95 s | 1 | "Water up to go over a bump, water down to go under a bridge." |
| Tam, 8, steers. Nia, 6, water | yes | about 105 s | 2 | "Water up for sand, water down for the bridge." |
| Juno, 6, steers. Kai, 9, water | yes | about 130 s | 4 | "Water up for sand, water down for bridges, and if there's sand AND a bridge you can't get through, so go the other way." |

- **Were words needed?** Not for the sand and the bridge: the water players made the right taps from the picture alone.
  At the fork the third pair needed them. Juno steered into the closed channel, Kai called "Top's blocked!", they tried
  both waters and turned back.
- **Nobody asked what to do.** What they said was mostly calls to each other and news about the babies.

The simulator's clock moves only while a player acts, so these times are not real playing times. Each player also spent
time thinking that the clock did not count.

## What changed because of them

| Finding | Change |
| --- | --- |
| "Stuck on sand!" stayed on the screen after the water had covered the sand, so a right tap looked wrong. | The hint follows the water: "Tap the river" for one, "All clear!" for the other. Later it says ["Watch the water"](turns.png) as long as the water is in the way. A fresh pair, Wren, 6, and Milo, 9, played that line and finished with one wrong try. |
| Three empty blue boxes looked like water tanks. | They are the colour of the bank, and a face fills each one. |
| The fork opened with no house on the screen. | The house is already coming into view. |
| "Which way?" was shown to the player who cannot choose. | That player reads "Pal picks a way". |
| A tap on the sand or the bridge itself did nothing (code review). | It counts as steering for it. |
| A tap on the last baby beaver steered into the closed channel (third pair). | It steers down the fall, to the baby's own channel. Changed after that play and covered by a test. |

## Known and left as it is

- The water player has about five taps in the whole trip and mostly watches the steering player.
- The gate on the job card can read as a ladder until it moves.
- The bell on the opening card looks like a button and does nothing there. The map change in the spec replaces that card.
- Real children on two boards have not played this version yet. The simulator cannot show touch feel or frame rate.
