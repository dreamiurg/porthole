# The Wrong Island

Island is game 21 on the launcher. The board and native simulator share the same
[chapter packs](../../README.md#the-wrong-island). The browser game runs
independently. Unless noted, paths and commands here start in
[the game directory](../../games/one-more-night/).

## Free exploration

The board, host simulator and WebAssembly emulator share Explore. The
standalone JavaScript story below remains the source of the printed pages.
The six stops borrow the clean illustration layer without consuming a story
preview. No pack layout or download changes. The first three clues show a
detail. The next two start with a riddle. A hint or two misses frame the
answer. Each location offers a six-piece postcard in any order. A solved
card changes the next shuffle. Bonus crops advance with the player, even
offline. No calendar, streak or expiry.

Save v3 adds a passport before the checksum. Each stop keeps the photo
and puzzle counts and the current permutation. Both previous formats open
with an empty passport. Back returns to the page that opened the excursion.
Relaunching resumes the story. See the [playtest](free-play/README.md).

## The browser game

Open `index.html` or build a single offline file with
`node pack.mjs`. Run `node --test test.mjs` for the browser rules.
Use [the session review](telemetry.md) to check
the first session through the native queue. Keep the browser rehearsal's
`tools/bench.js` out of the packed demo. A view code is a stable scene ID
and page index. Retest the review when adding a new action or page.

For a local input trace run `node playtest.mjs` after packing. Pass a port
to resume at the same browser origin. Reload after repacking. Only the
loopback playtest page records gestures. Close that tab to stop recording.
Keep personal recordings in the ignored output directory. Public playtest
evidence uses only simulated players in clean browser profiles.

## Reading and touch

Write short, natural English for fluent first and third graders. Give each
screen one idea. Keep the clue visible when the player needs it and let
the puzzles carry the challenge. A detour is a playable trip. No timers or
lost discoveries. Keep chapter writing and stable place IDs in the chapter
file, and screen controls in the player. Only the player writes the local save.
The browser shows only the 480 × 480 round display, scaled to the shorter
viewport dimension. Leave the outside black. Keep every glyph, control,
instruction and touch area inside the circle, including menus, feedback and
the journal. Keep the browser's normal arrow. Never signal an action by
hover or a cursor change. A background tap briefly lights up the
objects in place. Only an object or a button advances the story.
Give every scene a way back.
Test both crossings and both photo routes, including reload during a puzzle.

## Board and native simulator

Keep scene IDs in `tools/cards.mjs` append-only. Update `trip.cpp` alongside
`chapter.js` and test the route with both saved and new clues. Keep the
versioned `Save` in `game.h` compatible with earlier profiles. Replay uses a
temporary trip. The save stays on the board in the `island` namespace.

Regenerate IDs with `node tools/pack-card.mjs --header` and the globe with
`node tools/globe.mjs`. From the app directory run `make island-card`.
It compiles the browser's panels, authored hit areas and moving scenery,
then plays a recorded route against the pack and checks the queued events.
The packer only requests local files. The board decodes RGB565 strips on
scene changes and runs the globe, puzzles and controls in C++.

### Releasing the art pack

Run these commands from `apps/porthole/` after building the [local art
pack](../../README.md#building-a-local-art-pack). Keep the previous combined
download from `island-pack-f40a9bbc6a3d5694` as the first upgrade source.

```sh
node games/one-more-night/tools/chapter-packs.mjs --compact /path/to/previous/island.bin
make snap run-test_island_install
build/host/test_island_install build/host/island-compact.bin
ISLAND_VERIFY="$PWD/build/host/island-compact.bin" node --test games/one-more-night/tools/test-review.mjs
```

The adapter reads the ISL2 capture and produces an ISL3 index and independent
chapter files. It also records the exact original capture ID and part IDs, so
a card that already has the same art can open it offline. To reproduce an
older ISL2 release, omit `--compact` and use `island.bin` and `island-parts/`.
Both commands replace the local firmware pins. To repack published pictures
without changing any content, start with the exact published ISL2 capture.

Letters depend on the fonts of the machine that captures. Install Trebuchet MS,
capture once before and once after the change on the same machine, and take
only the pages that differ. Every other page keeps its published bytes, or
players download almost everything again and the lettering changes. No page
in Georgia (the letters) should be recaptured without that font.

When only the wording or position of a message changes, `LAYOUT` changes
but no picture does. Skip the capture. Join the published index and chapters
in order as `build/host/island.bin` and pass `--restamp` in place of
`--compact`. Only the index gets a new file, so a card with those pictures
downloads about 36 KB. Give it the same previous downloads as the last
release, and check that every other file keeps its name. First compare
`pages` from `tools/north-pages.mjs` before and after the change. If they
differ, a picture may have changed and needs a new capture.

When adding another chapter, extend the page boundaries in `split`,
`directory` and the call to `compact`. Pass previous combined downloads (including `6f97592888e38f37`) and
previous chapter data files as additional arguments. Omit standalone indexes.
Cards hold the chapter files, so pass those of the latest release under their published names.
Retain bases that players can upgrade from. Skipping a base means a larger
download for those cards.

Use `PORTHOLE_ISLAND_PACK` for a single local file, or set
`PORTHOLE_ISLAND_SD` to a scratch card directory and `PORTHOLE_ISLAND_SOURCE`
to the new release directory. Check offline fallback to the original joined
file and split files, including a damaged compact index alongside valid old art.

Publish only the printed files in
`build/host/island-compact-parts/` as a separate non-latest prerelease under the printed
tag. Keep earlier tags intact. Compare every downloaded file with its local
copy and run the [platform checks](../../../../platform/asset-packs.md)
before committing the generated `os/island_parts.h` for release.

### Compact art and idle reads

The header preserves the layout ID and CRC. The directory stores one end
offset and one 16-bit metadata field per stream. Each page uses 22 16-bit IDs,
with zero for an absent layer. Sorted offsets also give the start and length
of each stream. Only the current and predicted pages need expanded descriptors.

Within a chapter the encoder compares strips at the same screen height.
It samples to find candidates, then compares every byte in each shared span
of 16 pixels. A 180-byte bitmap marks common spans in a 480 by 48 strip.
The remaining pixels come from one independent stream per variant. Each
group must save at least 2 KiB and 25%, with at most 5% extra compressed
input for any single strip. The first two variants flank the common stream
so either pair can be read together. The decoder can reuse the common spans
already on screen.

Idle frames stage a likely next page in PSRAM. The Iceland predictor tries
moves on a copy of the puzzle state and skips ambiguous intermediate choices.
A repeated illustration stays decoded. The controls and motion are decoded
ahead like the pictures. A press replaces the guess: its first frame lights
the button, and the next ones read the page that button opens. Sliding off
brings the guess back. A wrong guess or suspend drops the prediction. See [measurements](native.md#compact-pack-and-prediction).

### Loading on both cores

A page is a list of pieces: ten strips, the touch map, the motion and ten
strips of a second layer. Only one core reads the card. Both unpack what has
arrived, so reading and unpacking overlap. While the player reads, each idle
frame unpacks one piece on one core and reads the next on the other. The
buffer holds two 96 KiB halves, so a piece read ahead survives the next read,
and 46 KiB of scratch for each core to rebuild a strip from its common stream.

### Download playtest

On the native simulator with art ID `6f97592888e38f37`, an independent child
playtester started with an empty simulated card and local release files.
Home at 61% returned to the launcher. Reopening checked completed files,
reached 95% and opened the cover. The tester opened three Portugal pages,
returned to the cover and opened four Iceland pages. No clipping or blocked
controls. [Inputs](parts-taps.txt) and [progress frames](parts.png).
This exercise checks interaction and recovery. Transfer speed depends on
the card and network.

Check the [console evidence](native.md) alongside
the browser references. Exercise missing media and sleep before release.

## Picture and movement checks

The static illustrated portraits never move. The scenery sheets have two
square illustrations each. The transparent companion sheet has four still
portraits. The tram is a separate side view. Keep its wheel contact line,
both rails and the overhead wire aligned on the lower street. Check the full
path to both edges of the circle and the pedestrian’s clearance at both stops.
Keep the lettering and touch targets separate from the scenery.
Tile order and angles are both indexed by slot and travel together on swap.

The browser layers 240 × 240 pixel sprites over the full-color illustrations
on a 480 × 480 display with separate native text. Keep chair, foot, cup and
quay positions anchored on that grid in `street.js`. Check new scenery in
`ambient.js` both before and after the caption moves the crop. A foreground
character inside a destination must lead to that destination. Background
passersby never advance the story. Reduced motion keeps the people still.
Compare a raised and lowered cup, a passing step and an idle pose at 480 px.
Inspect the same scenes with the brief touch highlight. Movement must not
cover a clue, change the save or generate telemetry.

## Planning a longer chapter

Give each leg a discovery worth making, a satisfying place to stop and an
open question the player can pursue right away or on another day. Let the
player use a real feature of a place to solve something, such as matching
a skyline from across a channel. Leave room to explore away from the main
route. An optional discovery can help with a later choice.

For a chapter meant to span sessions, play to a stopping point and close
the game. On return, check whether the picture and journal tell a fresh
reader where they are, what they found and what they could try next.
Keep completed chapters playable. Avoid streaks, forced waits and lost
progress. Test the pace before choosing a chapter length.

## Extending the trip

In `chapter.js`, add a stable key to `places` with the town, region and
[longitude, latitude]. Give it a scene of the same name. A choice targeting
`@town` travels and stamps the journal. A plain scene ID stays at the same
location and supports Back. For new countries, add a regional chart in
`land.js`, its map links in `atlas.js` and its itinerary in `atlasScenes`.
On a globe the map gets the glass. The goal sits at the top edge, one hint or
country name at a time at the bottom edge, and Back and Notes at the sides,
all with 12 px of map between them and the edge. Buttons are built like the
console's own, with a ledge that they sink onto. Hints and names are flat, so
nobody takes them for buttons. A hint that teaches a move leaves once the
player has made it, and comes back after 15 seconds without a touch.

The globe currently charts Portugal as the playable destination. Preserve
the geographic corrections in the map tests when importing new data.
Crimea is part of Ukraine. Areas without names stay plain and unselectable.

Group a quest's scenes together in `scenes`. Give optional detours their own
clue IDs and check the scene both before and after finding each clue.
`follow` records story decisions, `goal` selects the journal lead and
`journalStamps` in `game.js` supplies the milestones. Keep old IDs readable across chapter changes.
`pack.mjs` embeds local scripts from the HTML and WebP sheets from the CSS.
