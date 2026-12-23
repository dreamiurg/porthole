# Math quiz polish: black-box playtest

**Verdict: ready.** No Blocker or Major; one Minor and four Nits, all accepted (below). Roleplay by a model in the
headless emulator, not a real child and not the physical board.

- **Build:** `snap`, sha256 `a7705818ecd8b265a435f621c3310099baec4a3aae21dcadeb01d90696ba93ec`.
- **Persona:** "Remy" (invented), 7: reads short words slowly, impatient to play again, taps about 5 px off.
- **Brief:** the three fixes from the [first playtest](playtest.md): the words under the card turn it, the tap that
  brought the card counts once it is answered, and a wrong pick shows in red before the groups of dots. The tester read
  no game or shell source and no diff.
- **Input:** `tap`, `down`, `move`, `up`, `tilt`, `wait`; games opened with `app`, "Math quiz" switched on by hand.

![Contact sheet](playtest-polish.png)

## What happened

| Tried | Result |
|---|---|
| Taps on the words, their ends and just off them | The card turns. Below y 130 nothing happens. |
| Double tap on the words, up to 400 ms apart | The card turns, no answer is picked. |
| "Try again" in Pumpkin Hide & Seek, then a right answer | The next round starts, also after a wrong answer first. |
| The same button in Windup, Rimshot, Tangle, Tilt FC, Rally, Star Fighter | Each goes where that button goes with the quiz off. |
| Marble Kick's goal | The card comes by itself, then the next table. |
| Empty space on a result page | Back to the result, nothing started. |
| The sign on a result page | The card, then the launcher (Windup: its level map). |
| Double and triple taps on "Try again" | One round, no answer picked. |
| A finger held over "Hold to hide" as the round starts | The pumpkin does not hide. |
| Leaving by the card's sign, then any game | The card first, then that game's first page. |
| A wrong pick on 1 x 1 and 1 x 4 | The pick in red and the right one in green for 1 s, then the dots for 3 s. |

## Findings

| Finding | Resolution |
|---|---|
| Minor: tapping on without a pause as a round ends (Star Fighter's fire button) can turn the card and pick an answer | Kept. It was so before; a wrong pick only shows the answer and asks again. |
| Nit: a second tap 440 ms or more after the first, on the upper edge of the words, picks the answer now under it | Kept: the same 450 ms guard as every screen. |
| Nit: a press on the sign held past the end of the green is lost | Kept: the usual guard against a held finger. |
| Nit: sliding off "Try again" still counts | Kept: the card comes on the press. |
| Nit: the result page shows for about 0.1 s before the next round | Kept. |

## Gaps

Facts beyond 1 x n, several players, screen time running out on a card, playing together, and the games not named above.
