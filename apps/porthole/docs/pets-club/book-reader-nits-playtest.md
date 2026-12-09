# Pets Club book reader nits: independent black-box playtest

Date: 2026-12-09. This was emulator roleplay by an agent that did not write the change. No real child played, and no physical device was used.

## Persona and brief

- **Persona 1, "Mo"** (invented): a 6-year-old new reader with imprecise fingers. Mo taps quickly, sometimes taps twice, and often taps the middle of the screen or the picture. Mo adopts a fresh pup ("Rex") and reads the first English book, "The Big Splash".
- **Persona 2, "Ava"** (invented): a 7-8-year-old reading a level-6/7 English book. Fixture: `dbg readlevel en7`, run once after the pup ("Pip") is adopted.
- **Brief (from the coordinator):** verify three fixes and look for anything that got worse:
  1. The left half of a book page (x < 80) turns back and the right half turns forward. This applies on text pages, on picture pages, on page 1 (where back does nothing) and in Play > Little reads.
  2. No stray hearts at the bottom left of the question screen.
  3. Two-line titles ("The Brave Little Bark", level 7) sit fully under the back button. Text, marks and answers must still fit.
  4. Also judge whether the split matches what a kid expects, how tapping the centre of a picture feels, and whether any layout got more crowded.
- **Rules:** ordinary `tap`/`down`/`move`/`up`/`wait`/`snap`/`ui` input only. No game source, no `debug` and no rebuild. The only `dbg` used was the persona 2 fixture.

## Build

- `git rev-parse HEAD`: `8ef1fe1cbca25270b6539e706d1158179f28b439`, plus these uncommitted changes:
  ```
  apps/porthole/games/pets-club/game.cpp    | 14 +++++++-------
  apps/porthole/games/pets-club/learn.cpp   |  6 +++---
  apps/porthole/tests/playtests/05_read.txt |  4 ++--
  ```
- sha256 of `build/host/snap`: `b69425eac3ed4cc43d9abf5c461a1aced91924265fa91f327f408a2a0b604aaa`

## What was played

All scripts and PNG frames are in `book-reader-nits-playtest/`.

| Script | What it covers |
| --- | --- |
| `s3_bigsplash_first_page.txt` | Home > book > English shelf. Tapped the cover, then "Read to me!". On page 1, tapped back at x40 and x70. |
| `s4_ukrainian_split.txt` | I opened the Ukrainian shelf by accident; a real kid could do the same. "Кіт Мурко" has a picture page. Tested x80 (forward), x79 on the picture (back), x66 on a text page (back). Frame names describe the intended steps and are off by one: `s4_a` is the shelf. |
| `s5_bigsplash_fast_taps.txt` | Mo's natural pace: taps 600-1000 ms apart, centre-left and centre-right taps on pictures, a tap at x64. |
| `s6_timing.txt` | "The Big Splash" all the way to the question, with relaxed 3-second pauses. Question captured at 300 ms and 1.5 s. |
| `s14_dwell_*ms.txt` | The first tap on page 1 at 600 ms, 1, 1.5 and 2 s after opening the book. |
| `s10_bigsplash_question.txt` | Question frames at 50 ms, 500 ms and 1.5 s. A tap in the middle of the screen, a wrong answer, then "The End!". |
| `s7_level7_shelf.txt` | Ava scrolls the level-7 shelf with the right arrow. |
| `s8_brave_bark.txt` | All of "The Brave Little Bark" (5 text pages and the question), with `ui` dumps. |
| `s9_brave_split.txt` | A quick double-tap forward, back at x78 and x30, back on page 1, a 900 ms long-press, and a right-to-left drag. |
| `s11_play_menu.txt`, `s12_little_reads.txt` | Play > Little reads at level 1 (a one-page passage), its question and its result. |
| `s13_little_reads_l7.txt` | Little reads at level 7: "Staying on the porch", a two-line title over 4 pages. Back at x70, back on page 1, then the question and an answer. |

