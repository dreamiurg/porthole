# Pets Club: Mika looks for Pinocchio (blind first play)

An adult-built agent acted a child on a simulator. This is not a study with children or a test on a board.

- **Persona:** Mika (invented), 7, early keen reader of English, slow and out loud (20 s or more a page), loves the film Pinocchio, patient with a story, gives up when something can't be found, whole-fingertip taps a few pixels off.
- **Brief:** adopt a pup in Pets Club, find the book about Pinocchio, enjoy it as long as you like. Note where Mika would stop, then for coverage finish at least two more books, answer one end question wrong, look around the bookshelf, leave and come back.
- **Build:** Linux simulator binary, sha256 `8df13bec85ce8c458ef32fb2578c83869c2f95d0f9025707e99dd3ab14095f4d`. Fixture: `reset`, `profile Mika 7`. No source, design doc, `dbg` or hidden state was read. The project's playtesting guide was read first; it names some screens but gives no route to the book.
- **Trace (first play):** [session.txt](session.txt), run with `snap --script session.txt`. It includes the 10-minute break. A replay in a fresh folder gave the same two checked frames (end of Pinocchio, last frame).
- **How it was played:** pages were turned in batches at a reader's pace and the frames looked at afterwards. Two batches ran too far (past book 62, and into the break); the trace was cut back to the last frame Mika would have acted on. Covers were looked at for about 2.5 s each, faster than a slow reader.

## Verdict: needs another pass

The story, the covers and the short books are good. Mika probably never reaches Pinocchio alone, and once there the story contradicts itself at its most famous moment.

## Where Mika would stop

1. **First, on the shelf at book 13 of 70** (110 s in, 12 presses of the right arrow). No puppet, and "of 70" says there is a long way to go. This persona gives up here. See `shelf-13-of-70.png`.
2. **If someone helps past that: after Pinocchio part 2** (13 min in). A sensible guess ("He had a cold") earns a sad dog and no stars after five minutes of reading aloud. The part itself ends happily, so it is a fair place to stop.

Everything after that was coverage: Pinocchio parts 3 and 4, Frog in the Shed, The Big Splash.

## Findings

### Blocker

None.

### Major

1. **Pinocchio is book 62 of 70, with no way to look for it.** Reaching it took 37 arrow presses, 2 spine taps and a drag. The first dozen covers are nearly all dogs, with no groups. Pressing left from book 1 wraps to the end and would take 9 presses, but nothing hints at that. Tapping and dragging the spines is quick but skips covers. "The Long Nose" (57) is an elephant and an easy false find. Inputs: English shelf, `tap 136 62` repeated. `shelf-13-of-70.png`, `pinocchio-found.png`
2. **Part 3 contradicts itself about the coins.** The parrot says the Fox and Cat "dug up your gold!"; two text pages later the coins "were safe in his pocket". The reader has to know the coins are gone to know what the lie is. `part3-gold-stolen.png`, `part3-coins-in-pocket.png`
3. **The nose moment has the wrong picture.** Right after "His nose grew longer", inside the Fairy's house, the picture shows Pinocchio outside, arriving, with a short nose. The next page says the nose is too long to turn round in the room. The scene a fan waits for is never shown. `part3-short-nose-picture.png`
4. **The 15-minute break cuts in mid-page without a visible warning, and the place is lost.** The break came on page 3 of part 3; afterwards the book opened on page 1. Leaving with the back arrow loses the place too (Frog in the Shed, page 3), and the shelf still says NEW!. For a slow reader that is over a minute of reading to repeat. About two minutes of the 15 went on finding the book. Any sound was not checked. `before-break.png`, `break-mid-page.png`, `after-break-page-1.png`

### Minor

5. **"Why did Pinocchio become a real boy?" marks "He was brave" wrong.** He has just swum all night with his father on his back. The right answer, "He was kind", is not a word the part uses; it says bad boys "become good". `brave-is-wrong.png`
6. **Part 1's question has a loose answer.** "Why was Pinocchio sorry?" expects "He was alone". The page says cold, dark, nothing to eat, and wishing he had been kinder; he skipped home alone "pleased with himself".
7. **Finishing all four parts can end on a sad dog.** After a wrong last answer the finale is only "It was: He was kind". Nothing marks finishing the whole book. `pinocchio-finale.png`
8. **"The End!" appears after every part, above "Next part".** No screen says how many parts there are. `the-end-next-part.png`
9. **Pinocchio changes between pictures.** Cover: orange jacket, long green trousers. Bench: red overalls, purple cap, pale jointed wood. Street: brown top, shorts, black hair, little sign of wood. The bench picture also shows finished legs one page before "At last he carved the feet". `pinocchio-found.png`, `part1-bench.png`, `part1-street.png`
10. **The shelf keeps changing.** Finished books move, the total goes 70, 72, 73, and "Part 2, 2 of 72" is hard to read. The Big Splash was seen at 1, 4 and 5.
11. **Reading level is not shown.** Frog in the Shed has 3 or 4 short lines a page, Pinocchio about 8. The paw marks look like a level but change on the same book (three, two, one).
12. **Star rewards look random.** Right answers gave +21, +10, none (Frog in the Shed) and +1, with no reason shown.
13. **Swiping a page does nothing,** although it looks like a paper book. Input: `down 125 80`, moves to `55 80`, `up`.
14. **The house roofs are upside down** on "Pick your house!": triangles standing on their points. `upside-down-roofs.png`

