# The Wrong Island | First play and touch controls

For the console port, see [native playtests](native.md). This record covers the browser milestone.

Pack the browser chapter with `node pack.mjs` in
`apps/porthole/games/one-more-night`, open `build/The-Wrong-Island.html`
in a clean profile and start at the [title](opening.png).
The base was `71660d60`. That browser milestone had SHA-256
`93993ca58c8999e0e2b9c141920d08764186c4fc87eec7c957e8f056cde5a09f`.

[First look](portrait.png) · [Introduction](welcome.png) · [Postcard](card.png) · [Invitation](invite.png) · [Flight](flight.png) · [Café before the line](holiday.png) · [Envelope](envelope.png) · [Letter](letter.png) · [Request](favor.png) · [Whale sign](alfama.png) · [Shop](studio.png) · [Photo](clues.png) · [Diary](diary.png) · [Street](street.png) · [Coffee](coffee.png) · [After a miss](highlight.png)

[Tiles](tiles.png) · [Island names](ports.png) · [Deckhand](quay.png) · [Ferry](ferry.png) · [Horta](horta.png) · [Skipper](skipper.png) · [Wrong shot](retry.png) · [Boat](whale.png) · [Balcony](balcony.png) · [Wall](mural.png) · [Windows](windows.png) · [Comparison on a phone](phone-compare.png) · [Gift](gift.png) · [Party](party.png) · [Iceland postcard](north.png)

[Globe](world.png) · [Iceland](iceland.png) · [Ukraine](ukraine.png) · [Menu](menu.png) · [Replay](replay.png) · [Journal](complete.png) · [Reset confirmation](reset.png)

## Setup

Each first play used an independent agent, an isolated Chromium touch profile,
a 480 × 480 display and no saved trip. The players below are fictional. They
saw only screenshots and chose ordinary inputs. A second run by the same
player tested recovery. None of the runs measures a child's attention span
or validates the hardware.

The [input log](inputs.txt) contains only simulated play, grouped by run.
Coordinates are display pixels from the top left. A row names the frame
**after** the gesture. A drag consists of down, move and up. The initial
capture followed a 550 ms wait. Most captures followed 370 ms, moves 170 ms.
An explicit wait uses milliseconds. A double tap used a 75 ms gap unless
specified. The plate names above are selected captures from the same scenes.

## What changed across runs

- **A, first visit, `f9b26b350170`.** The simulated six-year-old checked the
  bag and journal for the letter. The envelope stamp, photo in the book,
  stripes and whale sign all looked usable but did nothing (05, 09, 12, 16).
  At 17 the player was tired of guessing. The wall asked for a swipe while
  dialogue covered it. A separate picture viewer showed the wall without
  allowing any painting (61–68). The player recovered and reached 5/5 at
  91. For drags the first 18 inputs were repeated in a fresh touch runner.
  The new script puts the swipe cue on the working wall and removes the
  separate viewer.
- **B, Robin, `f4827689d48b`, then `95101e6e9579` from 072.** The illustrated
  letter and print worked immediately. A mountain tap unexpectedly left the
  photo at 004. Robin completed the case at 071, reloaded, reviewed the
  journal and tried replay. A double tap skipped the first line at 086.
  A fast stroke missed a middle cell at 159–161. The second journey used
  the balcony and finished at 194. The chapter now checks individual shapes,
  protects consecutive story buttons against double taps and fills between
  sampled paint cells. Replay saves the interrupted trip, including a
  half-finished puzzle. End replay or reload restores it.
- **C, Kit, `bea9b1468cb3`.** The day off made sense before the letter. The
  title menu offered to resume a trip that had not begun. The tram sent Kit
  to the Azores before the shop had explained why (016–023). The early tram now points to the whale sign. The title eventually
  replaced that menu with a direct route to the globe. Kit chose both photo routes, would have stopped at the sunset
  picture (071), then painted the wall and solved the case at 106–109.
