# Book pictures, English starter shelf: kid playtest

Emulator roleplay by an independent `playtester` agent, 2026-12-09. Not a study with a real child and not run on a physical board.

## Persona and brief

Persona: a 6-year-old new reader. Reads short simple sentences slowly, taps fast and a little off target, loves dogs, gets bored by long waits.

Brief from the coordinator (exact goal): read "Frog in the Shed" and "Gran's Lost Ring" from start to finish as the child would. Turn pages normally, also go back across a picture and try a quick double tap on a picture. Answer each book's question. Report whether each picture matches what was just read, whether any picture confuses, scares or gives away the answer, whether the little squares in the row make sense, whether anyone gets stuck on a picture page, and whether it was more fun than a book with no pictures.

The brief named the start taps, the shelf drag (one book per 8 px), the cover tap, and `debug`. It gave no answers or picture contents.

## Build

- Branch `claude/project-thread-rt7mht`. Play started on `0935129` ("feat(porthole): pictures in nine English starter books"). During the session HEAD moved to `5aa04b4`, a merge, and `make playtest` rebuilt `snap`.
- I replayed both books on the `5aa04b4` binary. Four key frames (`frog_04_pic1`, `frog_07_p4`, `gran_03`, `gran_07`) were pixel-identical to the first run, so every finding below holds on `5aa04b4`.
- Headless `build/host/snap --script`, with `newgame Sam Biscuit` (the profile's age is 8, the newgame default).

## Inputs

The scripts are under `playtest-en-starter/inputs/`. They are the raw sim grammar, with `tap` = an 80 ms press.

- Shelf: `tap 92 129` (books), `tap 80 57` (English), then drag the spine strip at y=106 to the left: 16 px for Frog (book 3 of 70), 40 px for Gran (book 6 of 70). Then `tap 80 132` on the cover.
- Reading: about a 4 s wait on each text page (a slow reader), then `tap 121 128` on the forward arrow. On picture pages I tapped after 1 to 3 s.
- Probes:
  - A double tap into a picture: 80 ms apart.
  - A forward tap on the picture at 0 to 700 ms, in 100 ms steps.
  - Taps on the picture itself at (80,75), (40,75), (50,60) and (60,75).
  - Off-target taps around the arrows.
  - Back from page 2 across the picture to page 1, then forward again.
  - On the question screen, a tap at the lower left and the back button.
  - Leaving a picture page with the back button, then reopening the book.
- Answers: Frog, the right one ("A frog"). Gran, first a plausible wrong one ("On the bed").

## What I saw (first play, as the child)

### Frog in the Shed (5 text pages, pictures after pages 1 and 3)

Sheet: `playtest-en-starter/frog_sheet.png`. Zoom on the pictures: `frog_pics_zoom.png`.

- Page 1: "Beth has a dog. His name is Gus. Gus sniffs at the shed." The forward arrow is gray for about 2 s, then orange.
- Picture 1: a wooden shed in the sun, a girl in a yellow dress and a gray-blue dog with his nose at the shed door.
  - It matches what was just read, exactly. As the child: "That's Gus! He's sniffing!" This is the best moment in the test: the picture confirms the words the kid just worked through.
- Page 2: "Beth looks in the shed. She sees a mop and a bag. No pets."
- Page 3: "The bag jumps! Gus barks. Beth jumps back."
- Picture 2: inside the shed. Beth stands, Gus noses a brown lump on the floor.
  - Partial match. The scene is right (in the shed, a bag, the dog at it), but the action of the page is missing: nothing jumps, Gus's mouth is closed, and Beth stands still with a calm face.
  - The "bag" is a shapeless brown mound. A 6-year-old reads it as a pile of dirt or poop ("ewww, Gus!") before reading it as a bag. That is funny rather than scary, but it pulls away from the story's surprise.
  - A short dark stroke sits on Beth's head, left of her bun (`frog_pics_zoom.png`, right half). It looks like a stray mark.
- Pages 4 and 5: the frog hops out and to the pond. No picture of the frog: the kid never gets to see the "fat frog", which is the payoff of the story.
- Question: "What was in the bag?" (A frog / A mop / A cat). I tapped A frog: green, then "The End! Biscuit loved that story!" (`frog_end.png`).

### Gran's Lost Ring (5 text pages, pictures after pages 2 and 5)

Sheet: `playtest-en-starter/gran_sheet.png`.

- The cover on the shelf is a black puppy with a gold ring. It is appealing and reads as "a dog story".
- Page 1: "Gran had a gold ring. Then the ring was lost. Gran was sad."
- Page 2: "'Help me look, Midge,' said Gran. Midge is a small black dog."
- Picture 1: Gran with glasses and a cardigan, a hand raised as if talking, and a small black dog sitting on a table or bench.
  - Matches: Gran is asking Midge for help, and the small black dog is just as the text says.
- Pages 3 to 5:
  - Page 3: "They look on the bed. They look in the bag. No ring."
  - Page 4: "Midge sniffs the mat by the sink. She yips and yips."
  - Page 5: "There is the ring, on the mat! 'What a pup!'"
- Picture 2: Gran holds the shining ring up on a plain yellow background, and Midge looks up, happy.
  - Matches the happy ending well and feels like a reward. As the child: "She found it!"
- Question: "Where was the ring?" (By the sink / On the bed / In the bag). I picked "On the bed" on purpose: red, the right one green, then "The End! It was: By the sink" (`gran_wrong.png`). The failure is gentle.

### Answers to the brief's questions

- **Does each picture match what was just read?** Three of four match well (Frog 1, Gran 1, Gran 2). Frog 2 shows the place but not the action (no jump, no bark, no jump back), and its bag is not recognizable as a bag.
- **Does any picture confuse or scare?** Nothing is scary. Frog 2's brown lump is the one confusing image ("is that poop?").
- **Does any picture spoil the answer?**
  - No. With only the pictures, a child cannot pick either answer.
  - Frog: no frog or cat is drawn, the bag's contents are never shown, and no mop is visible. The title gives the frog away, not the pictures.
  - Gran: the last picture shows the ring found on a plain background, with no mat, sink or bed.
  - Putting Gran's second picture straight before the question is safe because of that plain background. Keep it that way if the art is redone.
- **Do the little squares in the row make sense?** Mostly yes (`marks_zoom.png`).
  - Each picture is a tiny framed landscape (sky and grass) in yellow. On a picture page the current one gets a plum frame. The heart at the end is the question.
  - A 6-year-old reads them as "pictures are coming". After one book, the kid knows a square means a picture is next, which is a small, nice anticipation.
  - Two weak points:
    - The text pages are also little gray squares, so "the squares" in the brief's wording is ambiguous. Only the yellow-framed ones are pictures.
    - Pages already read look the same as pages ahead (all gray), so the only progress cue is the moving plum dot.
  - The whole row shifts about 1 logical px sideways between text and picture pages (the heart moves). It is barely visible.
- **Does anyone get stuck on a picture page?** No.
  - The forward arrow is orange at once, both arrows work, and a tap anywhere on the right two thirds turns the page, the picture itself included.
  - A double tap does not skip the picture: a second tap up to about 500 ms after the first is ignored, and from about 580 ms it turns. That matches the 600 ms rule.
  - Going back works across the picture: page 2, then the picture, then page 1. Page 1 is no longer gated on the way forward again.
- **Was it more fun than a book with no pictures?** Yes, clearly for this persona.
  - A starter book is about 7 to 8 taps with a 2 s wait on each text page. The two pictures break up a run of text a slow reader finds tiring. Frog 1 and Gran 2 are real "aha" moments that pay off the reading.
  - For comparison, the level-4 books further along the shelf (6 pages, no pictures) would feel longer to this kid.
  - Where this child would stop: not inside either book. Both are short enough to finish. After two books in a row the kid would likely go back to the dog. That is fine.

## Findings (prioritized)

No Blocker. No Major.

**Minor 1**
- **Screen**: read (picture page), Frog in the Shed, picture 2.
- **Issue**: The picture after "The bag jumps! Gus barks. Beth jumps back." shows none of that action. The bag is a shapeless brown mound that reads as dirt or poop.
- **Concern**: comprehension.
- **Repro**: `playtest-en-starter/inputs/frog2.txt` up to `snap frog_07_p4`.
- **Screenshot**: `docs/book-pictures/playtest-en-starter/frog_07_p4.png`, `frog_pics_zoom.png`.
- **Suggestion**:
  - Make the bag read as a sack: a tied top, a cloth fold, maybe a bulge where something is moving.
  - Draw motion lines or a small hop on it, Gus with his mouth open, and Beth leaning back.
  - Do not show the frog.

**Nit 1**
- **Screen**: read (picture page), Frog in the Shed, picture 2.
- **Issue**: A stray dark stroke on Beth's head, left of her bun.
- **Concern**: consistency (art).
- **Repro**: the same as Minor 1.
- **Screenshot**: `frog_pics_zoom.png`, right half.

**Nit 2**
- **Screen**: read (picture page), Frog and Gran.
- **Issue**: A tap on the left third of the picture (for example the shed in Frog 1, at (40,75), (50,60) or (60,75)) turns BACK to the previous text page. A kid poking at something in the picture gets thrown back a page. This is consistent with text pages, but a picture invites pointing more than text does.
- **Concern**: feedback / recovery.
- **Repro**: open Frog, wait 4000, `tap 121 128`, wait 1000, `tap 50 60`. `debug` shows `page=0 picture=0`.
- **Screenshot**: `frog_04_pic1.png` shows the picture tapped.
- **Suggestion**: on picture pages, maybe only the arrows (or the picture as "forward") should turn pages.

**Nit 3**
- **Screen**: read (marks row).
- **Issue**:
  - Read pages and unread pages are drawn alike (gray), so the row does not show how far the kid has come.
  - The row also shifts by about 1 px between text and picture pages.
- **Concern**: feedback / consistency.
- **Repro**: any book, compare `gran_02` and `gran_03`.
- **Screenshot**: `marks_zoom.png`.

**Nit 4 (content, not pictures; outside this change)**
- **Screen**: read (question), Gran's Lost Ring.
- **Issue**:
  - The answer "By the sink" needs the kid to join page 4 ("the mat by the sink") to page 5 ("on the mat"). "On the bed" is a likely trap because the kid read "They look on the bed".
  - The question screen has no way back to the pages to check: a tap at the lower left does nothing, and the back button leaves to the shelf. Reopening the book starts again at page 1.
- **Concern**: comprehension / recovery.
- **Repro**: `inputs/gran2.txt` and `inputs/gran3.txt`.
- **Screenshot**: `gran_wrong.png`.
- **Note**: the failure is gentle and shows the answer, so this is not a blocker.

Observation, not a defect: Frog's payoff (the fat frog) gets no picture. If a third picture is ever allowed in a 5-page book, the frog at the pond (after page 5) would be the most rewarding one. It would not spoil the question, which comes after the frog is already revealed in the text.

## Supplementary QA

- `make -C apps/porthole playtest` on `5aa04b4`: 115 of 115 scenarios pass, 0 UI FAIL, 0 UI WARN. I read the report in full.
- `05_read` already covers pictures turning at once both ways and the 600 ms double tap. I added no new scenario because that coverage exists.
- `ui` on a picture page lists only the back button (64,-4,32,32) and the title text. The page-turn zones are not hit regions, so the audit does not size-check them. By probing, forward is x of about 62 or more, and back is x of about 55 or less, at y=128.
- Shelf: a drag of 8 px or less counts as a tap on a spine and selects the book under the finger. That is a direct pick, not a bug. A drag started at x=150 (outside the strip at 13..147) does nothing.

Gesture and interruption matrix:

| Check | Result |
| --- | --- |
| Turn forward, text to picture to text | ok |
| Back across a picture | ok |
| Double tap on a picture (80 ms apart) | the second tap is ignored |
| Forward taps at 0 to 400 ms on a picture | ignored |
| Forward taps at 500 ms or more on a picture | turn the page |
| Off-target taps around the arrows | ok |
| Tap on the left third of the picture | goes back (Nit 2) |
| Leave from a picture page with the back button | goes to the shelf |
| Reopen after leaving | restarts at page 1, no stuck picture |
| Long press on a picture | **not tested** |
| Drag across a picture | **not tested** |
| Process restart or reboot mid-book | **not tested** |
| Ukrainian shelf | **not tested** |
| The other 7 starter books | **not tested** |

## Screenshots

All are under `docs/book-pictures/playtest-en-starter/`:

- `frog_01_open.png`: Frog page 1, the forward arrow still gated.
- `frog_sheet.png`: Frog page 1, the picture right after the tap (300 ms), the picture at 3 s, pages 2 and 3, picture 2, pages 4 and 5.
- `frog_07_p4.png`: Frog picture 2, full size.
- `frog_pics_zoom.png`: both Frog pictures, enlarged.
- `frog_end.png`: the question answered right, The End.
- `gran_sheet.png`: Gran shelf cover, pages 1 and 2, picture 1, pages 3 to 5, picture 2, the question.
- `gran_07.png`: Gran picture 2, full size.
- `gran_wrong.png`: the wrong answer, the right one shown, The End.
- `marks_zoom.png`: the marks row through Gran (rows 1 to 7) and Frog (the last 3 rows), enlarged.

## Iteration history

Round 1 only. I asked for no game fixes and changed no code. The brief was adequate.

Suggested improvements to the brief:
- Say the profile's age (newgame makes an 8-year-old, while the persona is 6).
- Ask for a long press and a drag on a picture.
- Ask for one Ukrainian starter book once its pictures land.

## Judgment

**Ready**, with one Minor art fix recommended: Frog picture 2's bag and action. None of the findings blocks a child or spoils an answer. This was emulator roleplay, not a real child or a physical board.
