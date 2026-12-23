# Dawn on a return visit

![The bell, a moving note, the last catch, six bells, the crossing and the ending](pr.png)

## What the players tried

The [first release](../README.md) has the original source-free playtest and
fixture setup. These were return visits. The coordinator played both a
two-tilt story route and a mixed Tap and Tilt detour for lights, treasure and
mail. The story used sections of the earlier Morning inputs with manual
navigation between them. A separate tester played through the launcher
without reading the implementation.

The independent tester again played Pia, 7, a slow reader who taps pictures
and misses small targets, and Bo, 9, an experienced reader who rushes ahead
and oversteers. Both prefer playing to reading or waiting. The brief was
“Explore together again, try following the star without checking Map all
the time, get distracted and try the optional hunts, overshoot, rush apart
then come back. Check how you know where to go and what you caught and
whether you want to keep playing.” Coverage included the first bell,
the Woods, a bad tap and stopping and rejoining. After the first session
was interrupted, the tester repeated the task with only one pair active.
A visual pass checked the arrow and star at the ends of the thread.
As that run stopped in Woods, the tester also got a longer brief for Echo
and the ending. “Wake the deer together. Try a wrong turn, use the thread
and work out how to return from a doorway. Keep playing past the point you
would want to stop, then leave the game.”

## Findings and retests

![The original door loop, disappearing tally and confusing wait prompt](before.png)

| Input or interruption | What happened and what changed |
| --- | --- |
| Keep tilting north at the east end of Heights | On the original build the rooms alternated four times in 63 frames. Now the same lean is ignored toward the return door. In [the walk](deer.txt), 84 frames north left both players [inside Echo](echo-d-p.png). The [door test](door.png) also worked in reverse. Bo waited at the entrance, Pia followed and [stayed in Heights](backheld-p.png). Leveling and tilting again deliberately entered [Echo](held-echo-p.png). |
| Try to follow a star through a shelf | The old direction went straight through walls. The new guide follows the map around obstacles. Cutting diagonally across an exit briefly caused a loop at Ruins during development. The star-only Tap test now reaches Hollow with six bells and the supplies. |
| Split across the bridge or a rock | [Fox](river3-p.png) and [mole](river3-b.png) share the same bridge. The rope holds without dragging a partner. When terrain blocks the way the hint changes to [Go around](ne2-b.png). Near the top the local arrow moves below the hero. The [first](curve-p.png) and [second](curve-b.png) screens keep both heroes visible. The star can sit behind one of them at the limit. It [reappears](curve2-b.png) as the pair moves closer. |
| Touch a window or shelf and recover | [Tap a path](shelf-p.png) let the tester choose a spot on the floor. The star showed turns around the Bakery shelves. |
| Catch two lights and open Map | Previously the map counted complete areas and read 0/12. It now shows [2/48](dot-p.png). The same rule gives [4/48](complete-p.png) after three boxes and a shared treasure. Closing Map no longer prompts the player to exit. |
| Pass an unrelated treasure | The nearby chest used to interrupt both players' light hunt. Prompts now respect the selected goal. Pickups name the item. A [finished bell](bell4-p.png) has a check instead of a second gold star. |
| Visit Mine and then Echo | The second gem hunt repeated the first. Echo now has [drifting notes](nextnote3-p.png) to [catch with the thread](thirdnote-p.png). After overshooting one, the pair turned back and [caught it](n1touch-p.png). The same three save bits still count. |
| Cross at the last marks | Waiting is appropriate on the approach. The [diagonal crossing](crossagain-p.png) now names the next mark. Both players got [the ending](awake2-b.png). |
| Stop and rejoin from the title | [Back offered a hint](exit-help-p.png), a [hold ended the walk](exit-p.png), and two Tap players [resumed in Woods](retained-p.png) with one discovery and one bell. Both [returned to the launcher](home-p.png). This tested rejoining during a session. |

### Canceling a press

The returning tester's next brief was to inspect Map, change their mind
about leaving, try again and get home. In the [first attempt](drag-before.txt)
Pia held Back for nine ticks, dragged onto the path and lifted. This canceled
the exit but sent the fox [to the Bakery door](drag-before.png). The game
was steering by the finger's current position even if it started on a button.

In the [retest](gestures.txt) Pia slid off [Back](cancelend-p.png) and
[Map](mapdragend-p.png). Both heroes stayed put. A new tap on the same
path [moved the fox](overthere-p.png). Both players could double-tap Map
and Back safely. A hold starting ten ticks after Map opened was too early
for the new screen. A fresh tap worked. Holding Back through the transition
and lifting over Tap left [the picker open](overlift-p.png). The pair
rejoined, missed the door, found honey, saw [1/16](bothsee-p.png) and
returned to the launcher. In a separate [Tilt check](edge.txt) Bo slid
three pixels off the edge of Map and [steered left](steered-b.png)
without reopening Map or resetting his grip.

### A second pair on the same computer

Two pairs running in the same four-port loopback group could interrupt
each other. This check used four fresh processes.

1. Pair the first two in the Village, then pause their ticks.
2. Pair the second two and advance just that pair by 4,500 frames.
3. Resume the first pair for 135 frames. Sharing the ports resulted in
   “Pair again”. The active pair could send thousands of broadcasts into
   the paused pair's queues. The party only drains 32 packets per tick.
