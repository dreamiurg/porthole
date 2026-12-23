# One More Night

This folder is the browser-first adventure. Open index.html directly or run
`node pack.mjs` to build a single offline file. Run `node --test test.mjs`.
There is no firmware registration or device save migration in this version.
Use [the session review](../../docs/one-more-night/telemetry.md) for release
preparation. The local rehearsal exercises the native queue. Keep its
`tools/bench.js` out of the packed demo. A view code is a stable scene ID
and page index. Retest the review when adding a new action or page.

For a local input trace run `node playtest.mjs` after packing. Pass a port
to resume at the same browser origin. Reload after repacking. Only the
loopback playtest page records gestures. Close that tab to stop recording.
Keep personal recordings in the ignored output directory. Public playtest
evidence uses only simulated players in clean browser profiles.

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
Test both crossings
and both photo routes, including reload during a puzzle, before calling it done.

The static illustrated portraits never move. The scenery sheets have two
square illustrations each. The transparent companion sheet has four still
portraits. Keep the lettering and touch targets separate from the scenery.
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
