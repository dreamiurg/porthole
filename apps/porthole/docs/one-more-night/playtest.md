# The Wrong Island | Picture clues and whale tiles

Run `node pack.mjs` in `apps/porthole/games/one-more-night` and open
`build/The-Wrong-Island.html`. The browser adventure starts at its own
[title](opening.png). The entire display is a 480 × 480 circle.

Base revision `77ff757c`. The final HTML and served copy had SHA-256
`f9b26b350170072977d5d9a13a857fbb96d6e3d41d85104f2645dd5bc93917a9`.

[Letter](letter.png) · [Alfama](alfama.png) · [Workshop](tiles.png) · [Ferry](ferry.png) · [Horta](horta.png) · [Whale](whale.png) · [Balcony](balcony.png) · [Mural](mural.png) · [Windows](windows.png) · [Journal](complete.png) · [Globe](ukraine.png)

## Independent play

An independent playtester simulated Sam, a seven-year-old fluent reader,
in a new Chromium profile with touch at 480 × 480. The initial trip was
source-free. Decisions came from the pictures and words on the display,
starting with the suitcase and Atlas. There was no prepared save.
The [input log](inputs.txt) records observed actions, including misses,
with frame numbers, coordinates from the top left and capture delays.
Only the first encounter tests discovery without previous knowledge.

| Frames | HTML digest prefix | Path |
| --- | --- | --- |
| 001–073 | `3276ec98331c` | First play, tram detour, both ports before the workshop, whale tiles, deckhand and ferry |
| 074–104 | `3bcb868a6757` | Reload in Horta, boat, painting, incorrect window, correction and Iceland letter |
| 105–120 | `3bcb868a6757` | Restart, hold across a screen change, tram and return |
| 121–190 | `f9b26b350170` | Reload, start over, final fresh journey |
| 191–203 | `f9b26b350170` | Restart and release outside the tile board |

## What worked and what changed

Sam took the tram first. The word Pico on the old print was enough to
prompt a journey to the wrong island before visiting the shop. The trip
remained playable. Horta explained what was missing and offered a direct
ride back to Lisbon. The traveller stayed recognizable with a map, a rain
jacket and a camera. The ferry joke landed after a long detour.
The deckhand still speaks offscreen. The dialogue names the speaker
and the skipper recognizes the flag on the boat. No search for an
unmarked person or inventory item is required.

The first risk of giving up came with [the apparently complete tile puzzle](early-attempt.png)
at frames 054–055. The flowers lined up but the waves ran vertically. Swapping
and turning the bottom pair solved it at 061. The final panel puts a tiny
completed whale beside the gestures so the child can check the waves.
There is no timer or penalty. The boat let Sam retry after choosing a
spotted tail. Back in Lisbon, the stripe hint after picking the wrong
window made the second choice understandable (099–101). Sam’s first voluntary
stopping point was the Iceland letter and the full journal (102–104).
Nightfall over the completed mural was the most satisfying reward. The café
and the other photo route gave Sam reasons to return.

On the final run Sam started at Begin (124), used the journal to find
the shop, reopened the puzzle from the menu (137) and solved it at 150.
The reference made the direction of the waves clear. Sam sailed with
the flag, opened the boat by tapping the cabin, then backed out and used
the sunset slider on the balcony (157–168). The last brush stroke passed
over Continue again without pressing it (180–182). Sam picked the matching
view on the first try and reached the full journal at 190.

The short request, recognisable faces and immediately comparable pictures
gave Sam a goal without having to remember several clues at once. The
swaps, camera and painting each required a different action. The workshop
was the only point where the first trip stalled. In a replay the newly
visible model supported independent checking without giving away the
sequence of moves. A fast double tap can still skip a line, including the
opening joke. Back recovers the page. Keeping two deliberate taps distinct
also lets a quick reader move on.

The direct balcony route went from 28 reading cards and 563 words to 14
cards and 181 words. This counts story text through the Iceland letter
without optional stops, captions, buttons or map notes. Eugene appears
on 10 of the 14 cards. The diary is optional. The two pictured windows
stay below the original print while the player decides.

## Touches, detours and interruptions

| Probe | Result |
| --- | --- |
| Double tap (008), scenery (009–010) and held tap (012–013) | A quick pair advanced two pages. A hold advanced once. The full illustration stays still when the wallet is tapped. Its book button returns to reading. |
| Painted tram and door (016–018, 033–034, 116–117) | The blue door worked on the town screen. The tram front missed, then opened at the original point after its target grew. |
| Hold Explore, Enter, Escape, release (029–032, 111–114) | The release used to resume the trip through the new menu. It now leaves the menu open until another tap. |
| Drag, cancel, swap, reload, back and cancel restart (035–049) | Cancellation left the puzzle alone. The position and angle changes survived the interruptions. |
| Boat cabin and deckhand (067–076, 156–160) | Taking the flag also boards the ferry. The button now says “Take flag & sail”. An offset tap at (381, 347) missed the original cabin. The same point now opens the boat. |
| Last painting stroke (085–095) | Releasing over Continue left the completed mural on screen. It needed a fresh tap. |
| Drag off the board (200–203) | The top left tile returned to the same place and angle after release at (63, 242). All four tile interiors were unchanged. |
| Journal lead (129–137) | Opening the workshop from the journal used to leave a stale menu in history. Resume now returns to the puzzle. |

