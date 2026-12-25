# Dawn · where does a house go?

In both simulators pick Tap, then the gold bell in the village and **River trip**.
House still offers the short crossing. The long trip uses taps in either mode.
Hold the top arrow to leave. Pair again and reopen the trip to resume at
the last completed board. From the dock, both pick a job. After the rescue
both can pick Fork to try the other job or Home to return to the valley.

![Two views of a closed gate, a split decision and the two rescues](pr.png)

## What the pair has to work out

| Place | Who knows what | What changes |
| --- | --- | --- |
| Shoals and the low bridge | The pilot sees the gate directions. The keeper controls the water level and can point out a stranded kit by tapping it. | A white ring replaces the red one when the crossing opens. A rescue trades roles. Dots count the bends. |
| Dam and deck | Turn alternating pieces to connect every outlet. On deck each player moves all loads along one axis. Double arrows roll to a stop. | The family wakes up, cargo fills the rings, the wheel comes aboard. Either player can undo the last cargo move. |
| Two trials and a fork | Test carrying kits and draining the yard. Compare the roof and steps when someone votes. | A split vote stays open. A match starts the selected route. |
| Ferry | Build a gangway, gather the parents, then find the remaining kits through the reeds. | The family rides the roof. The shared book gains the House bell. |
| Mill | Turn two paddles, drain the den, move the grain, uncover stairs with flour and raise the chimney. | Dry stairs appear. The reward is the same House bell. |

A bell on House identifies the rescue in the existing six-bell book. Each
job also gets its own marker at the fork. A finished job can be rehearsed.
Pairing keeps the furthest board on each route and preserves each profile's
first ending. A version-one book with an existing House bell still starts
the long trip at Shoals. This prototype does not change the later chapters.

## Playtest

The design review prioritized a reversible choice with visible consequences.
A separate reviewer saw ordered images without the source. They could infer
the two jobs but expected the pilot to tap the distant flag and repeat a
request after the gate opened. We marked nearby tiles, changed the cue to
“Tap next tile”, and gave an open gate a white ring and a new instruction.

The [first independent pass](first.txt) on build `c45df48c` used fictional
players Pia, 7, a beginning reader who rushes, and Bo, 9, a puzzle fan.
The tester started at the launcher and knew only how to find River trip.
They chose Ferry, went home, reopened the fork and started Mill.
The [first frames](first.png) show the competing rings, Undo, disagreement,
the parents and the bell. Apple took 21 directional taps and Undo. Parents
took 38 taps and was Bo's likely stopping point. Last ride took 61 taps
over three boards. These counts describe an agent driving both seats.

| Finding | Impact | Change and evidence |
| --- | --- | --- |
| A misplaced tap made a second ring on open water. | The pilot could follow a false cue. | Only actual kits can be pointed out. They appear on the partner's map. Closed gates use red corners. |
| Returning to Low bridge repeated a finished bend. | Pia's first likely stopping point. | Each bend now has a checkpoint and the series has progress dots. A fresh tester with two fictional readers aged 7 and 9 tried mistakes, held Back on bend two, rejoined at bend two, swapped jobs and reached Dam burst. [Return inputs](return.txt) and [frames](return.png). |
| A directional tap on an already selected water level has little effect. | A player may try again. | The selected level stays highlighted and the pilot's call stays visible. Repeating an input is harmless. |
| The book credits House after River trip. | The short card can look newly completed. | Kept one bell for the rescue. Reopening the long trip shows which job was completed. |

The final independent visual check covered 59 ordered frames across both
routes. Gate handoffs, split votes and returning with both markers were
clear. The reviewer suggested “Jobs” for “Fork” on the endings. Both
labels fit, and Fork names the place the players revisit. The simulator
guide explains it. The shared House stamp remains a possible source of
confusion on the first return.

## Timing

Final paired simulator build SHA-256
`dbc9c4c5d1dc073289e054d268035a1111a4080435913eebd00705bf91047642`.
The [two-route inputs](both.txt) reproduce a practiced run, including a wrong
tile, a blocked gate, Undo and different votes. The driver sends ordinary
commands to two fresh `snap --serve` instances in one isolated room.
`a` and `b` identify boards, `p` sends to both, `t n` advances both by n
33 ms ticks, and `s` captures both views. In this run A was the host.
Each `do tap` advances the receiving board by 120 ms. Pauses between
commands for reasoning and inspecting images do not advance the game.

| Interval between captures | A taps | B taps | Host clock |
| --- | ---: | ---: | ---: |
| Start to dock, before votes | 82 | 85 | 102 s |
| Start through the split vote and Ferry choice | 83 | 87 | 105 s |
| Ferry to its ending | 90 | 90 | 102 s |
| Mill to its ending from the reopened fork | 50 | 55 | 52 s |

Even including transitions, the practiced trip took about 3 min 26 s
through Ferry. Combining the common approach with Mill gives about
2 min 36 s. The second job was played from the fork. These clocks measure
input pacing. They cannot establish 15–20 minutes of interest.

Ferry made it useful to trade information and change plans. Five consecutive
bends at the end reuse the same rule. The last two cargo boards are harder
to reason through than the crossings. Mill requires both sets of hands,
but a single player can direct both halves of the pipes. In a first
two-child test, watch who proposes the next move, whether each child
leads after a rescue, and whether they voluntarily continue past Parents.
No physical controls, wireless range or real child sessions were tested.
