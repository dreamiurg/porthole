# Windup: first-play black-box playtests

Emulator roleplay by independent `playtester` agents, not a study with real children and not a test on the physical
board. Four source-free first plays in two rounds, then replays of what changed. Date 2026-12-23.

## Builds

The headless sim `build/host/snap`, from the working tree before Windup's first commit:

| Round | sha256 |
| --- | --- |
| 1 | `30c62b5aa944b3fff2df0d148bd525379a19b4ae3fd081adcddb7d8ce8003a18` |
| 2 | `05093614013c8879d70585481cdd46bb1e906afa25c8a858c1972457abc5b90a` |
| 3, replay | `60139ee055d9b69747b8aeab88b644941c028d7ec63e6430c5db76b696a9563c` |
| 4, replay | `48a27021a1d6df90562d094263642d2fda91d9d91c5959bd52bfb6c124b180dd` |

After round 4 the code was tidied with no change to a pixel or a rule: the same scripts gave the same screens, and
`ea_windup` and `eb_windup_monkey` pass on the final build.

## Personas and brief

- **Pim** (round 1) and **Tavi** (round 2), 6. They read short common words slowly, have used a tablet and have never
  programmed. Taps land 5-8 logical px off centre; they double-tap, tap during animations and get bored in 20-30 s.
- **Oki** (round 1) and **Runa** (rounds 2 to 4), 8. They read short sentences, like puzzles, want every prize and
  have never programmed. They give up on a level after 6-8 failed tries in a row.
- Brief: "There's a new game with a robot. Find it on the launcher and play it." Frames only, no source, docs, tests
  or debug commands. Say what the child thinks before each tap; make plausible wrong choices; repair a wrong tile in
  the middle of a row; answer in the child's words; then probe mis-taps, double taps, stops and restarts.
- Disclosure: the sim's own output prints the game's name.

## The bar

| Question | Round 1 | Round 2 |
| --- | --- | --- |
| The younger child solves levels 1-4 unaided | yes (2, 2, 4, 3 tries) | yes (2, 1, 3, 3) |
| and says what the pointer does | **not fully** | yes: "It points at the arrow he's doing now" |
| The older child solves the first loop level (9) | yes, 2nd try | yes, 2nd try |
| Nobody calls a wrong run losing | yes | yes: "He shook his head and walked back. My arrows stayed" |
| "One more?" | both yes; the younger stops near 5 | both yes; the younger stops after 7 |

Both older personas solved all sixteen levels, Runa with every key.

## Findings and what was done

| Round | Finding | Resolution |
| --- | --- | --- |
| 1, major | A double tap on WIND UP stops the run | STOP is in another place, and a new page ignores the second tap |
| 1, major | The clock hand hides behind the board | An arrow drawn over everything, that reaches a tile as it lights; the first three levels run slower |
| 1, major | One wrong tile in the middle means retyping the rest | A tile taken out leaves its place open for the next one |
| 1, major | A double tap takes two tiles out | The second tap is the same tap |
| 1, major | The loop end is never introduced and looks like undo | A bracket, and a card on level 13 |
| 1, major | The gold key is not explained | The prize page shows the number of slots a key allows, and a small key marks the last of them |
| 2, major | A second tile taken out closes the first place, and the row slides under the finger | Every place stays open until WIND UP |
| 2, major | The orange arrow on the level map leads to a page of locks | It appears once the second world opens; the map's robot opens the level to play next |
| 2, major | Every win looks the same | The prize page has a star for each level solved in this world |
| 2, minor | The loop end is in the tray from level 9, unexplained until 13 | It joins the tray on level 13 |
| 2, minor | The glow on the tile that bumped is faint | Wider and redder |
| 3, major | A tap on an open place closes them all and the row slides | It makes that place the next one; nothing moves until WIND UP |
| 3, minor | The map's robot does nothing once a world is solved | It opens the next world's level, or the last one played |
| 3, minor | The row of dots reads as a tile count | Small stars |