4. Repeat with `PORTHOLE_SIM_ROOM=7` for both first players, leaving the
   second pair on the default room 0. Both kept playing, including after
   reversing roles for 4,400 frames. The first pair entered the Bakery.

The [comparison](rooms.png) shows the disconnect, both isolated pairs,
entry and the map before and after restarting both processes in a
separate packaged simulator test. With Tap on both, enter the Bakery,
collect honey and hold Back before closing. Reopen both with their save
directories, pair and check Map. The Bakery still had one find.

## Playability and pacing

Choosing a side errand worked. The two players could leave the honey hunt,
sweep the thread over four lights, [open the treasure together](open-p.png) and still
return to the bell. Spreading out to catch something and coming together to
open it gave both players a reason to watch each other. A close miss could
be corrected without losing anything. The directional marker helped identify the local hero.
The small map still rewards the stronger reader.

The tester's first voluntary stopping point was [one nut into Woods](nut1-p.png). Pia had
seen the shape of the hunt and would have packed up. Bo wanted another
treasure. Exit and rejoin continued for coverage. On the longer two-tilt
run, returning to the bridge while still looking for the Woods bell felt
like retracing work. The river crossing and moving notes gave both players
something to do together. The remaining pacing risk
is repeated collecting between bells. The new hunt in Echo varies one
stretch. A scripted completion time cannot establish appeal over several
days. These are simulated perspectives, with no child participants, physical
controls, hardware radio test or live analytics.

## Pixel art

Dawn uses a 160 × 160 grid at 3× with a 32-color palette. The pixel audit
found no off-grid pixels or extra colors in 166 frames from the collection
run and 41 individual screens. At full stretch the local arrow stays clear
of the top controls. The star can hide behind a hero until the pair moves
closer together.

## Evidence

The tested source is the Dawn changes on `a2da03405f92ba53694c6b7125e9bcfbcab532b2`.
The SHA-256 of the game, simulator and host test diff is
`05b39b61ed0c88c9882c1928eba62a24493ef4c7dc4ccb702842054fea3be176`.
Recreate it with the following command from the repository root.

```sh
git diff a2da0340 -- 'apps/porthole/games/dawn/*.cpp' 'apps/porthole/games/dawn/*.h' apps/porthole/host/test_dawn.cpp apps/porthole/host/sim.cpp | shasum -a 256
```

Run two fresh host emulators with the [same setup and command vocabulary](../README.md#setup-and-input-records).
For these traces the harness slept 0.15 ms after each pair of 33 ms ticks.
Only the profile fixtures, ordinary controls and visible frames were used.
These are input logs. UDP timing can change the path.

* Original build `37cf0340f5c25142337fe0687582099111884c747b0a7249957ef3889f02b12a`.
  [Treasure](treasure.txt) is the mixed detour, repeated on the final build.
* Intermediate build `2e0f8aea40d9272e3da0a0e45d6a655dccb30c3f0cc1435bf159dc39b98ccbc5`.
  In [overlapping emulator sessions](overlap.txt), both players saw Pair again
  at the [door](bakery-in-p.png) and later near the [chest](gold-down-p.png).
  They rejoined with their progress. Neither interruption reproduced with
  one pair at a time. The two-pair check above reproduced the interruption.
* Independent mixed run `0d8e8be57862cfa183b7c2c150e5777c2911fbcee5a99bd0cdd1d7935453bec0`.
  The star nearly merged with the mole by the turn toward Woods. That led to
  the final change to marker positions and drawing order.
* Marker retest `901a8a5c417486c3b8b5c1d8b25a62a0bf47d5a90c7e7d85f6eb1e3a935cdc4a`.
  [Return visit](return.txt) and [two-tilt story](deer.txt) were replayed in
  fresh processes. The independent tester accepted the monitored return
  run after inspecting both screens through the split, bell, Woods and
  rejoin. The longer route includes recovery after missing the first bell.
  On the [independent full walk](valley.txt), the tester used the earlier
  movement in sections, tried the door in both directions, then recovered
  from missed fish by eye. After [bell six](lastmap-p.png) the hint at
  an optional bell still suggested [finding hats](hats-p.png).
* Prompt and first cancellation check `cdd14d6f6eb8e9c4bd6af2d572eb629b5c03524c9635f3e67067991f55233d86`.
  The tester checked the route prompt with the same inputs. At the
  optional bell both boards now say [To Hollow](to-hollow.png). In the
  grove [Pia waited on a mark](firstthere-p.png) while [Bo could still
  see his destination](firstthere-b.png). Both [woke the deer](awake-p.png).
  After Bo left first, [Pia kept her result](boout-p.png). Both returned
  to the [launcher](launcherfinal-p.png).
* Final emulator `eda9b1dc9c59de3e738862388e1d9eb8ff14c152cd87dfb402db713164e513b4`.
  The independent tester repeated the gesture checks in simulator room 6.
  The coordinator ran the Tilt edge check and replayed [the full walk](valley.txt)
  in room 5. The ending and return to the launcher matched the previous run.
  A separate state-aware test reached all 192 finds, 12 letters and six
  bells in both saves. It exercised 86 door crossings in 66 minutes of
  simulated time. It did not assess enjoyment.
