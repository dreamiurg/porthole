# The Captain’s First Trip

## On Porthole

Open Island and choose Iceland from the cover or the menu. The two chapters
use separate [art packs](../../README.md#the-wrong-island). A version 1 save
keeps its Portugal bookmark. The new save appends a separate bookmark, puzzle
progress and album choices for Iceland. Starting over affects one chapter.
In Iceland open the journal and choose Title screen to go back to Portugal.

See the [two-chapter playtest](first-play/review.md) for the routes, screenshots and save check.

## Standalone browser playtest

From
[the chapter directory](../../games/one-more-night/north/), run
`node pack.mjs` and open `build/The-Captains-First-Trip.html`.
It stores one local bookmark per browser origin under
`one-more-night.captain.v1`. It sends no events and leaves the first game alone.

On a new background the illustration gets 750 ms alone, then the caption
appears in five steps over 240 ms. A tap on the upper picture during the
preview brings the caption up immediately. With text visible, tap the
picture to hide the controls. Tap again to return to the same line. The
artwork stays in place. The hint stays until the first manual reveal of a
trip. Reduced motion skips the preview. The arrow goes back. The book opens
the album and restart controls.
The globe can turn under a finger. Puzzles keep unfinished work.
Replaying a solved puzzle replaces the old answer only on completion.

![Lisbon with and without dialogue, Iceland, its roads and the harbour](captain.png)

## First play

A source-free tester played as an impatient early reader with no walkthrough,
using only pictures and taps on the round 480 × 480 screen. The first run
exposed clipped dialogue, an obscured ticket and ambiguous camera controls.
The next build fitted longer lines, separated the photo from the tickets once
picked up, and put each person’s control below the camera view. A continuity
review also caught an old portrait in the wrong location. The album now
shows the wheel, the waterfall photos stay at the falls, and the boat has
a quiet whale encounter.

The tester reached Home after the ending in the [second run](captain-taps.txt)
on build `ad27446126`, including wrong turns, collecting a duckling, undoing
and collecting it again. The [retry test](captain-retry.txt) on
`5880f2744b86` checked the new journal position, a miss beside the envelope
and a reload during a partial retry. The original success survived. Inputs
are synthetic x,y pairs in screen pixels from a fresh profile. Build IDs
are prefixes of the packed file’s SHA-256.

On build `1f3e68b44336`, a first-grade tester tapped Begin (239,387), the
picture hint (209,51) and the former advance area (298,412). The same line
returned. After advancing (228,398) and toggling the next picture (337,122
then 53,238), reloading and tapping Continue (239,396) kept the hint hidden.

## Map and framing pass

The outline uses the original Natural Earth coast. The shaded heights and
road layout are illustrative. On `4af9ad9d`, a simulated early reader selected
Húsavík (292,247) and Akureyri (268,275) on the map, picked the boat first
(328,178), recovered by choosing Akureyri (144,180) and reached the road
puzzle. The globe retained its original projection and controls.

The first preview could leave the screen without controls after an early tap.
In the retest, Begin (245,392) followed by a quick tap (255,162) brought up
the caption and kept the hint. Tapping (205,126) removed the controls until
another tap (278,385) restored them. Checked the harbour hull, the group
portrait and the whales in both views. The group portrait puts navigation
above the heads so it misses all three faces.

With Playwright and Chromium installed, run `node playtest.mjs` for a full
offline touch route through the packed chapter, including all photo toggles,
wrong guesses, mid-puzzle reloads, the album and cancelling a reset.

## Native playtest

A source-free tester playing as Pip, a seven-year-old reader, entered Iceland
from the cover, tried wrong towns and dates, undid a duck rescue and used the
timer. The first run found Home overlapping Continue and a painted layer
hiding the two July buttons. The second run on pack `868d7167d07dfeb1` used
206 taps. Both buttons were visible, 15 July gave a hint and 8 July advanced.
Home and Continue had separate targets. Reopening after the ending restored
the album.

A later pass caught a home portrait at the waterfall and name buttons
that stayed in place as people moved. Pack `6f97592888e38f37` uses crops
from the two actual album prints. The visible faces and labels move together,
and the shutter checks the final order.

### Pixel art

The 480 × 480 round captures show the caption and uncovered picture in the
same frame. The falls camera now shows an outdoor portrait. The globe keeps
its projection while the local map uses pixel relief. The whale choices
remain visible beneath the three tails. The simulator uses the same packed
RGB565 strips as the board.

![Island cover, Iceland, globe, rescue, route, camera, whale dates and ending](captain-native.png)

The [repeatable simulator route](captain-native.txt) uses 160 × 160 touch
coordinates. Run `make island-card` to check both chapters through the ending
and the local event queue. The simulator also installed the 30,345,130-byte
pack on an empty simulated card. Hardware transfer speed was not measured.
