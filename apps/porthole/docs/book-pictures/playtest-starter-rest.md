# Book pictures, rest of the starter shelves: kid playtest

Emulator roleplay by an independent `playtester` agent, 2026-12-09. Not a study with a real child and not run on a physical board.

## Persona and brief

Persona (invented): "Tymko", 6, a new reader in a Ukrainian family living abroad. He reads English and Ukrainian, both slowly, in short simple sentences. He taps fast and a little off target, and he loves dogs.

Brief from the coordinator: play as that child. Read "The Lemonade Stand" (English) and "Бабусині вареники" (Ukrainian) to the end. Turn pages normally and go back across a picture once. Report whether each picture matches what was just read, and whether any picture confuses, scares or gives away the question's answer. Say whether the new art style feels at home in the reader, and whether anything gets stuck or breaks. Note anything specific to Ukrainian. The brief gave the start taps, the shelf controls, `debug`, the text-page gate and the 600 ms picture guard. It gave no picture contents and no answers. The `newgame` profile is 8 years old, so the shelf offers level-2 to level-4 books. A real 6-year-old's profile would probably start lower (see Pacing).

## Build

- Branch `claude/project-thread-rt7mht`. Play started on `2063a28` ("feat(porthole): pictures in the rest of the English and Ukrainian starter books").
- During the session HEAD moved to `0d14cff` (a main merge and a comment-only fix), and `make playtest` rebuilt `snap`. I replayed both full reads on the `0d14cff` binary. All 42 frames were pixel-identical to the `2063a28` run, so every finding below holds on `0d14cff`.
- I used headless `build/host/snap --script` with `newgame Sam Biscuit`.

## Inputs

The raw sim scripts are in `playtest-starter-rest/inputs/`:

- `lem_b`: the whole Lemonade read.
- `lem_c`: a double tap and going back across a picture.
- `lem_d`: an early tap, a tap on the picture, and a wrong answer.
- `lem_e` and `lem_f`: tapping the dog in a picture, and the wrong answer "sign".
- `var_a`: the whole varenyky read.
- `var_b`: going back across a picture, the timing at 200 and 700 ms, and the right answer.
- `var_c`: the wrong answer "potato".
- `var_x`: leaving from a picture page and opening the book again.

The steps:

- Getting to the book: `tap 92 129` (books), then `tap 80 57` (English) or `tap 80 100` (Ukrainian). On the shelf I tapped the right arrow (`tap 134 60`): 13 times to reach Lemonade (book 14 of 70) and 6 times to reach varenyky (book 7 of 40). Then `tap 80 132` on the cover.
- Reading: a 4 to 6 s wait on each text page (a slow reader), then `tap 121 128`. On picture pages I tapped after 2 to 6 s, and probed at 200, 300, 700 and 800 ms.
- Off-target taps: the center of the picture (80,75), the dog in a picture (45,80), the left half (40,75), and early taps on a text page at 1 s.

## First play (as the child)

### The Lemonade Stand (English, level 4: 6 text pages, 3 pictures, 9 turns)

Sheet: `playtest-starter-rest/lem_sheet.png`. Close-up of the three pictures: `lem_pics_zoom.png`.

| After the page | Text just read | Picture | Matches? |
| --- | --- | --- | --- |
| 1 | "They had a jug of lemonade, a stack of cups, and a sign. Their dog Pepper sat under the table." | A big yellow pup lying in front of a little table with a lemonade jug. | Mostly. The jug and the dog are there. The dog is beside the table, not under it, and there are no cups, no sign and no kids. |
| 4 | "A lady stopped her bike and clapped. Two boys came running over. Soon there was a long line at the stand." | A striped-awning stand, a boy in green, a girl in a pink top on a blue bike, and a tan dog. | Partly. There is one boy, not two, and no line. The "lady" looks like a young girl. |
| 5 | "By the end of the day, the jug was empty. Pepper got a bowl of cold water and a hug." | A girl hugging a yellow pup that drinks from a bowl. | Yes, a clear match and the best one. |

- **As Tymko:** "The dog! It's yellow like the lemonade!" Picture 1 came after two pages of words, and it was a happy break.
- **On picture 2:** "Is that Marta on the bike?" The bike rider wears pink with dark hair, like Marta in picture 3. He also asked why the dog was a different color now.
- **The question:** "Why did people start to stop?" was the hardest line in the book for a 6-year-old.
- **Spoiler check:** the answer is "Pepper did tricks", and no picture shows a trick. Picture 2 shows people at the stand with Pepper sitting, so it does not give the answer away.
- **Fear check:** nothing in the pictures is scary.
- **Wrong answers:** "They saw the sign" (plausible) turned red, the right answer turned green, and then "The End! It was: Pepper did tricks". "It started raining" gave the same gentle ending.

### Бабусині вареники (Ukrainian, level 2: 11 short text pages, 5 pictures, 16 turns)

Sheet: `playtest-starter-rest/var_sheet.png`. Close-up of the five pictures: `var_pics_zoom.png`.

