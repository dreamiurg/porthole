# Playtest: pictures in the last Pets Club books

A playtester agent acted as children in the headless host simulator. These are not sessions with real children and were not run on a board.

## Build and setup

- Branch `claude/project-thread-rt7mht`, commit `94b995d` ("feat(porthole): pictures in the last Pets Club books").
- `apps/porthole/build/host/snap` sha256 `d88169dfb065ee745cdf3b631b4b36fabbdf8560a51dd2a81f66423ae8d37837`. `make snap` reported it was up to date. The hash did not change after `make playtest`.
- Fixture: `reset`, then `profile Mila 9` or `profile Taras 7`, which is the documented profile fixture. Everything after that was visible taps: the Pets Club tile on the launcher, tap the package, "A puppy!", name the pup BEA with the letter keys and OK, pick a house, "Welcome home", the book button in the room's bottom row, the shelf, the arrows and spines, "Read to me!", and the orange forward arrow near the bottom (logical 120,128).
- I used `debug` only to read title, page and picture index, and the shelf position. On the first two debug dumps I also saw the answer-index field before I started filtering it out. Those dumps were for "The Snowman's Nose" (not played) and Heidi part 1 (`correct=0`). I filtered it out after that. The part 1 answer was obvious from the text anyway.
- Paces: Mila waited 6 s per page, more than the ~4 s page gate. Taras waited 15 s per page.
- Traces: `playtest-last-books/trace-*-open.txt` (each one opens its book from a fresh reset) and `book.sh.txt` (reads N pages, snapping and dumping debug on each).

## Brief (as given)

> Play two Pets Club books in the headless host simulator, as kids would, through visible controls only. [...] Personas (invented): Mila, 9, a strong English reader who likes long stories, reads at an even pace and taps carefully. She plays "Heidi" part 3 on the English shelf, and if she has time, "Sand Fairy" part 3. Taras, 7, reads Ukrainian well but slowly, loves dogs and pokes at pictures. He plays "Новенька" on the Ukrainian shelf, then "Відеодзвінок бабусі". [...] Questions: does each picture page match what was just read; does any picture confuse or scare, or give away the answer to the question at the end; do characters look the same through a book (hair, clothes); is it too babyish for the reader's age; is anything stuck or broken. Known reader quirks, don't report again: a tap where the forward arrow was can answer the question; a re-read page waits again; the shelf order wraps.

## What was played

| Persona | Book | Path |
| --- | --- | --- |
| Mila | Heidi parts 1, 2, 3 | Part 3 opens only after parts 1 and 2, so a fresh profile reads all three, 10 to 11 pages each. Every page read, all answers right. |
| Mila | Sand Fairy parts 1, 2, 3 | Same: three parts read in full, all answers right. |
| Mila | probes on Sand Fairy part 3 | Tapped forward before the gate. Double-tapped forward. Tapped the text where a picture would go. Held the arrow for 1 s. Tapped 4 px off the arrow. Pressed back from a picture page, then reopened the book. |
| Taras | Новенька | 9 pages and the question, answered right. |
| Taras | Відеодзвінок бабусі | 7 pages, answered right. Then "Read again": poked the pup, poked the picture, double-tapped the picture, answered wrong, then went back to the shelf, the library and the room. |

## Answers to the questions

**Does each picture match what was just read?** Mostly yes. The picture always comes right after the page it belongs to.
- Heidi p3: Heidi meets Clara in her wheelchair, straight after the page that introduces Clara (`1x-heidi-p3-page04.png`). Then Heidi reads with Clara's grandmother, straight after "taught Heidi to read" (`page09`). Both are right on the beat.
- Heidi p1 and p2: hayloft, toasted cheese and milk, the flower meadow, the "mountains on fire" sunset. All match.
- Sand Fairy p3: a winged girl in a plum tree, after the orchard page. Two children stuck on the tower top at sunset, after "stuck on top of the tower" (`2x-sandfairy-p3-page03/08`). Both match.
- Новенька: the drawing lesson (dog drawing and cat drawing), then the two girls reading in the library after "Ти моя перша подруга тут". Both match.
- Відеодзвінок: grandma waving from the screen with a steaming cup. Then Bublyk on the sofa licking at the tablet, after "Бублик лизнув екран". Taras would love the second one, the best dog moment in the four books.
- Two pictures drift from their page:
  - Sand Fairy p2's second picture shows two children at a table at sunset with no officers. It sits after "the officers poured the coins on the table and wrote everything down". It reads more like the next page, where the coins vanish at sunset.
  - Sand Fairy p1's first picture shows the meeting with the Psammead, but it sits after "the wish came true" (being beautiful).

