# Book pictures: strong readers playtest (Black Beauty, Старий Сірко)

Independent emulator roleplay in the headless host sim, not a study with real children and not a test on a physical device.
The playtester did not write the pictures or the reader code and did not read game source. It used `debug` only to see the
book title, page and picture index, as the brief allowed.

## Setup

- **Build:** branch `claude/project-thread-rt7mht`. The brief named commit 4007537. HEAD moved to f4a4770 during the
  session; that commit only removes six Heidi pictures, so Black Beauty and Старий Сірко are the same. The final
  evidence was re-shot on the f4a4770 binary (`build/host/snap`, sha256 prefix `3764573b394ae79e`).
- **Dispatch brief (verbatim summary):** play "Black Beauty" (English shelf) as Ava, 9, a strong reader who reads fast,
  skims pictures, taps fast and sometimes swipes; play "Старий Сірко" (Ukrainian shelf) as Oleh, 8, a good Ukrainian
  reader who likes dogs and pokes at pictures. Fresh profile, room, library, shelf, arrows to the book, turn pages from
  the arrow row near y 130. Questions: does each picture match what was just read; does any confuse, scare or give away
  the answer to the question at the end; do characters look the same through a book; too babyish for a 9-year-old;
  anything stuck. Known reader issues (not re-reported): a tap where the forward arrow was can answer the question; a tap
  on the dog in a picture turns the page; a re-read page waits again; the shelf jumps back to book 1; two-line titles
  under the back button; Ukrainian end cards in English.
- **Path (both):** `profile NAME AGE`, `app pets-club`, package intro, name the pup BEA, pick a theme, room, book icon in
  the bottom row, shelf. The books were easy to reach on a fresh profile. The shelf wraps, so Black Beauty (68 of 70)
  took 3 taps on the left arrow and Старий Сірко (36 of 40) took 5. A child who only taps right would need 67 or 35
  taps, but the left arrow is right there and wraps.
- **Input scripts and logs:** `playtest-strong/ava-black-beauty.txt`, `oleh-staryi-sirko.txt`, `probe-bottom-pup.txt`,
  `probe-fast-swipe.txt` (each with a `.log` of the reader state lines). Screenshots: `playtest-strong/*.png` (native
  480x480, plus `*_zoom.png` crops at 2x).

## First play

### Ava, Black Beauty (11 text pages, 2 pictures, question)

- Pages turned after the forward arrow went from grey to orange (about 4 s). Ava's early taps did nothing, and the grey
  arrow showed why (`probe_early_tap.png`). A left swipe and a right swipe did nothing (`probe_swipe.png`). She would go
  back to the arrow.
- Picture 1 (`bb_turn04.png`, zoom `bb_turn04_zoom.png`) comes right after "a great oak tore up by its roots and
  crashed across the road... I stopped, trembling all over." It shows Black Beauty in harness, John in a brown coat and
  cap, autumn leaves blowing, and a big oak. The oak's trunk stands upright and fills the left half. The fallen tree is a
  tangle of branches on the right, behind John, and it is hard to read. Ava's likely reaction: "the tree didn't fall?"
  (Minor, below).
- Picture 2 (`bb_turn08.png`, zoom) comes after "John got down and tried to lead me forward... would not take a step."
  It shows rain, dusk, a wooden bridge, the black horse with the cart, and John. It matches the text and the mood. John
  stands by the cart wheel, not at the horse's head, and the high river is not shown (Nit). It does not give away the
  broken bridge or the man with the torch, so the reveal on the next page still lands.
- Question "Why did Beauty stop on the bridge?" (`bb_question.png`): neither picture gives the answer away. The horse
  standing still fits all three choices, and the picture never shows danger.
- Characters stay the same: the same black horse with a white mark on the face on the cover and in both pictures; the
  same John in a brown coat and cap in both pictures.
- Too babyish? No. These pictures are detailed, muted and painterly, closer to a chapter-book plate than a picture book.
  Only the cartoon reading pup under the arrows is cute, and it was there before. Ava would welcome them.
