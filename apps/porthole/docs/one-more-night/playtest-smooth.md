# Playtest: Island, first play as "Mika"

Verdict: **needs another pass.** Both stories can be finished without help and no page was blank or half-drawn.
No Blocker or Major was found. Eight Minor findings are open, and two are the kind this pass was looking for: the globe
leaves old map pixels beside its button, and the sunrise slider does not follow the finger.

**After the playtest:** this build only makes the game faster. The whole input trace was replayed on the build before it,
and all 1,119 captured frames are identical, so every finding below was there already. They are tracked in
[issue 595](https://github.com/dreamiurg/porthole/issues/595), and nothing new was found for the faster drawing.

This is a simulated child, played by an agent. It is not a real-child or board test. The headless simulator cannot
show real speed, so nothing here says how fast or smooth the board is.

## Setup

- **Build:** headless `snap`, sha256 `927a804a61b3ce3d6d1d01ee4d1044143e480dc68726a29e46020b3632a80f01`.
- **Persona:** Mika (invented), 7, reads first/second grade English, knows tablets but not this device, restless after
  a few seconds, taps 3 to 6 logical px off.
- **Brief, shortened:** no source, design or traces read. Enter from the launcher, find out what the story is about,
  stop where Mika would, then continue for coverage. Try drags, flings, fast page turns, double taps, Back straight
  after forward, wrong answers, leaving and returning, and waiting. Watch for late answers, leftover or missing
  picture pieces, labels that stay, and things that do not follow the finger. One brief, no revisions.
- **Fixture:** `reset`, one new profile, the supplied picture pack.
- **Disclosed:** one `ui` query was made on the journal page. It listed no regions and guided no choice. One `reboot`
  was used for the restart check. No `dbg`, `app` or clock jump.
- **Evidence:** [smooth-taps.txt](smooth-taps.txt) holds every input. Its `snap fNNNN` lines are the frame numbers
  below. Replayed in a fresh process, all 1,119 frames matched the live session.

## Paths played

1. The launcher, the title globe, then all of "The Wrong Island" to the gift and the postcard from Iceland.
2. All of "The Captain's First Trip" to The End, the photo album and Home.
3. Start over in the second story, fast page turns, and the globe again.
4. A restart, Erase trip in the first story, then the title globe straight to Horta.

Wrong answers were tried in every puzzle that has one, except that the harbour log's intended wrong date turned out
to be right for the photo then selected. Every wrong answer was met kindly and cost nothing.

## Where Mika would stop

At the gift and the postcard from Iceland (f0540 to f0549). Dad gets his sunrise, which is a satisfying end. Mika might
open Iceland another day. In that story the harbour log and the two tail pages (f0838 to f0878) are the likeliest place
to give up: three matching pages in a row about dates and stamps, with small pictures.

The 15-minute rest page arrived during the last photo puzzle. The game reopened on that puzzle.

## Questions from playtesting.md

- **Goal and actions clear?** Mostly. "Find a sunrise for Dad" is easy to retell, and the place pages name the next goal
  ("Find the whale"). Yellow buttons read as the way on. The ducks and the camera names were less clear (findings 4, 5).
- **Decisions, skill, feedback?** The tiles, roads, ducks and boat seats are real puzzles. The seat view shows why a seat
  is bad. The roads turn yellow as they join. Many story pages have only one button, so those are reading, not choosing.
- **Do pictures help?** Yes: the whale sign, striped awning, star and duck flag can all be matched by eye. The harbour log
  leans on reading.
- **Boring or frustrating?** Iceland opens with six story pages before the first thing to do. The tile puzzle gave no
  extra hint in 50 seconds of waiting, though its small picture is enough.
- **Can mistakes be recovered?** Yes. Undo, Back, Home and return all kept the page, the tiles and the painting.
  Erase trip and Start over both ask first.

## Findings

### Blocker

None.

### Major

None.

### Minor

1. **A double tap on the red camera button skips the photo.** The first tap takes it, the second lands on Continue, which
   appears in the same place, so the photo is gone almost at once. A single tap shows it properly. Back brings the photo
   up again, and the whale was in view before the shot, so little is lost.
   Input, sunrise ready: `tap 80 138`, `wait 80`, `tap 80 138` (f0420). The whale page does the same with `tap 82 135`
   twice. ![Before and after the second tap](smooth-double-tap.png)
2. **Old map stays around the "North of Lisbon" button when the globe turns.** A strip about 4 panel px wide keeps the
   coast from before the drag. It stays after lifting and clears on leaving and returning. The round buttons show a
   thinner rim of it. Input on Find Iceland: `down 40 80`, `move 60 82`, `move 100 90`, `move 140 95`, `up`
   (f0616 to f0621). Left and top right: after the drag. Bottom right: a clean page.
   ![Leftover map beside the button](smooth-globe.png)
3. **The sunrise slider does not follow the finger.** It has three stops. With the finger at x=66 the sun is already
   near 80, and it stays there while the finger moves to 84. Input: `down 58 30`, `move 61 30`, `move 66 30`,
   `move 74 32`, `move 84 34`, `move 95 45` (f0402 to f0407).
4. **The duck puzzle ignores the natural touches.** Tapping the mother duck, tapping a duckling and swiping her all do
   nothing visible. Only tiny arrows look active, though taps several px off them do work.
   Input: `tap 131 66`; `tap 106 43`; a swipe from `131 66` to `90 66` (f0698 to f0705).
5. **Messages cover the things they talk about.** "Tap a name to move a face" hides the names (f0804), "Just spray round
   a spot!" hides the dates (f0865), and "Look for a traffic light" hides the task (f0660).
   ![Duck page, and a message over the dates](smooth-puzzles.png)
6. **"Lisbon" on the title globe's map returns to the title.** Mika expects to arrive in Lisbon and has to find Begin.
   Input on that map: `tap 118 111` (f0083).
7. **Some of Eugene's pictures end before the edge of the glass.** His map or coat stops in a straight line with scenery
   showing below, so he looks cut out. Seen at f0656, f0666 and f0859.
8. **Sea sparkles are drawn over Eugene's coat and scarf on the ferry** (f0325 to f0331).
   ![Sparkles on the coat, and the cut-off map](smooth-edges.png)

### Nit

9. "15 July" touches the book button on The star page (f0863).
10. Messages drop accents: "Jon", "Ines" and "Sol", beside "Jón", "Inês" and "Sól" (f0654, f0889, f0947, f1021).
11. The finished whale keeps a yellow outline on one tile, and loose tiles show partial yellow edges (f0225, f0246).
12. A 2 px red line sits at the left edge of the road map (f0748 to f0770).
13. The photo divider's round handle stops before its line does near the edges (f0514).
14. The red camera button has no pressed look while held (f0360). The answer comes on release.

## Gesture and interruption matrix

| Check | Result |
| --- | --- |
| Slow globe drag, fast fling | Globe tracks each move and stops on lift; it does not coast |
| Drag, then tap a country | Right country named; its colour and label clear on the next drag |
| Tap while the globe is still moving | Not possible: it stops on lift |
| Lift outside the glass | Globe safe; a dragged tile goes home |
| Fast page turns, Back straight after forward | Right page each time, no mixed pictures |
| Double tap on a story button | One page only |
| Double tap on the camera | Skips the photo (finding 1) |
| Long press, drag off a control | Acts once on release; dragging off cancels |
| Leave from a page, the tiles and the painting | Same state on return |
| Process restart | Reopened on the same page |
| Waiting | Nothing lost; targets glow on many pages |

## Gaps

- Real speed, tearing, touch feel, sound and glare need the board.
- A touch held across a page change, two fingers, and tilt were not tried.
- Restart was tried on one journal page, not in the middle of a puzzle.
- The automated suite was not run, because the checkout was in use. FAIL and WARN counts are unknown.
- Most page turns were captured at the turn and once settled, not at every frame.

## Next

Fix findings 1 to 3, fix or explicitly defer the rest, then replay the camera pages, the globe, the slider and the ducks.
