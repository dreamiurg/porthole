# Kiwi: first-play black-box playtest

Emulator roleplay by an independent `playtester` agent, not a study with a real child and not a test on the
physical board.

## Build

- Revision `9f590af6dcab6c309ade1cc5e6e51d80538e6a1c` with local changes (Kiwi uncommitted).
- Headless sim `build/host/snap` sha256 `828a5dceceeb86b94868de5e4fd1974bdc02b44f5a0cda8d71905ee56ed38cf1`.
- Date 2026-12-20.

## Persona and brief

- **Mia** (invented), 6. She reads short common words slowly, has used a tablet and has never seen this game. Her taps
  land 5-10 logical px off centre, she sometimes double-taps or taps while things animate, she gets bored easily and
  she likes silly things.
- **A 9-year-old** who reads well, considered briefly.
- Dispatch brief (summary): play blind and source-free, enter from the launcher, explore like the child, try the way
  back, the restart arrow, the arrow for more words, Again/New and tapping the bubble and the bird, try mis-taps, taps
  during the thinking and rapid repeats, judge fun over several rounds, quote 15 or more lines and check that text and
  targets fit the round screen. `debug` was to be used only to confirm the screen.
- **Disclosures:**
  - The repo's app brief, loaded automatically, has a one-line description of Kiwi: word tiles for who, then doing,
    and the parrot finishes the line.
  - One `debug` dump was printed by mistake (late in the run, after leaving the game). It showed the current line and
    state fields. It did not shape any choice.
  - No game source, game brief or Kiwi test was read.

## What was played (inputs)

Raw sim scripts `s1.txt`-`s15.txt` were kept in the gitignored scratch folder `build/playtest-kiwi/`. Each one
starts with `reset / profile Mia 6 / wait 600`, and play goes in from the launcher.

1. **Launcher.** Pressing the green parrot tile shows "Kiwi" in the yellow caption, and lifting the finger opens the
   game. Mia picks the parrot because it is the bright, talking-bird picture.
2. **"Who is it?"** (red tiles, three a page plus an arrow; the eight are The dog, My cat, A big frog, Grandma, Kiwi,
   The fish, A little bear and My friend; the arrow loops through three pages). She taps "A big frog" off centre.
3. **The doing words** (purple tiles: likes, sees, wants, eats, jumps, sings, found, can). The bubble now reads
   "A big frog ...", and a restart arrow appears beside the home button. She taps "wants".
4. **Ready.** The bubble reads "A big frog wants ..." above one big green "Go, Kiwi!". She taps it.
5. **Thinking.** The buttons disappear, the parrot tilts its head and the bubble's dots change. This took about
   0.4-1.5 s in the sim.
6. **The line.** It types out word by word in about 3 s while the beak moves, with "Again!" (green) and "New" (red)
   under it.
7. **The other controls:**
   - Again: a new line for the same start.
   - Tapping the bubble: Kiwi says the same line again.
   - Tapping the bird: a new line, like Again.
   - New or the restart arrow: back to "Who is it?".
   - Home: back to the launcher. Opening the game again starts fresh at "Who is it?".
8. **Lines:** 22 starts in all, with 1 to 9 lines each, 51 lines (all quoted below).
9. **Mistake probes:** see the matrix below.

## Lines Kiwi said (exact)

