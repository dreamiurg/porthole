# Dawn · waking the deer

![Two travelers exploring the valley](pr.png)

[Quests that explain themselves](quests.md) is the spec for the two-player
quests. [River trip](river/README.md), [Mine](mine/README.md) and
[the map](map/README.md) are built
to it.

[Six bell quests](trips/README.md) covers choosing together, the five
encounters beyond the Bakery, and returning with the jobs reversed.

[Runaway bun](bun/README.md) covers the Bakery bell, the two views of
the gates, river controls and recovery after a wrong turn.

[Return playtest](return/README.md) covers the new turns, door controls,
collection counters, Echo notes and final hints. The original tests below
describe the first release.

## Independent emulator play

An independent tester played two fictional children. Pia, 7, is new to the
game, reads short words slowly, taps large pictures and overshoots small
targets. Bo, 9, reads labels, knows adventure games and tends to rush ahead
and oversteer. Neither wants to wait for instructions. The first pass was
source-free. Later passes benefited from experience with the game.

The initial brief was “Pretend to be two early readers, Pia 7 and Bo 9
(rushing), grade one/three. Your entire game brief is ‘Find Dawn on the
launcher, explore together and wake the deer.’ Use ordinary visible controls,
one board touch one tilt, separate and reunite, try wrong turns, imperfect
taps, boredom, map, woods, house, exits, rejoin.”

The revised brief was “Play Dawn again. Wake the deer together starting at
the launcher. Try a wrong turn and recover. Check if you can agree on a goal,
open the map and read a tale. After the ending, rejoin and go home.”
Two tilt players tested joint steering. The first run had drifted into two
different objectives, so this pass asked about agreement and picking up
again after a distraction. The final checks also probed imprecise input,
separation and recovery. No destination sequence was supplied.

The focused retest brief after the full walk was “Visit Bakery, walk the
fox closely across to the right of the mole, check both map dots, swap
positions and check again, and try leaving/reopening the map.” Include a
short Back tap, canceled holds, a held touch across a transition, a double
tap and imprecise map taps. This pass targeted the two visual fixes after
the full walk. The final follow-up asked for “checking the near-exact overlap,
crossing either way and leaving Map.” The controls and progression did not change.

### Setup and input records

Built with `make snap` in `apps/porthole`. Start two instances of
`build/host/snap --serve --fresh` by absolute path in separate empty
directories containing `build/host`. Use local UDP. The only fixtures are
`do profile Pia 7` and `do profile Bo 9`. Play through the launcher.
The following files record the attempts including wrong turns. Each hash
is the SHA-256 of the local executable. The final build uses the chapter
changes on top of `03289fae`.

| Pass | Executable | Result |
| --- | --- | --- |
| [First look](firstlook.txt) | `66f00fdebe0cc9cc245900a48fa619c3a2539e87275545a5add200da9b0d8c2c` | Mixed controls, two light hunts, [split in Lodge](first-split.png). Lost the story goal. |
| [Reunion](reunion.txt) | `b1b080a3a0ee4fbf00f4738f3535c933908ac51d750ea6c6ceacca25e459512f` | Two tilt players agreed on a goal and reached Ruins with two bells. [Earlier map](early-map.png). |
| [Daybreak](daybreak.txt) | `835f67e213b7c95d4e1bb4436beeb4de32c9ec6e843050df35ec51d3e182df68` | Six bells and the three pairs of marks. [First win](first-win.png). |
| [Morning](morning.txt) | `f84697bdfe4e0516ba682ade598e8fc16f00b55b9910f87451830ef4e0e2568e` | Full replay with brighter map marker. [Grove](finale2-p.png), [win](finale7-p.png), [rejoined](rejoined-map-p.png), [home](launcher-home-p.png). |
| [Markers](markers.txt) | `81f0dbf5c625658fa256a8be7aaf4241732fb781a538e23c52057c5b1e6f8b9d` | Marker order, short Back hint and interruptions. |
| [Dots](dots.txt) | `13adc536a52090a24aaae833b5e2953b5e2f0f877b9a251a0fbb6309267608d7` | Final map replay after matching the positions of overlapping characters. |

Read comma-separated operations in order. `p` sends to Pia, `b` to Bo and
`a` to both, Pia first. The remainder is a serve command. Coordinates are on
the 160 × 160 grid. Tilt is in milli-g. `t N` advances N pairs of `tick 33`
commands with a 1 ms pause per pair. `s name` requests both RGB frames.
`quit` ends a run. UDP delivery can vary. These are observations from play,
not deterministic test fixtures.

## Findings and changes

- **Major, competing directions.** In the Bakery, advance one map to Lights
  and compare both boards. The two stars had different goals. One could hide
  behind Map or Back. Both players now change the same quest. The star avoids
  those controls. A dotted route around obstacles helps when a direct line
  hits a wall. A player can still read the local tale independently.