### Nit

15. The launcher pictures have no names, and two of the six are dogs.
16. Ruled lines run through the lower part of the letters on every text page.
17. Two spines on the first English shelf match the wood; only white dots show.
18. "Read to me!" can sound like the device will read aloud. It means reading to the dog.
19. "+1 stars".
20. The "Welcome home!" card has no "tap" hint, though later cards do.
21. In the part 2 tent picture he holds a round brown thing, not the spelling book he is about to sell.

## The questions

- **Goal and actions clear?** Adoption yes: parcel, puppy, name, house, each one tap. "?" gives a random name, a nice surprise. The bookcase was found at first look. Finding one book was not clear.
- **Decisions, feedback, pictures?** The end question is the only decision. "How did the Fairy know he was lying?" is a good one, answered by the text. The arrow turning from grey to orange, the track with picture frames and the heart all read without words. In The Big Splash both pictures match their page. In Pinocchio the words carry the story.
- **Where does it drag?** The shelf, then four or five full text pages in a row before a picture.
- **Recovery?** Off-center taps on arrows, buttons and answers all worked. An early tap on the grey arrow only wobbles it. A wrong answer shows the right one but can't be retried in place. Pup, finished books and stickers survived leaving and a power cycle; the page in a book does not.
- **Best moments:** the wooden eyes staring back, the kick on the nose, the shark and the candle, "they light up the whole house". Mika can retell it: a puppet runs off, gets tricked, lies, saves his dad and becomes real. He would ask who had the gold.
- **Natural stopping point?** Yes, after each part or short book.

## Not covered

Sound, brightness and motion between saved frames; the Ukrainian books beyond the first cover; feeding, ball, paw button and other pet play; double taps, long presses and touches carried across screens; the "Next part" path after finishing all four parts; the automated suite (left out by the brief).

**Better brief next time:** say whether sound can be checked, and warn that a long session meets a timed break without saying when. A second child who only looks for a favorite book, with no other goal, would test the shelf better.

## Retest on the final build

Only moving from one part of Pinocchio to the next was replayed. The tester had already played, so this says nothing new about a first look. Build sha256 `7ddf8077d081683c3ebc343a7bcfe4e6d08739f6b3334c541f1c4446c7a6899d`, same fixture. Trace: [retest.txt](retest.txt), run with `snap --script retest.txt`; a fresh replay gave the same last card. Pages in parts 2 to 4 were turned every 9 s, faster than Mika reads.

**1. Clumsy touches on the part 1 card.** Each started from a fresh copy of the card, which is `session.txt` up to `snap s4`. See `retest-card-touches.png`.

| Touch | Input | Result |
| --- | --- | --- |
| Left and right ends of the button | `tap 39 132`, `tap 121 132` | Goes on |
| Just beside, above or below it | `tap 32 132`, `129 132`, `80 115`, `80 149` | Card stays |
| Card, dog, empty corner | `tap 80 65`, `80 111`, `20 110` | Card stays |
| Press that slides off, or onto, the button | `down 80 131`, moves, `up` at `105 95`; `down 80 90`, moves, `up` at `80 131` | Card stays |
| Long press | `hold 80 131` | Goes on |
| Double tap | `tap 80 131`, `wait 80`, again | One step, to the sticker card; the next tap opens part 2 |
| Six quick taps | about 60 ms apart | Part 2, page 1; the sticker card flashes past |
| Tapping from the answer onward | 14 taps, 180 ms apart | Part 2, page 1; no page skipped |
| Arrow, once or twice | `tap 82 14` | Sticker card, then the shelf |

"Goes on" passes through the First Story sticker card the first time.

**2. Back to the shelf.** The arrow lands on part 1, just finished, with a big green "Read again". Part 2 is one press to the right, marked NEW!. See `retest-shelf-after-arrow.png`.

**3. On to the last part.** "Next part" opened part 3 after part 2, and part 4 after part 3, each at page 1. The last card has no button and no arrow, only a small "tap"; a tap anywhere returns to the shelf at part 4. After a right answer it says "Mochi loved that story! +15 stars". It still says only "The End!", like the parts before it. See `retest-last-card.png`.

**4. After a wrong answer.** The part 2 card shows the right answer and a sitting dog, with the same "Next part" button. Near misses left it alone, and a double tap on its left end opened part 3 at page 1. See `retest-card-after-wrong-answer.png`.

**Findings**

- **Minor:** after the arrow, the shelf offers the finished part again, not the next one. The tester pressed the big green button and was back on page 1 of part 1.
- **Minor (still there):** "The End!" on every part, and nothing special for finishing the whole book.
- **Nit:** quick tapping can skip past the sticker card unread.

**Verdict, for moving from one part to the next only: ready.** No Blocker or Major: no touch tried got stuck, skipped a part or left by accident. The first play's Major findings were not rechecked here, so the verdict at the top still stands for the rest.
