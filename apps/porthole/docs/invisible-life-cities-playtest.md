# Invisible Life: four-city chooser, black-box playtest

## Brief

- **Change under test:** "Where do you live?" now offers four city pills (Seattle, Kirkland, Bellevue,
  Tacoma) instead of two. Tacoma and Bellevue sort some items differently; Tacoma never deals glass or
  shredded paper. The end card shows one item worth remembering, with a city-specific line.
- **Persona:** a 7-year-old who reads short words, lives near Seattle, plays with imprecise fingers
  (taps land a few px off), sometimes taps the wrong city, and gets bored fast. Emulator roleplay, not a
  real child and not the physical board.
- **Dispatch brief (verbatim scope from the coordinator):** look at the first screen, tap each city pill
  (including near the pill edges and between two pills), play at least one full Tacoma round and one
  Bellevue round with a mix of right and wrong choices, check the end card text, check every pill and
  text sits inside the circle, nothing overlaps confusingly, and the home button works. Do not read the
  game's source; do not edit code.
- **Build:** branch `claude/invisible-life-cities`, sim `snap`
  (`build/host/snap` sha256 `ea9ce92292684eb99f6145ea5515b42de1a6e55c5e55b51aeaf582abddd6b643`).
- **Source exposure:** none. The game's source was not read. The `ui` geometry dump and contrast maths
  below are supplementary QA, done after the first-play pass and kept separate from it.

## Inputs

Every run starts from the visible launcher, not the `app` shortcut:

```
reset
profile Zoe 7
wait 500
tap 96 135      # launcher page 2
wait 600
tap 96 136      # launcher page 3
wait 600
tap 80 73       # Invisible Life tile
wait 1500
```

Bins are tapped at compost (37,108), recycle (80,108), garbage (124,108); each sort is followed by
`wait 3000`. Runs played (c/r/g = compost/recycle/garbage):

| Run | City tap | Moves | Result |
| --- | --- | --- | --- |
| Tacoma 1 | Tacoma (110,92) | c r c g r g c, then `tilt 600 800 0` for the chip bag held ~4.5 s, `tilt 0 1000 0`, r | 4/10, "Nice try!", card: Foam box |
| Tacoma 2 | Tacoma (110,92) | g x10 | 6/10, "Great sorting!", 2 stars, card: Banana peel |
| Tacoma 3 | Tacoma (110,92) | c g c g r c g g r r | 8/10, card: "Tacoma doesn't take plastic berry boxes. Garbage!" |
| Bellevue 1 | Bellevue off-centre (30,86) | r c g r c g r c g r | 1/10, "Nice try!", 0 stars, card: Compostable fork, "Bellevue's compost takes no plastic, even compostable. Garbage!" |
| Bellevue 2 | Bellevue (50,92) | r g r c r c g r c g | 10/10, "Super sorter!", card: "Bellevue recycles clean plastic berry boxes." |
| One-bin mashing | each city | c x10, r x10, g x10 | see finding 2 |

City-pill tap probes (one fresh run each, then `screen`):

| Tap | Lands | Result |
| --- | --- | --- |
| (50,70) Seattle centre | Seattle | play starts |
| (110,92) Tacoma centre | Tacoma | play starts |
| (83,70) Kirkland left edge | Kirkland | play starts |
| (77,70) Seattle right edge | gap | nothing (stays on chooser) |
| (80,70) between Seattle and Kirkland | gap | nothing |
| (50,82) between Seattle and Bellevue | gap | nothing |
| (50,102) Bellevue bottom edge | just outside | nothing |
| (50,105) under Bellevue, on the bin | bin art | nothing |
| (80,112) bins on the chooser | bin art | nothing |
| double tap 150 ms apart on Bellevue (37,95), Tacoma (124,95), Kirkland (120,70) | pill, then a bin underneath | city picked; the second tap does not sort the first item |

Home: single tap on the chooser (80,12) goes to the launcher; during play a tap shows "Hold to go home"
and `hold 80 12` goes to the launcher. Re-opening the game asks the city again. "Tap to play again"
starts a new round in the same city without asking.

## Screenshots

- `invisible-life-cities-playtest/01-city-chooser.png`: the four pills.
- `invisible-life-cities-playtest/02-tacoma-end-card.png`: Tacoma's city line on the end card.
- `invisible-life-cities-playtest/03-bellevue-end-card.png`: Bellevue's city line on the end card.
- `invisible-life-cities-playtest/04-tacoma-garbage-only-6of10.png`: tapping garbage ten times in Tacoma
  scores "Great sorting!".

