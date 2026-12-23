# Math quiz under fast taps: black-box playtest

**Verdict: ready.** No Blocker or Major; two Minor and one Nit, all accepted (below). Roleplay by a model in the
headless emulator, not a real child and not the physical board.

- **Build:** `snap`, sha256 `a4e525b72eea48e9689c7ee48a9374caf74222d8e5ade53d88c2d41656f487ee`.
- **Persona:** "Remy" (invented), 7: impatient, taps fast, about 5 px off.
- **Brief:** the card, and then its four answers, ignore taps until no finger was down for about 0.6 s; the sign waits
  only its usual moment. The tester was told this rule, so the run says nothing about first-time understanding. The
  tester read no game or shell source and no diff.
- **Input:** `tap`, `down`, `up`, `tilt`, `wait`; games opened with `app`, "Math quiz" switched on by hand.

![Contact sheet](playtest-calm.png)

## What happened

Gaps are from finger up to finger down, in Pumpkin Hide & Seek and Star Fighter.

| Tried | Result |
|---|---|
| Tapping on as the round ends, 150 to 450 ms apart, steady or uneven | The card turned in 0 of 135 runs. |
| Uneven tapping, 300 to 500 ms apart | It turned in 14 of 30, no answer picked. |
| Tapping with longer gaps (250 to 550 ms, 300 to 700 ms), answers included | An answer was picked in 26 of 40 and 35 of 40, mostly a wrong one. |
| The right answer 0.3 or 0.5 s after turning the card | Ignored. |
| The right answer 0.7 or 1.0 s after | Counts. The limit is between 520 and 540 ms. |
| Another try after an ignored one | Counts after a pause of 0.5 s; every 0.3 or 0.4 s it stays ignored. |
| Tapping on after a wrong answer | The card that comes back turned in 0 of 12 runs. |
| A right answer | The next Pumpkin round starts, no second tap. |
| The sign while tapping fast | Works. |

## Findings

| Finding | Resolution |
|---|---|
| An earlier build of this change guarded the card only: uneven tapping about 400 ms apart turned it in 19 of 30 runs and then picked an answer in 15 | Fixed: the answers wait for the same rest. The same 30 inputs now pick an answer in 1. |
| Minor: an ignored tap on the answers shows nothing, and quick retries keep them waiting | Kept: reading four answers takes longer than the wait, and a half-second pause ends it. |
| Minor: tapping with gaps over half a second still turns the card and picks an answer | Kept: that is as slow as tapping on purpose. A wrong pick only shows the answer and asks again. |
| Nit: the sign waits about 0.42 s on the answers, 0.3 s on the card | Kept: the usual guard. |

## Not covered

Facts larger than 1 x 1, wins, other games, two fingers, and recorded taps of real children.