## Results for the three fixes

1. **Back/forward split: works everywhere I tried.**
   - Back: x30, x40, x64, x66, x70, x75, x78 and x79, on text pages, picture pages and Little reads (`s4_d_x79`, `s4_f_x66_back`, `s9_c_back_x78`, `s13_c_back_x70`).
   - Forward: x80 and up (`s4_c_x80`, `s12_g_fwd_x80`).
   - On page 1, a back tap does nothing and nothing breaks (`s3_p1_backtap`, `s9_e_p1_back_noop`, `s13_d_back_on_first`).
   - A double-tap turns only one page (`s9_a_after_doubletap`). A long-press turns forward.
   - A drag counts as a tap where the finger first lands (judged from the result, not from source). So a right-to-left "swipe to next" happens to turn forward, which is the natural direction (`s9_g_dragRL`).
   - Tapping the centre of a picture now depends on which side of the middle the finger lands. The arrows sit at the left and right edges, so the halves read naturally, and I saw nothing that feels off. A kid who pokes the exact middle of a picture will sometimes go back, but there is always a forward arrow on the right to recover with.
2. **No stray hearts on the question screen.** I checked at 50 ms, 300 ms, 500 ms and 1.5 s after it appears, in both "The Big Splash" and "The Brave Little Bark" (`s10_b/c/d`, `s6_6_q`, `s6_7_q`, `s8_07`). Nothing appears at the bottom left, and nothing is cut by the bezel. The dog's hearts on reading pages stay next to the dog.
3. **Two-line titles fit.** "The Brave Little" / "Bark" sits fully below the back button on every text page and on the question (`s8_01`..`s8_06`, `s8_07`).
   - The `ui` dump shows title lines at y24 and y33, with page text from y48 to about y106. The marks row and the dog stay clear.
   - On the question, the question text is at y46/55 and the answer buttons cover y68-138. The bottom-left corner of the last button is at radius about 79.2 of 80, so it is tight but inside. Nothing is clipped.
   - Little reads "Staying on the porch" has the same two-line layout and fits, with 7 lines of text (`s13_a_p1`).

No regressions found in the touched flows.

## Findings (prioritized)

None are Blocker or Major, and none come from the three fixes.

- **Minor, pre-existing, out of scope (pacing/feedback).**
  - **Screen:** book reader, text pages.
  - **Issue:** right after a text page appears, forward taps are silently ignored for about 1.5-3 s (page 1 of "The Big Splash": still ignored at 2 s, works at 3 s). The only cue is a grey right arrow that turns orange.
  - **Concern:** feedback. Mo's natural fast taps (600-1000 ms apart) lost a page turn several times. On the last page of "The Big Splash", a tap 600 ms after arriving did nothing and Mo was left waiting with no prompt. This looks like a deliberate "read before you turn" gate, and the grey arrow is a reasonable signal, but a 6-year-old will read it as "the book is stuck".
  - **Suggestion:** a tiny wiggle on the grey arrow, or a nudge from the dog, when a tap is rejected.
  - **Repro:** `s5_bigsplash_fast_taps.txt`, `s14_dwell_2000ms.txt`.
  - **Screenshot:** `sheet_fast_taps.png`, `s5_h_q0.png`.
- **Nit, pre-existing.** On the shelf, long titles are cut short with ".." ("The Brave Little B..", "Pickle Learns to S..") instead of wrapping (`s8_00_shelf.png`).
- **Nit, pre-existing.** Little reads passages split pages in the middle of a sentence ("...but Pip" / "would not budge"; `s13_a_p1`, `s13_b_p2`). This is fine for Ava; a weaker reader might lose the thread.

## Verdict

**Pass.** All three fixes behave as described on this build, and I found no new crowding, clipping or input problems. The back/forward split is what a kid would expect: left goes back, right goes forward, the arrows match the halves, and page 1 safely ignores back.

## Iteration 2

