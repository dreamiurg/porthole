# The Wrong Island on the round console

## Swiping the ducks

Pack `b262ccd8e881868c` holds the pictures of `79daefd6f9d84da3` unchanged.
Three harbour messages moved off the log's heading, and message positions are
part of `LAYOUT`, so only the index is new. The upgrade from
`79daefd6f9d84da3` transfers 35,698 bytes.

A tester who was not told how the ducks move tried taps, swipes, drags and
slips on the pond in the [playtest](swipe/playtest.md). Each one moved the
family or lit the arrows.

The family then swims its lane in 205 to 520 ms and picks up each duckling as
the mother reaches it. Those she has found swim close around her. They used to
wait in the reeds along the bottom, which look like the nest, so a player could
think they were home already. After the last move everyone rests in the nest for
2.5 seconds before the page turns, long enough for a slow reader. The save holds the end of the lane as soon as the
move is made, so leaving or falling asleep in the middle loses nothing. A page
opened on a finished rescue shows the nest again, then turns. Neither show sends
an event. A touch ends the swim or the rest and does nothing else, but a swipe
made during a swim still counts as the next move. Touches in the first 400 ms of
the rest are ignored, because a tap meant for the swim can land just after it. With reduced motion the
browser moves the family at once and keeps the rest in the nest.

![Picking up a duckling on the way, one move from the nest, and everyone home](swipe/swim.png)

A burst of taps in one spot counts as one. Home sits under the book button, and a
tap on a picture takes the words off it, so these answer only after an 800 ms pause
there. Bringing the words back needs no such pause.

## Playtest fixes

![The ferry, the globe, a full picture, a message and a date, before (top) and after](bugfixes.png)

Pack `79daefd6f9d84da3` keeps every page of `6f97592888e38f37` except where a
source picture changed: the portraits, the whale tile, the edge of the road map
and one date. Only the changed pixels were taken from a new capture, so lettering
matches the earlier release. Sparkle frames leave out the cells behind a portrait.
The upgrade from `d3577d0766a92cbd` transfers 2,470,408 bytes.

An independent simulator tester played Portugal to the end as Nils, an
eight-year-old who taps twice and drags past the end of things. The sunrise
slider followed the finger and settled on the nearest stop, a double tap never
skipped a photo and the comparison handle could be picked up at both ends.
Another played Iceland as Mira, a seven-year-old who tries wrong answers first.
Long spins left no old map around the buttons and no picture ended above the glass.
Mira found two messages over the pictures to compare and sparkles on a coat at
the harbour. All three were moved and checked again. A second wrong date in the
harbour log now gets an answer.

Both played beta 0.49.38 again with the released files. The listed bugs were gone,
except that two messages in the harbour log hide its heading for a moment. That
waits for the next picture update. Saves made in 0.49.37 opened on the same page.
Mira found that a relaxed double tap (about 250 ms) still turned two pages in
Iceland, and once left the game from The End. Oki, a seven-year-old who taps
twice at everything, then doubled each tap of both routes on the simulator. A
second tap could also undo a choice, such as the binoculars or the camera's clock,
which was fixed and checked in the same frames. Both games now ignore a second tap
in the same place for 450 ms after a page or a choice changes or a picture closes,
and 600 ms after a photo. Pressing Back twice still goes back twice.

## Compact pack and prediction

The ISL3 test build `d3577d0766a92cbd` repacks the released ISL2 capture
`6f97592888e38f37`. Size falls from 30,345,130 to 24,195,264 bytes, including
the directory (124,096 to 35,710 bytes). Three native decode sweeps compared all
470 pages including previews, touch maps and motion, with sequential visits,
complete read-ahead and shuffled visits with interrupted or incorrect predictions.
All 272,468,456 decoded bytes per sweep matched.

The simulator replayed [Portugal](native-direct.txt) and [Iceland](captain-native.txt)
through the launcher on both formats. We counted payload bytes requested by
`island_read` during page loads and separately during idle prefetch. The table
includes the cold cover on each route. The baseline is the 0.49.34 behavior.

