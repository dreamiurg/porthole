# Pets Club: end-of-book question vs. the forward arrow, and the waiting-arrow nod (playtest)

Independent black-box emulator playtest. This is roleplay in the headless sim, not a real-child study and not a test on a physical board.

## Build

- `git rev-parse HEAD` = `6805357f0027383f1ebcba1a58296fb3437bc572` plus uncommitted changes (`games/pets-club/game.cpp`, `game.h`, `ukrainian.cpp`, `AGENTS.md`, `host/test_pet.cpp`, new `tests/playtests/d2_question_arrow.txt`).
- `build/host/snap` sha256 prefix `492f86214417cfd8`, run with `--fresh --script`.
- I did not read the game source.

## Persona and brief

Persona (invented): "Tess", 7, reads simple English, impatient. While reading she taps the forward arrow (bottom right of a book page, about x 118-124, y 124-132) several times quickly, sometimes 1-2 s apart. Her fingers land within about 6 px of where she aims, and she sometimes double taps.

Coordinator brief, summarised: judge the narrower answer column (x about 26-108) on the end-of-book question. Check that it reads well, that nothing is cut by the round edge, whether the off-centre column looks odd, and that Tess can still answer on purpose. For the wide-answer books, the first tap on the arrow's spot is ignored once. Check the grey "waiting" arrow's nod after a forward tap or a picture tap, and look for anything that got worse.

The brief allowed two fixtures: `dbg ask en|uk N` to open a book on its question, and `dbg readlevel`. I did not use `readlevel`.

## What I played

1. **Normal read from the shelf, no fixture** (`question-arrow-playtest/read_rush.txt`). I went home, tapped the book button, then English, then the cover ("The Big Splash"), then "Read to me!". I tapped the arrow spot 30 times with seeded ±6 px jitter, waiting 0.4-2 s between taps and double-tapping about a quarter of the time. The question appeared after tap 9. The next 21 taps on the arrow spot answered nothing. Evidence: `01_shelf_read_arrow_mash.png`.
2. **Answering on purpose, no fixture** (`answer_wrong.txt`). I tapped the right edge of the top button (104,70) and got a wrong answer. The buttons turned red/green, then "The End! It was: Chip and Dad", then the sticker, then back to the shelf. Recovery was gentle. Evidence: `02_question_narrow_big_splash.png`, `03_wrong_then_end.png`.
3. **Questions by fixture**: en64, en8, en12, en16, en54, en74, en78, uk0, uk17, uk30 (`04_questions_en_uk.png`). I also scanned en0-78 and uk0-39 with `ui` to see which books keep the wide buttons.
4. **Wide books** en54, uk17 and en64 (`wide_en54.txt`). I tapped the arrow spot once, then again. Then I tapped a wide button on purpose, away from the arrow spot (`wide_intentional.txt`). Evidence: `05_wide_books_arrow_taps.png`, `06_wide_intentional_tap.png`.
5. **The nod**:
   - On a grey text page, about 0.7 s after it opened, I tapped the arrow and sampled frames every 33 ms (`nod_frames.txt`, `nod_zoom.png`).
   - I tapped at the arrow spot, at offsets around it, at the lower middle of the page and at the top-left text.
   - I tapped the picture on a picture page (`07_picture_tap_hearts.png`).
6. **Back** from the question page: the orange back button returns to the shelf.
7. **`make playtest`**: 118 of 118 scenarios pass, with 0 UI FAIL and 0 WARN. `d2_question_arrow` passes with 6 checks. I read the full report at `build/playtest/report.md`.

## Gesture matrix