- **Major, unclear progress.** Two completed hunts looked like a fraction
  of a single task. The map now separates local finds from the selected
  quest and names the deer goal. The title and grip screen explain the first
  walk. Local stories give a reason to pause and look around.
- **Minor, map legibility.** Arrive at a door together and open Map. A single
  apparent marker made it hard to check where the other player was. The
  markers now separate at close range. A review caught the reversed case
  when the fox passes to the right. Both dots now keep their left-to-right
  order. The regression test checks that both fills are equally visible.
  In Markers, the [map](swappedmap-p.png) could still reverse that order
  relative to the field when both stood almost on the same spot. The final
  [map](final-map.png) uses the same fox-left convention as the
  [field](final-field.png) at that distance.
- **Minor, leaving.** After rejoining, repeated [quick taps](backquick-p.png)
  on Back produced a fading ring and left the game running. The same ring
  now accompanies a [“Hold to exit” hint](hint-p.png). A 600 ms hold exits.
  Tapping Back to close Map can briefly show the same reminder. This is
  acceptable because the next hold exits and a tap keeps both players safe.

The first natural stop came after finding all four lights in each of two
houses. More searches then felt similar. On the story run, Pia would have stopped
after the fourth bell at the Mine exit. Bo wanted to finish. Play continued
for coverage. Getting around the river and crossing Heights rewarded looking
for a new route. Echo repeated the gem hunt from Mine in this build.
The return playtest covers the replacement. The final paired marks change the task from gathering
to coordinating. A bell, a family reunion or one area of lights can each
finish a short walk. The map and story still reward a more confident reader.
The pictures, thread and star do most of the steering work. The tester
and coordinator accept this build. Both players could recover from missing
the bell, tell which hero to move and reunite at the bridge. The detours
and shared finish sustained the older persona's interest. For the younger
one, the option to leave with a bell and come back matters.

### Gesture and interruption checks

| Input or interruption | Observed result |
| --- | --- |
| Tap a different launcher icon, back out, try again | First look reached Dawn without an app shortcut. |
| Split and tilt past a target, stop one player, regroup | [Pia](river3-p.png) and [Bo](river3-b.png) saw the same bridge, different local arrows and “Come closer”. The pair reunited and collected the nuts. |
| Overshoot the first bell | In Morning, `bell-1` missed. Adjusting one player and approaching together worked at `recovered-bell1`. |
| Change objectives on either board, read a tale, go back | The [map](woods-map-p.png) kept the same goal. Reading was local. Closing Map returned to walking. |
| One player dismisses the win first | [Split win](splitwin-b.png) kept the other celebration. Choosing Tap again reached Hollow with seven area marks including the deer. |
| Hold Back on one board, then leave | One board returned to the picker and the other [offered to pair again](leaveone-b.png). Both returned to the launcher. |
| Cross in the Bakery and reopen Map | [Starting order](beforemap-p.png), [fox right](right-close-p.png) and [map](right-close-map-p.png), [fox left](left-close-p.png) and [map](left-close-map-p.png). |
| Tap near the map edge and quickly double tap | At (112, 35) Map opened. At (108, 36) the player walked. A quick double tap left one map open. |
| Start holding Back, slide off early and lift | Both attempts kept Map open. |
| Walk away from a stationary player | At the [limit](wait-for-bo-p.png) the arrow still identified the local character. The second player could [catch up](reunited-p.png). |
| Carry a held Back into the picker and release | [No extra action](after-back-p.png). Picking Tap on both boards [resumed the Bakery](back-in-p.png). |

## Pixel art

Dawn uses its own 32-color palette on a 160 × 160 grid at 3×. The independent
art pass compared grayscale frames and native and enlarged crops of the
Village, Bakery, Woods, map, lake and grove. The local arrow, two character
silhouettes and different grove symbols held up. The original map dots
differed by only 1.9 L*. Light blue with a dark border raised the difference
to 38.4 L* on both Village and Echo maps, above the 15 target. All 166 frames
from the separate full collection run passed `tools/pixel_audit.py`.

## Separate engineering checks

Two emulators in a keyboard preview reached the thread limit with opposite
inputs on the same keyboard, regrouped and walked into the Bakery. After a
process restart and a switch to mixed controls, the pair resumed in the
Bakery on safe ground. The preview uses local save directories.

A state-aware, in-memory pair exercised all five goals in Tap mode. From
empty books the deer woke after 8 min 29 s of simulated time. At 66 min 9 s
the pair had crossed 86 doors and both saves held 192 finds and 12 delivered
letters. These timings describe one scripted path. They do not predict how
long a child will play. The host tests separately check a silent return
channel, a delayed last snapshot, save merging, route connectivity, diagonal
scrolling at tile boundaries and telemetry levels.

No real children, radio hardware, natural hand tremor, physical screen,
multi-day retention or live analytics were tested.