- **D, Pip, `d42a750e28c6`.** The player explored the atlas before Begin,
  tapped the envelope and photo directly and read the marked clues. The
  whale sign on the close-up still failed at 024. The sign and the ferry
  now lead straight to their destinations. The tram led Pip back to the
  shop. Four turns on a wave showed how similar the bottom pieces look.
  The [older attempt](early-attempt.png) shows the same trap. The reference
  whale stays visible. Nightfall on the wall was the strongest surprise.
  The stripe clue led to a retry and 5/5 at 106. The final artwork has
  neither persistent outlines nor dotted hints.

- **E, Lou, age seven, `75a061b44357`.** Drawn to pictures, little patience
  for guessing. The envelope worked and the highlights faded. Reload at
  036 on `b851e3ab46fe` kept the diary. Lou tried two tails, took both
  photographs, tried the paint can, then swiped the wall and reached 5/5 by
  119. Rechecks at 120 (`250043c1`) and 136 (`b09081b9`) covered camera
  instructions and the return clue. The text now directs the player to
  the visible whale sign. The normal browser arrow stays visible.
- **F, Jo, age seven, `1129325f`, 000–158.** A picture-first reader
  checked whether the objects and people stayed consistent. The flag
  changed hands offscreen. The café, a conflicting old print and a sudden
  trip to Iceland made the sequence hard to explain. The envelope now
  awaits Eugene at his table. The shop, diary, deckhand, skipper and
  birthday gift have distinct illustrations. The postcard stays on the
  table in Lisbon. Looking east across the channel now leads to sunrise.
  The journal link from a collected postcard once returned to Collection
  (140–146). It now goes to the main journal.
- **G, Sam, age seven, `ca8361bf`.** An impatient reader tried the
  invitation, changing direction mid-touch, returning via Lisbon and
  reordering the tiles. At 063–073 choosing the current port caused Back
  to show the old street introduction. It now returns to the map. The
  player reached 5/5 and voluntarily stopped at 157. After reloading,
  Sam checked the updated global controls, rotating the globe and
  returning from replay with the saved ending intact (162–199,
  `6e07ce00`).
- **H, Max, age eight.** A fluent reader who likes puzzles, explores
  the illustrations and sometimes misses the target. Started on
  `ff7f258a`, resumed at 047 on `d7e05444` and recovered the exact tile
  positions. The diary was the first place Max might have stopped. The
  swap puzzle brought attention back, and catching the whale at sunrise
  was the payoff. Max explained the mountain across the channel and
  finished at 144. The first menu in this run predates the three choices.
  The later menu, globe, Back and reload preserved the ending (145–165).
  On `918cfda6`, two quick taps on New trip no longer erased the save.
  Keep my trip and reload preserved all five stamps (166–169). A deliberate
  restart, rotation, country selection and a full replay followed, with
  5/5 at 263. On `95477bd1`, a tap on Iceland above Portugal now selected
  Iceland (268). The journal returned to the unread invitation and could
  no longer bypass the second letter page (271–296).

- **I, Nell, age seven.** A fluent reader curious about the globe and
  the whale played `1151e76f` without a guide. Spinning Earth and returning
  to Begin worked, but the return label was confusing (000–010). The
  letter and birthday made sense. The diary felt slow at 027. Six turns
  and three swaps solved the picture (030–045). A tap on the plane sent
  Nell back to Lisbon. Pico looked tappable and did nothing (048–060).
  One early shutter each on the boat and at the hotel prompted a useful
  correction. The second swipe completed the wall. The journal reached
  5/5. After Iceland, New trip sounded like another destination (106–116).
  The [session review](telemetry.md) records which observations another
  reviewer could infer from synthetic events alone.
- **I, retest on `a024b8e3`.** Back to title worked before Begin
  (001–003). The plane stayed between the ports. Tapping the island
  names went directly to Madalena on Pico and Horta on Faial (041–047).
  Both cameras, the wall and the gift led back to the full journal
  (053–085). Start over now names the destructive path. Keep my trip
  preserved the completed collection (085–089).