## Qualitative assessment

- **Goal and actions.** "Where do you live?" over four short city names is readable for this persona,
  and the words are big. A kid near Seattle who knows the name picks quickly. Once in play, "Tilt or tap
  a bin!", the item drawn with eyes and its name under the bins make the job obvious. After a wrong sort
  the item hops into the right bin and the bin's name pops up ("Garbage!"), which teaches without
  punishing. Friction: nothing in play says which city was chosen (the skyline is Seattle's for every
  city), so a kid who tapped Tacoma by accident sorts by Tacoma's rules with no way to notice.
- **Choices and feedback.** The city changes real answers: napkin and chicken bone land differently in
  Tacoma, berry boxes and compostable forks differ in Kirkland and Bellevue. When the remembered item is
  one of those, the end card line names the city ("Tacoma doesn't take plastic berry boxes. Garbage!"),
  which is the best teaching moment in the change. Pictures carry most of the play; reading is two to
  four words per item.
- **Where it gets dull or confusing.** A round is ten items of about 3 s each, roughly 30-40 s; this
  persona would likely play one or two rounds and stop after the end card, a natural stopping point. The
  end card's explanation line runs up to three lines of grey text, which is long for a 7-year-old; they
  would probably skip it. In Tacoma, tapping garbage every time earns two stars (finding 2), which a bored
  kid will find quickly.
- **Recovery.** Mis-taps between or just outside pills do nothing, so a near miss is safe, but it also
  gives no feedback; the kid simply taps again. A wrong city is recoverable only by holding Home and
  re-entering the game; "Tap to play again" keeps the city. Nothing is lost and no failure is harsh: 0 of
  10 still reads "Nice try!".

## Findings

### Major

1. **City pills are under the kids' 24x22 tap-target floor.**
   - Screen: `invisible_city`.
   - Issue: each pill's hit region is 54x18 logical px (Seattle 23,62; Kirkland 83,62; Bellevue 23,84;
     Tacoma 83,84). AGENTS.md constraint 1 requires 24x22 for anything tappable; `make playtest`'s UI
     audit labels this WARN, and WARN fails a run. No scenario in `tests/playtests/` reaches this screen,
     which is why the 112-scenario suite passes.
   - Concern: target size.
   - Repro: the launcher steps above, then `ui`.
   - Screenshot: `invisible-life-cities-playtest/01-city-chooser.png`.
   - Suggestion: make the pills at least 22 px tall (there is room between the title at y 53 and the
     bins), and add a scenario with `ui-check` on the chooser so the audit covers it.

### Minor

2. **In Tacoma, tapping garbage every time scores "Great sorting!".**
   - Screen: `invisible_play` and `invisible_done`, Tacoma.
   - Issue: ten garbage taps score 6/10 with two stars in Tacoma; the same lazy play scores 2-4/10 in
     Seattle, Kirkland and Bellevue. It may match Tacoma's real rules, but it rewards not choosing.
   - Concern: challenge / meaningful choice.
   - Repro: the launcher steps, `tap 110 92`, `wait 1500`, then `tap 124 108` + `wait 3000` ten times.
   - Screenshot: `invisible-life-cities-playtest/04-tacoma-garbage-only-6of10.png`.
   - Suggestion: weight Tacoma's deck toward items where garbage is wrong, or only praise a round that
     uses more than one bin.

3. **The end card can skip the city-specific miss.**
   - Screen: `invisible_done`.
   - Issue: in Tacoma 1 the kid missed the berry box and foil pie tray (both Tacoma-specific), but the
     card showed the foam box with a generic line, apparently because it was the first miss. Tacoma 2
     showed the banana peel, also generic. The city line appeared only in Tacoma 3, where the berry box
     was the first miss.
   - Concern: comprehension.
   - Repro: Tacoma 1 in the inputs table.
   - Suggestion: when the round has a city-specific miss, prefer it for the card.

4. **The chosen city is never shown during play.**
   - Screen: `invisible_play`.
   - Issue: no city name, and the same Seattle skyline for every city. The persona "sometimes taps the
     wrong city", and then sorts by another city's rules without knowing; the only fix is Home + re-entry.
   - Concern: recovery / feedback.
   - Repro: tap Tacoma, then look at any play frame.
   - Screenshot: `../build/host/c_tac.bmp` (regenerate with the probe above).