## Additional checks

- Chromium at 480 × 480 and WebKit at 390 × 844 each completed the
  standalone file with visible controls. The trips covered early travel,
  both ways to finish the puzzle (last move a swap or a turn), reloading
  after a swap, both crossings and camera routes, an early shutter press,
  reloading a partial mural, the [photo divider](phone-compare.png), a wrong
  guess, the collection, a return to the wall and both restart choices.
- In a separate persistent Chromium profile, turn one tile in the packed
  build from `77ff757c`, close the process, replace the file at the same
  path and relaunch. The old position and angle survived. Solve the puzzle,
  leave for the balcony, close and relaunch again. The balcony reopened
  with two discoveries. This tested normal shutdown. A forced kill and
  clearing site data were outside the test.
- On the globe, focus the map, press Right four times and Up twice.
  In both engines, taps at Kyiv, Sevastopol, Simferopol, Kerch, Yalta,
  Donetsk and Luhansk all showed Ukraine and the same highlight, including
  Crimea. Unnamed ground at 40° E, 56° N stayed unselected. Poland still
  responded. Unit tests also check the source raster, ocean, ambiguous
  coastal taps and opposite map edges.
- A separate layout audit with prepared saves checked 86 views per engine.
  The furthest text or control corner was 234.8 px from the centre. Each
  button and input measured at least 72 × 66. At 1280 × 720, 320 × 568, 480 × 480
  and 812 × 375 the title stayed inside the circle. The rest stayed black
  beyond the antialiased edge. Corner taps did nothing. Frames half a second
  apart changed with motion enabled and matched with reduced motion.

This is browser evidence from one simulated first grader. There was no
separate third-grade session, physical device test or playtest with children.

## Dispatch and revisions

The local URL and installation paths are shortened for portability.

> You are the independent first-play playtester requested by repo AGENTS. Use ONLY the packed playable demo The-Wrong-Island.html (build 3276ec98331c), via isolated headless Playwright Chromium at 480×480 with touch. New context. No code inspection, README, other tests, hints, hidden state, test hooks, DOM queries or scripted bot. Inspect screenshots after every action. Your only write area is output/playwright/young-blind under workdir [worktree], use full workdir on exec. Standalone Playwright available via require('playwright'). Use your own process (not user's open tab). Escalate the command for the isolated browser if needed. Save exact dispatch brief, per-frame inputs, and screenshots in your folder. No git edits. Persona: Sam, 7, fluent multilingual first grader who likes visual puzzles and jokes but loses track of stories with many steps. Quick reader, impatient with long explanations, taps imprecisely. Discover the goal without help and play to a natural ending, try detours, plausible mistakes, back and restart/cancel. Judge whether the current picture and short lines are enough, character presence and recognizability, engagement and first voluntary stopping point. Test offset taps, quick double taps, prolonged press, drag and cancellation, a carried touch over a transition, and a reload mid-puzzle. Use ordinary touch or mouse gestures, keys and reload only. Report blockers or suggestions promptly, then a short report with frame numbers after you finish. Preserve progress if a retest is needed. Please proceed efficiently.

After the held tap, missed tram and tile confusion, the follow-up requested a repeat with the revised controls.

> Please reload at the next natural break (tell me frame) to get 3bcb868a6757. Finish your current run. Then please do a fresh normal journey after reset to 5/5 via a different route on the revised build. Include the earlier hold/Enter/Escape/release, tram front and tile/waves checks. Try Journal → Tile shop, and Resume after opening the menu at the puzzle. Please confirm which build you are on. No need to chase tiny scenic details, focus on comprehension, control and progression issues.

The next two dispatches added the cabin and departure checks, then requested a fresh run when those fixes were available.

> I’m expanding the touch area on the painted red cabin and clarifying that the flag choice boards the ferry. Please continue with the current fresh run. These will be local changes to those 2 targets only. When updated I'll ask for a reload at a natural stopping point and a focused recheck of those targets on one of the return trips.
>
> Final build f9b26b350170 is now served. Please reload now, record the frame, then test the two revised targets as part of a complete fresh normal run from Begin to 5/5 on f9b26b350170 (confirm restart). Include your planned balcony route, tapping the painted red cabin that missed earlier and backing out. Keep the existing evidence for other unchanged controls and avoid unnecessary retries. Please report practical findings and the end frames. You can batch known ordinary navigation if each frame is still captured and checked.

One last check isolated a release outside the puzzle after the natural ending.

> Thank you. As a final focused input probe, please check dragging off a target before release (drop a tile away from the puzzle without changing its position or angle), using a clean restart after your natural stopping point. Please record the frame range and outcome then return your assessment. No more full runs needed.