**Does any picture confuse, scare or give the answer away?** Nothing scary. The Heidi p3 tower page ("a very long way down, the ground looked hard") is text only, and its picture is calm.
- No picture gives an answer away.
  - Heidi p3 asks "Why did Heidi walk in her sleep?". Both pictures come before the sleepwalking and show happy scenes.
  - Sand Fairy p3 asks "Why were they stuck?", and the tower picture shows the children without wings. That fits the text Mila has just read. It is a reminder, not a giveaway.
  - Новенька and Відеодзвінок have no picture that hints at the answer. The grandma picture has no morning cue (no sun, no window), so it neither helps nor spoils "У Києві вже був ранок".
- Small confusions:
  - The Psammead in part 1 is a brown lump with two eye stalks and no face, monkey or bat ears. The cover shows a cute big-eared creature.
  - In the Heidi p3 grandmother picture, the white shapes on the open book could be read as the kittens from the page before.
  - In Відеодзвінок, the coffee cup stands outside the screen on Marichka's side, and the sandwich the text mentions is missing.

**Do characters look the same through a book?** Inside Heidi, yes. Heidi has black curly hair and a red scarf in all six pictures. Her dress is green in four, and brown in Frankfurt and in the grandmother picture, which is believable as new clothes. Her skin is lighter in the hayloft picture (part 1) than in the rest.
- The Heidi cover does not match the pages: brown hair in a bun, lighter skin, a brown dress (`95-heidi-cover-3x.png` against `90-heidi-all-pictures-2x.png`).
- Sand Fairy drifts more. The girl with a brown braid wears a lavender dress (p1), a green dress (p1 fence), navy (p2 table) and blue (p3). The boy wears a white shirt in three pictures and lavender at the p2 table, where his hair is darker.
- Новенька is consistent: Marichka has pigtails, yellow and blue bows and a yellow top, and Amira has a black afro. Both wear yellow, so only their hair tells them apart. The Новенька cover (loose hair and an orange dress, a ponytail and a blue top) matches neither girl well. The Відеодзвінок cover shows a teenage-looking Marichka with a ponytail.
- Grandma is the same in both Відеодзвінок pictures: grey bun, glasses, an embroidered blouse. The background behind her changes from white to green.

**Too babyish?**
- Mila (9): no. Heidi and Sand Fairy read as real chapter books, and the pictures are warm but not toddler-like. She likes long stories, so three parts of 10 to 11 pages suit her. Her friction is finding the next part, not the content.
- Taras (7): Новенька and Відеодзвінок have 2 to 5 short lines per page in a clear font, which is right for a slow reader. Neither book is babyish. He would want more Bublyk in Новенька, where the dog is only a small drawing.

**Anything stuck or broken?** Nothing stuck. Back works from the reader, the shelf and the library. Every probe behaved:
- An early tap on the arrow is ignored while it is grey.
- A double tap turns only one page.
- A tap 4 px off the arrow still turns the page.
- A hold before the gate does nothing.
- Poking the pup or a picture shows a heart.
- A wrong answer shows red, then the right one in green, then "Bea loved it anyway!" with no penalty.

**Where would they stop?**
- Mila would put it down after Sand Fairy part 1 or 2. The story pulls her on, but the next part is not next to the one she just finished: it is 15 books away for part 2 and 43 for part 3 (finding 1). With Heidi, the next part sat 4 slots to the left, which was findable.
- Taras's natural stop is the end of Відеодзвінок, after the dog-licks-screen picture and a right answer. It is a satisfying ending.

## Findings

**Blocker**: none. **Major**: none for pictures. Finding 1 is the closest to Major.

1. **Minor, close to Major for Mila.** After you finish a part, its next part is hard to find on the shelf.
   - Inputs: finish Sand Fairy part 1, then tap through "The End" and the sticker card. The shelf returns at "Part 1, 5 of 74". Part 2 is at slot 64 (`20-sandfairy-p2-at-slot64.png`).
   - After part 2, part 3 is at slot 51 of 75 (`21-sandfairy-p3-at-slot51.png`). I reached it with nine taps on the right edge of the spine row, then three arrow taps.
   - For Heidi, parts 2, 3 and 4 appeared at slot 1, 4 left of the finished part (`03-heidi-part1-done-shelf.png`, `04-heidi-part2-at-slot1.png`).
   - Nothing says where the next part went. The finished book also jumps (Heidi from 63 of 70 to 5 of 71; Новенька from 22 of 40 to 4 of 40), so the shelf feels shuffled. A 9-year-old who wants "what happens next" may give up here.
