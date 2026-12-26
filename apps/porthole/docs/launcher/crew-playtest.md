# Crew and game picker playtest

**Ready.** Both earlier findings passed retest. An independent agent played the 480×480 simulator through visible
controls, first without source or coaching, then again on the updated build. No children or hardware took part.

## Player brief

> Rowan, 8, reads short English labels and numbers, knows touch games but is new to this device. Gets impatient after a sentence, taps approximately and sometimes holds too long. Pick your own look, find your playtime and stars, try a game that catches your eye and return to the starting screen. Try mistakes and see if you can recover. Come back later and see what stayed. Separately, as a parent on a new device, find settings before creating the first player and then make one.

The retest kept the same goals and added the earlier page timing, a canceled settings hold and a held exit
from Invisible Life. These were checks after ordinary play. The second pass used prior experience.

## What Rowan saw

The sail looked playable but did nothing. The dog with my name lit up when pressed, then reappeared among the
games at sunset. My rule was to tap my face for my things, the pictures around it for games, the house to
leave a game and the arrow to go back. Only the time ranges needed much reading.

I tried the die and the color dots. The check mark and matching scarf made each choice easy to undo.
On first play I saved a purple octopus. On retest I picked a parrot with a blue scarf. The rainbow jar caught
my eye. Choosing the matching colors and dragging made waves in the sand. Seeing my new face back on the boat
was my first natural stopping point. No clipped labels or obscured exits stood out on any of the four pages.

## Findings and retest

- **Minor, resolved.** On page four, tapping previous at (60,140), waiting 360 ms after release and tapping
  (55,138) left me on page three. I pressed (118,103) expecting Sand Jar and opened Kaleidoscope. Home and a
  slower retry recovered. The same inputs now reached [page two](crew-second.png) and opened Sand Jar. Two forward
  turns with 320 ms gaps worked. An immediate double tap turned only one page.
- **Nit, resolved.** Setup originally told me to hold the gear for five seconds even when a tap worked.
  The hold showed little progress. The [new hint](crew-hint.png) matched the result. As a parent I chose My kids,
  skipped Wi-Fi and a code, set 30 minutes and tapped the [gear before creating anyone](crew-empty.png).
  Settings opened. I returned and created Mila, age seven, with a purple scarf and no code.

## Mistakes and interruptions on the updated build

| Probe | What happened |
| --- | --- |
| Slide from Tess to Rowan, from a game to the center, or off Save | No selection or save. Back discarded the preview. |
| Tap either side of the scarf gap at (104,112) and (107,113) | Cyan then purple. |
| Double Back from brightness, press again immediately after Save or Home and hold | Each changed screens only once. |
| Return after 48 seconds and switch players | Tess had zero time. [Rowan's Log](crew-laterlog.png) showed 5 seconds in all three ranges and zero stars. |
| With a child profile, tap the gear, then hold and slide off after 3.2 seconds | A tap said “For grown-ups.” [Gold bars](crew-mid.png) grew, then cleared on cancellation. A fresh five-second hold opened Settings. |
| In Invisible Life, [press Home](crew-exitdown.png) at (79,11) during Chip bag | Page three appeared while held. [Release](crew-released.png) stayed there, including after another 640 ms. A separate Back reached crew. |
| Restart each process with its own saves | [Rowan's parrot](crew-child-restart.png) and Mila's fox both persisted. |

## Builds and replay

The first pass used `be8eae41`. The retest used `60077db7`.

- First pass `7fd283276bc9ee52b625debbad713ddd32445f1f45242d397b78bd696a42b006`
- Retest `62cd07524cea58effd1290754f525e95d2ac8dc32ca39e1afe74635c63267e0e`

Start `snap --serve` in separate fresh folders containing an empty `build/host/` for [child.txt](crew-child.txt)
and [parent.txt](crew-parent.txt). The child fixture was `do profile Rowan 8`, `do profile Tess 6`, `do reboot`,
`tick 600`. The parent had no fixture. An initial attempt without the save folder showed the opening question,
keyboard and a save error before any crew screens. Adding that directory corrected setup.

Send the lines in order. Read one response line per command plus the indicated RGB bytes for each frame.
Coordinates are one third of panel pixels. Both retest traces replayed in new processes with matching RGB bytes
for all 66 child and 24 parent frames. Relaunch in each same folder and send `tick 600` and `frame` for restart.

Game completion, earning stars, PIN setup, networking, tilt calibration and automated checks were outside this pass.

## Final check on `9312393b`

**Ready** on simulator SHA-256 `2ec74ac8309425fe447ab688f5a1d7b6f1cbedfdd4a1f936db8ca1aafe75289b`.
Both earlier traces reproduced all 90 frames and both restart pictures byte for byte. I also played the changed
controls again from the child fixture. A fresh replay of [paging.txt](crew-paging.txt) matched all 36 new frames.

- Next, a tap on the counter at (80,139), then Next after 200 ms reached page three. A further 320 ms and Next
  reached page four. A double tap on Previous moved one page. Dragging from Previous to the counter canceled.
  The original 360 ms repeat still reached page two. A held touch begun immediately on arrival opened nothing.
  A fresh tap opened Sand Jar. Home and Back returned to crew.
- The gold bars grew as I held the gear. Sliding off after 4.48 seconds cleared them. Progress restarted on a
  new hold, which opened Settings after five seconds. Releasing early at 4.56 seconds kept me on crew.


## Design and pixel art

The design puts each player at the center of six games. The first sequence review found the
small book easy to miss. The middle now carries the player's name, “Log” and their stars. A separate critic
followed twelve frames from choosing a player to a game, back to the same page, through a change of scarf
and back to the harbor. The log was clear. The sun was ambiguous in stills. In play it opened brightness
and Back returned to the log. The final build reproduced the same twelve frames.

At 480×480, labels are drawn at panel resolution. The curved title uses two panel pixels per art pixel.
The rest of the background uses three. The ship and enlarged faces have less fine detail than the first
build. This keeps the title legible and leaves room in the update slot. The shared house and arrow have
distinct silhouettes on both indexed and RGB565 screens. The eight Spooky reference frames changed only
inside the 69×70 area around the sign. The dark strip keeps the item label legible in Invisible Life.
The simulator cannot establish how the finer details or touch response feel on the real glass.
