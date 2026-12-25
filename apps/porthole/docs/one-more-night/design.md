# The Wrong Island

Island is game 21 on the launcher. The board and native simulator share the same
[chapter packs](../../README.md#the-wrong-island). The browser game runs
independently. Unless noted, paths and commands here start in
[the game directory](../../games/one-more-night/).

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
node games/one-more-night/tools/chapter-packs.mjs /path/to/previous/island.bin
build/host/test_island_install build/host/island.bin
```

The adapter reads ISL2 strip offsets and puts the index and each chapter in
separate files. When adding another chapter, extend the page boundaries in
`split`. Pass previous combined downloads (including `6f97592888e38f37`) and
previous chapter data files as additional arguments. Omit standalone indexes.
Retain bases that players can upgrade from. Skipping a base means a larger
download for those cards.

Commit the generated `os/island_parts.h`. Publish only the printed files in
`build/host/island-parts/` as a separate non-latest prerelease under the printed
tag. Keep earlier tags intact. Compare every downloaded file with its local
copy and run the [platform checks](../../../../platform/asset-packs.md)
before releasing firmware.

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
The globe currently charts Portugal as the playable destination. Preserve
the geographic corrections in the map tests when importing new data.
Crimea is part of Ukraine. Areas without names stay plain and unselectable.

Group a quest's scenes together in `scenes`. Give optional detours their own
clue IDs and check the scene both before and after finding each clue.
`follow` records story decisions, `goal` selects the journal lead and
`journalStamps` in `game.js` supplies the milestones. Keep old IDs readable across chapter changes.
`pack.mjs` embeds local scripts from the HTML and WebP sheets from the CSS.