| Start | Kiwi's line |
| --- | --- |
| A big frog wants | A big frog wants to bake with a frog. |
| The dog eats | The dog eats pears and jam. / The dog eats pie and bananas! / The dog eats pizza in the bath! |
| Grandma likes | Grandma likes to jump in the bath. / Grandma likes to hop at night. |
| Kiwi found | Kiwi found a tiny box in the snow. / Kiwi found a cow on the bus. |
| A little bear sees | A little bear sees a horse all day! / A little bear sees a shiny boat in the garden. |
| My cat sings | My cat sings a song about peas! / My cat sings with a frog in the sky! |
| The fish can | The fish can play with a bird. / The fish can spin like a frog. |
| My friend likes | My friend likes carrots and peas. / My friend likes to skip on the rug. |
| A big frog eats | A big frog eats pie in the morning. / A big frog eats pizza for lunch. |
| The dog can | The dog can skip like a dog. / The dog can spin like a goat. |
| Grandma jumps | Grandma jumps over a mouse. / Grandma jumps over a dog. |
| A little bear found | A little bear found a frog in the kitchen. / A little bear found a bike under the bed. |
| My cat sees | My cat sees a dog after lunch. / My cat sees a pig at school. |
| Kiwi wants | Kiwi wants to play with a goat! / Kiwi wants a cake and a box! |
| The dog sees | The dog sees a dog with a green drum. / The dog sees a bird with a tiny hat! |
| The dog likes | The dog likes to swim in the kitchen. |
| Kiwi eats (8 Agains in a row) | Kiwi eats pizza and pie. / Kiwi eats pears and carrots. / Kiwi eats pizza and jam! / Kiwi eats peas for lunch. / Kiwi eats noodles with a bird. / Kiwi eats cookies with a horse! / Kiwi eats carrots and noodles. / Kiwi eats cake and carrots! / Kiwi eats pizza for lunch! |
| Grandma eats | Grandma eats peas at night! |
| My friend eats | My friend eats cookies with a dog. |
| The fish found | The fish found a duck on the rug. |
| My cat can | My cat can paint like a bird! |
| A little bear wants | A little bear wants to fly with a bird. |
| The dog sings | The dog sings a song about pizza! |
| Grandma sees | Grandma sees a cat with a big cup! |
| A big frog likes | A big frog likes the big box! |
| My friend jumps | My friend jumps over a cow! |
| The fish eats | The fish eats apples and pizza! |

All 51 lines were whole, grammatical sentences, with no broken words, no rude, scary or unsafe line and no line
that made no sense. "Kiwi eats noodles with a bird" is the only line near "eating an animal", and it reads as
company. The words are at a 6-year-old's level: "found", "kitchen", "garden" and "morning" are the hardest.
The silliest and best lines were "pizza in the bath", "a cow on the bus" and "Grandma jumps over a mouse". The weak
ones repeat the subject ("A big frog wants to bake with a frog", "The dog can skip like a dog", "The dog sees a dog").

## Gesture and interruption matrix

| Probe | Result |
| --- | --- |
| Taps 5-10 px off centre on every tile, Go, Again and New | All hit; the tiles are 66x22 and Go is 108x34 |
| Double tap on a who tile (80 ms) | Picks one word; the second tap does not skip the doing page |
| Taps in gaps between tiles, on the sky and on the grass | Nothing happens; safe |
| Holding a word (long press) | Still picks it (good for slow pressers) |
| Pressing a word and sliding off before lifting | Cancelled; nothing picked |
| Double tap on Go | One line |
| Tapping where Again or New will be, during thinking | Ignored; no buttons show while Kiwi thinks |
| Mashing Again five times while a line types | One new line; nothing stacks |
| Tapping the bubble or the bird during a line | Replays the line (bubble) or gives a new line (bird) |
| Restart arrow on the doing page, the ready page and the line | Back to "Who is it?" |
| Home on every screen | Launcher; one tap is enough |
| Home or restart tapped within about 0.4 s of a screen change | Ignored (the shared touch gate); a second tap works |
| Leave mid-line and come back | Starts fresh at "Who is it?"; nothing to lose, as nothing is saved |
| Process restart or reboot mid-line | **Not tested** (gap; nothing is saved, so the risk is low) |
| Sleep or wake mid-thinking | **Not tested** (gap) |
| Real board thinking time | **Not tested**; the sim took about 0.4-1.5 s |
| The stock-line fallback (when no line comes out) | **Never seen**; not reachable by ordinary play here |

## Qualitative assessment

