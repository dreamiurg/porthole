# Book pictures, held-back set: kid playtest

Emulator roleplay by an independent `playtester` agent on 2026-12-09. This was not a study with real children and did not run on a physical board.

## Build and setup

- Branch `claude/project-thread-rt7mht`, commit `743ff11` ("feat(porthole): pictures in six more Pets Club books").
- Binary: `apps/porthole/build/host/snap`, sha256 `f3db05106b4cf9932ea7a025e53f79daed47f11be06c718d7a8641a838ec877f`. `make snap` reported it up to date at `743ff11`, and `make playtest` used the same binary.
- Runs used the headless `snap --script`. Each run starts from `newgame <Kid> Biscuit`, a fresh profile aged 8 with a pup. There were no other fixtures.
- I used `debug` only to confirm the book title, page and picture index after each step. I did not read the game source or the picture metadata.

## Personas and brief

These personas are invented.

- **Mila, 7:** reads English well, taps quickly and sometimes double-taps.
- **Taras, 6:** a beginning reader of Ukrainian who looks at pictures more than words.

The coordinator's brief, in substance:

> Play "The Thunder Storm" (English shelf, pictures after text pages 1, 3, 5) as Mila and "Де шапка?" (Ukrainian shelf, pictures after pages 2, 4, 6, 9, 11) as Taras. Find each book from the Pets Club room via the library, the shelf, and the right arrow; pages turn from the arrow row near y 130 after a short wait.
>
> Questions:
> - Does each picture match what was just read? (In Де шапка? the boy is bare-headed wherever his hat is still missing; Parker is under the bed, not in it.)
> - Does any picture confuse, scare or give away the end question's answer?
> - Do the characters look consistent?
> - Is anything stuck?
> - Was it fun?
>
> Known issues not to re-report:
> - A double tap on the last page answers the question.
> - A tap on the dog in a picture turns the page.
> - A re-read page waits again.
> - The shelf jumps back to book 1.
> - Two-line titles sit under the back button.

The brief included no answers or picture contents. It was adequate. One suggested improvement is at the end.

## Inputs

The scripts are in `playtest-held-back/inputs/`, in the raw sim grammar. Each `tap` is an 80 ms press.

- **Finding the books:**
  - Open books with `tap 92 129`.
  - Pick the shelf: `tap 80 57` for English, `tap 80 100` for Ukrainian.
  - Step with the right arrow, `tap 134 60`: 10 times to reach Thunder Storm (English 11 of 70) and 7 times for Де шапка? (Ukrainian 8 of 40).
  - Open the book with `tap 80 132`.
- **Reading:** forward is `tap 121 128` and back is `tap 39 128`.
  - Mila spends about 3.5 s on each text page.
  - Taras spends 4 to 5 s on each text page and 2 s or more on each picture.

| Script | What it does |
| --- | --- |
| `thunder1.txt` | Mila reads straight through. She keeps tapping the arrow spot on the question page. |
| `thunder2.txt` | An early tap at 1 s. Picture taps at 300 and 900 ms. Back across a picture. Double taps (80 ms apart) on a text page and on a picture. |
| `thunder3.txt` | Leaves the book with the back button on picture 3, reopens it, reads to the end and answers correctly. |
| `thunder5.txt` | `skip 1200` (20 min) on a picture page, then `reboot` while on picture 3. |
| `shapka1.txt` | Taras reads straight through. |
| `shapka2.txt` | Taps on the picture, offset arrow taps (128,138 / 112,122 / 140,128), a 900 ms hold, an offset back tap (44,134), a drag off the arrow, and a swipe. |
| `shapka3.txt` | Taps on text areas and margins, to learn where a tap turns the page. |
| `shapka4.txt` | Reads to the question, gives a plausible wrong answer ("У шафі"), and goes back to the shelf. |

## First play: The Thunder Storm (Mila)

Sheets: `thunder_sheet_1.png`, `thunder_sheet_2.png`. Zoom on the pictures: `thunder_pics_zoom.png`.

**Page 1 and picture 1.** Page 1: "One summer night, a storm rolled over the farm. Thunder banged and rumbled. Rain hammered on the window."

- Picture 1 shows a red house at night, with slanting rain, a lightning bolt and warm yellow windows.
- It matches the page exactly. It is stormy but cosy rather than scary, because the lit windows say people are safe inside.
- Mila: "That's the storm!"