| Case | Result |
| --- | --- |
| Arrow-spot taps on a narrow question, ±6 px, singles and doubles | Never answer (21/21) |
| Answer button tapped on purpose, near its right edge (104,70) | Answers |
| Wide book (en54, uk17): arrow spot, 1st tap | Ignored, nothing visible happens |
| Wide book (en54, uk17): arrow spot, 2nd tap (1.2 s later) | Answers the bottom option blind (wrong in both books) |
| Wide book en64: arrow spot | Never answers (buttons end at y 117, above the arrow spot) |
| Wide book: deliberate tap on a button away from the arrow spot | Answers on the first tap |
| Grey page: tap at the arrow spot, ±6 px, lower middle (80,100) | Nods |
| Grey page: tap on the top-left text (40,60) | No nod |
| Grey page: tap within about 450 ms of the page opening | Ignored, no nod (the shell's FreshGate, which predates this change) |
| Picture tap | Hearts fly to the dog, and the orange arrow nods the same way |
| Back from the question | Returns to the shelf |
| Not tested (gaps) | Wide books reached through the shelf; leave/resume mid-question; process restart; long press on answers; drag off an answer |

## Qualitative assessment

- **Goal and actions.** Tess can recognise the question page: the forward arrow disappears and three big blue buttons hold the answers. Her arrow-mashing simply stops working, and that is what makes her look up and read the question. The answer is chosen on purpose, which is the point of the change. After she answers, the colours and "It was: ..." show what happened.
- **Choices and pictures.** The question is a real comprehension check, and the pictures earlier in the book help. The wrong-answer path is gentle: the right answer is shown and the sticker still comes.
- **Friction and where Tess would stop.** Tess's arrow mashing on a question now produces nothing at all: no nod and no hint. She would stall for a second or two, then read. That is acceptable, but a nod on the empty arrow spot, or a small wiggle of the buttons, would tell her "answer up here". Her natural stopping point is the sticker after the book; she would then go back to the dog. Pacing on the reading pages is unchanged: the grey wait was about 1-2 s per text page.
- **Recovery.** A wrong answer costs nothing, and back is always there. On the wide books, the second blind tap still answers wrong (see M1).

The off-centre column: the question is centred and the buttons sit about 13 px left, with empty ruled paper on the right. To a 7-year-old the page looks like a notebook with buttons on it, not broken. An adult notices the imbalance. Nit.

On the nod: it is clearly visible in motion. The 5x9 px arrow jumps 6 px (about 2 mm) right, four times in about 0.8 s (`nod_zoom.png`). It confirms that the tap landed, so it does not read as "broken". It reads more as "this way, this way" than as "not yet". The same forward nudge happens on the orange arrow after a picture tap, where it means "go on". Only the grey colour says "wait". Tess would likely tap again during the nod, which only starts another nod; that is harmless.

## Findings

No Blocker.

**M1 (Minor, borderline Major for the affected books). Wide-answer books still answer blind on Tess's second arrow tap.**
- Screen: `read`, question page of en54 ("The Lion's Thorn") and uk17 ("Робот для квітки").
- Concern: recovery / meaningful choice.
- Detail: the one-tap ignore is shorter than Tess's mashing. On the shelf read she sent 21 taps after the question appeared. Here the 2nd tap picks the bottom answer ("The emperor said no" / "Відмовилася від ярмарку"), and both are wrong. The consequence is gentle (the right answer is shown), but on these two books the change's goal is not met.
- Repro: `question-arrow-playtest/wide_en54.txt` (fixture `dbg ask en54`), taps at (121,128) and then (119,126).
- Screenshot: `question-arrow-playtest/05_wide_books_arrow_taps.png`.
- Suggestion for the owner: shorten those answers so they fit the narrow column, or keep ignoring arrow-spot taps until the finger has been off the spot for about 1 s, or until a tap lands elsewhere.

**m2 (Minor, brief/doc accuracy). The list of wide books does not match the build.**
- Concern: consistency.
- Detail: the build keeps wide buttons on en54, en64 and uk17. en74 and en78 have narrow buttons (both open "The Big Splash"). en64's wide buttons end at y 117, above the arrow spot, so they are safe anyway.
- Evidence: `question-arrow-playtest/04_questions_en_uk.png`; scan of `dbg ask en0..78 / uk0..39` with `ui`.
- Ask: check the numbering in `games/pets-club/AGENTS.md` and in the dispatch brief.

**m3 (Minor). The nod is the same motion for "not yet" and for "go on".**
- Screen: `read`.
- Concern: feedback / comprehension.
- Detail: the grey arrow's rightward nudge is identical to the orange arrow's nudge after a picture tap. A sideways shake, or a smaller "bump back", would read more like "not yet". It is noticeable and does not look broken.
- Repro: `question-arrow-playtest/nod_frames.txt`.
- Screenshot: `question-arrow-playtest/nod_zoom.png`, `07_picture_tap_hearts.png`.

**Nit 1. The off-centre column leaves the right third of the question page empty.**
- Screenshot: `question-arrow-playtest/02_question_narrow_big_splash.png`.

**Nit 2. Two-line answers fill the narrow button almost edge to edge.**
- Detail: for example, "Shared with" in en12 has about 1 px of side padding, and its two lines nearly touch. It is legible.
- Screenshot: `question-arrow-playtest/08_en12_two_line_answers.png`.

**Nit 3. uk30's bottom button shadow touches the rim.**
- Detail: the bottom-left corner of the shadow, near (26,139), touches the round edge. The button itself is inside, and the audit passes.
- Screenshot: `question-arrow-playtest/09_uk30_bottom_corner.png`.

**Nothing got worse** in what I played: the reading pages, the picture hearts, the back button, the end card and the sticker flow all behave as before.

## Verdict

**Pass, with M1 noted.** The narrow layout does what it should for most books, as checked here: arrow mashing never answered on the shelf read or on the narrow-layout books tried. The buttons are legible, inside the circle and comfortable to tap (83x22 px, above the 24x22 floor). The nod is visible and harmless. M1 leaves two books (en54, uk17) where a mashing kid still answers blind on the second tap. The coordinator should either fix it (shorter answers would let these books use the narrow column too) or accept it explicitly. Neither this report nor the build is final until that happens.

## Iteration 2

**Build:** HEAD `6805357f` plus uncommitted changes. Rebuilt `build/host/snap`, sha256 prefix `3aa1706aea49ed42`.

**Owner's changes:**
- M1: on a wide-answer book, taps on the arrow spot are ignored while they run on, each within about 1 s of the last. A tap there after a pause of 1 s or more answers.
- m2: the `dbg ask` fixture now opens en74 ("Heidi") and en78 ("Sand Fairy"). The wide books are en54, en74, en78 and uk17.
- m3 is kept by design. The nits are accepted.

### What I replayed

1. **en54, en74, en78 and uk17, opened with the `dbg ask` fixture.** On each I made 12 run-on taps on the arrow spot, ±6 px, 0.37-0.87 s apart. After a 1.5 s pause I made one more tap, at the arrow spot in one run and on a chosen button in another.
   - All 48 run-on taps were ignored.
   - The paused arrow-spot tap answered the bottom option on en54 and uk17. On en74 and en78 it did nothing, because their bottom buttons end at y 128.
   - The deliberate taps on the middle buttons answered at once on all four books.
   - Evidence: `question-arrow-playtest/10_i2_wide_runon_then_pause.png`.
2. **"The Lion's Thorn" (en54) through the shelf, no fixture.** I went to the library, then English, tapped the right arrow 59 times to reach "English 60 of 70", then "Read to me!", then the arrow spot. The script is `i2_shelf_lions_thorn.txt`; changing its tap gaps gives the fast run.
   - **Fast run, taps 0.37-0.87 s apart:** the question appeared at tap 47, and the next 44 taps never answered.
   - **Slow run, taps 1.0-2.0 s apart:** Tess's own brief says "sometimes 1-2 s apart".
     - The question appeared at tap 25.
     - Tap 26 came 1.06 s after the question appeared and was ignored.
     - Tap 27 came 1.7 s later and blind-answered "The emperor said no", which is wrong.
     - Tess kept tapping. The end card and the sticker took taps, and a tap on the cover's "Read again" button restarted the book. On the second pass she blind-answered the same way.
     - Evidence: `question-arrow-playtest/11_i2_shelf_lions_thorn_slow_taps.png`.
3. **Narrow book "The Big Splash" through the shelf, replaying `read_rush.txt`.** The result is the same as in iteration 1: the question appeared after tap 9, and the next 21 arrow-spot taps never answered.
4. **Iteration 1 nod and layout findings:** I did not recheck them in iteration 2, because the owner's changes were not meant to touch them.

### Findings, iteration 2

- **M1: fixed for run-on mashing.** At a 0.4-0.9 s rhythm, no wide book answers blind.
- **M1b (Minor, still open).** With 1-2 s gaps, the rhythm the persona brief names, Tess still blind-answers the bottom option of en54 and uk17 on her second or third tap. Her bottom-right taps cover only en54's and uk17's bottom buttons; en74's and en78's end at y 128, above most of the arrow spot. The consequence is gentle: the right answer is shown, and the sticker still comes. Possible fixes for the owner:
  - Raise the pause to about 2 s. A child who reads the question first takes longer than that.
  - Or count a tap there only once a tap has landed somewhere else.
  - Repro: `question-arrow-playtest/i2_shelf_lions_thorn.txt`. Screenshot: `11_i2_shelf_lions_thorn_slow_taps.png`, frames sw_slow_24 to sw_slow_26.
- **m2: fixed.** en74 and en78 open their own questions, with wide buttons (`10_i2_wide_runon_then_pause.png`).
- **New observation (Minor, existed before this change).** After the end card, a tap on the arrow spot lands on the cover's "Read again" button (x 36-124, y 120-144) and restarts the book. A mashing kid loops straight back into page 1 without choosing to.
  - Repro: the same slow run, frames sw_slow_29 to sw_slow_31.
- **`make playtest`** was not re-run on this build.

### Verdict, iteration 2

**Pass.** Run-on mashing, the case M1 targeted, no longer answers blind on any wide book. A deliberate tap still answers at once, and the narrow book is unchanged. Two items remain for the coordinator to fix or explicitly accept:
- **M1b:** a 1-2 s tapping rhythm still answers blind on en54 and uk17.
- **The "Read again" restart:** existed before this change and is outside its scope.

## Resolutions after iteration 2

- **M1b (taps 1-2 s apart on a wide-answer book):** the run-on window went from 1 s to 2 s (`SPOT_RUN_MS`): an arrow-spot tap within 2 s of the last one there is ignored too, and one after a longer pause answers. `tests/playtests/d2_question_arrow.txt` covers it.
- **m3 (the nod reads "this way" for both a waiting page and a picture):** kept by design; game design asked for the same nod on both.
- **"Read again" under the arrow's spot on the end card:** existing behaviour, not changed here; noted for game design as a follow-up.
- **Nits (off-centre column, tight padding on two-line answers, the shadow corner on uk30):** accepted; every answer box stays inside the circle (`host/test_pet.cpp`).

## Iteration 3: The End card and "Read again"

Follow-up: run-on taps on the arrow's spot (each within 2 s of the last there) now carry through The End card and are
swallowed on the cover picker, whose "Read again" lies under the spot. Report: `question-arrow-playtest/iteration-3-end-card.md`
(persona Tess, 6). Verdict: Pass; fast tapping never reopened the book in over 100 run-on taps, and a 2 s pause or a tap on
the middle of the button opens it. Scenarios `d3_end_card_arrow` and `d4_end_card_center`.

Resolutions: the Minor (a kid re-tapping the button's right edge about once a second keeps extending the wait) is kept as
designed: the rule is that run-on taps there never press "Read again", and the middle of the button always works. The Nit
(a quick tap on the edge of "Read to me!" right after picking another book with the arrow is ignored) is the same rule
and is kept. Fast tapping past the answer's "It was:" line predates this change and is out of scope.