- **Can Mia see the goal and the actions?** Yes, after the first try. She reads "Who is it?" slowly, the three
  words on big tiles and the arrow look tappable, and her pick shows up in the bubble at once ("A big frog ..."),
  which tells her the bubble is her sentence. The single "Go, Kiwi!" and the parrot's beak moving as the words type
  out make "the parrot finishes it" clear by the second round. **Friction:** Kiwi's words are drawn the same as
  hers, so only the typing shows which part the parrot added. A child who looks away misses it.
- **Decisions and feedback.** The choice is real (64 starts), and each choice changes the line in a way she can see.
  Feedback is immediate on every tap. **Friction:**
  - Reading carries the whole interaction. The tiles have no pictures, and a slow reader has to sound out up to
    eight words on three pages to find a favourite.
  - The parrot, the most tempting thing on screen, does nothing when tapped on the word pages.
  - There is no failure state, so challenge does not apply; this is a toy.
- **Where play gets repetitive.** Each round is 3 taps plus about 4-5 s of watching, a good pace. Mia would happily
  do about 5-8 lines (3-5 minutes), mostly with "A big frog" and "Grandma". She would slow down when Again on one
  start keeps giving food lists: in 9 "Kiwi eats" lines pizza came 4 times and carrots 3. Her likely voluntary stop
  is around the 6th-8th line, when the lines start to sound alike and there is nothing to collect or keep.
  The 9-year-old reads everything at once and would like the silliest lines, but would want to type their own words
  after about 10 lines. Every line is a natural stopping point, and Home is one tap.
- **Recovery.** Every mis-tap, double tap and tap during an animation was harmless. Restart and New always lead back
  to the start, and nothing is lost on leaving. No adult help was needed at any point.

## Findings, ranked

No blocker. The automated suite has no FAIL or WARN for Kiwi.

### Should fix (Minor)

1. **The parrot does nothing on the word pages.**
   - Screen: `kiwi_who` and `kiwi_doing`.
   - Concern: feedback and comprehension. The bird is the most tempting thing to tap, and a dead tap teaches Mia that
     it is decoration, so she may never find that tapping it later gives a new line.
   - Repro: `reset / profile Mia 6 / wait 600 / tap 86 76 / wait 1500 / tap 80 20 / wait 500 / screen` stays on
     `kiwi_who` with no change in any frame.
   - Screenshot: `docs/kiwi/playtest/01-who.png`.
   - Suggestion: a hop, a wiggle or a "Pick a word!" reaction.
2. **Kiwi's words look the same as the kid's.**
   - Screen: `kiwi_say`.
   - Concern: comprehension. Once the typing is done, the screen no longer shows who wrote which half.
   - Repro: any start then Go, for example "A big frog" / "wants" / "Go, Kiwi!".
   - Screenshot: `docs/kiwi/playtest/05-line.png`.
   - Suggestion: draw Kiwi's part in a second colour.
3. **Repeated lines on one start.**
   - Screen: `kiwi_say`.
   - Concern: boredom.
     - "eats" falls back to "X and Y" food lists (pizza 4 times and carrots 3 times in 9 lines).
     - "can" falls back to "... like a <animal>".
     - Some lines repeat the subject ("The dog can skip like a dog", "A big frog wants to bake with a frog").
   - Repro: Who page 2 "Kiwi", doing page 2 "eats", Go, then Again 8 times (`s13.txt`).
   - Screenshot: `build/playtest-kiwi/sheetA.png` (scratch, not committed).
4. **The word tiles are text only.**
   - Screen: `kiwi_who` and `kiwi_doing`.
   - Concern: comprehension and reading load for a 6-year-old who reads slowly. A small picture on each who tile
     (dog, cat, frog, grandma, parrot, fish, bear, friend) would let a pre-reader play.
   - Screenshot: `docs/kiwi/playtest/02-doing.png`.

### Nice (Nit)

5. **The grey prompt has low contrast.** "Who is it?" is `#7B8294` on `#FFFBEF`, 3.72:1. That passes only as large
   text; every other text measures 4.76:1 or better.
   - Screen: `kiwi_who`.
   - Repro: `ui` on `kiwi_who`.
   - Screenshot: `docs/kiwi/playtest/01-who.png`.