- Skimming: a picture page turns about 0.5 s after it appears, so a skimmer is not held up. Two taps 120 ms or 300 ms
  apart land on the picture and never skip past it (`probe_double_tap_into_picture.png`). Tapping the horse, the tree or
  the frame does nothing. Back from a picture goes to the text before it, and forward then goes straight back to the
  picture.
- Pacing: about 70 s for the whole book. The suspense (tree, dark bridge, "Stop! Stop!") would hold Ava to the end. The
  only drag is the grey-arrow wait on short pages. She reads them in under 2 s, then waits. That is the existing gate,
  not the pictures.

### Oleh, Старий Сірко (10 text pages, 2 pictures, question)

- Picture 1 (`ss_turn03.png`, zoom) comes after "Тарас кликав його гратися, а Сірко тільки махав хвостом і клав голову
  на лапи." It shows Taras (blond, blue shirt) holding out a red ball, and Sirko lying on a red rug with his tail up. It
  matches the text.
- Picture 2 (`ss_turn09.png`, zoom) comes after "Тарас вигадав нову гру... сховав смаколик під старою ковдрою, а Сірко
  шукав його носом." It shows Sirko sniffing out a treat and Taras cheering. It matches. The old blanket looks like a
  sand or dirt pile (Nit).
- Nothing gives the answer away ("Сірко досі його любить", `ss_question.png`). Picture 2 is warm, but it only shows the
  game, and the answer comes from the grandfather's words.
- Scary? No. The book is about an old dog; the pictures are cheerful and nothing hints at illness or loss.
- Characters: Taras and Sirko look the same in both pictures. But Sirko does not look old: he has puppy proportions, a
  glossy brown and white coat and a white blaze, not a grey muzzle, though page 2 says "морда в Сірка стала сивою".
  The cover dog (`ss_cover_zoom.png`) looks like a different dog: orange, curled up, with different face markings
  (Minor, below).
- Too babyish for an 8 or 9-year-old? Brighter and more cartoony than Black Beauty, but still welcome. Oleh likes dogs
  and would linger on these two.
- Poking: taps on Taras, the ball, the rug corner and Sirko inside the picture frame did nothing. Taps from y of about
  108 down turn pages. The reading pup under the arrow row is split: its left half (70,148) went **back** and its right
  half (88,148) went **forward** (`probe_after_left_pup_tap.png`, `probe_after_right_pup_tap.png`). Oleh poking the pup
  gets a page turn in a direction he cannot predict (Minor, below; it may share a cause with the known dog-tap issue).
- He finished: about 60 s; he answered correctly and got "+8 stars" (`ss_end.png`; the English end card is a known
  issue).

### Stuck?

Nothing got stuck. Leaving from a picture page with the back button returned to the shelf with the same book selected.
Opening it again started at page 1, not at the page he left (a reader behavior, not the pictures; noted only).

## Qualitative assessment

- **Comprehension:** both kids follow the stories without help. All four pictures land on the page they illustrate. One
  picture (the fallen oak) is harder to read than its text.
- **Engagement and boredom:** Black Beauty's suspense and Sirko's dog carry each book. The pictures are a welcome
  breather and slow nobody down. Neither persona would stop before the question.
- **Pacing:** picture pages turn fast; text pages keep the existing about 4 s wait, which a quick reader notices on short
  pages.
- **Challenge and meaningful choice:** the questions need the text, not the pictures. Good.
- **Recovery:** back from a picture works; early taps are harmlessly ignored, and the arrow shows when it is ready.
- **Pressure, loss or coaching:** none. A wrong answer showed the right one, gently (seen during the first play).

## Findings (by severity)

No Blocker. No Major.

**Minor 1**
- **Screen:** read, Black Beauty picture 1 (page 3+).
- **Issue:** the oak that "tore up by its roots and crashed across the road" reads as a standing tree; the fallen tree is
  not clear.
- **Concern:** comprehension.
- **Repro:** `playtest-strong/ava-black-beauty.txt`, snap `bb_turn04`.
- **Screenshot:** `apps/porthole/docs/book-pictures/playtest-strong/bb_turn04_zoom.png`.

**Minor 2**
- **Screen:** read, Старий Сірко pictures 1 and 2, and the book cover.
- **Issue:** Sirko looks young (no grey muzzle, puppy build), though the text has just called him old and grey; the cover
  dog looks like a different dog from the one in the pictures.