Date: 2026-12-09. Emulator roleplay by an independent agent that did not write the change and did not read game source. No real child played, and no physical device was used.

### Build

- `git rev-parse HEAD`: `ba1911d759305471a4461a5573ae4c5a5382e8e0`, clean tree.
- sha256 of `build/host/snap`: `cd72fc332e95711f8041f909e15a7be0b6e740d077c3933a83250486e5d60aad`
- Not rebuilt. Each script ran with `./build/host/snap --fresh --script FILE`. Scripts and PNG frames are in `book-reader-nits-playtest/it2/`.

### Personas and brief

- **"Mila"** (invented), 7: pokes pictures, double-taps a lot and taps the middle of the screen. She adopts a fresh pup ("Bun") and reads "The Big Splash", then "Кіт Мурко" on the Ukrainian shelf.
- **"Remy"** (invented), 6: a slow reader who sounds words out and has imprecise fingers. He waits about 6 s per page and taps a few px off target. Fixture: `dbg readlevel en5`, run once after the pup ("Dot") is adopted. He reads "Where Is Bear?", "The Mitten Mystery" and "The Brave Little Bark".
- **Brief (from the coordinator):** verify five things on the final build.
  1. A double tap on the last page never answers the question. The question ignores taps for about its first 0.6 s, because its bottom answer sits where the forward arrow was. Probe gaps of 80-500 ms, then answer normally.
  2. A tap inside a picture's frame makes a heart and does not turn the page. The arrow row and the left/right sides turn it. Does a kid find how to move on, and does the heart read as a response?
  3. A text page read to its end, left for a picture and then returned to, turns at once.
  4. After finishing a book and its end cards, the shelf stays on that book.
  5. Still true: the left half of a text page turns back and the right half forward; two-line titles sit under the back button; no stray hearts on the question.
- **Rules:** ordinary `tap`/`down`/`move`/`up`/`wait`/`snap`/`ui` input only. No game source, no `debug` and no rebuild. The only `dbg` was the persona 2 fixture.

### What was played

| Script | What it covers |
| --- | --- |
| `m1_enter`, `m2_shelf`, `m3_english` | Home > book button > English shelf. Mila taps the cover in the middle, which opens the book straight away. |
| `m4_mila_read` | Page 1, then the first picture. Mila pokes the middle of the picture, then double-taps it. |
| `m5_heart_path` | Frames 50-900 ms after taps inside the picture near its bottom-right and bottom-left corners. |
| `m11_tapmap_example_125_105` (+ `sheet_picture_tapmap.png`) | A 13-point tap map of a picture page: the arrow row, the sides, the frame's edges, the dog and the dots. |
| `m6_to_end` | "The Big Splash" read to its question using the right arrow. |
| `m7_dbl_{80..650}`, `m12_gate_downup_gap{400,450}` | Double taps at (100,120) on the last text page, with gaps of 80, 150, 250, 350, 450, 500, 560 and 650 ms, plus a down/up boundary probe. |
| `m8_answer_end` | A quick double tap, a right answer 1 s later, the end cards, then the shelf. |
| `m9_back_to_picture` | Item 3: a page that was read, back to a picture, then forward; and a page not read yet, back and forward. |
| `m10_ukrainian` | "Кіт Мурко": cover tap, picture, a 900 ms long-press and a right-to-left drag on the picture, then back to the shelf. |
| `l1_shelf`, `l2_strip` | Remy's shelf at level 5, and taps along the strip of book spines. |
| `l3_bear` | "Where Is Bear?" read slowly, tapping forward at (114,125) every 6 s, through to the shelf. |
| `l4_mitten`, `l5_bark` | Two-line titles, the left half going back, and right-half taps on a picture page. |
| `l6_bark_picture` | Remy taps the right half of a picture three times, then uses the right arrow, the left arrow and the left side. |
| `l7_heart_to_question` | A tap inside the last picture of "Where Is Bear?", then the arrow 150 ms later. Question frames at 50 ms, 300 ms and 1 s. |
| `l8_picdbl_{80..500}` | Double taps on the last picture's forward arrow (118,126), with gaps of 80-500 ms. |
| `l9_shelf_after` | After finishing "Where Is Bear?": the shelf, then the next and previous books. |

