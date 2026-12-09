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
