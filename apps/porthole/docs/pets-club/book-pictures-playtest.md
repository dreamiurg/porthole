# Pets Club book pictures: black-box playtest

This was emulator roleplay by an independent playtester agent. No real child or physical board was involved. The agent did not write the feature and did not read any game source.

- **Build:** `git rev-parse HEAD` = `ed3f7634abbefc93e7ef7292deacbf455f40fe79` ("feat(porthole): picture pages in Pets Club books"). `build/host/snap` sha256 = `974cb9c0a70f5e97c5071e421f3a06731df31da7bb692ac43c3ca8b9b73700e7`.
- **Harness:** `./build/host/snap --script` with ordinary `tap` / `down` / `move` / `up` / `hold` and `wait` only. Native 480x480 frames were read after each step. Hit boxes came from `ui`.
- **Fixture:** persona 2 only. `dbg readlevel en8` ran once on the English shelf; that is the disclosed fixture.
- **Disclosure:** one throwaway script also contained `debug` (hidden state). The permission system refused it and it never ran. No other `dbg`, `app` or state query was used.
- **Screenshots:** `book-pictures-playtest/*.png`.
- **Input traces:** `book-pictures-playtest/inputs/*.txt`, raw sim scripts that replay from `reset`. `pC.txt` and `pG.txt` were overwritten inside loops and hold only the last value tried.

## Exact brief (from the coordinator, verbatim in substance)

> Independent black-box playtest of Pets Club's reader, which now has picture pages. Drive `./build/host/snap` with ordinary taps and `wait`; no `dbg`, no reading game source. Fixture for persona 2 only: `dbg readlevel en8` once on the English shelf.
>
> What changed: some books now have pictures. After certain text pages the next page is only a framed picture with no words, then reading goes on. The row of marks at the bottom shows dots for text pages, small framed squares for pictures and a heart for the question. Only "The Big Splash" (first English book for a new kid), "Crow Gifts" (level-8 English) and "Кіт Мурко" (first Ukrainian book) have pictures.
>
> Persona 1: a 6-year-old new reader who reads slowly and sounds words out, has imprecise fingers, taps quickly and sometimes twice, and is curious. New profile, Pets Club, library, English shelf: "The Big Splash" to the end, then answer. Then the Ukrainian shelf: "Кіт Мурко" (does not read Ukrainian well: pages through, looks at the pictures, answers).
> Persona 2: a strong 9-year-old who reads every page of "Crow Gifts".
>
> Probe: Does the kid understand the framed squares? Does anyone get stuck on a picture page? Do fast taps or double taps skip a picture unseen? Go back and forth across a picture (the left half turns back). Does the text page after a picture still wait (grey arrow), while the picture never waits? Does the question still follow? Do the pictures match the text, confuse, or give away the answer? Is the layout clean? Assess comprehension, boredom and delight.

The brief was not revised during this pass.

## Paths played

1. **First play, persona 1, all by visible taps (`inputs/s1.txt`).**
   - Setup: new profile "Ada", age 6. The kid hit a "5" on the code pad by mistake, then pressed skip. They picked the dog tile on the launcher (pressed and held to see the caption "Pets Club"), opened the parcel, adopted the pup, named it "Bea" and picked a house.
   - Reading: home, book button, English, "Read to me!". The kid tapped once before the arrow turned orange. All 4 text pages and 2 pictures were read. The kid answered "Chip and Dad" (right), got "The End! +4 stars", then the First Story sticker.
   - Afterwards: the shelf moved on to "Frog in the Shed" (no pictures, as expected).
2. **"Кіт Мурко", persona 1 (`inputs/pK.txt`).** The kid paged through 5 text pages and 2 pictures, tapping about every 2 s, and picked "Кіт Мурко" (right). End card: +2 stars.
3. **"Crow Gifts", persona 2 (`inputs/p2.txt`, `p4.txt`).** New profile age 9, then the fixture. The kid read 12 text pages and 2 pictures, waiting 9 s on each page, and answered "She fed them" (right). End card: +13 stars.
4. **Mistake and gesture probes on "The Big Splash"** (`inputs/pA`–`pI`, `pL`):
   - a wrong answer
   - two taps 80–600 ms apart
   - back and forward across a picture
   - taps at x = 50/60/70/79 on a picture
   - a tap in the centre of the picture
   - a long press on the picture
   - the back button on a picture, then reopening the book

