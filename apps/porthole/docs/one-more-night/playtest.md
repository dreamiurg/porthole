# The Wrong Island | Round browser playtest

The entire game fits on a single 480 × 480 round display. Open the packed
file in a fresh browser profile to start. Run `node pack.mjs` in
`apps/porthole/games/one-more-night` to reproduce `build/The-Wrong-Island.html`.
The browser chapter has its own opening screen and local save.

Base revision `68444966`. The SHA-256 of the final HTML, including all art, is
`5000ccaec15cb923f4364a9b5900dee4b89a21ed47f5c0b56da015807bd0e5ed`.
The served file and the standalone build were identical.

[Opening](opening.png) · [Letter](letter.png) · [Alfama](alfama.png) · [Tile panel](tiles.png) · [Boat](whale.png) · [Balcony](balcony.png) · [Comparison on a phone](phone-compare.png) · [Journal](complete.png)

## Independent play

An independent agent used a fresh, isolated Chromium profile with touch at
480 × 480. All decisions came from inspecting the rendered game. The
simulated player had no source, walkthrough, debug controls or staged save.
There was no physical-device or real-child test.

### First-play brief

> Persona: Alex, 9, fluent fast English reader, curious about places, likes visual puzzles and dry humour, can read paragraphs but dislikes waiting, sometimes taps imprecisely.
>
> From its opening screen discover the goal unaided, play a full natural run, try detours and plausible mistakes, near misses, holds/drags, back, reload and restart. Judge comprehension, visual quality, whether EVERYTHING is inside the round display and easily tapped, boredom, perceived blockers and recovery. Make decisions from rendered screenshots, using only ordinary clicks/taps/keys and browser reload. No hidden state, staged saves, scripted bot, DOM queries for solutions, or debug.

### Builds and follow-up checks

The [input log](inputs.txt) records the observed actions in order. Frame IDs
are capture numbers. Tap and drag coordinates use the top left as origin.
Durations are in milliseconds. This log documents the sessions across builds.

| Frames | HTML digest prefix | Scope |
| --- | --- | --- |
| 000–002 | `253af94983` | Opening screen and menu |
| 003–073 | `f2ff0b9b24` | Reload before Begin. Blind trip through Madalena, the balcony and the boat |
| 074–111 | `abd8469e66` | Reload with earned progress. Wall, return trip, deductions, 5/5 and restart |
| 112–186 | `5000ccaec15c` | Fresh trip from Begin to 5/5 on the final build |
| 187–226 | `5000ccaec15c` | Supplementary input checks in a new session |

> Please reload on your next natural break so that you can check the updated spacing and credit the build accordingly.
>
> Besides finishing your playthrough, please verify the wall label and pin in Horta, return to the streets in Alfama from the café, tapping the painted blue door at 402,289, and whole solved tile result on this new version, from progress you earned or replay after reset.
>
> For the controls gate, please complete a fresh natural journey after reset through 5/5 on the revised build (e.g. via a different viewpoint). Reuse the pending door and café checks there.
>
> Updated the photo comparison drag positions, made room for the finished painting, and Map notes → Resume the journey should return to the interrupted gameplay directly. Include these in your fresh revised full journey.
>
> Please check a quick deliberate double tap on a plausible in-game target in the final build and report what happened. Did the last mural brush carry through transition before release?

### What the player saw

Inês’s request to find the window gave Alex a reason to study the print
and look for the whale in Alfama. Exploring the café and tram was worthwhile.
The two ports made the first wrong turn interesting. Madalena offered a
deckhand, a clue and a short crossing. The matching star made sense once the
blue tiles were assembled. A wrong photograph was cheap to retry. At the
workshop, a wrong island and the idea that the whale proves the location
both earned explanations. The ferry's direction made the second argument
stronger. Alex wanted to follow the Iceland letter. The journal at 5/5
was the natural stopping point on frame 106. The only reported tedium was
repeating the street introduction. The story allowed reading at full speed.

On the fresh trip Alex went directly to [Horta](horta.png), tried the
wall first and got a useful hint about finding the star. Three vertical
brush strokes finished the [mural](mural.png). The divider followed the
finger across the two photographs in both directions. The Iceland letter
and the completed journal on frame 186 closed the second trip.