### Nit

5. **The remembered item's name is red even after a perfect round.** Bellevue 2 (10/10) shows "Berry
   box" in the same red used for "Oops!", which can read as "you got this wrong". Concern: feedback.
6. **Explanation text contrast is borderline.** The grey (`7B6D7B` on `F7F3D6`) is 4.34:1, just under
   4.5:1 for small text; the red item name is 3.49:1 and the green heading 2.66:1 (the heading is larger).
   Concern: contrast.
7. **Home is a single tap on the chooser but a hold during play.** Defensible (play guards against mis-taps),
   but inconsistent within one game. Concern: consistency.
8. **Out of scope, seen in passing:** "RECYCLE" and "GARBAGE" under the bins nearly touch. Separately,
   a tilt held after an item drops also dropped the next item into the same bin (Tacoma 1: the newspaper
   went into garbage while the board was still tilted right, held ~4.5 s). The app brief documents that a
   held tilt steers the next item "after a second", so this is intended; it still cost this persona a
   point they did not mean to give. Both are older than this change.

### Checked and fine

- Every pill, heading, end-card line and "10 in a row!" sits inside the circle (end-card text spans x 24
  to 136 at y 102 to 132, worst corner 64.5 px from centre).
- Taps in the 6 px gaps between pills, and just past a pill's edge, do nothing; no accidental city.
- A double tap on a pill that overlaps a bin does not sort the first item.
- Bellevue and Tacoma rounds both complete naturally; win (10/10) and loss (1/10) end cards are gentle.
- No glass or shredded paper appeared in the four Tacoma rounds played (30+ items). Four rounds cannot
  prove absence.

## Automated suite

`python3 tools/playtest.py` (no rebuild): 112 of 112 scenarios pass, 0 UI FAIL / 0 WARN. No scenario
covers Invisible Life's city chooser, so finding 1 is not caught there.

## Verdict

**Not met.** Finding 1 is a Major against the kids' hard target-size rule (constraint 1 in
`apps/porthole/AGENTS.md`); the audit would fail it as WARN if a scenario reached the screen. Everything
else in scope works: the four cities are readable, the city-specific rules and end-card lines appear, home
and recovery work, and play is gentle. After the pills reach 22 px, replay the chooser taps (centres,
edges, gaps, double taps) and one Tacoma round; findings 2-4 should be fixed or explicitly deferred with
their player impact.

Emulator roleplay only; no real child and no physical board.

## Replay (after fixes)

- **Fixes under test:** the city pills are taller (22 px), and the end card prefers a missed item that the
  chosen city sorts differently. Deferred by the coordinator, not part of this change: finding 2 (Tacoma
  garbage-only scoring), finding 4 (city not shown during play) and the nits 5-8.
- **Persona and brief:** unchanged from the first pass (7-year-old, short words, imprecise fingers, near
  Seattle). Brief for this replay: tap each pill at centre, near its edges and in the gaps, run `ui-check`
  on the chooser, play one full Tacoma and one Bellevue round with mixed right/wrong choices, check the end
  card names a city-specific miss. No brief revision was needed.
- **Build:** branch `claude/invisible-life-cities` at `e3e7eaf` (working tree dirty), `build/host/snap`
  sha256 `619802abc33fd67603c6b1a2385ef0cbebccb3fbd6174c31e9a10108d56792e7`.
- **Source exposure:** none; game source not read. Each sort was chosen from the rendered frame (item
  picture and name). `debug`'s `city=` and `screen` were read only after the fact, to confirm which pill a
  probe tap landed on, since the city is not visible during play (finding 4).

### Inputs

Every run enters through the launcher exactly as in the first pass (`tap 96 135`, `tap 96 136`,
`tap 80 73`), then the city tap and `wait 1500`. Bins: compost (37,108), recycle (80,108), garbage
(124,108), each followed by `wait 3000`.

The chooser now draws two rows of pills at y 62-84 and 87-109, columns x 23-77 and 83-137 (`ui`: four
54x22 regions). One fresh run per probe:

| Tap | Lands |
| --- | --- |
| centres (50,73) (110,73) (50,98) (110,98) | Seattle, Kirkland, Bellevue, Tacoma |
| Seattle edges (50,63) (50,83) (25,73) (76,73) | Seattle |
| Kirkland edges (84,73) (135,73) (110,63) | Kirkland |
| Bellevue edges (50,88) (50,108) (24,98) | Bellevue |
| Tacoma edges (110,88) (110,108) (135,98) | Tacoma |
| gaps (80,73) (80,98) (50,85) (110,85) (80,85) | nothing, stays on the chooser |
| just outside (50,60) (50,111) (110,111) (21,98) (139,73), bin art (80,115) | nothing |
| double tap 30 ms apart on Bellevue (37,105), Tacoma (124,105), Kirkland (120,70) | city picked; first item not sorted (first progress dot still unfilled) |

`ui-check`: `python3 tools/playtest.py c8_invisible` (the new scenario `tests/playtests/c8_invisible_cities.txt`
audits the chooser and starts Tacoma and Bellevue): PASS, UI 0 FAIL / 0 WARN.

Rounds (c/r/g = compost/recycle/garbage):

| Run | City tap | Items and moves | Result |
| --- | --- | --- | --- |
| Tacoma | (110,98) | banana g, foam box g, apple core c, used napkin c, berry box r, chicken bone g, dog poop bag g, chip bag r, newspaper r, foil pie tray r | 4/10 "Nice try!", 1 star. First miss is the banana (generic); card shows **Used napkin**: "Tacoma's yard cart takes no napkins. Garbage!" |
| Bellevue | off-centre (30,92) | berry box r, compostable fork c, cereal box r, banana r, milk carton r, apple core c, dog poop bag c, soda can r, used napkin g, plastic bag r | 5/10 "Nice try!", 1 star. Card shows **Compostable fork**: "Bellevue's compost takes no plastic, even compostable. Garbage!" |
| Seattle probe | (50,73) | c x10 | 4/10; card "Berry box: Clean plastic berry boxes are recycled in Seattle." |
| Tacoma probe | (110,98) | g x10 | 6/10 "Great sorting!", 2 stars; card Banana peel, generic line (finding 2 unchanged, deferred) |

Home: a single tap at (80,12) on the chooser goes to the launcher; `hold 80 12` during play goes to the
launcher; re-entry asks the city again.

### Screenshots

- `invisible-life-cities-playtest/replay-01-city-chooser.png`: the taller pills.
- `invisible-life-cities-playtest/replay-02-tacoma-end-card.png`: the card skips the earlier generic miss
  (banana) and names the Tacoma napkin rule.

### Qualitative notes

The taller pills read as proper buttons and every tap a few pixels inside an edge hits its own city. The
row gap is now 3 px (84 to 87) and the column gap 6 px; a tap in either does nothing, and no probe picked
the wrong city. The Tacoma end card now teaches the one thing the kid could not have known from Seattle
habits, which is the point of picking a city; a kid near Seattle sorting by habit in Tacoma made four
city-specific misses and the card picked one of them. The Bellevue fork line likewise lands on the item a
kid gets wrong by reading "Compostable". Pacing and stopping point are as in the first pass: one or two
rounds of about 35 s, then the end card.

### Earlier findings

1. **Pill tap size (Major): resolved.** Pills are 54x22; the chooser's `ui-check` passes with 0 FAIL /
   0 WARN, and a scenario now covers it.
2. **Tacoma garbage-only scores "Great sorting!" (Minor): deferred.** Still 6/10, 2 stars. Impact: a bored
   kid can coast through Tacoma rounds without choosing.
3. **End card skipped the city-specific miss (Minor): resolved.** Tacoma card picks the napkin over the
   earlier banana miss.
4. **City not shown during play (Minor): deferred.** A kid who taps the wrong city still sorts by its rules
   unknowingly; recovery is Home and re-entry.
5-8. **Nits: deferred,** unchanged (red item name after a good round, grey text contrast 4.34:1, home tap
   vs hold, bin-label spacing and held tilt).

No new findings.

### Automated suite

`python3 tools/playtest.py` (no rebuild, same `snap`): 113 of 113 scenarios pass, 0 UI FAIL / 0 WARN.

### Replay verdict

**Met.** No Blocker or Major remains; the Major target-size finding is fixed and audited, finding 3 is
fixed, and findings 2, 4 and 5-8 are deferred with their impact stated above. Emulator roleplay only; no
real child and no physical board.