## Checks the brief asked for

| Check | Result | Evidence |
| --- | --- | --- |
| Picture page never waits | Pass. The arrow is orange within 100 ms of arriving. | `03`, `08` |
| Text page after a picture still waits | Pass. The arrow is grey on arrival and orange after about 4 s. | `04` |
| Question still follows the last page | Pass in all three books | `06`, `17`, `22` |
| Stuck on a picture page | No. Right side forward, left side back, back button out. A long press also turns forward. | `03`, `24` |
| Fast taps or double taps skip a picture unseen | **Yes, a bug.** See F1. | `08`, `09`, `10` |
| Back across a picture | Works: text, picture, text. Revisiting a text page makes the kid wait again (F2). | `11` |
| Layout | Clean. The frame sits inside the circle and the title fits. The row of marks sits between the arrows with room to spare, even with 14 marks in Crow Gifts. The dog stays under the row. | `03`, `05`, `20` |

## Findings (prioritized)

### Blocker

None.

### Major

**F1. A quick second tap skips a picture page before the kid can see it.**
- **Screen:** `read`, any picture page in any of the three books.
- **Issue:** On a text page whose arrow is orange, tap the right side twice. The first tap shows the picture and the second tap turns past it at once. Gaps of 80, 250, 400 and 600 ms between taps all landed on the next text page, so the picture was on screen only for the gap. Text pages ignore taps until their wait ends, but a picture page has no guard at all.
- **Why it matters:** This persona taps twice whenever feedback feels uncertain, and turning onto a picture makes no sound, so a double tap here is natural. That kid's pictures flash by. Pictures were added to give kids a break from text, and this tapping style defeats that.
- **Concern:** feedback / pacing / input.
- **Repro:** `inputs/pB.txt`:
  1. `reset`, then onboard to "The Big Splash" and "Read to me!".
  2. `wait 6000`
  3. `down 120 90`, `wait 60`, `up`, `wait 40` (the picture shows)
  4. `down 121 91`, `wait 60`, `up`, `wait 40` (now page 3, "A duck swims...")

  `inputs/pC.txt` repeats this with gaps of 250, 400 and 600 ms.
- **Screenshots:** `book-pictures-playtest/08_doubletap_first_tap_picture.png`, `09_doubletap_second_tap_picture_skipped.png`, `10_two_taps_400ms_picture_skipped.png`.
- **Suggested fix (for game-engineer):** on a picture page, ignore a forward tap for a short settle time, about 0.6–1 s after arriving, or any press that began within that time. Keep the arrow orange so the picture still never "waits". Back taps can stay instant. Add a playtest or unit regression for a double tap onto a picture.

### Minor

**F2. Going back to look at a picture makes the kid wait again on a page they already read.**
- **Screen:** `read`.
- **Issue:** Read page 3 until its arrow is orange, tap back to the picture, then tap forward. Page 3 shows the grey arrow again for about 4 s and ignores taps. The same happens when returning to page 1. This punishes a kid for going back to look at a picture, which the feature should encourage. It may be the reader's existing rule rather than new behaviour, but pictures make going back far more likely.
- **Concern:** pacing / recovery.
- **Repro:** `inputs/pD.txt` (on page 3 after the wait: `tap 40 90`, `wait 1000`, `tap 120 90`, then snapshots at 300, 1500 and 4500 ms). `inputs/pA.txt` shows page 1 waiting again.
- **Screenshot:** `book-pictures-playtest/11_revisit_p3_waits_again.png`.

**F3. Some pictures are hard to read at this size.**
- **Screens:** `read`, "Кіт Мурко" picture 2 and "Crow Gifts" picture 1.
- **Issue:**
  - "Кіт Мурко" picture 2: an orange cat on an orange-tan wall. The cat on the wardrobe barely separates from the background.
  - "Crow Gifts" picture 1: the tablet Maya sets up is a thin dark sliver that reads as a stick.
  - Neither "Crow Gifts" picture shows a crow, although the crows are the title, the cover and the payoff (a crow dropping a button on camera). The story's most fun moment gets no picture.