| Route | Baseline foreground | New code on ISL2 | New code on ISL3 | Total including idle, baseline → ISL3 |
| --- | ---: | ---: | ---: | ---: |
| Portugal | 3,845,768 | 2,351,069 | 2,221,775 | 11,197,888 → 10,278,211 |
| Iceland | 10,251,032 | 2,126,723 | 1,671,301 | 21,108,341 → 18,983,463 |

Excluding the covers, 129 of 185 transitions needed no foreground reads
on either format, up from one. Speculation increased total bytes on the
old format by 3.1% and 2.4% respectively. The compact format can cause more
nonsequential reads. Measure timing on physical cards before drawing latency
conclusions.

An independent simulator tester used the [opening replay](prefetch-taps.txt)
with the compact pack, including a wrong country, quick Back taps, detours and
a return to the story in both chapters. Pictures and buttons stayed together.
Some rapid repeat taps were ignored. Normal taps worked.

## Page turns

![Begin and the invitation before, during and after a press](press.png)

On simulator build `4b9f4eee`, an independent tester played as Mira, a
seven-year-old reader, using only the round display to find Island and
reach the tile shop. The [touch trace](press.txt) replays with the same
pack as the three routes below. A fresh run matched all 47 snapshots.

Mira tried Sand Jar first, returned home and found Island. Sliding off
Begin canceled the press. Holding near its edge opened the story once
on lift. The postcard and its button responded together. Back returned
one step and a second quick tap did not skip the invitation. Dragging
the plane did nothing, but Fly was clear. The whale sign led to the
shop even after skimming the letter. A separate visual review found both
pressed buttons readable and stable inside the circle. The full picture
after Begin gives way to the invitation after 1.25 seconds.

Across 178 page loads on the three recorded routes, excluding opening
covers, the median fell from 12 to 2 compressed block reads and from
154,796 to 2,913 bytes. The 90th percentile fell from 371,270 to 216,512
bytes. These counters measure payload requested during synchronous loads
against 0.49.25, not physical sectors or elapsed time. Including covers
and speculative reads, total payload rose from 33,151,481 to 34,893,961
bytes. Fast taps and detours can still require a full read.

The same routes produced identical save records and telemetry. Of 9,477
frames, only the 341 with press feedback changed. With shading disabled
all frames matched. The pack and save format are unchanged.

## Picture verification

![Download and verification on the round display](verification.png)

The [first-install route](install.txt) leaves during saving and again at 51%
of checking. Reopening starts a clean download. The completed left bar stays
lit while the right bar follows bytes checked on disk. The cover opens on
success. Reopening offline with the same card skips setup.

An independent player acting as Kit, a fluent seven-year-old reader, tried a
wrong launcher icon, a double tap and a drag off Home before leaving and
returning. A single bar dropping from 97% to 13% briefly looked like a restart.
A separate visual review found that keeping the first bar filled resolved
that ambiguity. On host build `36dce373` the independent retest reached
Begin after leaving both phases at 51%. A fresh replay matched all 48 frames.
Labels and both bars fit the circle. The art pack is unchanged.

## First install and the Lisbon street

![Saving pictures, title, street introduction, tram at the foot of the stairs, open shop and artist](first-install.png)

