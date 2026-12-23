# One More Night

This folder is the browser-first adventure. Open index.html directly or run
`node pack.mjs` to build a single offline file. Run `node --test test.mjs`.
There is no firmware registration or device save migration in this version.

Write short, natural English for fluent first and third graders. Give each
screen one idea. Keep the clue visible when the player needs it and let
the puzzles carry the challenge. A detour is a playable trip. No timers or
lost discoveries. Keep chapter writing and stable place IDs in the chapter
file, and screen controls in the player. Only the player writes the local save.
The browser shows only the 480 × 480 round display, scaled to the shorter
viewport dimension. Leave the outside black. Keep every glyph, control,
instruction and touch area inside the circle, including menus, feedback and
the journal. Give every scene a way back. Test both crossings
and both photo routes, including reload during a puzzle, before calling it done.

The static illustrated portraits never move. The scenery sheets have two
square illustrations each. The transparent companion sheet has four still
portraits. Keep the lettering and touch targets separate from the scenery.
Tile order and angles are both indexed by slot and travel together on swap.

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
`progress` counts milestones. Keep old IDs readable across chapter changes.
`pack.mjs` embeds local scripts from the HTML and WebP sheets from the CSS.