- **Concern:** comprehension / delight.
- **Repro:** `inputs/pK.txt` (7th tap), `inputs/p2.txt` (5th tap).
- **Screenshots:** `book-pictures-playtest/16_murko_picture2.png`, `20_crow_picture1.png`. Route to pixel-artist.

### Nit

**F4. The back zone is narrower than "the left half".**
- **Screen:** `read`, picture page.
- **Issue:** Taps at x = 50 and 60 go back, but taps at x = 70 and 79, still inside the picture's left half, go forward. A kid tapping the picture itself moves on, which is acceptable, but this does not match the "left half" description.
- **Concern:** consistency.
- **Repro:** `inputs/pG.txt` (one run per x value).
- **Screenshot:** `book-pictures-playtest/12_tap_x70_on_picture_goes_forward.png`.

**F5. The dog's hearts drift onto the question screen and are cut by the bezel.**
- **Screen:** `read`, question page.
- **Issue:** Hearts from a tap during a page's wait keep floating into the question screen, bottom left, and are clipped by the round edge. This is probably the existing dog effect.
- **Concern:** round edge.
- **Repro:** `inputs/pK.txt` to the question.
- **Screenshot:** `book-pictures-playtest/17_murko_question_stray_hearts.png`.

**F6. The row of marks does not show progress.**
- **Screen:** `read`.
- **Issue:** Read and unread text pages are the same grey square. Only the current page is a round purple dot, and the brief's "dots" are really squares. A pink ruled line runs through the row on every page.
- **Concern:** feedback.
- **Repro:** any page.
- **Screenshot:** `book-pictures-playtest/03_splash_picture1.png`.

## Qualitative assessment

**Can the kid recognize the goal and actions, and tell what changed?**
- **Pictures and the row of marks.** On page 1 of "The Big Splash" the row shows a dot, a yellow-framed square with a tiny sky-and-grass icon, more squares, and a heart. The framed squares are visibly different from page squares and look like tiny pictures. After the first picture appears in that slot, a 6-year-old would very likely link "little framed square = a picture is coming". The current picture's frame turns purple, matching the current-page dot.
- **The heart.** It is less obvious that the heart means the question, but it has always meant that.
- **What changed after a tap.** Turning onto a picture is instantly clear: no words, a big framed scene, and the arrow already orange.
- **Ukrainian.** For the kid who cannot read Ukrainian, the two cat pictures are the only things on 7 pages they can follow, and they make the book feel like something read rather than just paged through.

**Do the pictures help, and do they give the answer away?**
- **"The Big Splash".**
  - Picture 1 (Chip by the pond, the red ball splashing) follows "drops it in the pond. Splash!".
  - Picture 2 (Chip swimming with the ball in his mouth) follows "Chip jumps in... grabs the ball".
  - Both match closely. Dad is in neither, so the answer "Chip and Dad" is not given away; the pictures support remembering that Chip got wet.
- **"Кіт Мурко".**
  - Picture 1 (the cat sitting on a rug) follows "Ось кіт Мурко."
  - Picture 2 (the cat on the wardrobe) follows "Мурко ... сидить на шафі."
  - Both match. The question ("Хто спить на дивані?") is not answered by either picture. A non-reader can still match the answer to the title word, as before.
- **"Crow Gifts".**
  - Picture 1 (Maya and Pickle at the snowy post) follows the page about filming the post.
  - Picture 2 (the gift jar on the windowsill) follows the jar page.
  - Both are on topic. Neither shows feeding outright, so "She fed them" still has to come from the text.
- **Confusion:** none observed, apart from the readability notes in F3.

**Pacing, boredom and stopping points.**
- **"The Big Splash", 6-year-old.** It has 4 text pages and 2 pictures, alternating text, picture, text, text, picture, text, then the question. Each text page waits about 4 s, which is shorter than this persona's sounding-out time, so the wait was not felt as a block. Early taps only made the dog show a heart.
  - The pictures arrive at page 2 and page 5, which is good relief for this persona.
  - Delight moments: the splash picture, the swimming pup, the stars and the "First Story" sticker.
  - The first voluntary stopping point is the sticker card. This kid would then probably tap the next book, "Frog in the Shed", and notice it has no pictures ("where are the pictures?"). The brief says this is expected, but it is the next thing the kid sees.