2. **Minor.** Covers do not match the pages.
   - Heidi cover: brown hair in a bun and a brown dress. Inside: black curly hair, a red scarf and a green dress (`95`, `90`).
   - Sand Fairy cover: a big-eared, green-eyed creature. Inside: a faceless brown lump (`30-sandfairy-p1-pic1.png`).
   - Новенька cover: neither girl looks like the Marichka or Amira inside (`93`).
   - A child picks the book by the cover and then meets someone else.
3. **Minor.** Sand Fairy's children change clothes from picture to picture.
   - The girl wears lavender, green, navy and blue. The boy's shirt goes from white to lavender at the p2 table (`91`, `92`).
   - The text names four children, but the pictures show one or two, so a reader cannot tell Anthea from Jane.
4. **Minor.** Leaving mid-book loses your place.
   - Inputs: in Sand Fairy p3, reach the picture after page 3, tap back at (80,10), then "Read to me!" again. The book reopens at page 0 (`debug` page=0).
   - With the known page gate, this costs Mila several minutes on an 11-page part, and it hits harder in later parts.
5. **Nit.** Two pictures drift off their page.
   - Sand Fairy p2's second picture (children at a table at sunset, no officers) sits after the police page, and reads like the next page (`31-sandfairy-p2-pic2.png`).
   - Sand Fairy p1's Psammead picture sits after "the wish came true", but shows nobody becoming beautiful.
6. **Nit.** Small mismatches between text and picture.
   - Heidi p1: she "pulled off" her dresses and scarf, yet the next pictures show the red scarf.
   - Відеодзвінок: the cup is outside the screen and the sandwich is missing (`5x-video-page03.png`).
   - Heidi p3 grandmother picture: the white blobs on the book look like kittens (`1x-heidi-p3-page09.png`).
7. **Nit.** Taras sees English chrome around Ukrainian books: "Ukrainian 22 of 40", "Read to me!", "NEW!", "The End! Bea loved that story!", "tap".
   - The green button is obvious without reading it. A Ukrainian-first 7-year-old cannot read the end card.
   - This may be the device language and outside this change.
8. **Nit, outside pictures.** Rewards are uneven or unclear.
   - Stars per book went +21, +15, +15, then +2 for later books (Sand Fairy p3 and Відеодзвінок), which is probably a daily cap. Nothing tells the child why.
   - The cover paws on Відеодзвінок showed three before reading and one after a correct read (`50`, `59`). I could not work out what the paws mean.

Not findings:
- After the end card, an extra tap at the centre of the shelf lands on the cover and reopens the book. That was my own carried tap, and the cover is a real control.
- The shelf title "Ukrainian 22 of 40" comes close to the rim, but `30_ui_audit` passes and the glyphs are readable.

## Automated suite

`make -C apps/porthole playtest`: 146 of 146 scenarios pass, with 0 UI FAIL and 0 WARN. That includes `05_read`, `0a_puzzles_reads`, `30_ui_audit`, `49_biscuit_read_tour`, `d0_uk_book_pictures`, `d1_en_book_pictures`, and the monkeys under ASan and UBSan.

## Not covered, and how the brief could be better

- Not played: Heidi part 4, Sand Fairy beyond part 3, the other books of this commit, evening and night tints, a reboot in the middle of a book, and the browser or SDL front ends. I tried only one wrong answer (Відеодзвінок), and for Mila only the right answers.
- "Heidi part 3" assumes you can open part 3 directly. On a fresh profile you must read parts 1 and 2 first, about 21 pages. Next time, state that, or give a save fixture with parts 1 and 2 done and disclose it.
- Ask the playtester to compare cover and pages on purpose. The biggest consistency gaps were there, not inside the books.
- The brief says Taras "reads Ukrainian well". Saying whether he reads any English would let the playtester judge the English chrome.

## Verdict per book

| Book | Verdict | Why |
| --- | --- | --- |
| Heidi part 3 (and parts 1 and 2) | **ready** | Pictures land on the right beat, Heidi is consistent, nothing is scary or a giveaway. The cover mismatch (finding 2) is cosmetic. |
| Sand Fairy part 3 (and parts 1 and 2) | **needs work** (minor) | Part 3's pictures are fine. Across the parts, the children's clothes change (3), the Psammead does not match its description or cover (2), and one p2 picture drifts (5). Finding 1 makes the next part hard to reach. |
| Новенька | **ready** | Both pictures match, the girls are consistent, the reading load suits a 7-year-old. The cover does not match the girls (2). |
| Відеодзвінок бабусі | **ready** | Both pictures match. The dog picture is a highlight for this persona. Small cup and background nits only. |

Overall: **needs another pass**, for Sand Fairy's consistency and the shelf placement of next parts. No Blocker or Major finding in the pictures.