The simulator used the [released pictures](https://github.com/dreamiurg/porthole/releases/tag/island-pack-f40a9bbc6a3d5694).
The HTTPS download matched the 11,001,943-byte pack used to build the game.
The installer saved that response to a blank FAT32 disk image. The local event
queue recorded `card.1` → `arrival.0` via `download` and an exit with five stamps.
With the source disconnected a fresh process opened straight to the cover.
Physical card writes and the board’s Wi-Fi connection still need a device run.

| Artifact | SHA-256 |
| --- | --- |
| Host snap | `1a508e88f7f2c925c442d7470435819c1b2c70e48852e5e3eb5920870567d671` |
| Card file | `f40a9bbc6a3d5694d066bbf152928460fac5e51f36e975b33c84f8592cfcd760` |
| Application binary | `0301784a729ba65b9021c68f9f129fc933d53c6cd0a8b852fe4b0178e80487e4` |

The first-install build used 7,452,640 bytes of one 8,323,072-byte slot. Static
internal RAM uses 92,200 of 98,304 bytes.

An independent tester played as Pip, a fictional seven-year-old reader.
The first pass used the round display and ordinary taps, with no source
or walkthrough. The brief was to find Island, try leaving during setup,
explore a detour, and solve the first puzzle. The early Horta detour
mentioned a letter the player had never seen. It now lets the player
start the story before the letter appears.

On a targeted retest, Pip [left during setup](install.txt) at 28%, reopened
Island, then [played offline](street.txt). Run the first script with
`PORTHOLE_ISLAND_SD` pointing to an empty directory and `PORTHOLE_ISLAND_SOURCE`
pointing to the release file. Run the second in a fresh simulator directory
with the same card and the source unset.

The tram runs across the lower street on two parallel rails with a clear
sidewalk above. From the street and the tram the doorway shows the same
clear path, with a workbench on the left. A tap at (127, 68) used to miss
the door during the introduction. That tap, the tram view (119, 64),
the threshold (134, 95) and the whale sign (111, 58) all opened the studio.
Back returned to the previous view. Pip solved the tiles by turning and
swapping them.

All three full routes below reached 5/5 again. The updated traces follow
the relocated whale sign and test the open door on return. The ferry
route no longer needs the second tap after reaching the door.

## Earlier console port

The gallery and build measurements below describe the original port.

![Nine screens from the native simulator](native.png)

The tested revision is the console change containing this report, based on
`c2c4fc25`. These are SHA-256 digests of the local builds used here.

| Artifact | SHA-256 |
| --- | --- |
| Host snap | `d5d9c5562bde9b58e1c854d32a0eddaf8390dde284a9fa8cc208c0b032c80a3b` |
| Card file | `98c50d7a7d633cbaa087e4cc3e0b7aea73c0f391071bed44ce286182163680b7` |
| Application binary | `14ddd289fb822111066894e6b650909c5522ae16d102a9e180e4431fe95e8a86` |

A subsequent host rebuild (SHA-256
`49b11069d70d5670f388efa0da2d6c1a1e43b18182541acc21d537e5045e9048`)
reproduced all 130 first-play bitmaps and the session summary byte for byte.

## Play from the launcher

Three independent agents used fictional, fluent English readers new to this
game. Each started with an empty trip on the same synthetic profile fixture
in a separate simulator directory. They saw only 480 × 480 frames, chose
touches and waits, and got no solution, source, internal state or shortcuts.
These are simulated perspectives. The waits do not measure reading speed.

1. **Fern, 7**, curious, impatient with instructions, sometimes taps off
   center. “Find the game via the visible launcher, play to the end. You
   have NO background, tips, source or assistance, only what you see on
   the round screen. Try plausible wrong turns, a few misses, off-centre
   touches, recovery, judge boredom/story/interaction as well as correctness.”
   Explored the globe before starting and went straight to Horta. Got 5/5.
   A tap on the striped awning before Explore did nothing. The paint pots
   and yellow counter invited touches that went unanswered. These were
   material control problems. The awning now enters the hotel, the pots
   and counter apply paint, and the prompt says “Swipe the wall”.
   Replayed those touches on the revised controls.
2. **Robin, 8**, patient reader, likes side trips, uneven drag precision.
   “From the launcher find and complete the native round console game Island
   (The Wrong Island). Try to follow the story's first suggested travel
   destination, try a detour, leave to launcher mid-puzzle and resume, try
   plausible imperfect touches like tapping on illustrated clues and props,
   inspect writing/image coherence.” The arrangement survived Back and Home
   (033–038). Took the ferry, visited the wall early and recovered from
   incorrect photos and a wrong view. “Slide the yellow button” prompted
   a drag on Use the camera (082–085). The new line gives the actions in
   order. Reached the gift, journal and launcher (124–147).
3. **Kit, 7**, follows pictures, eager to get past the reading. “Find and
   complete Island (The Wrong Island) from the launcher on a round console.
   You see only what appears on-screen, no source or other information. You
   enjoy boats, follow visual clues, react like a first-timer and make
   plausible imprecise taps and detours. When you first see something to
   photograph, describe what to tap and where before trying, using only what
   you see. Play through to the end then leave via screen controls.”

The independent continuity critic could retell the goal from a sequence of
55 frames. The star merged into spray on the moving tail, a required visual
cue for the boat route. Enlarged the fluke, moved the spray clear and made
the optional boat trip distinct from the required sunrise photo. The critic
passed the revised six-frame sequence. Kit then identified the star and
shutter before touching either one in the final build.

| Decision | Visible evidence and outcome in [Kit's run](native-first.txt) |
| --- | --- |
| Begin or explore | 004–011. Found Island, spun the globe, inspected a country and returned. The tram detour was also reversible. |
| Rebuild the clue | 040–051. Used the whale thumbnail, six turns and three swaps. Chose Pico, revisited the map and took the ferry. The direct route can skip Pico. |
| Take the optional photo | 074–078. Pointed out the star near (125,230) and tapped (138,242). Tapped the shutter at (221,409). Both worked first try. |
| Find the required view | 087–094. Opened the camera before sliding. Captured sunrise first try. Both photo routes use the same journal stamp. |
| Paint and identify the port | 100–104. A pot tap and three swipes completed all nine sections. 112–114. Matched the awning and mountain to Horta. |
| Deliver and leave | 116–129. Dad received the gift. Journal showed 5/5. Backpack and Home returned to the launcher. |

The boat was the strongest moment. Two minor uncertainties remain. Two
readers found the opening long before the first puzzle. The postcard and
invitation establish the trip, so check early departures before shortening
them. Kit expected the red pot to select red. It filled a blue section.
The wall follows a fixed design and the next swipes succeeded. Watch for
repeated taps or abandonment before changing the painting controls.

## Reproduce locally

[Build the matching card](../../README.md#the-wrong-island) first. From
`apps/porthole`, use a fresh directory for each script. The first records
130 frames in `$run/build/host`. The other two omit screenshots.

```sh
app="$PWD"
for route in first direct ferry; do
  run=$(mktemp -d)
  mkdir -p "$run/build/host"
  (cd "$run" && PORTHOLE_ISLAND_PACK="$app/build/host/island.bin" \
    "$app/build/host/snap" --script "$app/docs/one-more-night/native-$route.txt") \
    > "$run/sim.log"
  grep '^{' "$run/sim.log" | node games/one-more-night/tools/review.mjs
done
```

All three traces replayed in fresh processes with the final card and build.
The scripts use the simulator's touch grid, a dummy telemetry destination
and a local batch drain. No upload runs. The [session reader](telemetry.md)
found consecutive visits in each run.

- First play yielded steps 0–54 ending in Home and 5/5.
- [Direct](native-direct.txt) yielded steps 0–64, including a canceled
  drag, 18 turns, three swaps, two wrong shutters, one wrong view and full
  recovery to 5/5. A separate reviewer could reconstruct those attempts
  from events alone on an earlier iteration.
- [Ferry](native-ferry.txt) left at 1/5 with tiles unfinished, resumed at
  the puzzle, completed both photos and exited at 5/5. Two opens yielded
  63 visits. A missing close after a power cut stays unknown across profiles.

An additional replay check reused Kit's script through frame 045 (two
swaps, two turns, 1/5). Open Backpack → Replay story, use the gestures
after 011 through 021, then Backpack → Home. Reopen Island. The four
tiles match 045. Start Replay story again, use the gestures after 011
through 125 and check the temporary 5/5 journal. Backpack → End replay
returns to 045. Leave via Home and reopen again. All three returned
screens matched the original pixel for pixel. The queued events show
the replay restoring 1/5 and the next open resuming tiles at 1/5.

A separate 60-view queue test restored 153 records including shell events
after simulated restart, using 20,990 bytes of a 32 KiB ring. Enough offline
backlog can still evict older events. Anonymous, Off, demo and absent queues
suppress chapter details. Host tests also cover missing, mismatched and
damaged card data, retry, suspend, resume and replay without replacing a save.

## Device budget and limits

The original 7,443,056-byte binary fits one 8,323,072-byte update slot. Even the
14 original WebP files total 6,633,622 bytes against 880,016 spare. Keep
both update slots and the save partitions. Static internal RAM uses
92,192 of the project's 98,304-byte budget. The 152-byte save lives in
`island` in NVS2. Four profiles and a rewrite leave 203 entries there.

For 179 panels, storing compressed whole pictures with duplicate removal
took 18,262,379 bytes. Sharing compressed 480 × 48 strips and storing
sparse motion cut this to 11,210,055 bytes, including touch maps. The
pictures retain 480 × 480 detail after conversion to the display's RGB565.
The globe, dynamic lettering and moving water are drawn separately.
Compare the [browser plates](playtest.md) with the gallery above. Globe
labels and counters differ slightly in width. The console includes Home.

The page-turn build uses 7,458,048 bytes in the update slot and 92,216
bytes of static internal RAM. With this pack, the calculated album budget
including read-ahead is about 2.33 MB, excluding display buffers, filesystem
and runtime. Up to 921,600 bytes of that are optional and released on
suspend. An optional 8 KiB DMA buffer is returned on close or recall.
Verify peak memory, card latency, touch,
sleep and remount, and event delivery on hardware. This review covers
the native simulator, the standalone HTML and a successful firmware build.
The shared WebAssembly launcher omits Island until a page gives it pictures.

## Browser emulator

Build with `make web`. A page gives the game its pictures in one of two ways,
both set in Emscripten's `preRun`:

- **Piece by piece.** Cut the joined pack (the index, Portugal and Iceland in
  order) into 65,536-byte files named `0.bin`, `1.bin` and so on, and set
  `Module.ENV.PORTHOLE_ISLAND_ART` to the folder's address. `porthole-web.json`
  in each release names the pack, its parts and the piece size. Nothing is
  fetched until the game opens. The scene on show comes first, then about four
  scenes ahead in story order. Pieces stay in the tab's memory.
- **As one file.** Write the joined pack to `/island.bin` with
  `Module.FS.writeFile` and set `Module.ENV.PORTHOLE_ISLAND_PACK` to that path.

Either way the shell loads the same chapters and touch maps as the board.
After the guest starts, a page can send `do app island` through `web_cmd`.
Without either variable, boot still shows the regular games.

A picture that has not arrived never holds the story
([playtest](web-stream-playtest.md)). After 350 ms the scene
shows its text and buttons and the picture fills in. If nothing on the scene
can be tapped yet, a loading card with the way home shows instead. A failed
piece is asked for again every two seconds. After ten seconds the card says
"No internet yet", and the story goes on by itself once the piece is here. On a board every read finishes
before it returns, so none of this happens there.

![The game opening on a 1 Mbit/s line: loading, text and buttons, the whole picture](web-stream.png)

Before copying the guest's game save from memory, send `checkpoint` to flush
the last input. Only a browser with Island's pictures starts without the
default guest's break. No device settings or save formats change.

![Direct player in a browser, Portugal and Iceland](web-player.png)

On a WebAssembly build from `1d66bfd6` with the virtual card change and
pack `d3577d0766a92cbd`, a separate tester played as Kit, an eight-year-old
first-time reader. The goal was to explore from a link and find a second
place. At 800 × 800, Begin (475,670) led to Lisbon. A reload kept the letter.
Kit tried the wrong country, spun the globe and found the way back. The gap
between buttons did nothing and a double tap opened Iceland once. The café
briefly looked familiar until the postcard explained the connection.
On a fresh visit Kit tapped (447,667), doubled (370,654), opened the bag
(611,194), chose Iceland (398,468), began (432,664) and viewed the mail
(283,681). Reload returned to the postcard. Neither chapter needed a profile
or a trip through the launcher.

An early reload could bring back the previous chapter during the normal
five-second write interval. With the checkpoint, the tester reloaded
about 230 ms after tapping (355,665) and kept the Lisbon postcard.
Reloading Iceland's mail and switching back to Portugal before another
reload also restored the correct scene. A 17-minute simulated session
kept the adventure open.