- **Concern:** consistency / comprehension.
- **Repro:** `playtest-strong/oleh-staryi-sirko.txt`, snaps `ss_cover`, `ss_turn03`, `ss_turn09`.
- **Screenshot:** `apps/porthole/docs/book-pictures/playtest-strong/ss_turn03_zoom.png`, `ss_cover_zoom.png`.

**Minor 3**
- **Screen:** read (picture and text pages).
- **Issue:** the reading pup under the arrow row is split into back (left half) and forward (right half) tap zones, so
  poking it turns the page either way. It may be the same cause as the known "dog tap turns the page"; the owner should
  confirm.
- **Concern:** feedback / recovery.
- **Repro:** `playtest-strong/probe-bottom-pup.txt`: on a picture page, `tap 70 148` goes back a page; `tap 88 148`
  goes forward.
- **Screenshot:** `apps/porthole/docs/book-pictures/playtest-strong/probe_after_left_pup_tap.png`.

**Nit 1**
- **Screen:** read, Black Beauty picture 2.
- **Issue:** John stands by the cart instead of leading the horse at its head; the "very high" river is not shown.
- **Concern:** comprehension.
- **Repro:** `ava-black-beauty.txt`, snap `bb_turn08`.
- **Screenshot:** `.../playtest-strong/bb_turn08_zoom.png`.

**Nit 2**
- **Screen:** read, Старий Сірко picture 2.
- **Issue:** the old blanket reads as a pile of sand or dirt.
- **Concern:** comprehension.
- **Repro:** `oleh-staryi-sirko.txt`, snap `ss_turn09`.
- **Screenshot:** `.../playtest-strong/ss_turn09_zoom.png`.

**Nit 3**
- **Screen:** read.
- **Issue:** swiping does not turn pages; a fast reader who swipes gets no response. (The grey arrow does show the
  wait.)
- **Concern:** feedback.
- **Repro:** `probe-fast-swipe.txt`, snap `probe_swipe`.
- **Screenshot:** `.../playtest-strong/probe_swipe.png`.

Observation (tooling, not the kid): the `ui` dump on reader pages lists only the back button, not the arrows or the
picture, so the automated size and overlap audit cannot check the page-turn zones.

## Automated suite

`make -C apps/porthole playtest` at f4a4770: 117 of 117 scenarios pass, 0 UI FAIL, 0 UI WARN (including
`d0_uk_book_pictures` and `d1_en_book_pictures`). Report read in full: `apps/porthole/build/playtest/report.md`.

## Gesture and interruption matrix

| Check | Result |
| --- | --- |
| tap forward arrow (ready / early) | turns / ignored, arrow grey |
| double tap into a picture page (120 ms, 300 ms) | lands on the picture, does not skip |
| swipe left / right | nothing |
| tap inside the picture | nothing |
| tap the reading pup under the arrows | back or forward depending on the half (Minor 3) |
| back arrow on a picture page | text page before it |
| back button mid-book, reopen | shelf, same book; reopens at page 1 |
| long-press | tested only on a text page (turned forward) |
| process restart / sleep mid-book | gap, not tested |

## Iteration history

One pass; no game changes requested or made during it. The findings go to the owner (pictures: pixel-artist; tap
zones: game-engineer). The affected pictures should be replayed after any redraw.

## Suggested brief improvements

- Say whether the persona may use the left arrow (the shelf wraps); that path is the real-child path to late books.
- Ask the tester to compare the book cover with the interior pictures; the cover is the first picture a kid sees.
- List the reading pup separately from "the dog in a picture" among the known issues, so the two can be told apart.

## Verdict

**Ready** for these two books from the strong-reader point of view: the pictures match, spoil nothing, scare no one and
are not babyish. The three Minors are polish (a redraw of one Black Beauty plate, an older-looking Sirko and a matching
cover, and the split tap zone on the reading pup).

## Resolutions

- Minors 1 and 2 and the nits are art polish (no contradiction of the text, nothing given away); they join the redraw
  list for the next picture pass, with the Старий Сірко cover.
- Minor 3 (the reading pup's two tap zones) and swipes are reader behaviour, reported to the reader's follow-up.