- **"Кіт Мурко".** 2 pictures in 7 pages. Paging through takes about 15–20 s for a non-reader. The pictures are the reward, and the kid would probably stop at the end card.
- **"Crow Gifts", 9-year-old.** 12 dense text pages (7–8 lines each) and 2 pictures. The first picture comes only after 5 text pages; the second after 4 more. For a strong reader this rhythm is fine and the pictures feel like a pause, not filler. The kid would read to the end; the +13 stars felt earned.
- **Repetition.** The only repetitive friction was F2, re-waiting after going back.

**Recovery from imprecise input, wrong guesses and interruptions.**
- A wrong answer turns that choice red, the right one green, and the end card says "It was: Chip and Dad". Gentle, nothing lost.
- The back button on a picture page returns to the shelf, and "Read to me!" restarts the book at page 1. This is acceptable for books this short; there is no resume.
- A long press on a picture page acts as a forward tap.
- Taps during a text page's wait are safely ignored.
- The only input failure is F1, the double tap.

## Gesture and interruption matrix

| Gesture | Text page (waiting) | Text page (ready) | Picture page |
| --- | --- | --- | --- |
| Single tap, right side | ignored, dog heart | forward | forward |
| Single tap, left side (x ≤ 60) | back, where a back exists | back | back |
| Tap at x 70–79 | – | – | forward (F4) |
| Double tap, gap 80–600 ms | ignored | forward then forward past the picture (**F1**) | forward |
| Long press | not tested | not tested | forward |
| Swipe right to left | ignored (tried only on a waiting page) | **gap** | **gap** |
| Back button | not tested | not tested | to the shelf; reopening starts at page 1 |
| Process restart or reboot mid-book | **gap** | **gap** | **gap** |
| `skip` time jump | **gap** | **gap** | **gap** |

## Automated suite

I did not run `make -C apps/porthole playtest`. The coordinator told me to use only `build/host/snap` while another job runs `make ci`.

The `build/playtest/report.md` on disk comes from that other job. It covers only the 13 monkey scenarios: 0 FAIL, 0 WARN. It is not evidence for this change.

No new suite scenario was added. One that asserts the picture survives a double tap would fail today and turn the other job's CI red. The repro is `inputs/pB.txt`; game-engineer should add the regression along with the F1 fix.

## Verdict

**Fail: needs another pass.**

What works:
- Layout and art placement are clean.
- Picture pages never wait, and the text after a picture still waits.
- The question follows in every book.
- The pictures match their text and do not give answers away.

The verdict is fail because of F1 (Major): the double tap typical of the 6-year-old persona skips a picture before the kid can see it, which defeats the point of the feature. After F1 is fixed, retest:
- the double tap and fast taps on all three books
- F2, if it is changed
- one natural run of "The Big Splash"

## Iteration 2

- **Build:** `git rev-parse HEAD` = `7458e8ac8ba791c947b287d7137fc60535ca8751` ("fix(porthole): a double tap never skips a book picture; pages turned past don't wait again"). `build/host/snap` sha256 = `97980040194a13842e3087d74864c0db12e822c30d1addaafa7f14cdf9771e28`. `make snap` was up to date with this commit.
- **What the owner changed:**
  - F1: a forward tap in a picture's first 600 ms is ignored.
  - F2: a page already turned past in this read no longer waits again.
  - Crow Gifts' pictures were removed from this PR, to be redrawn with crows later. That retires F3's Crow Gifts part.
- **Persona:** the same 6-year-old, with the same rules: ordinary taps and `wait` only, no `dbg`, no source. The brief was not revised; the coordinator only narrowed the scope to the affected flow.
- **Inputs:** `book-pictures-playtest/inputs/it2/`.

### What was replayed

