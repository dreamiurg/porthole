# Book pictures, English middle shelf: black-box playtest

Emulator roleplay by an independent `playtester` agent. This is not a study with a real child and not a test on a physical device.

## Setup

- **Build:** branch `claude/project-thread-rt7mht`, commit `24ccb1b`, headless `build/host/snap`, sha256 prefix `ad73bc7f53cba47d`.
- **Persona:** Mila, an invented 7-year-old. She reads simple chapters on her own, loves animals, gets impatient with long pages and pokes at pictures. Her fingers are imprecise: she double-taps and taps wherever her eye is. The profile came from `newgame Sam Biscuit`, so the game treats her as an 8-year-old.
- **Dispatch brief (exact, from the coordinator):** "Play as Mila, an invented 7-year-old who reads simple chapters on her own, loves animals, gets impatient with long pages, and pokes at pictures. [...] Change: seven English middle-shelf books now have picture pages between text pages. Start: `newgame Sam Biscuit`, `wait 2400`, `tap 92 129` (book button), `tap 80 57` (English shelf); drag the close-up shelf under the cover to choose [...]; tap the cover (80 132) to open; new text pages wait for their words (use long waits); a picture ignores forward taps for 600 ms. Read "Moon Puppy" and "The Library Dog" to the end and answer the questions. Go back across a picture once; tap on the dog inside a picture once. Report [...]: does each picture match what was just read; does any confuse, scare or spoil the answer; does the dog look the same across a book; anything stuck or broken; was it fun." The brief had no revisions.
- **Disclosure:** I used `debug` to read the title, page and picture state, as the brief allowed, and to confirm where things were. It never told me which answer was right. I chose answers from the text I had just read. I did not read any source code.
- **Inputs:** the raw scripts are in `playtest-en-middle/inputs/`. Run them from `apps/porthole` with `./build/host/snap --script FILE`; they write to `build/host/mila/`. The screenshots are in `playtest-en-middle/`.

## Paths played

| Path | Outcome | Evidence |
| --- | --- | --- |
| Moon Puppy, first read, taps on the forward arrow | Picture 1 (after page 3) and picture 2 (after page 5). A rhythmic forward tap landed on "Just a bone": wrong answer, then a gentle end card. | `mp_pic1.png`, `mp_n2.png` |
| Moon Puppy, tap on the dog inside picture 1 | The page turned to the next text page. The dog in the picture did not react. | `mp_pic1_dogtap.png` |
| Moon Puppy, back across picture 1 | The back arrow on page 4 showed picture 1 again; forward continued normally. | `mp_back_from_pic.png` |
| Moon Puppy, double-tap into a picture | The second tap was ignored (600 ms guard). | `dt_6.png` |
| Moon Puppy, double-tap from picture 2 | The second tap answered the question before it was seen. | `dt_7.png` |
| Moon Puppy, clean run | Answered "A bone and a book": "Biscuit loved that story! +4 stars", First Story sticker. | `cl_mp_ans.png`, `cl_mp_after.png` |
| The Library Dog, first read | Both pictures seen. A forward tap again landed on the bottom answer (wrong). | `ld_n03.png`, `ld_n06.png` |
| The Library Dog, leave from picture 1 with the top back button | Back to the shelf, still on this book. Opening it again starts at page 1. | `cl_ld_backout.png`, `cl_ld_reopen.png` |
| The Library Dog, back across picture 1 from page 4, then forward | Works. The page I had already read made me wait again. | `cl_ld_p3_revisit.png` |
| The Library Dog, clean run | Answered "Listening to kids": "+11 stars". | `cl_ld_ans.png`, `cl_ld_end.png` |
| Comparison: The Mitten Mystery (no pictures), double-tap at the end | Same answer-by-double-tap as with pictures, so it is not caused by them. | `mm_06.png` |
| Process restart (`reboot`) on a picture | Goes to the profile picker. Expected; book position is not kept. | `inputs/rb.txt` |

## Picture-by-picture