Automated: `python3 -W error tools/playtest.py 05_read 0a_puzzles_reads d0_uk_book_pictures d1_en_book_pictures` gave 4 of 4 PASS, with 0 UI FAIL and 0 WARN. The full `make playtest` suite was not run, because this pass was told not to run make.

### Results for the brief

1. **Partly fixed: double taps up to about 0.4 s are ignored, but slower ones still answer.**
   - On the last text page, gaps of 80, 150, 250 and 350 ms are ignored. Gaps of 450, 500, 560 and 650 ms answer the bottom choice ("Just Mom", wrong) without the kid reading anything (`sheet_lastpage_doubletap.png`).
   - The down/up probe puts the edge between a 400 ms and a 450 ms gap, both with 80 ms presses (`m12_gap400_ignored.png`, `m12_gap450_answered.png`). That is about 0.45 s after the question appears, short of the "~0.6 s" in the brief.
   - The last picture page of "Where Is Bear?" behaves the same: 80-350 ms is ignored, and 450 and 500 ms answer "A bunny", which is wrong (`sheet_lastpicture_doubletap.png`).
   - A wrong answer costs the book's stars. "Dot loved that story! +5 stars" appears only after a right answer (`l7_d_q1000.png`).
   - Answering normally a second later works (`m8_b_right.png`).
2. **Works as described, with a comprehension cost.**
   - A tap inside the frame makes a small red heart at the finger, then it is gone (`sheet_picture_hearts.png`, `l6_b/c/d_heart*.png`). It reads clearly as "I like it", on a white dog as well as a brown one.
   - The arrow row turns the page: (120,129), (126,132), (112,126), (88,129) and (80,145) go forward; (40,129) and (42,124) go back. The sides do too: (134,70) and (140,80) go forward, (20,80) and (24,80) go back.
   - Mila found the arrows quickly, because they are the same orange arrows as on the text pages.
   - Remy had just learned that the right half of a page goes forward. He tapped the right half of "The Brave Little Bark" picture five times over 25 s and stayed there (`l5_06`..`l5_10`). Hearts are a pleasant answer, so he keeps poking instead of looking down. A 6-year-old most likely finds the arrow after a few hearts, but some will say "it's stuck".
3. **Fixed.** A page read to its orange arrow, then back to the picture and forward, turns on the next tap (`m9_c` to `m9_d`). A page not read yet still waits (`m9_f`, `m9_g`), which matches the old "read before you turn" gate.
4. **Fixed.** The shelf comes back on the book just read: "The Big Splash" (`m8_f`) and "Where Is Bear?" (`l3_11`, `l9_a`). The back button from the middle of a book also returns to that book (`m10_h_back`).
5. **Still true, with one exception: hearts can still reach the question.**
   - The left and right halves of text pages work (`l4_mitten_03_back_left_half`).
   - Both two-line titles sit under the back button. The `ui` dump shows them at y24 and y33, with text from y48, and the question still fits (`l4_*`, `l5_*`).
   - The question itself makes no hearts.
   - However, a heart from a picture tap rides onto the question when the page turns within about 0.3 s. Two hearts sit at the bottom left over "A bunny" for under 300 ms (`l7_b_q50.png`).

### Findings (prioritized)

- **Major**
  - **Screen:** book reader, question after the last page.
  - **Issue:** a double tap with a gap of about 450 ms or more still answers the bottom choice blind, on both text and picture last pages. The accepted window is about 0.45 s after the question appears, not 0.6 s.
  - **Concern:** recovery and challenge. The persona's normal re-tap rhythm picks a wrong answer and loses the book's stars.
  - **Repro:** `it2/m7_dbl_450.txt`, `it2/m7_dbl_500.txt`, `it2/l8_picdbl_450.txt`, `it2/m12_gate_downup_gap450.txt`.
  - **Screenshot:** `it2/m7_g450_a.png`, `it2/l8_g500.png`, `it2/sheet_lastpage_doubletap.png`.
  - **Suggestion:** take the window to at least 0.8-1.0 s, or require a fresh press that starts after the question has shown. Moving the answers off the arrow's row would also help.