| Input or interruption | Observed outcome |
| --- | --- |
| Edge taps, drag off Open the letter, 820 ms hold (004–010) | The missed taps and drag gave no accidental step. The hold advanced one page. |
| Reload after turning tiles (037) | The partial picture survived. |
| Early shutter (057) | A prompt pointed to the sun slider. Dusk revealed the whale. |
| Cancel and confirm restart (107–112) | Cancel preserved the trip. Confirm returned to Begin. |
| Open the atlas mid-puzzle (128–134) | Resume returned to the same two oriented tiles. |
| Reload the camera (154–155) | The current focus reset. The location and discoveries survived. |
| Drag across the mural (162–164) and the divider (174–176) | The last stroke revealed the whole mural. The comparison handle remained reachable at both ends. |
| Double tap Begin and Open the letter (187–191) | Two taps 90–95 ms apart advanced two pages. Back restored the skipped introduction. The reader controls the pace without a delay between pages. |
| Double tap the tiles (197, 200, 201) | Each pair turned its tile twice. |
| Carry the last stroke onto Continue with the mouse (222–226) | The completed mural appeared while the mouse was down. Releasing over Continue left it in place. A new tap advanced the story. |

The upper buttons touch the decorative corners of the solved panel.
All four flowers, the whale and the waves remain visible. There was no
forced process termination or physical multitouch test.

### Findings and retest

| Observation | Change and evidence |
| --- | --- |
| Leaving a café or the tram replayed the street text. Tapping the blue door at (402, 289) missed on frame 027. | Returning locally keeps the exploration screen. The label and painted door both respond. Frames 121–122 show the direct return and successful door tap. |
| The suitcase took a tap to identify. | A clearer handle distinguishes it from the back arrow. How to play also explains what it opens. |
| Continue hid the bottom of the solved tiles on frame 040. The wall marker covered the pin in Horta on 053. The completed mural lost a strip of waves on 081. | The tile control moved above the panel (139), the wall label moved left (147–148) and the mural action moved down (164). |
| A tile could spin backwards when going from west back to north. | Each tap now advances a quarter turn. The save retains the four orientations. |
| Resume in map notes used to stop at the menu. A malformed saved page index could lock the help panel. | Resume unwinds navigation to the interrupted story. Frames 128–134 return to the partially solved tiles. A rule test covers extreme invalid page indices. |
| The photo handle drifted away from the finger. | The handle travels with the touch. At the ends the last strip of the picture moves past the handle so either photo can fill the circle. |

## Additional browser checks

These are separate from the independent play. Two scripted journeys used
the final offline HTML with mouse input in Chromium at 480 × 480 and
touch-enabled WebKit at 390 × 844. Both reached 5/5 with no HTTP requests
or page errors.

1. Visit both ports before the letter, including the harbour, and return
   to Lisbon. Open the letter, examine the print, visit the café and shop.
2. Turn the upper left tile once and reload. Interrupt the puzzle with
   Atlas and Resume via the globe and again via the Atlantic notes.
   Turn upper left twice, upper right once, lower left twice, lower right
   three times. Read the diary.
3. Go via the deckhand in Madalena and board the boat in Chromium. Try
   the wrong tail and focus on the star. In WebKit go straight to Horta
   and the hotel, press the shutter early and then slide to dusk.
4. Paint one section, reload and finish the wall. Compare the prints at
   the workshop. Check the divider at x = 160, 240, 320 and both stops.
   Try the wrong port and evidence, close the case and open the Iceland
   letter. Reload the journal and revisit the mural.
5. In Chromium take the second photograph and switch between the two
   prints. In both engines cancel a restart and then confirm a new trip.

A separate layout audit used prepared states for 118 views in each engine.
It measured text lines and control rectangles, checked overlaps and found
a maximum corner radius of 234.8 px against the 240 px limit. Every measured
button and input was at least 72 × 66 in native coordinates.

The opening screen was also checked in both engines at 1280 × 720, 320 × 568,
480 × 480 and 812 × 375, with and without reduced motion. The pages did
not scroll. Beyond the one-pixel antialiasing edge, every outside pixel
was black. Corner taps stayed on the title. Frames half a second apart
differed with motion enabled and matched with reduced motion.

These checks cover the browser build. They do not establish memory use,
frame rate, SD access, or touch behaviour on the board.
