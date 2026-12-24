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

## Loops a first-time player can read, and a slower robot (2026-12-23)

Playtest feedback from a grown-up first-timer: levels 1 to 8 were clear, the loop levels were not, and the robot walked
too fast to match its steps to the tiles. What changed: levels 9, 10, 11 and 13 open with the loop already on the rim,
the hand sweeps back along the band to the loop's tile, a counter says "2 of 4", the band covers the loop's empty places
too, one ring pulses on level 10's loop, and a tile takes 900 ms on every level.

- **Builds:** `87474c252b3ddeefafe04595f066a2292e2b4e4f899c1fd9cfe52ec19de0b370` (round 1: 650 ms a tile on the loop
  levels, a card on 13), `b016b9709f28779ed666eddf8452287b31abc59a4bd02a82bea7a710ef6a79e7` (round 2: 900 ms, 13 laid,
  no card), `cd933357836414d0bf2f2041ef93737e19ae65568952ad0f7d00c1d3608a9989` (replay of the fixes).
- **Personas:** two grown-ups who have never programmed, Marek (41) and Halina (38), and two children of 6, Juno and Bo,
  who read short words slowly and tap 5-8 logical px off centre. A fresh agent each, frames only. They skip every card.
- **Brief:** carry on with the robot game from level 9, on a save with levels 1 to 8 solved (a fixture made with debug
  commands), and say what each new thing is before tapping on. Nothing in the brief says what the purple tile does.
- **Disclosure:** the agents' background said that loops had confused a grown-up and that the robot was too fast.

Runs needed to solve each level:

| Level | Marek, 41 | Juno, 6 | Halina, 38 | Bo, 6 |
| --- | --- | --- | --- | --- |
| 9, watch | 1 | 1 | 1 | 3 |
| 10, change | 1 | 3 | 1 | 2 |
| 11, fill | 2 | 4 | 2 | 4 |
| 12, build | 1 | 2 | 1 | 3 |
| 13, the loop's end | 2 | 4 | 2 | 2 |

All four said in their own words that the purple tile does the tiles in its band again, as many times as its number.

| Round | Finding | Resolution |
| --- | --- | --- |
| 1 | Level 10's ring goes at x3, which reads as "right" | It stays until x4 |
| 1 | A player who skips level 13's card never learns the loop's end | Level 13 opens with a loop and its end laid; the card is gone |
| 2, major | A poke at the robot doubles its speed with nothing to say so | A tap does that only while the fast-forward mark shows, and another tap slows it again |
| 2, minor | A second tap on STOP lays the arrow that stands there | The tray waits 600 ms after STOP |

**Replay**, by Bo's agent, no longer a first-timer: 9 to 13 solved; pokes on a first run change nothing; the mark goes on
and off; a second tap 200 or 400 ms after STOP lays nothing, and one a second later works. One at 450 to 550 ms still
laid a tile, because the wait was counted to the finger's lift. It now counts to the press. On the final build
(`8b26646b4755d7c652b307730be51306c7e9a140fb31243e4e859b3b7875960e`) the same inputs give the same 118 frames but four:
the ones after those late second taps, now with no extra tile.

Left as it is:

- A second tap pressed 600 ms or more after STOP lays a tile: by then it can be a tap the player means.
- For about half a second after a failed run the tray ignores taps: it comes up where STOP was.
- One tap past x4 takes the loop tile out, and it comes back as x2. Three of the four players met this.
- The red ring marks where the robot bumped, not the tile that is wrong. Finding that one is the puzzle.
- The trail goes when a failed run rolls back. A solved level opens empty when it is played again.

Not tested: the frame rate and real fingers on the board, and real children.

Screens: ![Level 9 before, during and between two rounds of its loop; levels 10, 11 and 13 as they open](loops.png)
Inputs, a line a call: `loops-inputs-grown-up.txt` and `loops-inputs-child.txt` (round 2).

## A loop's count goes round, and the trail stays (2026-12-23)

What changed: a tap on a loop tile steps x2, x3, x4, x2 and never takes it out; for 3 s after the tap a cross beside the
tile takes it out; the dotted trail of a run that did not win stays, faded, until the program changes or runs again.

- **Builds:** `67de8b1d279fcd881b78471c6335b4faa87fffe6ac6b278ffa7703060bed905a` (round 1: a red cross, four places for all
  the slots), `993e4a5592a9f098b421bd5574f680af61e117fee33cd027efda208f3eaa58ef` (round 2: the same places, violet),
  `e36ff19f73cd3d5654c16709d6767bf832b9e19cd0caf5b04981f55bd773d366` (round 3, final: a place for each slot, joined to its tile).