- **Minor**
  - **Screen:** book reader, question.
  - **Issue:** hearts from a tap on the last picture carry onto the question at the bottom left, over the bottom answer, for under 0.3 s.
  - **Concern:** consistency and feedback; brief item 5 asked for no stray hearts on the question.
  - **Repro:** `it2/l7_heart_to_question.txt`.
  - **Screenshot:** `it2/l7_b_q50.png`.
- **Minor**
  - **Screen:** book reader, picture pages.
  - **Issue:** the right half turns forward on text pages but makes a heart on a picture. A kid who learned "tap the right side" pokes the picture repeatedly.
  - **Concern:** comprehension and consistency.
  - **Repro:** `it2/l5_bark.txt` (taps at (104,84)), `it2/l6_bark_picture.txt`.
  - **Screenshot:** `it2/l5_bark_06.png`..`l5_bark_09.png`, `it2/l6_b_heart1.png`.
  - **Suggestion:** a short pulse of the right arrow after a heart.
- **Minor, carried over**
  - **Screen:** question.
  - **Issue:** the bottom answer sits where the forward arrow was. Remy, tapping "next" at his own pace 6 s after each page, answered "A bunny" without reading the question.
  - **Concern:** comprehension.
  - **Repro:** `it2/l3_bear.txt`, the last tap.
  - **Screenshot:** `it2/l3_10.png`, `it2/l3_11.png`.
- **Minor, pre-existing**
  - **Screen:** text pages.
  - **Issue:** a page not read yet silently ignores forward taps (see Iteration 1).
  - **Concern:** feedback.
  - **Repro:** `it2/m9_back_to_picture.txt`.
  - **Screenshot:** `it2/m9_g_p3_tap.png`.
- **Nit**
  - **Screen:** picture pages.
  - **Issue:** hearts fall downward from the tap, not up. One from near the lower left drifts to the bezel edge at about (36,146).
  - **Concern:** round edge and feedback.
  - **Repro:** `it2/m5_heart_path.txt`.
  - **Screenshot:** `it2/m5_g_left_400.png`, `it2/m5_b_200.png`.
- **Nit**
  - **Screen:** shelf.
  - **Issue:** finishing a book reorders the shelf around it. "The Big Splash" went from 1 to 3 of 70, and "Where Is Bear?" from 6 to 4, with new neighbours. The "next" book is no longer the one a kid saw beside it.
  - **Concern:** consistency.
  - **Repro:** `it2/m8_answer_end.txt`, `it2/l9_shelf_after.txt`.
  - **Screenshot:** `it2/m8_f.png`, `it2/l9_b_next.png`.
- **Nit**
  - **Screen:** picture pages.
  - **Issue:** a right-to-left swipe across a picture does nothing at all: no turn and no heart. Iteration 1's swipe turned forward.
  - **Concern:** feedback.
  - **Repro:** `it2/m10_ukrainian.txt`.
  - **Screenshot:** `it2/m10_g_drag.png`.

### Qualitative judgment

- **Mila:** enjoys the hearts and pokes the pictures several times, which is a good, cheap delight. She moves on with the orange arrows without help. Her double-tap habit is still the main risk, at the question.
- **Remy:** reads at his own pace with no pressure. Picture pages slow him down until he notices the arrow. Both personas would finish a short book, and neither would stop out of boredom inside one. The end cards and sticker reward them.

### Verdict

