# Island: duck page playtest

**First build: needs another pass.** The current verdict is under [Final build](#final-build). Every duck page gesture
got a sensible answer and nothing blocked the story, but the mother duck jumped instead of gliding, and nobody saw the
family reach the nest. This is a simulated child on a simulator, not a study with children or a board test.

- **Build:** simulator `94c1b2455a1557c1`, art pack `b262ccd8e881868c` (first 16 hex digits of SHA-256).
- **Persona:** Mabel (invented), 7, early second grade. Reads short sentences slowly, skips long ones, brings tablet
  habits, has imprecise fingers and moderate patience.
- **Brief:** find Island from the launcher and explore its first screen. Play Iceland until the ducks are home, trying
  every way Mabel might move them. Leave halfway and return. Go on to the harbour log if patient. No solution was given,
  and no source or design file was read before or after play.
- **Inputs:** [playtest-inputs.txt](playtest-inputs.txt) replays the whole Iceland route from a fresh device, through
  the tail pictures. Side probes started from fresh devices too. Coordinates are 160x160.

## First screen

| Mabel taps | She expects | What happens |
| --- | --- | --- |
| Launcher, hunting for "Island" | A name | Tiles have no names. She opened a sand toy first; Island is on page 4. |
| Globe `33 38` | Pick a place | A globe that spins and names countries. Clear and fun. Portugal opens a flight map. |
| Azores, then Madalena | An island visit | The middle of the Portugal story: "What about my bags?" (finding 4) |
| Azores, then Horta | An island visit | A kind choice: start the story, or visit the harbour. |
| Iceland on the globe `77 83` | The Iceland story | Only its name (finding 5) |

## What Mabel tried on the duck page

| Try (from the start unless noted) | Result |
| --- | --- |
| Tap a duckling, water or arrow to the left or below, even a little off (`125 84`) | Mother goes that way until something stops her |
| Tap the mother, nest, a rock, the reeds, the title or a diagonal duckling | Both open arrows flash large; nothing moves |
| Flick left on open water; drag the mother left or down | Moves that way, but only when the finger lifts |
| Drag the mother diagonally to the nest; trace a route down, then left | Goes left only (finding 6) |
| Drag a duckling to the mother; to the nest | Arrows flash; the mother goes down instead |
| Flick right or up (blocked); tiny wiggle; long hold | Arrows flash |
| Slide off the edge of the glass; two quick swipes | A normal swipe; both count |
| Double-tap the near duckling | Goes left, then straight back right (finding 7) |
| Swipe starting on back, book or Undo; ending on Undo | Nothing, no accidental exit; a normal swipe |
| Reach the nest with 2 of 6; tap the far nest with 6 of 6 | "Some are still out there!"; the arrows flash |
| Circle the pond for 16 moves with 6 of 6; wait 45 s in another run | No extra help (finding 3) |

**Solved** with down, left, up, right, down, right, up, left, down, left, down. An earlier, wandering run took 16 moves.
**Leaving:** at 4 of 6, book, Home, then the Island tile returned straight to the pond with everything in place.

## Questions

- **Goal and actions clear?** Yes. "Help the mother duck", the counter and the arrows are enough. Retold: "Slide the mum
  till she bumps, get all six babies, go to the nest."
- **Interesting and fair?** Yes. The first move wins two ducklings, and the way home needs a real think. No try is
  punished. The rule "she slides until she bumps" has to be guessed, because the slide is not shown.
- **Do pictures carry it?** On the pond, yes, apart from the missing movement. The story pages lean on reading.
- **Where would she stop?** First while circling the pond with all six. With help, she would happily stop after the
  photo of the two friends.
- **Can she recover?** Yes, from every wrong guess, slip and interruption tried.

## Findings

**Blocker:** none. **Major:**

1. **The duck does not glide.** The page says "Swipe or tap to glide", but she is across the pond in the first frame
   after the finger lifts, and the ducklings vanish and appear in the reeds in that same frame. Mabel cannot see whom
   she collected or why she stopped, which is the whole rule. `down 106 66`, `up`, then look at each frame.

**Minor:**

2. **No homecoming.** The last move cuts straight to the captain's portrait. The mother is never seen in the nest with
   her ducklings, so the reward for the hardest page is one sentence. Final `down 80 60` … `up` of the solution.
3. **No help on the way home.** At 6 of 6, down, left, up, right returns to the same spot. Four laps bring no new hint.
4. **Madalena drops a new player into the middle of a story**, unlike Horta. Globe, `80 40`, `34 103`, `104 114`.
5. **Iceland on the globe leads nowhere**, and the book says "Our journey starts in Portugal", though Iceland can be
   chosen on the first screen.
6. **A traced route is read as one straight swipe**, by where it ends. `down 131 66`, down to `131 111`, left to `80
   111`.
7. **A double-tap undoes itself:** `tap 106 66`, `wait 80`, `tap 106 66`. She keeps the ducklings, but looks unmoved.
8. **Dragging works for ducks, then silently fails.** "Tap a name to move a face" ignores dragging a face (`103 70` to
   `62 65`), and "Lift a paper cover" ignores pulling its folded corner (`72 90` to `40 58`).

**Nit:**

9. Six ducklings were lost, then "all seven were safe". Mabel counts six and thinks one was missed.
10. Undo stops working after ten steps back.
11. After a wrong day under the whole tails, "That tip bends down." covers the bottom of both day buttons for about two
   seconds. The dates can still be read.

**Harbour log words:** all readable, before and after one, two and three wrong tries, and after switching photos. The
matching stamps that appear after a mistake are good help. The star and whole-tail pages are readable too (see 11).

**Not covered:** Iceland after the tail pictures, the Portugal story, tilt, sound, a restart of the device, other ages,
a real board and the automated suite. No screenshots are saved.

## Final build

Simulator `cd1c896986765f4b`, same art pack, after two duck page touch fixes and a fix for finding 12. Not a first play.
The touch tries and the table below were first played on `3869f67aabcdcf54`; every touch try gave the same frames again.

**Verdict on the duck page's touch handling: ready.** No try was lost, misread badly or punished.
**Rest of the page and chapter: wishes remain.** Finding 1 is still Major for enjoyment, but it is about showing the
move, not about reading the finger. The others are Minor or Nit.

- **Replay:** the saved inputs end on the same frames as before. The pond's eleven moves also go as before.
- **Short straight drags:** 5 to 8 pixels on open water flash the arrows; 9 or more move her. Starting on a duckling,
  6 pixels already count, as a tap on it would.
- **Short diagonal drags:** 5 by 5 flashes the arrows; 7 by 7 and longer goes left, 6 by 9 goes down.
- **A useless move, then a good one at once** (right then left, or tapping the mother or nest first): it works.
- **Starting on Undo:** a swipe away neither undoes nor moves. A 5-pixel slip still undoes, as she meant.

| Place, from the first screen | New player | After four or five Portugal pages, back to the first screen |
| --- | --- | --- |
| Begin; globe, Lisbon | Page one, story carries on | Same: page one again |
| Globe, Azores, Horta | Sensible: start the story, or see the painted wall and return | Same |
| Globe, Azores, Madalena | Odd words, then a ferry to Horta, which offers the story | Same |
| II · Iceland | Iceland title, story carries on | Same |

Every place leads into a story. The globe can also be opened mid-story from the bag. Backing out of it always kept her
place. From the street with the tile shop, Lisbon and Horta ("Return to Lisbon") kept it too.

**Changed:** finding 4 is now a Nit, because Madalena does lead on to the story. Findings 1, 2 and 7 were seen again.
**Finding 12 is fixed.** Before, choosing Lisbon on the globe from the café page sent her back to page one. Now, from
the first page, café and letter, Lisbon returns to the page she left. So do Horta's "Start the story" and the journal's
"To Lisbon", also after two islands, notes, journal, the bag or the Iceland title on the way. Back then goes one
story page back, and from an island it goes map by map to her page. Leaving from the bag, on a story page or an
island, and returning through the launcher kept her place. From the first screen, Lisbon starts at page one, like Begin.
**New, Nit (13):** from the letter's second page, Lisbon opens the next page, so a half-read favour is skipped.
**New, Nit (14):** Horta says "Start the story" even when the button takes her back to the middle of it.

## The swim and the nest

**Ready.** Juno (invented), 6, quick fingers, often taps two or three times. She was given the pond and "get the ducks
home", and was not told what had changed. A simulated child on the simulator, 43 runs.

- After each move she could say where the family went and why it stopped, and she saw them reach the nest.
- **Fixed after the first round:** a slow burst of taps on the book ended in the launcher, and a tap just after the last
  swipe cut the nest short. In the second round neither happened.
- **Left as it is:** the buttons do nothing while she swims.
- **Fixed since:** the found ducklings waited in the reeds at the bottom, and a burst of taps that ran on into the next
  page could hide its words until one more tap.

## Words after a burst of taps

**The words stay.** Pip (invented), 7, reads well and taps the same spot two to eight times. He was not told what had
changed. A simulated child on the simulator, about 25 pages, gaps of 80 to 700 ms on buttons, pictures and edges.

- No page was left without its words, and slow single taps always did what he expected. Steady taps on a picture leave
  the words up; after a pause one tap takes them off.
- **Left as it is:** taps 200 to 700 ms apart on a page's button keep turning pages, so he skipped some he had not read.
  A few taps on the photo timer can end with it switched off, and extra taps turn a finished road tile past its place.

## The ducklings with their mother

**Ready.** Bram (invented), 6, sounds words out, swipes with a whole finger and sometimes taps twice. He was not told
what had changed. A simulated child on the simulator, 13 runs.

- He always knew which ducklings he had and which were missing. Going to the nest with two did not look like the end.
- **Fixed after the run:** with five ducklings, one of them hid the arrow that points up.
- **Left as it is:** the nest stays 2.5 seconds, which is still short for a child who sounds words out, and a tap turns
  the page. The way home is seven glides with nothing to collect. "All seven were safe" counts the mother.