6. **Three-line answers sit close to the bubble's top border** (about 8 physical px, against about 30 for two lines).
   Nothing is clipped.
   - Screen: `kiwi_say`.
   - Repro: start "A little bear" / "found".
   - Screenshot: `docs/kiwi/playtest/06-three-lines.png`.
7. **The pixel audit (report only) flags all 7 Kiwi snaps** at about 8% of art pixels off the 3x grid. This is likely
   the smooth bubble and buttons beside the pixel parrot.
   - Repro: `make playtest`, Pixel art section of `build/playtest/report.md`.
8. **New and the restart arrow do the same thing** on the line screen. It is harmless and gives two ways back; no
   change is needed.

## Automated suite

`make playtest` at `9f590af-dirty` passed 134 of 134 scenarios with UI 0 FAIL and 0 WARN, Kiwi's `e5_kiwi` and
`e6_kiwi_monkey` included. The report was read in full: its only Kiwi entry is the pixel-art note above.

## Screenshots

- `playtest/01-who.png`: the first page, "Who is it?".
- `playtest/02-doing.png`: the doing words after "A big frog".
- `playtest/03-ready.png`: "Go, Kiwi!".
- `playtest/04-thinking.png`: Kiwi thinking.
- `playtest/05-line.png`: "A big frog wants to bake with a frog."
- `playtest/06-three-lines.png`: a three-line answer.

## Verdict