**Pages 2 and 3, then picture 2.** Page 2: Parker "jumped under the bed. He was shaking from his nose to his tail". Page 3: Lena "was under her blanket, holding her teddy very tight."

- Picture 2 shows Lena in bed hugging a teddy, and Parker's face low under the bed.
- The hiding places are right. Parker is clearly *under* the bed frame, not in the bed.
- However, the floor under the bed is the same blue as the blanket, with lighter ripple strokes (`thunder_pic2_native.png`). At native size it looks like water, and Parker's head looks as if it is poking out of a pool, eyes shut and calm.
- Mila: "Why is Parker in the water? Is the house flooding?" She only worked it out from the words.
- Parker is meant to be shaking with fear, but his face looks content.

**Pages 4 and 5, then picture 3.** Page 4: Nora turns on a lamp, sits on the floor and hums. Page 5: "Parker crept out and rested his head on her leg. Lena peeked out and crawled into her lap."

- Picture 3 shows Nora in green pyjamas by a lamp with a yellow puppy at her knee. It is warm and nice.
- **Lena is missing.** The page just said Lena crawled into Nora's lap, and the next page says "all three of them".
- Mila notices: "Where's Lena?"

**The question.** "Why did Nora hum a song?" The options are "To calm them down", "She likes loud songs" and "To wake them up".

- No picture gives the answer away. Picture 3 shows a calm scene, but no picture shows Nora singing or explains why she hums.
- On the straight run, Mila carried on tapping where the forward arrow had been, at (121,128), about 3.5 s after the question appeared. That tap answered "To wake them up" (wrong), and the game showed "It was: To calm them down" (`thunder_question_arrow_spot.png`).
- `ui` shows why: on this page the third answer's hit region is `26 114 108 22`, which covers the arrow's spot. This was a single tap after a long pause, not a double tap. It is probably the same root cause as the known double-tap issue (see Minor 4).
- On the deliberate run (`thunder3.txt`) she picked "To calm them down". The game showed green, then "The End! Biscuit loved that story! +8 stars" and the First Story sticker (`thunder_leave_answer.png`).

**Character consistency.**

- Parker is golden-yellow in pictures 2 and 3, and Lena (black hair) and Nora (brown ponytail) are easy to tell apart.
- The shelf cover dog is darker orange-brown with dark ears, so it reads as a slightly different dog. This is a nit, and the cover is not new.

**Mila's verdict:** fun and quick, about 1.5 minutes for six pages. She would read it to the end without prompting. Picture 1 was the favourite.

## First play: Де шапка? (Taras)

Sheets: `shapka_sheet_1.png`, `shapka_sheet_2.png`, `shapka_sheet_3.png`. Zoom on the pictures: `shapka_pics_zoom.png`, which also shows the cover.

| After page | Text just read | Picture | Hat? | Match |
| --- | --- | --- | --- | --- |
| 2 | Остап шукає свою шапку. | The boy with both hands on his bare head, mouth open. | Bare | Yes. Clear "where's my hat?!" |
| 4 | Шапки немає в шафі. | The boy from behind, looking into an open wardrobe of coats. | Bare | Yes |
| 6 | Пушинка спить у шапці! | The boy alone, eyes down, hand to his mouth. No cat, no hat. | Bare | Partial (see Minor 2) |
| 9 | Він бере татову шапку. | The boy in a big brown dad's ushanka, eyes wide. | Dad's hat | Yes |
| 11 | А Пушинка спить далі. (After page 10: "аж до носа!") | The ushanka over his eyes, a big grin. | Dad's hat | Matches page 10. The cat on page 11 is not shown. |

- **The bare-head rule holds.** The boy is bare-headed in every picture before he borrows dad's hat. Dad's hat is a brown ushanka and his own hat on the cover is a red knit hat, so the late pictures cannot be misread as "he found his hat". Good.
- **The answer stays hidden.** No picture shows the cat or the basket, so the pictures do not give away "У кошику Пушинки".
- **The cost is that Pushinka never appears in the book.** The punchline "Пушинка спить у шапці!" is followed by a picture of the boy looking down with a hand at his mouth. There is also a gray-purple smudge on his right cheek (`shapka_pic6_face.png`, `shapka_pic6_native.png`).
- Taras reads that picture as "he's sad, he's crying", which is the opposite of the next page, "Остап тихо сміється". He asks "where's the kitty?" and gets no answer from any picture.
- **Picture 4 can lead to the wrong answer.** For a picture-led child, the wardrobe picture is the most memorable hat-related place. Taras picked "У шафі", which was a plausible wrong guess (`shapka_wrong_answer.png`). The wrong button turned red and the right one green, with "The End! Biscuit loved it anyway!" It was gentle, and nothing was lost.
- **Consistency inside the book is good.** The boy has the same brown hair and green parka throughout, and the parka shading differs slightly in picture 11. The cover child looks like a different boy (darker skin, red hat, teal patchwork coat). That is a nit, and the cover is not new.
- **Taras's verdict:**
  - The pictures arrive every one or two short pages, so he never waits long for the next one, and he liked the big furry hat.
  - Pages 7 and 8 come between pictures 6 and 9 and are short, so there is no boredom wall.
  - He would finish the book.
  - He would be a little let down that the cat never appears, and he cannot read the question alone. A grown-up or the "Read to me!" voice would carry that.