| After the page | Text just read | Picture | Matches? |
| --- | --- | --- | --- |
| 0 | "Ярина їде до бабусі в село." | A white thatched khata, a sunflower, a wooden fence, and a girl in a vyshyvanka walking up. | Yes. Arriving at the village shows the sentence well. |
| 3 | "Її вареник кривий і смішний." | The girl and grandma (in a red flowered khustka) laughing over dough, with flour on the girl's nose. | Yes, a lovely match. |
| 5 | "Він дуже хоче вареник." (after "Пес Сірко сидить поруч.") | A gray dog with its paws on the kitchen table, looking hopeful. | Yes. The gray dog fits the name Сірко. |
| 8 | "Кривий вареник дуже смачний!" | The girl tasting a white dumpling on a spoon, delighted. | Yes. |
| 10 | "А Сіркові бабуся дає кісточку." | Grandma handing the dog a bone, and the dog dancing. | Yes, and a funny ending. |

- **As Tymko:** "Бабуся як моя!" He reacted to the headscarf and the khata. Each page is one sentence, so a picture every two or three pages kept the pace bouncy, and he wanted to see the next one.
- **Spoiler check:** the question is "З чим були вареники?", and the answer is "з вишнями". Page 9 says it in words, and the picture after page 8 shows a plain white dumpling with no cherries. The pictures do not give the answer away.
- **Fear check:** nothing is scary.
- **Wrong answers:** "З картоплею" is the plausible wrong one, since potato varenyky are common. It turned red, "з вишнями" turned green, and the ending was "The End! Biscuit loved it anyway!" (`varc_wrong.png`). The right answer gave "+2 stars" and the First Story sticker (`varb_sheet.png`).

### Pacing, boredom and where Tymko would stop

- **Varenyky:** he would read it to the end. The pages are short, the pictures come often, the setting is warm, and it has a dog.
- **Lemonade:** at level 4, each page has five or six lines with words like "hottest" and "frown". That is heavy for a 6-year-old new reader. Without picture 1 after page 2, he would probably have tapped through without reading, or asked a grown-up to read. With the pictures he reached the end, but the question's wording lost him. That is a level-fit observation about the 8-year-old `newgame` profile, not about the pictures.
- **Waiting on a text page:** the gray arrow, which turns orange once the words have had time, made the wait readable. He did not think the screen was broken.

### Does the art feel at home?

Mostly yes. Each picture sits on the lined page in a framed card with a drop shadow, like a print glued into a book. The page squares in the dot row (yellow squares for pictures) show that pictures are coming.

- **Finer style:** the art is finer-grained and more softly shaded than the chunky 8x8 text and the pixel pet. It reads as a "picture book insert" rather than a clash.
- **Ukrainian book:** the warm palette fits the cream page well.
- **Lemonade picture 1:** the full-yellow backdrop is the loudest image.
- **One look per book does not quite hold in Lemonade:** Pepper is drawn two ways (see the findings).

### Stuck or broken

Nothing got stuck. On both books the guards and turns behaved as the brief described:

- **Taps during the picture guard:** a double tap into a picture (second tap after 300 ms) and a forward tap at 200 ms were ignored. A tap at 700 or 800 ms turned the page.
- **Back across a picture:** back went from the text page to the picture, then to the page before it, at once, even 300 to 400 ms into the picture. Forward again re-showed the picture, and the page already read did not wait again.
- **Leaving from a picture page:** the back button returns to the shelf.

## Gesture and interruption matrix

| Probe | Result |
| --- | --- |
| A normal forward tap (121,128) | OK |
| A tap on a text page at 1 s (before its words had time) | Ignored. The arrow stays gray. |
| A forward tap on a picture at 200 or 300 ms | Ignored |
| A forward tap on a picture at 700 or 800 ms | Turns |
| Back across a picture, both books | OK |
| A tap on the center of a picture (80,75) | Forward |
| A tap on the dog in a picture (45,80) or the left half | **Back**: see the findings |
| The back button on a picture page, then reopening the book | Shelf, then the book starts again at page 0 |
| A wrong answer, a right answer | Gentle; the right one is shown |
| Long press or drag on a picture, `skip` mid-book, `reboot` mid-book, a real board | **Not tested (gap)** |

## Findings

No Blocker and no Major.

**Minor: Pepper changes look within one book**

- **Screen:** read, "The Lemonade Stand", pictures 1 to 3.
- **Issue:** Pepper is a bright yellow cartoon pup in pictures 1 and 3, but a tan, more realistic dog in picture 2. A 6-year-old asks whether that is another dog.
- **Concern:** consistency, comprehension.
- **Repro:** `inputs/lem_b.txt`, steps 2, 6 and 8.
- **Screenshots:** `playtest-starter-rest/lem_pics_zoom.png`, `lem_s06b.png`.

**Minor: the bike "lady" reads as Marta**

- **Screen:** read, Lemonade picture 2.
- **Issue:** "A lady stopped her bike" is drawn as a young girl in a pink top with dark hair, which looks like Marta in picture 3. The page's "two boys" and "long line" are one boy and no line.
- **Concern:** comprehension.
- **Repro:** `inputs/lem_b.txt`, step 6.
- **Screenshot:** `playtest-starter-rest/lem_s06b.png`.