| Book / picture | Text just read | Picture | Match? |
| --- | --- | --- | --- |
| Moon Puppy 1 | "Luna climbed the tallest hill. She jumped as high as she could. She did not reach the moon. But she got very close!" | A white pup with a pink collar on a green hill, paws pressed on a full moon | **Partly.** It shows her touching the moon, which the text just said did not happen. Mila: "She DID touch it!" (`zoom_mp.png`, left) |
| Moon Puppy 2 | "When Luna woke up, the moon was gone. But the sun was up, and it was warm. 'Good morning, sun,' said Luna." | The same pup asleep (eyes shut) on a blue blanket, with a sun | Mostly. The setting is right, but she is still asleep after the text has her awake. The art style changes: thick black outlines and a big yellow arc behind her that reads as a second sun (`zoom_mp.png`, right). |
| Library Dog 1 | "One boy named Theo read very quietly. He was afraid of making mistakes. Olive did not mind mistakes." | A golden dog with a green collar trotting between bookshelves | Generic. Right place and right dog, but Theo, the subject of the page, is not in it. |
| Library Dog 2 | "One day Theo read a whole book out loud. Everyone clapped. Olive got a biscuit. It was her best day ever." | The same dog sitting with a biscuit in her mouth, next to a pile of books | **Yes.** The best match of the four. It reads as a reward. |

- **Same dog across each book:** yes in both books. Luna is white with a pink collar in both of her pictures. Olive is golden with a green collar on the cover and in both pictures. In picture 2 she gains a white muzzle blaze, but she is still clearly the same dog. Moon Puppy's two pictures are drawn in visibly different styles.
- **Scary:** nothing. All four pictures are calm and warm.
- **Spoiling the answer:** no picture shows the answer.
  - Moon Puppy asks what Luna packed. The blanket is visible but is not one of the choices, and the bone and the book are not shown.
  - Library Dog asks for Olive's job. The pictures show books, which slightly favors the wrong choice "Sorting books", but the text says outright that she did not sort books. This is a mild lure, not a spoiler.

## Qualitative assessment

- **Recognizing the goal and actions.** Yes. The cover, "Read to me!" and the orange arrows are clear.
  - The new progress row helps. Little picture icons sit among the page dots, so Mila can see a picture coming and that the heart (the question) is at the end. She liked "two more pages till the picture".
  - The picture page is obvious: a framed image with the title above it and the same arrows below.
  - Things change visibly after each turn.
  - One confusion: she expects tapping the dog in a picture to make it do something, but it turns the page instead.
- **Decisions, feedback, help from pictures.** Reading is still the main task, with one question at the end. The pictures are a reward and a pause, not something to act on.
  - They worked as relief. With 5 text pages of 4 to 7 lines each, a picture arriving after the 3rd page and before the question breaks the run at the point where Mila starts to sag.
  - Library Dog picture 2 (the biscuit) is the payoff moment.
  - Feedback after an answer is clear and gentle: green for right, red for wrong, and the end card names the right answer.
- **Repetitive, passive or frustrating points.**
  - Each text page holds the arrow gray for about 3.3 to 3.5 s. That is fine the first time, because Mila reads at about that speed.
  - It is frustrating when she goes back to look at a picture again: on the way forward, the page she already read makes her wait again (`cl_ld_p3_revisit.png`). Tapping during that wait does nothing and shows no feedback.
  - Her first natural stopping point is the end card of a book. She would read one or two books in a sitting, so two books in a row is about her limit. At the shelf she would browse covers, not start a third right away.
  - The shelf jumping back to "English 1 of 70" after a finished book (`ld_n10` in the input trace) makes finding the next book a chore with 70 covers.
- **Recovery from mistakes and interruptions.**
  - Back across pictures works both ways.
  - Leaving from a picture with the top button returns to the same book on the shelf. Reopening starts the book over, which is acceptable for a 5-page book.
  - A double tap into a picture is safely ignored.
  - The weak spot: a double tap, or a tap on the arrow's old spot when the question arrives, answers the question with whatever is under the finger. I did this by accident twice in a row in my own first reads. In one run this lowered the shelf level from 2 to 1 (`debug` `level=`), which suggests that wrong answers caused by the timing count toward the reading level.