## Supplementary QA (deliberate mistakes)

| Probe | Result |
| --- | --- |
| Forward tap 1 s into a 3.3 s text page (Mila) | Ignored. The gray arrow shows "not yet". No skip. |
| Forward tap 300 ms after a picture appears | Ignored. A tap at 900 ms turns. |
| Double tap (80 ms) on a text page before a picture | It lands on the picture. The second tap does not skip the picture. |
| Double tap on a picture | Goes to the next text page only, with no overshoot. |
| Back across a picture | Text, then picture, then text, in order. The picture shows again. |
| Offset forward taps (128,138), (112,122), (140,128) | All turn the page, which is forgiving. |
| A 900 ms hold on the forward arrow | Turns once. |
| Drag off the forward arrow before release | Cancelled. No turn. |
| Swipe left across the page | Nothing. There is no swipe page-turn. Taras might expect one, but the arrows are visible. |
| Tap on the picture's centre or the boy's face | Turns the page. This is the known "tap on a picture" issue and is not re-reported. A tap on the left half of the page goes back. |
| Back button on picture 3, then reopen | Returns to the shelf on the same book. Reopening starts again from page 1. This is pre-existing behaviour, not picture-specific. |
| `skip 1200` on a picture page | Still on the same picture, which renders correctly. Nothing is stale. |
| `reboot` on picture 3 | The profile picker shows normally. |
| Question page, a single tap at the old arrow spot (English) | Answers the third option (Minor 4). On the Ukrainian question the third button ends above y 128, so the same tap does nothing. |

**Gesture and interruption matrix: tested**

- Tap, early tap, double tap, offset tap, hold, drag-off, swipe and picture tap.
- Back across a picture.
- Leave and reopen (ordinary).
- A long idle (`skip`).
- A process restart (`reboot`).

**Gaps (not tested)**

- Carrying a touch held across the book-open transition.
- Low battery or sleep in the middle of a picture.
- "Read to me!" (voice) mode.
- The other four books in this commit.

## Findings

No Blocker or Major.

**Minor 1**

- **Screen:** read, The Thunder Storm, picture 2.
- **Issue:** The floor under the bed is blanket-blue with ripple strokes, so Parker looks like he is in water. His calm, closed-eye face contradicts "shaking from his nose to his tail".
- **Concern:** comprehension.
- **Repro:** `inputs/thunder1.txt`, the frame after the second text page (`ts_p05`).
- **Screenshot:** `apps/porthole/docs/book-pictures/playtest-held-back/thunder_pic2_native.png`, `thunder_pics_zoom.png` (middle).

**Minor 2**

- **Screen:** read, Де шапка?, picture 6, after "Пушинка спить у шапці!".
- **Issue:** The book's punchline gets a picture of the boy alone, looking down with a hand at his mouth and a gray-purple smudge on his cheek. It reads as sad or crying, which is the opposite of the next page's "тихо сміється".
- **More:** Pushinka never appears in any picture, so a picture-led reader gets no visual payoff. Withholding the basket protects the question. A picture of the boy clearly giggling, or of the cat with the hat cropped out, would fix the mood without giving away the answer.
- **Concern:** comprehension / boredom.
- **Repro:** `inputs/shapka1.txt`, frame `uk_p09`.
- **Screenshot:** `apps/porthole/docs/book-pictures/playtest-held-back/shapka_pic6_native.png`, `shapka_pic6_face.png`.

**Minor 3**

- **Screen:** read, The Thunder Storm, picture 3.
- **Issue:** Lena is missing, although the page just read says she crawled into Nora's lap and the next page says "all three".
- **Concern:** comprehension.
- **Repro:** `inputs/thunder1.txt`, frame `ts_p08`.
- **Screenshot:** `apps/porthole/docs/book-pictures/playtest-held-back/thunder_pics_zoom.png` (right).