**Fail.** Items 3 and 4 are fixed, and item 5 holds apart from a brief carry-over of hearts onto the question. Item 2 works, though its rule differs from text pages. Item 1 is only partly fixed: double taps with a gap of 450-500 ms still answer the question blind. After the fix, the affected flow needs a replay: last-page double taps at 80-700 ms, and a picture tap followed by a quick turn.

## Iteration 3

### Build and setup

- Commit `bcbe39b7f11177bd8783df55b32555feadd61a14`; `build/host/snap` sha256 `faab27a0ca870333a624ac5e5764efdc6cc78e6a15e97fd3c6b3ece66a3a230c` (prebuilt, not rebuilt for this pass).
- Independent black-box retest in the emulator (`snap --fresh --script`), ordinary `tap`/`down`/`up`/`wait` input only. No game source was read, no `debug` queries; `dbg readlevel en5` once per Remy script after adoption, as in iteration 2. Emulator roleplay, not a real-child or physical-device test.
- Input scripts and PNG sheets: `book-reader-nits-playtest/it3/`.

### Brief

Retest of Pets Club's book reader after three changes: (1) the question ignores any press that began in its first second; (2) hearts from a picture tap are cleared when the question appears; (3) a tap on a picture makes a heart and the forward arrow nods. Personas (invented): "Mila", 7, picture-poker and double-tapper; "Remy", 6, slow reader, imprecise fingers, taps the right half for "next". Re-check: picture double tap, back across a picture, a read page not waiting again, the shelf staying on the book read, two-line titles, left half back. Out of scope: the bottom answer sits where the forward arrow was (carried over from iteration 2).

### What was played

| Script | What it covers |
| --- | --- |
| `a_text_dbl_{80..900}` | Mila double-taps the last text page of "The Big Splash" at (100,120), gaps 80, 150, 250, 350, 450, 500, 600, 700, 800, 900 ms. |
| `b_pic_dbl_{80..900}` | Remy double-taps the forward arrow of the last picture of "Where Is Bear?" at (118,126), same gaps. |
| `c_answer_at_{700,900,1100,1300}`, `c_held_press`, `h_retap` | A single deliberate answer at 0.7-1.3 s; a press begun at 0.6 s and lifted at 1.5 s on the bottom answer; an answer too soon followed by the same answer again. |
| `c_leo_answer` | Remy reads the question for 4 s and answers "Baby Sam". |
| `d_heart_to_question`, `d_heart_to_question_80` | A picture tap (or three quick pokes) and then the arrow 80-150 ms later; question frames at 30-1000 ms. |
| `e_nod`, `f_nod_timing`, `g_nod_slow_press` | Remy taps the right half of the "Brave Little Bark" picture; arrow frames every 20 ms after a quick tap and after an 800 ms press. |
| `r_m4_mila_read`, `r_m9_back_to_picture`, `r_m8_answer_end`, `r_l4_mitten`, `r_l9_shelf_after` | Iteration 2's regression scripts, replayed unchanged (snap names prefixed). |

Automated: `python3 -W error tools/playtest.py 05_read 0a_puzzles_reads d0_uk_book_pictures d1_en_book_pictures` gave 4 of 4 PASS, 0 UI FAIL, 0 WARN. The full `make playtest` was not run (this pass was told not to run make).

### Results for the brief

