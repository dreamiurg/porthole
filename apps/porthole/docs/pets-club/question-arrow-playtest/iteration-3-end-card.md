# Iteration 3: run-on arrow taps after The End (cover picker)

Independent emulator roleplay, not a real-child or physical-device test.

## Setup

- Persona: "Tess" (invented), 6. Reads simple English slowly, taps fast and repeatedly on one spot (the reader's
  forward arrow, bottom right) to get through a book, fingers a few px off.
- Brief (coordinator, verbatim in substance): after the last page of a book, taps on the forward arrow's spot that
  keep coming (each within 2 s of the previous one there) must never press "Read again" on the cover picker after
  The End card; a tap there after a 2 s pause must work normally; the question page already swallows run-on taps.
  Check: (1) fast tapping never reopens the book, (2) after a short pause Read again works on the first tap,
  (3) the kid is never stuck or confused, (4) answering by tapping still works, (5) no other reader regression.
- Build: headless `build/host/snap` on the working tree over `e234a84` (dirty: `games/pets-club/game.cpp`, `game.h`,
  `AGENTS.md`). Started on binary sha256 `fddf5dbd99960d97`; `make playtest` rebuilt it to `05f21fa8cbf321c8`
  and every probe below was rerun on that binary with the same results.
- Source: not read. Only the visible screens, `ui`/`screen`/`debug` output and the coordinator's brief were used.

## Paths played

1. Normal entry: home > book button > Library > English shelf > "The Big Splash" > Read to me! Then 70 arrow-spot
   taps at 250-600 ms, x 110-131, y 118-137 (script `i3_shelf_read_mash_end.txt`, sheet
   `12_i3_shelf_read_mash_to_question.png`). Pages turn once the arrow lights; the question swallows the run.
2. Same book: a plausible wrong answer ("Just the duck"), then 60 more arrow-spot taps at 250-500 ms through
   The End, the "New sticker!" card and the picker (`13_i3_answer_end_picker_mash.png`, `14_i3_wrong_end_sticker_picker.png`).
3. `dbg ask uk17`, `en8`, `en54`: 5 run-on taps on the question, a tap on the top answer, 25 arrow-spot taps at
   250-900 ms, then the back button (`i3_uk17_question_end.txt`, `16_i3_uk17_answer_and_pickers.png`).
4. Probes from the picker after the run (gap = time since the last arrow-spot tap):
   gaps 700/1000/1500/1800/1900 ms swallowed; 1950/2050/2100/2500 ms open the book (`i3_gap_1900ms.txt`,
   `i3_gap_1950ms.txt`); a tap every 1.2 s, 12 taps (`i3_picker_tap_every_1200ms.txt`); a tap on the middle of
   Read again during the run (`i3_center_tap_in_run.txt`); next-book arrow then a quick Read to me! on its right
   edge (`i3_next_book_then_quick_read.txt`); press-and-hold frames (`15_i3_picker_no_press_state_and_next_book.png`).

## Results

| Check | Result | Evidence |
| --- | --- | --- |
| 1. Run-on taps never reopen the book | Pass | 58 + 3x20 run-on taps on the picker, screen stays `books` |
| 2. After a pause, first tap opens | Pass | gap >= ~1.95 s opens on the first tap; 1.9 s does not |
| 3. Never stuck or confused | Pass with a Minor | see finding 1; back button and middle of the button always work |
| 4. Answering by tap | Pass | wrong answer shows red/green and "It was: Chip and Dad"; uk17/en8/en54 answers work |
| 5. No reader regression | Pass | page turns, pictures, question, End, sticker card, back to Library all as before |

Tess's experience: she taps through pages, reaches the question, and her taps stop doing anything until she reads it
and taps an answer (she does, after a few useless taps; the three big blue answers are the only thing on the page).
After The End and the sticker card she lands on the shelf and keeps tapping the same spot for a while with no
effect, which is harmless; she would then either look at the shelf, tap the big green button's middle, or wait and tap
again. Where she would stop: at the picker, satisfied with the sticker, unless she wants the next book.

## Findings

**Minor: a kid who keeps re-tapping "Read again" at its right edge is never let in.**
- Screen: `books` (cover picker after The End).
- Issue: each tap on the arrow's spot within 2 s restarts the 2 s window, so a kid who taps there about once a
  second because "it didn't work" is swallowed indefinitely (12 taps over 14 s, none opened). There is no pressed
  state on the button for a swallowed tap (nor for a working one), so nothing tells her to pause.
- Concern: recovery / feedback.
- Repro: `i3_picker_tap_every_1200ms.txt` (prefix = path 2, then `tap 118-120 128-131` every 1200 ms).
- Screenshot: `15_i3_picker_no_press_state_and_next_book.png` (top: mid-press on a swallowed and on a working tap,
  identical).
- Impact: low. The right edge is only ~15 px of an 88 px button; a kid aiming at "Read again" aims at its words, which
  always work (`i3_center_tap_in_run.txt`), and most kids pause within a few taps. Suggestion for the owner if wanted:
  bound the guard (for example only while the run started in the reader, or at most N s after the picker appears)
  rather than letting picker taps extend it.

**Nit: a new book's "Read to me!" right edge is swallowed right after browsing.**
- Screen: `books`.
- Issue: during the run, tapping the next-book arrow and then within ~1.5 s the right edge of the new book's
  "Read to me!" does nothing (works after a pause).
- Concern: consistency.
- Repro: `i3_next_book_then_quick_read.txt`.
- Screenshot: `15_i3_picker_no_press_state_and_next_book.png` (bottom).
- Impact: a deliberate choice of a different book is briefly ignored at one edge; the middle works. Acceptable.

Observation (out of scope): fast tapping skips past "The End! It was: ..." and the sticker card in under a second
each, so Tess never reads the reveal. Unchanged from before; not this change.

## Automated

- `make playtest`: 120 of 120 scenarios pass, 0 UI FAIL / 0 WARN (includes the implementer's `d3_end_card_arrow`).
- Added `tests/playtests/d4_end_card_center.txt`: during the run-on, a tap on the middle of Read again still opens
  the book (passes).

## Verdict

Pass. No Blocker or Major. The Minor and the Nit are left to the owner's judgment with the impact stated above.