**Minor 4** (likely the same root cause as the known double-tap issue; listed so its fix covers this case)

- **Screen:** read, The Thunder Storm, question page.
- **Issue:** With two-line English answers, the third answer's hit region (`26 114 108 22`) covers the forward arrow's spot. A child who keeps tapping "next" answers "To wake them up" with a single tap, even several seconds after the question appears.
- **Concern:** recovery / meaningful choice.
- **Repro:** `inputs/thunder1.txt`, the last two taps (`ts_p11` and `ts_p12`).
- **Screenshot:** `apps/porthole/docs/book-pictures/playtest-held-back/thunder_question_arrow_spot.png`.

**Nit 1**

- **Screen:** books shelf covers.
- **Issue:** The cover characters differ from the new interior pictures. Thunder Storm's cover dog is orange-brown with dark ears, not the pale-gold pup. Де шапка?'s cover child has a different skin tone and coat.
- **Concern:** consistency.
- **Screenshot:** `thunder_leave_answer.png` (2nd frame), `shapka_pics_zoom.png` (bottom right).

**Nit 2**

- **Screen:** read, Де шапка?, pictures 6 and 9.
- **Issue:** Gray and purple fringe pixels sit around the hair outlines, which look like scaling or palette artifacts.
- **Concern:** consistency.
- **Screenshot:** `shapka_pic6_face.png`.

**Out of scope, noted only:** the end-of-book cards in a Ukrainian book are in English ("The End!", "Biscuit loved it anyway!", "New sticker!"), which a beginning Ukrainian reader cannot read (`shapka_wrong_answer.png`). This is pre-existing and not caused by the pictures.

## Qualitative assessment

- **Goal and actions:** Both personas know what to do. They turn pages with the arrows, and the progress row marks picture pages with little picture squares. Pictures appear at once and clearly change the page.
- **Do pictures help:**
  - Yes, mostly. Thunder picture 1 and Shapka pictures 2, 4 and 9 confirm the words a child just worked through, and for Taras the pictures carry the story.
  - Thunder pictures 2 and 3 and Shapka picture 6 work against the text (Minors 1 to 3).
  - The questions are not given away by any picture.
- **Repetition, waits and stopping point:**
  - Mila's six pages take about 1.5 minutes, the gates (3.3 s) suit a fluent reader, and she stops naturally at "The End".
  - Taras's 11 tiny pages with 5 pictures keep moving. The 1 s gate never felt like a wait to him.
  - Neither would quit mid-book. Taras's mild let-down is the missing cat.
- **Recovery:**
  - Wrong answers are gentle and show the right one, and nothing is lost.
  - Double taps and offset taps never skipped a picture or got stuck.
  - Leaving mid-book restarts the book, which is a small annoyance for Mila and pre-existing.
  - Minor 4 can make Mila answer by accident.
- **Stuck:** Nothing got stuck. There were no frozen or half-drawn frames after a wait, a skip or a reboot.
- **Scary:** Nothing. The storm is cosy, and Minor 1's "flood" reading is the closest to a worry.

## Automated suite

`make -C apps/porthole playtest` at `743ff11` passed all 117 of 117 scenarios, with 0 UI FAIL and 0 UI WARN. That includes `d0_uk_book_pictures` (28 checks) and `d1_en_book_pictures` (20 checks). I read the report (`apps/porthole/build/playtest/report.md`) in full.

## Suggested brief improvement

Name the end-of-book question's answer layout as a probe ("keep tapping where the arrow was after the last page"). The single-tap variant of the known issue only surfaced by accident.

## Verdict

Ready, with Minor art fixes recommended: Minors 1 to 3 are art changes and Minor 4 is likely covered by the known fix. Nothing blocks a child from understanding or enjoying either book. If pictures 2 or 3 of Thunder Storm or picture 6 of Де шапка? are redrawn, replay those pages. This is emulator roleplay only: no real child and no physical board.

## Resolutions

- Minors 1 to 3 (The Thunder Storm pictures 2 and 3, Де шапка? picture 6) and Nit 2 are art polish: none contradicts the
  text's facts or gives an answer away. They join the redraw list for a later picture pass.
- Minor 4 and the Ukrainian end cards are the reader's own issues, already being fixed outside this change.
- Nit 1 (covers) joins the cover follow-up.