Level 13 also changed: a run of every program that fits its slots showed that the staircase from level 12 won it with
no loop end. Blocks now close the staircase. In round 3 Runa tried the staircase, then a loop with no end, then the
loop end, and could say why: "The purple has to stop before he turns."

Round 4 replayed the row repairs (three places filled in another order, double taps, a change of mind, a loop on the
rim), the prize page, the map after 8 and after 16, and the bump: all acceptable, nothing moved, vanished or landed in
the wrong place. "The white circle is where the next one goes. I tap another hole and the circle goes there."

## Left as it is

- "WIND UP" is hard to read at 6; its place and its colour carry it.
- The orange glow marks where the robot bumped, not the tile that was wrong. Finding that one is the puzzle.
- A tile cannot be pushed in between two others; the ones after it are taken out and laid again.
- Taking out one more tile puts the white ring back on the first open place, even if the kid had picked another.

## Not tested

Real fingers on the real glass (nine slots on the rim), the chime, sleep and wake, and real children: the personas
are a model's, and levels 6 to 8, 11 and 16 will most likely take a child more tries.

Screens: ![Windup: a program, a run, a prize, a loop running, the loop end's card, the level map](pr.png)
Inputs: the same taps, played in full, are `tests/playtests/ea_windup.txt`; every level's program is played through the
tray and the rim in `host/test_windup.cpp`.

## The ending and the first-play gaps (2026-12-23)

What changed: an ending after level 16, a locked level that wiggles while the hand points at the one to solve, half-built
programs kept until the game closes, and a fast-forward mark from a level's second run on.

- **Builds:** `1a12b85adc598bfede2e1098585f674963e70db8d486e1343cc55601bfbcf1c5` first, then the final
  `7918b305388108929b9bcebb8f0dde92240b7028c5d408222ef54a87b3127831`.
- **Persona:** Mika, 6: reads short words letter by letter, has used a tablet, has never programmed, taps 5-8 logical px off
  centre, double-taps, gets bored in 20-30 s of nothing. A fresh agent that saw only frames.
- **Brief:** "Carry on with your robot game and finish what's left", from a save with levels 1 to 15 solved and twelve
  keys (a fixture made with debug commands), stopping at anything new to say what it means before tapping on; then "There's
  a new game with a robot. Find it and play it" on a fresh profile until Mika would stop; then the locked levels,
  half-built rows and second runs, by visible controls. The final build got a replay of what had changed.
- **Level 16:** solved on the sixth try, with the key. On the ending: "The winning page! Robot is jumping." "Stars all
  round, I got them all." "More soon. Not now." More to play now? "No." Mika found it again from the map at once.
- **First play:** levels 1 to 6 in 2, 1, 4, 2, 2 and 4 runs; Mika would stop at 7, tired of turning. A locked level:
  "Do 7 first." The mark: "Go fast!" Rows left half built, open places too, were as expected.

| Finding | Resolution |
| --- | --- |
| minor: the ending's keys are dark and read as not earned | Gold, and pale where not earned, as on the map |
| nit: the mark covers the board's corner square | Moved off the squares; taps under it count too |
| nit: slivers of squares round the prize page | Gone |
| minor: going to the launcher empties a half-built row | Left: it is kept while the game stays open, not saved |
| minor: the ending's robot does not answer a tap, nor do all sixteen keys get more | Left: the page is an ending, not a toy; the way back is clear |
| nit: a tap 8 px off the mark's right side misses it | Left: another tap works |

After the replay the map's drawing code was tidied (`6f092d0441df7cbbf3f7cbeffc30f73f1f17562338e7796b6ce81f892aa4a42d`):
both input files give the same frames, byte for byte.

Judgment on the final build: ready. Not tested: levels 9 to 15 by this persona, sound, real fingers and real children.

Screens: ![The ending, the last world done, a locked level tapped, the fast-forward mark](ending.png)
Inputs, a line a call: `ending-inputs-later.txt` and `ending-inputs-first.txt`.
