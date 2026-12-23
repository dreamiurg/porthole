# The Wrong Island | Browser playtest

## Build and scope

The browser chapter runs independently of the launcher. From
`apps/porthole/games/one-more-night`, run `node pack.mjs` and open
`build/The-Wrong-Island.html`. A fresh browser profile has no saved trip.
Tested on base `b6a3d266` with the game in this change. SHA-256 identifies
the actual HTML, including the scripts, styles and pictures.

| Pass | SHA-256 |
| --- | --- |
| First play | `6a0b84af36a13ef1cae0b6feef7124ca4360116abe2631248c36d7762bad5657` |
| Revised route and photo comparison | `cdd1e0a6abd173f89b8ecc3520855c214ac2b6ffbefa07039a85ea7a5010ea72` |
| Ferry description | `0ce5fb9ecce18e81bc518c86a8a2f331b8fb3811fe70e04590259bd60d84038f` |
| Final photo and divider | `4f840e98b629f62f3c1a876392855769d4159bb5b0ec9ec9f8e08d8bb2d06c15` |

## Independent play

Ellis is a simulated ten-year-old reader interested in visual mysteries and
geography. A separate agent played in Chromium at 1280 × 720 from the opening
page with no walkthrough, source, save fixture or debug controls.

### First play brief

> Persona: Ellis, 10, fast fluent English reader who likes geography and
> visual mysteries, inquisitive, imprecise taps, notices when the game gives
> away an answer or becomes repetitive. Play this standalone browser game
> http://127.0.0.1:8743/The-Wrong-Island.html from first screen to natural
> completion, then test replay/exit. No source code, hidden state, prior docs
> with solutions, DOM scripting for decisions, shortcuts, debug, staged
> progress or bots. Only visible inputs through isolated Playwright Chromium
> (no Chrome profile).
>
> Inspect rendered frames/visible text as you go, try detours, near misses,
> wrong choices, feedback, reload. Judge pacing, enjoyment, navigation,
> comprehension and visual quality, give concrete issues.

### Revisions to the brief

> From the start, check the pre-letter detour, both islands, recovery and
> a normal successful run, one camera angle (choosing either route to solve
> is deliberate), 'Compare the prints' including dragging, and the finale.
> No source or scripted bot.

> Please continue the same full pass then specifically revisit the ferry
> and its exit using a fresh load of 0ce5fb9ec, and save one screenshot of
> that copy.

> New success/keepsake photo renders the actual balcony view without baked
> red shutter, the comparison knob stays inside the circle, the mountain
> prompt asks about the outline. Please verify these affected views and
> exits on this final HTML with ordinary clicks only, inspecting actual frames.
> You may use progress earned earlier, or replay naturally.

### What the player did

Ellis picked Brazil on the globe before spinning back to Portugal. The
unopened-letter detour exposed the first issue below. The journal led back
to the case. A tap on the café awning missed safely, a tap beside the marker
worked. The extra tart paid off in the last line. Ellis turned a tile, reloaded,
finished the panel, followed the ferry clue to Madalena and took the pennant.
The first photo was wrong. Refocusing on the star succeeded, then two swipes
filled the mural. The change from day to lamplight rewarded the effort.

At the shop Ellis compared the prints, chose the wrong island and tried
to use the whale as proof. The reply about the whale swimming to either
shore explained why the ferry mattered. The 5/5 ending was a natural
stopping point. Ellis opened the Iceland letter, revisited the mural,
cancelled a restart, then deliberately began again.

In a fresh profile the second pass went to Madalena, Horta and the wall
before returning to Lisbon for the letter. It then went straight from the
workshop via the atlas to the hotel. Dragging the pictured sun did nothing.
The early shutter hint helped Ellis spot the slider at the top. Dusk,
a photograph, paint by button, drag and taps, and comparison in both
directions led to a second 5/5 finish. The pictures carried the tile,
camera and painting tasks. Reading the field notes mattered for the final
deduction. Neither route required waiting for an animation or repeating
the journey after an error.

## Findings

1. An immediate trip through Atlas, Portugal, Azores and Madalena assumed the
   player knew about the photo. Horta referred to a character the player had
   never met. Both ports now support sightseeing before the letter. The ferry
   and harbour stay open. Returning to Lisbon restores the unopened letter.
2. On the first trip the skipper route gave no explanation of the window.
   The skipper now identifies the distinctive awning. Either vantage point
   is sufficient. Returning for the second earns a second photo.
3. The workshop offered to compare prints but showed one picture. The player
   can now slide a divider between the old print and their shot. The position
   of the right answer varies across the two deductions.
4. The first touch on mobile could shift the mural under the player's finger
   as the counter appeared. It starts at zero and reserves space from entry.
5. The ferry text described a reflection absent from the art. The final line
   points out the cloud running around the mountain.
6. The old balcony result included a painted shutter that looked tappable.
   The saved image now shows the camera view without controls. The divider
   handle stays inside the circle at both extremes and the prompt asks
   about the matching outline rather than an exact position.

On the last build Ellis took the ferry, returned to Lisbon for the workshop,
followed the diary to the balcony, checked the saved picture in the journal,
finished the wall and moved the divider to each end. Returning to the pin
and explaining the crossing led to the [completed case](complete.png).

## Additional browser checks

Separate scripted runs of the final offline file used ordinary inputs in
Chromium at 1320 × 860 and touch-enabled WebKit at 390 × 844. Neither made
HTTP requests. These steps describe the coverage and contain spoilers.

1. Visit both ports before opening the letter, including the harbour. Return
   to Lisbon. Read the letter, inspect the print and visit the café and shop.
2. Turn the upper left tile once and reload. Turn upper left twice, upper right
   once, lower left twice and lower right three times. Read the diary.
3. On desktop, travel via Madalena, take the deckhand's pennant and board
   the boat. Try the wrong tail, then focus on the star. On mobile, travel
   directly to Horta, try taking a picture too early, then slide to dusk.
4. Paint one section, reload and complete the wall. Return to the workshop.
   Slide the divider, try the wrong port and wrong evidence, then solve
   the case and read the next letter. Reload the journal and revisit the wall.
5. On desktop, take the other photo and switch between both journal prints.
   In both browsers cancel a restart, then confirm a fresh trip.

[Touch layout and comparison](phone-compare.png) · [Hotel at dusk](balcony.png) · [Saved print](whale.png)

The browser's reading panel extends beyond the round illustration. These
passes do not establish memory use, load time or touch behaviour on the board.