1. **Fixed.** Every double tap, 80-900 ms, on the last text page and on the last picture page leaves the question unanswered 1.8 s later (`it3/sheet_text_dbl.png`, `it3/sheet_pic_dbl.png`). Single answers at 700 and 900 ms are ignored; 1100 and 1300 ms answer, and the right answer goes green and leads to "The End!" (`it3/sheet_answer_timing.png`). A press begun at 600 ms and lifted after the first second is ignored too (`c_held_press`, last tile). An answer ignored at 700 ms followed by the same tap at 1.3 s works (`it3/sheet_retap.png`). Remy, reading for 4 s, answers "Baby Sam" and gets "+5 stars" (`it3/sheet_heart_question.png`, last tile).
2. **Fixed.** No heart shows on the question at 30, 50, 230, 300 or 1000 ms after a picture tap followed by a quick turn, even after three quick pokes (`it3/sheet_heart_question.png`).
3. **Works, but the cue is weak.** The forward arrow shifts 3 logical px (about 1 mm) to the right three times over about 0.26 s, starting about 20-40 ms after the finger lifts: `.RR...RR...RR....` in 20 ms frames (`f_nod_timing`, `it3/nod_crop.png`, `it3/sheet_arrow_nod.png`). After a slow 800 ms press nothing moves until the lift; then the same nod (`g_nod_slow_press`, `it3/sheet_slow_press.png`). Remy's eyes are on the heart at his finger, about 45 px (15 mm) above the arrow, and on the board his own hand, coming from below on the right, sits over the arrow during and just after the lift. The falling hearts do draw the eye down toward the arrow row (`it3_e_n330` in the sheet). Roleplay judgment: Remy now probably finds the arrow after two or three hearts (about 10-15 s) instead of five over 25 s, but that is not shown, and a few kids will still miss a 1 mm twitch that is over in a quarter of a second. Better, not solved.
4. **No regressions.** Picture double tap makes hearts and stays on the picture (`r_m4`); a read page, back to the picture and forward, turns at once, and an unread page still waits (`r_m9`); the shelf comes back on the book just read ("English 3 of 70", "English 4 of 70"; `r_m8`, `r_l9`); two-line titles fit, with the question under them (`r_l4`); the left half goes back (`r_l4_mitten_03`). See `it3/sheet_regress_mila.png`, `it3/sheet_regress_leo.png`.

### Findings (prioritized)

- **Minor**
  - **Screen:** book reader, picture pages.
  - **Issue:** the arrow's nod is 3 px (1 mm) for about 0.26 s, after the lift, under where the kid's hand usually is; a kid poking the picture can easily miss it.
  - **Concern:** comprehension and feedback.
  - **Repro:** `it3/f_nod_timing.txt`, `it3/e_nod.txt`.
  - **Screenshot:** `it3/nod_crop.png`, `it3/sheet_arrow_nod.png`.
  - **Suggestion:** a bigger, longer nod (6-8 px, or a brighter flash of the arrow, for about 1 s), or a nod that waits until the second or third picture tap and repeats then.
- **Nit**
  - **Screen:** question.
  - **Issue:** a tap in the question's first second is ignored silently: no pressed look, nothing. A quick reader who taps at 0.8 s may think the button is broken (a second tap works).
  - **Concern:** feedback.
  - **Repro:** `it3/c_answer_at_700.txt`, `it3/h_retap.txt`.
  - **Screenshot:** `it3/sheet_answer_timing.png` (first two tiles), `it3/sheet_retap.png`.
- **Nit**
  - **Screen:** picture pages.
  - **Issue:** a long press on the picture shows nothing until the finger lifts.
  - **Concern:** feedback.
  - **Repro:** `it3/g_nod_slow_press.txt`.
  - **Screenshot:** `it3/sheet_slow_press.png`.
- **Carried over, out of scope:** the bottom answer sits where the forward arrow was (Remy's slow "next" can still answer); the falling-heart direction and the shelf reorder nits from iteration 2 are unchanged.

### Qualitative judgment

- **Mila:** her double taps no longer answer for her, at any rhythm she uses. She reads the question, answers in a second or two, and gets the end card. If she answers in under a second, her tap is ignored without a sign; she taps again and it works. She would finish the book happily.
- **Remy:** the question waits for him and no stray hearts sit on it. On pictures he still pokes a few times before he looks down; the nod helps a little. He would not quit over it inside a short book.

### Verdict

**Pass.** Item 1, the iteration 2 Major, is fixed for every gap tested (80-900 ms, text and picture), while a deliberate answer after about a second works. Item 2 is fixed; item 3 works, with a weak cue left as a Minor. No regressions in the re-checked flows. No Blocker or Major remains.