**Minor: tapping the dog in a picture turns the page back**

- **Screen:** read, any picture page whose subject is on the left (Lemonade pictures 1 and 2).
- **Issue:** a tap on the dog in the picture goes back a page, because the left half of the screen means back. Pictures invite poking the dog more than text does. Recovery is one tap, but it is a surprise.
- **Concern:** input, recovery.
- **Repro:** `inputs/lem_e.txt`: on the picture after page 1, `tap 45 80` goes from picture=2 to page=1 picture=0 (the text page before it).
- **Screenshot:** `playtest-starter-rest/lem_sheet.png` (the picture frame).
- **Note:** the left-half rule predates this change. Consider ignoring taps inside the picture box, or making a tap on the picture always go forward.

**Minor (predates this change): the back button covers the title**

- **Screen:** read, "The Lemonade Stand", every page.
- **Issue:** the round back button covers "em" in "Lemonade", so the title reads "The L..onade". The title text box (38..123, y 16..24) sits under the back region (64..96, y -4..28). The automated audit does not flag it. The Ukrainian title sits below the button and is fine.
- **Concern:** overlap.
- **Repro:** `inputs/lem_b.txt`, the first page.
- **Screenshot:** `playtest-starter-rest/lem_01.png`.

**Minor (predates this change, Ukrainian-specific): the end cards of a Ukrainian book are in English**

- **Screen:** celebrate, after a Ukrainian book.
- **Issue:** a Ukrainian book ends with "The End!", "Biscuit loved it anyway!" and "New sticker! You earned the First Story sticker!" in English. A bilingual child copes, but a Ukrainian-only reader would not.
- **Concern:** comprehension, consistency.
- **Repro:** `inputs/var_c.txt`, the end.
- **Screenshots:** `playtest-starter-rest/varc_wrong.png`, `varb_sheet.png`.

**Nit: Lemonade picture 1 leaves things out**

- **Screen:** read, Lemonade picture 1.
- **Issue:** the text says Pepper sat under the table, with cups and a sign. The picture has Pepper beside the table, with no cups, no sign and no kids.
- **Concern:** comprehension (slight).
- **Repro:** `inputs/lem_b.txt`, step 2.
- **Screenshot:** `playtest-starter-rest/lem_pics_zoom.png`.

**Nit: two different grandmas**

- **Screen:** shelf cover versus the pictures in "Бабусині вареники".
- **Issue:** the cover grandma is gray-haired with no scarf and holds a plate of orange varenyky. In the pictures she wears a red flowered khustka. They are recognizably different people.
- **Concern:** consistency.
- **Repro:** `inputs/var_a.txt`, the cover and steps 5 and 15.
- **Screenshot:** `playtest-starter-rest/var_sheet.png`.

**Nit (predates this change): no bookmark**

- **Screen:** read, after leaving mid-book.
- **Issue:** leaving a 16-turn book from page 4 and opening it again starts over at page 0.
- **Concern:** recovery, pacing.
- **Repro:** `inputs/var_x.txt`.
- **Screenshot:** none (the result is in the `debug` output: page=0 turns=16).

## Ukrainian-specific notes

- **Setting:** the setting is authentic and warm: a thatched white khata, a sunflower, a wooden fence, a vyshyvanka, a red khustka, cherry varenyky, and a gray dog named Сірко.
- **Text:** the text renders cleanly in the reader's Ukrainian font, including "ʼ" in shelf titles such as "Бублик і мʼяч". The question line ("З чим були вареники?") and the answers are drawn at about 10 logical px, smaller than the story text, but readable.
- **English shell around the book:** the end cards are English (see the findings), and so is the shelf header ("Ukrainian 7 of 40").

## Automated suite

- **Full suite:** `make -C apps/porthole playtest` on `0d14cff` passed 115 of 115 scenarios with UI 0 FAIL and 0 WARN. I read the report in full.
- **New scenario:** `apps/porthole/tests/playtests/d0_uk_book_pictures.txt` reads the Ukrainian picture book end to end. It checks the five picture positions and going back across a picture, runs `ui-check` on the question, and answers wrong once. It passes with 28 checks and 0 FAIL / 0 WARN. Picture handling on the English shelf was already covered by `05_read`.

## Iteration history

This was one pass with no game changes. HEAD moved from `2063a28` to `0d14cff` mid-session, and the replay was pixel-identical. I made no fixes.

## Judgment

**Ready**, with the Minor items above for the owner. The two picture-content issues in Lemonade are candidates for a quick redraw: Pepper's two looks, and the bike rider who looks like Marta. The tap on the dog going back is worth a small reader change. Nothing blocks a child from reading either book to the end, and the pictures were a welcome break, especially in the Ukrainian book.

## Suggested brief improvements

- **Age:** give a 6-year-old profile (`profile NAME 6` and adopt), so the shelf serves the level a 6-year-old actually gets. With an age-8 profile, level-4 Lemonade text was judged at the wrong level.
- **Probe:** ask the playtester to tap on the subject of a picture, as children poke dogs.