- **J, Nell, streets on `62e4e6e922f7`.** Revisited the three towns with
  normal motion. Tapping the walker lit the three choices. Tapping the
  seated guests opened the café (017–031). The blue door still worked.
  A tap on the striped shirt at (243, 305) opened the sailor with the
  same yellow flag (055–064). A diner under the awning led to the
  balcony. Back returned to the quay. The skipper recognized the flag
  (065–078). The player completed the wall, delivered the gift and
  reached 5/5 at 114. No moving object blocked a control. The short
  walking loop was noticeable during a longer look. Cups in Horta were
  easy to miss. The same visible inputs were replayed on the final
  `93993ca58c89` build after WebP compression and save validation.
  The 115 captures again ended in the same 5/5 journal.

## Art and pacing

A separate visual review of the first sprite pass found a foot on a
planter, the same couple in two towns, a misleading street pin and a
crew label above a bollard. The revised pass moved the Horta guests
to the right table and varied the costumes. The tram label covers the
pin. The sailor now stands on the quay. The reviewer checked the changes
at display size and in close-ups. Both browser engines kept static people
and working targets with reduced motion. Idle animation generated no
game actions.

The direct route through Faial and the hotel has about 355 words in
dialogue and letters. Visiting Pico, the café, the sailor and both camera
locations brings it to about 440. Around 200 precede the tile puzzle.
Check the diary before adding more exposition. A screen replay has fixed
delays, and a simulated reader can reuse moves. Neither gives a child's
reading speed. On hardware, time active play from Begin to the fifth
stamp and to the journal separately, accounting for interruptions and
resumptions. Compare direct and exploratory routes.


## What each route established

| Question | Visible choice or mistake | Evidence and recovery |
| --- | --- | --- |
| Does the trip have a reason? | Open the invitation, then the envelope. Open Journal before reading the request. | H 271–296. The letter stamp waits for page two. Inês stays in Lisbon. |
| Can a detour be undone? | Visit another port before starting, select Lisbon again, or try the chart from the dock. | H 055–071 and the two-engine run. Back recovers the originating chart. |
| Do hands-on clues lead somewhere? | Turn, swap, miss an edge, then reload. | H 034–054. Tiles retain their place and orientation. The star returns in the camera and on the gift. |
| Is the boat required? | Board with a flag or go straight to the balcony. | H 072–104 and the mobile route. The boat has a tip. Both routes need a sunrise shot from the striped balcony. |
| What if the player guesses wrong? | Try the wall early, press the shutter too soon, choose Madalena, then compare. | H 072–104 and 122–138. The correction points to a visible clue. The earned photographs stay collected. |
| Can the ending be lost? | Reload, replay and end replay. Double-tap New trip. | G 158–199 and H 166–171. Deletion needs a separate tap on the opposite side of the confirmation. |

A separate reader examined 63 numbered screens without the script. They
correctly identified Inês's plan, the wrong island and the return to Lisbon.
The review found an unexplained whale hunt, a camera hint across the tails,
a missing star on the gift and an ambiguous time jump. A second blind
reading of the affected sequence passed all four corrections. The first
look at a new illustration lasts 1.25 seconds. An early touch reveals its
caption and leaves the next decision alone. Reduced motion skips the delay.
The Iceland stamp was visible only in that first look on H. The final
build moves the bag clear of the stamp.

## Final play and limits

The full final HTML replayed H 000–144 in order, including the wrong
destination, missed taps, a controlled reload mid-puzzle, two cameras,
a failed comparison and its correction. Waits for a picture included time
for the caption to appear. The journal retained all five stamps and the three towns. A separate Chromium run used normal motion. Both Chromium
and phone-sized WebKit reached the end, checked Back, reload and replay,
and tested deliberate reset after a double tap. A geometry check visited
93 views in each engine and found no clipped controls or text. The
geography check included the Crimean peninsula and mainland Ukraine.
The current 63-frame sequence was recaptured and verified against the
packed file.

Preserve the globe, the delayed discovery of the picture on the wall and
the chance to recover from guessing the wrong island. The diary is still
a pacing risk. The two bottom wave pieces can be hard to distinguish,
and the comparison shows illustrations of the same place from slightly
different positions. Neither prevented solving in these runs. These are
questions for first sessions on the display. No physical device or live
player data was used.

See the [session review](telemetry.md) for the firmware queue rehearsal
and limits on what its summaries can explain.