- **Personas:** three children of 6, Tavi, Runa and Milo, who read short words slowly, have never programmed, tap 5-8
  logical px off centre and skip every card. A fresh agent each, frames only, told nothing of the controls.
- **Brief:** "Carry on with your robot game" from level 9, on a save with levels 1 to 8 solved (`loop-count-fixture.txt`,
  made with debug commands); then, from what is visible: step a loop's number up, round and up again; get rid of a purple
  tile on purpose and put one back; do that all round the rim with tiles beside it; say whose the new thing is, and
  whether it looks like "you did it wrong". Rounds 2 and 3 asked that last part because of round 1.
- **Runs to solve:** level 9: 1, 1, 1; level 10: 3, 3, 2; level 11: 1, 2, 3; level 12: 3, 4, 2; Tavi solved 13 in 3.
- **The count:** none of the three lost a loop by stepping it. **Taking one out:** two taps, the tile and its cross; all
  three first tried what works on an arrow, or a drag. **The trail:** all three worked out their next change from it
  ("he stopped in the middle", "one row under the star").

| Round | Finding | Resolution |
| --- | --- | --- |
| 1, major | A red cross after a right tap reads as "wrong", and its red rim looks like the bump's | Violet, the loop tile's own colour |
| 1 and 2, major | One place served two slots: the bottom loop's cross sat on its neighbour, and with two loops there the wrong one went | Each slot has its own, touching its tile |
| 2, minor | On level 10 the ring hid what ties the cross to its tile | The neck is drawn over the ring |

In round 3 no tap 5-8 px off a cross, at any of the six places, changed a neighbour, and no tap beside a cross took a loop out.
Judgment: ready.

Left as it is:

- The first cross, on level 10, still made the players ask "is that wrong?" for a moment. It passed with the next tap.
- The cross goes after 3 s; a tap on the tile brings it back, one count on.
- The trail goes with the first change, so a second change is made from memory.
- One tap takes an arrow out but steps a loop. A loop laid again starts at x2. A drag does nothing.
- The orange ring marks where the robot bumped, which may be a right tile.

Not tested: real fingers on the board, and real children.

Screens: ![The cross on level 10 and 13, at the right and at the bottom of the rim; the trail after a run that fell short; a bump](loop-count.png)
Inputs, a line a call: `loop-count-inputs-1.txt`, `-2.txt` and `-3.txt`.

## "Again" after the action, and STEP (2026-12-23)

What changed: the loop tile and its end tile are gone. "Again" repeats the one tile before it and "all again" everything
before it, x2 to x4. No level opens with tiles laid. World 2 has new levels: 9 to 12 with "again" alone, 13 to 16 with
"all again" too. STEP does one command and stops. After a miss the robot, the hand and the trail stay where they were
until the next run or the first change.

- **Builds:** `e06d5bf925fd03184aed39a0e751c316919194a51b5876b5b4cdb9f05d1c0f1e` (round 1),
  `c2cfaa72479f58284a381544acb2ea934da5302c0b9feb5380699909bd6a6156` (round 2). The build that ships,
  `59100ec38e069bd1026d7ff7056ed5272eaffbe7bbd088a2f3b795a947ffbd7f`, is round 2's after a code clean-up with no change to
  what a player sees; the scripted playtests and the full-repaint checks ran on it.
- **Personas:** two grown-ups who have never programmed and skip every card, Marta, 44, and Petra, 39; two children of 6,
  Nilo and Ferro, who read short words slowly and tap 5-8 logical px off centre. A fresh agent each, frames only.
- **Brief:** "someone else solved levels 1 to 7 and left a full row on level 8 that does not work: find what is wrong and
  mend it" (`again-fixture.txt` is the children's; the wrong tile is the 7th for the grown-ups, the 8th for the children). Then the next
  levels, then rough handling. Nothing was said of STEP, of repeats or of anything found before.

| Runs to solve | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Marta (round 1) | 4 | 3 | 1 | 1 | 1 | 1 | 1 | - |
| Nilo (round 1) | 4 | 4 | 1 | 2 | 8 | 4 | 1 | - |
| Petra (round 2) | 4 | 3 | 1 | 1 | 1 | 3 | 1 | 2 |
| Ferro (round 2) | 4 | 7 | 6 | 3 | 3 | 11 | 2 | 5 |

- **Finding the wrong tile:** in round 1 Nilo stepped to it and Marta saw STEP but never pressed it. In round 2 both pressed
  STEP because it glowed after the miss, and saw the robot turn away from the star on the tile that was wrong.
- **"Again":** both round 2 players first laid it before the arrow; grey and a robot that moved once told them it
  did nothing there. Laid after the arrow, the band and "1 OF 2" settled it: "do the last one again". **"All again":** learned from its
  long band and the robot starting the row over, in one to six runs.