- **Was it fun?** Yes, modestly. Mila would say "I like the moon one, but she did touch the moon!" and "the dog got a biscuit!" The pictures are what she remembers. The question feels fair once she actually sees it.

## Gesture and interruption matrix

| Gesture / interruption | Text page | Picture page | Question |
| --- | --- | --- | --- |
| Single tap on forward | Ignored until the gate opens, then turns | Turns (after 600 ms) | n/a |
| Double tap on forward | Turns one page | Second tap ignored | **Answers immediately (finding 1)** |
| Tap on the image (the dog) | n/a | Turns the page (finding 2) | n/a |
| Back arrow | Previous page or picture | Previous text page | not tested |
| Top back button | Back to the shelf: tested on a picture | Shelf, same book | not tested |
| Reopen after leaving | Starts at page 1 | same | n/a |
| Process restart (`reboot`) | not tested | Profile picker | not tested |
| Long press, drag off, slide | gap | gap | gap |
| `skip` (time jump) mid-book | gap | gap | gap |

## Findings (prioritized)

### Major

1. **A double tap answers the question unseen** (exists before this change; the pictures did not cause it)
   - **Screen:** read, question page (`books` > read).
   - **Issue:** a second forward tap 150 ms after the turn that reveals the question lands on the bottom answer ("Just a bone" / "Guarding the door"), which sits under the forward arrow's spot. The answer is graded, and in one run the shelf level dropped from 2 to 1.
   - **Concern:** recovery / comprehension. The question is the comprehension payoff, and Mila loses it to a double tap she makes all the time.
   - **Repro:** `playtest-en-middle/inputs/dt.txt` (Moon Puppy, `tap 118 130`, `wait 150`, `tap 118 130` at each step; the 7th pair). The same happens with no pictures in `inputs/mm.txt` (The Mitten Mystery).
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/dt_7.png`, `apps/porthole/docs/book-pictures/playtest-en-middle/mm_06.png`.
   - **Suggestion:** give the question the same 600 ms ignore that pictures have, or the 450 ms fresh-screen gate.

### Minor

2. **Tapping the dog in a picture turns the page**
   - **Screen:** read, picture page.
   - **Issue:** a poke at the pictured dog, the first thing a picture-poking 7-year-old does, makes the picture disappear and shows the next text page. Nothing in the picture reacts.
   - **Concern:** feedback / comprehension. She loses the picture she wanted to look at. Back recovers it.
   - **Repro:** `inputs/mp3.txt` (on picture 1 after 1 s, `tap 76 66`).
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/mp_pic1_dogtap.png`.
   - **Suggestion:** make taps inside the frame do nothing (or a little wiggle or heart), and keep the arrow, or the area outside the frame, for turning.

3. **The Moon Puppy picture contradicts the text**
   - **Screen:** read, Moon Puppy picture 1.
   - **Issue:** the text says "She did not reach the moon"; the picture shows her paws on the moon.
   - **Concern:** comprehension.
   - **Repro:** `inputs/mp2.txt`.
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/mp_pic1.png`, `apps/porthole/docs/book-pictures/playtest-en-middle/zoom_mp.png`.
   - **Suggestion:** a gap between her paws and the moon, or her reaching up.

4. **A re-entered text page makes the reader wait again**
   - **Screen:** read, text page re-entered after going back to a picture.
   - **Issue:** the forward arrow is gray again for the full ~3.4 s on a page she just read. Taps do nothing and give no feedback.
   - **Concern:** pacing. Looking back at a picture is exactly what this change invites.
   - **Repro:** `inputs/rg.txt` (taps at 1000 ms and 2050 ms after re-entering page 4 are ignored).
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/cl_ld_p3_revisit.png`.

5. **The shelf forgets the place after finishing a book** (exists before this change)
   - **Screen:** books.
   - **Issue:** after the end card the shelf returns to "English 1 of 70" instead of the book just read, so Moon Puppy (16) and The Library Dog (25) have to be found again.
   - **Concern:** consistency / pacing.
   - **Repro:** `inputs/ld.txt`, after the celebrate screen.
   - **Screenshot:** `build/host/mila/ld_n10.png` (from the input trace; not copied into the docs folder).

