# Math quiz between rounds: black-box playtest

**Verdict: ready, with minor findings.** No Blocker or Major. The card is fair, gentle and hard to dodge, and no stray
finger answered it or started anything. The rough edges are what a tap on the result does, and where the card listens.

This is roleplay by a model in the headless emulator. It is not a test with a real child or on the physical board.

## Session

- **Build:** `snap`, sha256 `da3bccbe24dea4049d32a366a97018e203b846cbef0cb0769c876918481ebcdf`.
- **Persona:** "Remy" (invented), 7. Reads short words slowly, plays quick arcade games, impatient with anything before
  the next level, taps about 5 px off, would like to get out of maths.
- **Brief:** a grown-up switched on "Math quiz". Keep playing. Try a right answer, one and several wrong answers, the
  orange sign at every point, double taps, mashing, carried touches, and Times Cards while a card is due. The tester did
  not read the game or shell source, the diff or the existing scenarios for this feature. The brief named the feature
  and these probes, so this is not an uncoached first-discovery test.
- **Setup:** `reset`, `profile Remy 7`, then the switch by the visible path: picker, 5 s hold, Settings, Device 1/3.
- **Input:** `tap`, `down`, `move`, `up`, `tilt` and `wait` only. No debug hooks, state queries or app shortcuts.

![Contact sheet of the main moments](playtest.png)

## Paths and outcomes

Rounds were losses in Pumpkin Hide & Seek: tilt right, get caught, "Try again".

| Tried | What happened |
|---|---|
| Right answer first time | The button turns green, then the same "Caught!" result returns. "Try again" then starts the round. |
| One wrong answer | "1 x 2 = 2, 1 group of 2" with dots for about 3 s, then "One more try" with the answers shuffled. |
| Two wrong, then right | Same calm help each time, no score or penalty. The right answer ends it. |
| Tapping during the help | Ignored; it does not shorten the help. |
| Sign on the result | The card appears instead of the launcher. A later tap on the sign leaves. |
| Sign on the question or the answers | Leaves. The same game and another game (Marble Kick) both open on a card. |
| Sign just after a wrong pick | Leaves. The next game asks a new fact, so a card is still owed. |
| Sign just after a right pick | Leaves. The next game (Marble Kick) opens with no card. |
| Sign during the help | Leaves. The next game asks a card. |
| Double tap on the sign, on the result | The card appears; the second tap does nothing. |
| Triple tap on "Try again" | The card appears and stays on the question. |
| Hold "Try again" across the card, then release | Nothing is answered or turned. |
| Hold "Try again", slide onto the card, release | Nothing is answered or turned. |
| Double tap on the question | The answers appear and none is picked. |
| Mashing one spot on the answers | Early taps are ignored, then a tap picks. One mash was wrong, another happened to be right. |
| Press an answer, slide off, release | Cancelled. |
| Tap in the gap between answers | Nothing is picked. |
| Second press held through the end of a right answer | The next game opens; the finger starts nothing. |
| Times Cards while a card is due | Opens normally. Leaving it part-way does not pay: the next game still asks. |

## Findings

### 1. Minor: the sign on a round's result opens maths, not home

- **Screen:** Pumpkin Hide & Seek result, then the card.
- **Concern:** comprehension, consistency.
- **Repro:** with the switch on, lose a round, then `tap 80 12` on "Caught!".
- The house sign means "leave" everywhere else. Here the first tap brings a card, and a quick second tap is ignored, so
  Remy thinks the sign is broken. A child told to stop playing meets one more task. A later tap does leave.

### 2. Minor: "then tap!" does not work on the words

- **Screen:** card, question side.
- **Concern:** target, feedback.
- **Repro:** on the question, `tap 80 112`, `tap 80 118` or `tap 80 125`. Nothing happens. `tap 80 80` works.
- The finger is already low on the screen after "Try again", and the words are the only instruction. A slow reader taps
  them and gets no response at all. Making the words part of the target, or saying "tap the card", would fix it.

### 3. Minor: after a right answer, "Try again" has to be tapped again

- **Screen:** card, then the result.
- **Concern:** pacing, consequence.
- **Repro:** lose, tap "Try again", answer correctly. The old "Caught!" result is back until "Try again" is tapped again.
- Remy already asked to play. Seeing "Caught!" straight after a right answer reads as if the answer did not count.

### 4. Minor: short rounds make the card frequent

- **Concern:** pacing, boredom.
- **Repro:** lose several rounds of Pumpkin Hide & Seek in a row.
- Every finished round brought a card, including losses that took a few seconds. A child who is bad at the game does the
  most maths. This may be the intended rule; it is the thing most likely to make Remy switch games.

### 5. Nit: the wrong pick is never shown as wrong

- **Repro:** pick a wrong answer. The buttons vanish at once and the full fact appears.
- It is gentle, but a child who tapped 5 px off cannot tell which number they hit.

## Assessment

- **Comprehension:** a big sum and four big numbers are clear without much reading. The "Warm-up" title and the change to
  "One more try" help. Findings 1 to 3 are the unclear moments.
- **Annoyance:** a right answer costs four taps from the result to the next round. That is tolerable once, and grating
  after very short rounds.
- **Fairness:** good. The facts seen were easy (1 x 1 to 1 x 6). Leaving never pays, and a right answer counts even if
  Remy leaves at once. Guessing works eventually, but the shuffle and the help make it slower than answering.
- **Recovery:** good. Nothing was lost by a wrong answer, a slip or leaving, and every card had a working way out.
- **Best moment:** the dots after a miss, which show the answer without scolding.
- **Where Remy would stop:** after about three quick losses, each with a card. The launcher is a clean stopping point.

## Gaps

- Only losses in Pumpkin Hide & Seek produced a card. No win, and no round end in Marble Kick, Windup, Rimshot or the
  other games was tried. The other games were only opened while a card was due.
- At most two misses in a row were made on one card, so a longer run of misses is unknown.
- Facts beyond 1 x 6, a finished Times Cards deck, a second player, screen-time limits, sleep and sound were not tried.
- A new process no longer asked for the card that was due, which is the known behavior. The switch stayed on.
- `make playtest` was not run in this session, so automated UI rules are not covered here.