| Round | Finding | Resolution |
| --- | --- | --- |
| 1, major | A grown-up never used STEP | It glows on and off after a miss until it is tried once |
| 1, major | Levels 13 to 15 could be won without "all again" | A block or two more on each; the host test now requires it on 13 to 16 |
| 1, minor | For a second after a miss, taps to mend the row were lost | The rim and the tray answer while the robot still looks round |
| 1, minor | The hand of a stopped run covered the buttons' words | A small arrowhead at the tile's edge |
| review | STEP tapped at a steady pace ran past the miss | It stops there until a tap that comes later |

Judgment: ready. All four solved every level asked of them.

Left as it is:

- Level 13 is the steepest: a new tile and a pattern of four at once. Ferro would have stopped there after eight runs.
- The lit last tile of a run that fell short is where the robot stopped, not what is wrong; both round 2 players blamed it
  first. Finding the wrong one is the puzzle, and STEP the way to it.
- No tile can be pushed in between two others.
- A solved level opens empty, and leaving the game clears every row.
- Two repeats laid by a double tap nest: a long run that is hard to read. Open places close up on WIND UP.

Not tested: level 16, the frame rate and real fingers on the board, and real children.

Screens: ![Level 14 being laid and with its "all again" running; level 9 with "again" running and its cross; level 8 after a miss, and stepped to its second tile](again-and-step.png)
Inputs of round 2, a line a call: `again-inputs-grown-up.txt` and `again-inputs-child.txt`.

## A jump, and eight levels that need it (2026-12-23)

What changed: a third world, levels 17 to 24, with a new tile in the tray: a jump, two squares forward over whatever is
between, one command for WIND UP, STEP and the repeats. A jump that cannot land is a bump. The ending now comes after level 24.