**Ready**, with findings 1-4 recommended. Mia can find the game, understand it without coaching, steer it with
imprecise fingers and recover from every mistake tried, and the lines are safe, readable and often funny. The
remaining concerns are about how long she stays (repeated lines, text-only tiles), not about whether she can play.
If findings 1-4 change player-visible behaviour, the affected flow needs a replay on the new build. The gaps in the
matrix (reboot or sleep mid-line, the board's real thinking time, the stock-line fallback) are still untested.

## Round 2

The same independent agent replayed the changed flow, still without the source.

### Build

- Revision `9f590af6dcab6c309ade1cc5e6e51d80538e6a1c` with local changes.
- Sim sha256 `9c1e3f01cbfbecc132e5cc99165716bcfa8115ef4e20242f6a7226bf924c9610`.

### What changed

- Tapping the parrot on the who and doing pages now makes it hop.
- "Who is it?" is darker.
- Not changed, logged as follow-ups: findings 3 (repetition) and 4 (picture tiles), and finding 2, telling Kiwi's
  half apart.

### What I did

Script `build/playtest-kiwi/r2.txt` (scratch). As Mia:

- Tapped the parrot once, a little off centre, on "Who is it?".
- Tapped it 4 times in about 0.5 s.
- Tapped the more-words arrow, then the parrot about 0.2 s later, during the 450 ms touch gate.
- Tapped the parrot on the doing page.
- Built "Grandma likes", then Again twice, New, "The fish jumps", Again, and the restart arrow.

### Findings

- **The hop works.** The parrot jumps up off the branch for about 0.25 s and lands back
  (`playtest/07-hop.png`). This happens on both the who and doing pages, and the tap picks no word and changes no
  page. Repeated taps keep it hopping and nothing breaks. Mia now gets an answer from the thing she most wants to
  touch. Finding 1 is fixed.
- **A tap inside the 450 ms after a page change does nothing,** as for every other button (the shared touch gate).
  A second tap hops. This is acceptable and consistent.
- **The prompt is darker.** "Who is it?" is now `#5A617B` on `#FFFBEF`, 5.92:1 (it was 3.72:1). Finding 5 is fixed.
- **Lines, all fine:**
  - "Grandma likes to jump in the snow."
  - "Grandma likes to paint with a cow!"
  - "Grandma likes carrots for lunch."
  - "The fish jumps over a bunny!"
  - "The fish jumps in the snow!"
- **Nothing new found.** Again, New and restart behave as in round 1.
- **Still open, deferred by the coordinator:**
  - Finding 2: Kiwi's words look the same as the kid's (comprehension; the typing still shows it).
  - Finding 3: repetition on one start (boredom after about 6-8 lines).
  - Finding 4: the tiles are text only (reading load for a slow reader).

  None of them blocks play. They limit how long a 6-year-old stays, not whether she can play.

### Verdict

**Ready.** Round 2 has no blocker or major finding, and findings 1 and 5 are verified fixed on this build.

## Round 3

A fresh independent `playtester` agent replayed the changed flow without reading the game's source. It read rounds 1
and 2 of this report first, so it knew the layout (disclosed; the persona has played Kiwi before).

### Build

- Revision `efc78a527413dc50c830897ed4b55bd955383838` with local Kiwi changes (`game.cpp`, `line.cpp`, `render.cpp`
  and others uncommitted).
- Sim sha256 `71dc47bab044321e555f5cda310486277bc25327ffb203084cb98e562f0b394f`, built after the last Kiwi edit.

### Persona and brief

- **Mia** (invented), 6. She reads short common words slowly and has played Kiwi before. Her taps land 4-8 logical
  px off centre, and she likes pressing Again many times on one start.
- Brief (summary): judge two changes. First, Kiwi's half of the line is drawn green and the kid's start stays dark;
  is it clear who wrote what, also on a row that holds both halves, and does the green read on the cream bubble?
  Second, Again (or tapping Kiwi) on one start should repeat topics less; do 9+ Agains on two starts, one of them
  "Kiwi eats", and list the lines. Also check the bubble replay, New, the restart arrow and Home mid-thought.

### What I did

Raw scripts `t1`, `t2`, `ke`, `gl`, `dc`, `reg` and `home` (`.txt`, scratch, gitignored, in
`build/playtest-kiwi3/`). Each one starts with `reset / profile Mia 6 / wait 600`, enters from the launcher, and
uses only visible taps, each 4-8 px off centre.

- "Grandma likes", then Again 10 times (11 lines).
- "Kiwi eats", then Again 12 times (13 lines).
- "The dog can", then 9 taps on the parrot (10 lines).
- "A little bear found" (the start fills a whole row), then a bubble tap, 3 Agains mashed while the line typed, New,
  the restart arrow, Home 480 ms after Go (while thinking), Home while typing, and opening the game again.

### Findings

- **The two colours work (change 1).**
  - Kiwi's words are green `#187931` on the cream `#FFFBEF`, 5.3:1. Mia's start stays navy `#21304A`, 12.8:1.
  - The green is also the colour of the parrot and the Again! button, so "green is Kiwi" makes sense.
  - The split shows while the line types, not only after it.
  - A row holding both halves reads clearly: "Grandma likes **to**" (`08-two-tone.png`) and "Kiwi eats **peas
    at**".
  - The weakest case is a lone green "a" at the end of a navy row: "The dog sees **a** / horse with a green / ball."
    (`09-two-tone-mixed-row.png`). It is still readable, but it is easy to miss that "a" is Kiwi's. That is fine;
    it is a small word.
  - When the start fills a row ("A little bear found"), Kiwi's half starts on its own row (`10-two-tone-wrapped-start.png`).
  - A simulated deuteranopia view keeps the two halves apart: navy against olive (`15-deuteranopia-sim.png`).
- **Fewer repeats (change 2), better but not gone.**
  - "Kiwi eats" (13 lines, `11-kiwi-eats-13.png`): peas at night! / pears for lunch! / noodles with a fish. /
    cookies with a pig. / bananas and noodles! / peas and pizza. / noodles with a dog! / carrots for lunch! / pie
    with a fish. / pears with a frog! / cookies with a mouse. / pizza in the park! / peas for lunch!
    - No food came more than 3 times in 13. Round 1 had pizza 4 times in 9.
    - In the first 9 lines, noodles still came 3 times (lines 3, 5 and 7).
    - The ending "with a <animal>" came 6 times in 13, and "for lunch" 3 times. The repeats moved from the food to
      the ending.
  - "Grandma likes" (11 lines, `12-grandma-likes-11.png`): to jump in the bath. / to read with a cow! / to dance
    with a bird! / to play in the morning. / the little book. / pie for lunch. / to spin with a cat! / to jump with
    a fish! / to hop with a bird! / to sing with a frog. / to skip in the park!
    - The action words vary well; only "jump" came twice.
    - "with a <animal>" came 6 times in 11, 4 of them in lines 7-10, back to back.
  - "The dog can", by tapping the parrot (10 lines, `13-dog-can-10.png`): sing on the rug! / spin on the moon. /
    run like a pig. / read in the morning. / nap with a dog. / spin like a pig. / paint after lunch. / play with a
    frog! / swim with a cow! / jump at the beach!
    - The best spread of the three. "on the moon" and "at the beach" are new and fun.
    - Some lines still repeat the subject: "The dog can nap with a dog" (round 1 finding 3).
  - Mia now gets to about 8-10 lines on one start before she notices "it always says with a ...". In round 1 it was
    6-8. Her likely voluntary stop is still about the 8th-10th Again. Then she switches to New, which is a natural
    thing to do, not a dead end.
- **No regressions:**
  - **Bubble tap:** replays the same line ("a dog on the bus!"), typing again with the same two colours.
  - **Again mashed 3 times during typing:** one new line ("a cat at the beach!"); nothing stacks.
  - **New and the restart arrow:** each goes to "Who is it?".
  - **Home 480 ms after Go (thinking):** goes to the launcher (`14-home-mid-thought.png`).
  - **Home during typing:** goes to the launcher.
  - **Opening the game again:** starts fresh at "Who is it?".
  - **Thinking:** the dots animate (".", "..").
  - **Home within about 300 ms of Go:** ignored, as before (the shared 450 ms touch gate). A second tap works.
- **Untested gaps (unchanged):** reboot or sleep mid-line, the board's real thinking time, and the stock-line
  fallback.

### Ranked

No blocker or major finding.

- **Minor (boredom):** repetition has moved from the food to the ending. "with a <animal>" makes up about half of
  the lines for "likes" and "eats" (6 of 11, 6 of 13), sometimes 4 in a row. Subject echoes remain ("The dog can nap
  with a dog"). Repro: `build/playtest-kiwi3/gl.txt`, `ke.txt`. Screenshots: `12-grandma-likes-11.png`,
  `11-kiwi-eats-13.png`.
- **Nit (comprehension):** when Kiwi's half starts with a lone small word at the end of the kid's row, it is easy to
  miss that the word is Kiwi's. Repro: "The dog" / "sees" / Go (`home.txt`). Screenshot: `09-two-tone-mixed-row.png`.
- **Nit (consistency, older):** in the deuteranopia view, the green Again! and red New buttons look almost the same
  colour. Their labels tell them apart. Screenshot: `15-deuteranopia-sim.png`.
- **Still open from round 1:** the tiles are text only (finding 4).

### Automated suite

`make -C apps/porthole playtest` at `efc78a5-dirty`: 134 of 134 scenarios pass, with UI 0 FAIL and 0 WARN.
`e5_kiwi` (14 checks, which snaps the two-tone line) and `e6_kiwi_monkey` pass. The report was read in full: its only
Kiwi entry is the pixel-art note (7 of 7 snaps about 8% off the 3x grid), the same as round 1.

### Verdict

**Ready.**

- Change 1 does what it should: Mia can tell at a glance which words are hers and which are Kiwi's, on mixed rows too.
- Change 2 lowers the repeats of the same topic, though the "with a <animal>" ending now repeats instead. That is
  worth a follow-up, but it is not a blocker.
- Nothing regressed.

This is emulator roleplay, not a test with a real child or on the physical board.