### Nit

6. **Moon Puppy picture 2 does not quite fit the text or the first picture**
   - **Screen:** read, Moon Puppy picture 2.
   - **Issue:** the pup is asleep while the text has her awake and greeting the sun. The big yellow arc behind her plus the sun reads as two suns. The outline style differs from picture 1.
   - **Concern:** consistency.
   - **Repro:** `inputs/mp4.txt`.
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/mp_n2.png`.

7. **Library Dog picture 1 is generic**
   - **Screen:** read, Library Dog picture 1.
   - **Issue:** it follows the page about Theo being afraid of mistakes, but shows only the dog among shelves. Picture 2's yellow dog on a yellow wall is also low contrast.
   - **Concern:** comprehension.
   - **Repro:** `inputs/ld.txt`.
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/ld_n03.png`, `apps/porthole/docs/book-pictures/playtest-en-middle/zoom_ld.png`.

8. **A book title is drawn under the back button** (exists before this change; not a picture book)
   - **Screen:** read, The Mitten Mystery.
   - **Issue:** the back button covers "Mi" in "The Mitten Mystery".
   - **Concern:** overlap.
   - **Repro:** `inputs/mm.txt`.
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/mm_06.png`.

9. **The UI audit cannot see the page arrows**
   - **Screen:** read.
   - **Issue:** `ui` lists only the back button as a hit region. The page arrows and answer area are not logged, so `ui-check` cannot measure their size.
   - **Concern:** target size (audit gap).
   - **Repro:** `inputs/mp0.txt`, `ui` line.
   - **Screenshot:** `apps/porthole/docs/book-pictures/playtest-en-middle/mp_p0.png`.

Nothing got stuck, crashed or left a dead screen. Every screen had the top back button.

## Automated suite

`make -C apps/porthole playtest` at `24ccb1b`:

- First run: 116 of 116 scenarios passed, 0 UI FAIL, 0 UI WARN. I read the report in full.
- I added `tests/playtests/d1_en_book_pictures.txt`. It covers Moon Puppy's picture positions, the double tap into a picture, a poke at the dog turning the page, back across a picture, and the question after the last picture.
- Rerun: 117 of 117 passed, 0 FAIL, 0 WARN.

## Iteration history

One round on build `24ccb1b`. No game fixes have been made yet. The findings go to the owners: 1, 2 and 4 to game-engineer, 3, 6 and 7 to pixel-artist, 5 and 8 to game-engineer. The affected flows need a replay after the fixes.

## Judgment

**Needs another pass.** The pictures themselves work as intended: they come at good points, show the same dog throughout each book, are not scary, do not spoil answers, and nothing gets stuck.

- Finding 1 is Major. It does not come from the pictures, but it hits every picture book's question and can lower the kid's level.
- Findings 2 to 4 directly affect how picture-poking kids experience this change.

## Suggested brief improvements

- State that the forward arrow's spot overlaps the question's bottom answer, so the next tester knows to probe double taps at the question. This describes the hazard; it does not give a solution.
- Ask for the shelf level before and after, to catch level changes.
- Name the gesture gaps (long press, drag-off, `skip`) as required coverage.

## Resolutions

- Finding 3 and the Moon Puppy nits: Moon Puppy's two pictures are held back from this change (the first shows the
  dog touching the moon, which the text says she did not reach; the second shows her asleep after the text wakes her).
  The book shows no pictures until both are redrawn. The scripted playtest `d1_en_book_pictures` now reads
  "Where Is Bear?" instead, with the same checks.
- Findings 1, 2, 4 and 5 and the title overlap are in the reader, not in the pictures, and happen in books without
  pictures too. They go to the reader's own follow-up.
- The Library Dog's first picture (generic, no Theo) and the second's yellow dog on a yellow wall stay as nits for a
  later redraw; neither contradicts the text or gives the answer away.