- **Builds:** `61c6a1cf0f802fcaa717bac36dd4581a2997e996644f28c7d34181960dd9dba8` (round 1),
  `dc6a18e1e2cf877eb3b3a04410fcf9d661361b76641018061a8d06e6ec953aa9` (round 2: new maps for 21 to 24),
  `f3d0874e6f0eab87f1a1122772972dfd2d1e77f176210ad51d7465c3b956ef17` (round 3: 23 and 24 swapped, WIND UP's edge) and
  `03b404b9a1b038404a5c4e07594743d6815a7e7d1b8a806f766c99d439259647` (replay, and the build that ships: a new map for 22).
- **Personas:** three children of 6, Bex, Ivo and Pola, who read short words slowly, tap 5-8 logical px off centre and plan
  two or three tiles ahead; two of 9, Juno and Nell, who read well and want every key. A fresh agent each, frames only.
- **Brief:** "You have finished the first two pages of the robot game. There is a new page. Find the robot game and go on",
  on a save with levels 1 to 16 solved (`jump-fixture.txt`, made with debug commands). Nothing was said of a jump. They
  skip every card. Then rough handling: taps beside the new tile, double taps, STEP through a jump, the crosses.

Runs to solve, with the maps of that round (round 1's 21 to 24 were other maps; levels are numbered as they ship, so
the staircase is 24 in every column):

| Round, player | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1, Bex, 6 | 2 | 1 | 3 | 2 | 5 | 3 | 3 | 6 |
| 1, Juno, 9 | 2 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| 2, Ivo, 6 | 2 | 1 | 3 | 3 | 3 | 3 | 3 | gave up after 8 |
| 2, Nell, 9 | 2 | 1 | 2 | 1 | 1 | 1 | 2 | 2 |
| 3, Pola, 6 | 2 | 1 | 3 | 1 | 2 | 1 | 6 | 8 |

- **The tile:** the younger ones took it for a turn at first ("maybe it turns him right round"); the older ones read the
  page's title, JUMPS. One run settled it for all five: "Boing! Over the bricks!" Nobody took it for a fast walk: the robot
  grows, leaves its shadow and a curved blue trail.
- **The first jump that failed** was one square too far from level 17's fence for four of them: "He bonked. He needs to get
  closer first." Bex's came on 20: "He came back! A stone was there." Nobody called a miss losing.

| Round | Finding | Resolution |
| --- | --- | --- |
| 1, major | Two jumps, a turn and two jumps won 21, 23 and 24, and all but the last jump won 22: nothing new to work out | New maps with a block or two more. The host test now requires that nothing shorter than par wins 21, 23 and 24 |
| 2, major | The staircase was level 23, and a child who could not do it never saw 24 | It is the last level now, and locks nothing |
| 2, minor | A tap on the very edge of WIND UP or STEP took the repeat tile beside it out, while its cross was up | The buttons answer first |
| 3, minor | Level 22 fell to level 21's row turned the other way | Another map; see the replay |

**Replay** of 22 and 23 on the build that ships, by Pola's player, no longer a first-timer: the old row bumps on 22; 22 took five
runs (`R F F L J F F`) and 23 four (`R J J L J J`). 22 now teaches the way round that 23 makes longer. Judgment: ready.

Left as it is:

- Level 24 is steep: the way round takes six tiles and it opens five places, and the way up the stairs takes "all again" round a pattern of
  four. Pola solved it by swaps after her player had seen the answer, so count it as hard. It is the last level.
- The jump's icon curves to the right, and reads as a turn until it is used once.
- A gold key is the listed program's length; levels 19, 20 and 22 can be done in fewer.
- STEP tapped again and again, quickly, through a win goes past the prize page: NEXT is where STEP was.
- A double tap on the jump tile lays two, which is a row that works on 18.
- The bump's red ring marks the tile that bumped, not the one that was wrong.

Not tested: real fingers and the frame rate on the board, sound, and real children.

Screens: ![Level 17 with the jump in the tray, a jump into the fence, a jump over it and the trail it leaves; level 23; level 24 with its "all again" running](jump.png)
Inputs, a line a call: `jump-inputs-child.txt` (round 3) and `jump-inputs-older-child.txt` (round 2).

## The robot stays while the program grows (2026-12-24)

What changed: the robot goes home only when asked, or when a tile it has already done changes. RESET takes it back, WIND UP
goes on from where it stands, STEP never sends it home, and a tile that bumped can be swapped on the spot. The prize
page stays through quick STEP taps, and every par is the shortest program there is.

- **Builds:** `7d497c85…1756` (round 1), `3a84ee21…59f8` (round 2, fresh players), `f7cbc69f…3cc1` (replay by the round 2
  players). After the replay two rare cases in an open place behind the hand and a repeat inside a repeat were mended
  (`633c7a37…ef3a`) and checked by the host test and a random run, not played again.
- **Personas:** Milo and a new Bo, 6 (tap 5-8 logical px off, double-tap, bored in 20-30 s); Sana and Nell, 9 (read well,
  want every prize). None has programmed; all skip cards. A fresh agent each, frames only.
- **Brief:** carry on with the robot game from level 8, a few moves at a time, on a save with levels 1 to 7 solved
  (`stay-fixture.txt`, made with debug commands). Nothing about what a control does or that the robot used to go home.
- **Disclosure:** "a few moves at a time" suggests the habit under test, so this shows that it works, not that a child finds
  it alone.

Round 2, by level: Bo's runs with the win counted, and the runs that fell short or bumped for Nell:

| Level | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Bo, 6 | 3 | 5 | 4 | 3 | 4 | 5 | 2 | 6 | 3 | - |
| Nell, 9 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 1 | 0 |

- All four laid tiles, stepped, laid more, and were not surprised: "He waits for me." Nell's rule: "If I change something he
  already did, he goes back to the start. If I change something he hasn't done yet, he waits for me."
- RESET: "Back to the start, and my row stays." Bo first took it for "throw it all away".

| Round | Finding | Resolution |
| --- | --- | --- |
| 1, major | STEP after the last tile sent the robot home | It stays, looks round, and the tray lights up |
| 1, major | Taking out the tile that bumped sent it home | It stays; the hand goes back to the tile before |
| 1, major | A higher count on a repeat just done sent it home | It stays, and does the times that are left |
| 2, minor | Tapping the count all the way round to what it did sent it home | It stays unless the count is lower than what is done |
| 2, minor | NEXT never answered a finger that kept tapping | It does once the prize has been there for 4 s |
| review | A tile laid after a bump could drop into an open place behind the hand, and send the robot home | It drops ahead of the hand |

Replay on levels 8 to 10 (Bo) and 9 to 17 (Nell): ready, both.

Left as it is:

- For about half a second after a run ends the tray ignores a tap, which may be meant for STOP; it looks ready.
- STEP with no tile left looks ready. A full rim asks for RESET by its colour alone.
- WIND UP after a bump starts from the start, so a tile laid after the one that bumped is not reached.
- The large arrow on the level map reads as "play" and turns the page; going on that way skips a level.
- No tile can be put in between two others, and there is no way to empty the rim at once.

A blind read of twelve frames in order (a `game-critic`) found no contradiction in the robot, trail, hand and rim. It took the
back button on the rim for a possible first tile, and up for "up the screen"; both are older than this change, and
levels 1 to 7 teach the second.

Not tested: real fingers on the board, sound, and real children.

Screens: ![Level 8: stepped to the fourth tile; a fifth laid and the robot has not moved; STEP does the fifth; RESET](reset.png)
Inputs, a line a call: `stay-inputs-child.txt` and `stay-inputs-older-child.txt` (round 2).