1. **Two taps on "The Big Splash", page 1 to picture 1** (`it2_dbl_<gap>.txt`), with gaps of 80, 250, 400, 550 and 700 ms between taps.
   - At 80, 250 and 400 ms the picture stays. The ignored tap makes the dog show a heart.
   - At 550 and 700 ms the second tap turns the page. The script's tap takes time itself, so the second press lands past the 600 ms window.
   - The original F1 double tap is fixed.
   - Screenshots: `it2_01_two_taps_gap*.png`.
2. **Mashing** (`it2_b.txt`: taps 150 ms apart, each 50 ms long; `it2_a.txt`: four taps onto picture 2).
   - Taps 2 and 3 are ignored. Tap 4, about 0.6 s in, turns past the picture.
   - The next text page then waits for its words, which stops the mash.
   - So a kid hammering the glass now sees each picture for about 0.6 s instead of about 0.1 s.
   - Screenshots: `it2_02`–`it2_05`.
3. **Back and forward across the pictures** (`it2_a.txt`).
   - Going back from page 6 passes picture 2, page 4, page 3 and picture 1, down to page 1.
   - Page 4 and page 1 show the orange arrow at once, with no second wait (F2 fixed). Forward from page 1 goes to picture 1.
   - Page 6, which was reached but never turned past, still waits on its first full view. That is correct.
   - A forward tap within 600 ms of returning to a picture is ignored too. This is harmless, because the next tap works.
   - Screenshots: `it2_06`–`it2_08`.
4. **"Кіт Мурко"** (`it2_uk.txt`).
   - A double tap 200 ms apart onto picture 1 and onto picture 2: both pictures stay.
   - Back from picture 2 to page 5: no wait. Forward to picture 2, then the question.
   - The kid picked "Кіт Мурко": +2 stars.
   - Screenshots: `it2_09`–`it2_12`.
5. **Natural run of "The Big Splash"** (`it2/s1.txt`: new profile through the visible screens, an early tap during page 1's wait, then every page read).
   - Picture 1, then page 3 waits on its first view (grey arrow, `it2_15`).
   - Picture 2, page 6, the question, "Chip and Dad", "The End! +4 stars" and the sticker.
   - Screenshots: `it2_13`–`it2_16`.
6. **Crow Gifts:** the row of marks now has 12 page marks and a heart, with no picture squares, as expected (`it2_17`).

### Findings after iteration 2

| ID | Status | Note |
| --- | --- | --- |
| F1 (Major) | **Resolved** | A double tap (up to about 400 ms between taps) never skips a picture in either book. |
| F1a (new, Nit) | Open, accepted as a nit | Steady mashing at about 6 taps a second still passes a picture after about 0.6 s, the designed window. The kid sees the picture briefly, the ignored taps give the dog's heart as feedback, and the next text page stops the mash. If kids are later seen flicking past pictures, the window could grow to about 1 s or require a calm finger. Repro: `inputs/it2/it2_b.txt`; screenshots `it2_02`–`it2_04`. |
| F2 (Minor) | **Resolved** | Pages already turned past no longer wait again (`it2_06`, `it2_07`, `it2_11`). |
| F3 (Minor) | Partly retired | The Crow Gifts pictures are out of this PR. The low contrast of Murko's picture 2 (orange cat on an orange wall) remains an art nit for pixel-artist. |
| F4, F5, F6 (Nit) | Open, out of scope | These are pre-existing reader behaviour, not changed by this PR, as agreed with the coordinator: the back zone ends at about x 65; the dog's hearts drift onto the question screen and are clipped by the bezel; the row of marks shows no progress. |

**Not covered in this pass:** a swipe on a ready page, a process restart or reboot mid-book, and `skip` time jumps. `make playtest` was not run, at the coordinator's instruction, because another job is running `make ci`.

### Verdict (iteration 2)

**Pass.** No Blocker or Major remains.
- The double tap that hid pictures is fixed in both picture books.
- Going back to look at a picture and turning forward again no longer costs a wait.
- A full natural run of "The Big Splash" plays cleanly to the question, the stars and the sticker.
- The remaining items are nits, listed above with their player impact.

This is emulator roleplay, not a real-child or physical-device test.
