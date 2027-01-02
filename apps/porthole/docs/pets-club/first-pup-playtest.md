# Choosing the first pup: playtest

Two independent agents each acted a child of 6 on the simulator: reads short words slowly, loves dogs, taps again after
half a second, lands a few pixels off, has never opened Pets Club. This was not a study with children or a test on a
board. The brief: on your own profile, open Pets Club, get a dog you like and get to its home. Each played once unaided,
then tried to break it: ways out and back, double taps at 300 to 600 ms, long presses, sliding off, near misses, power
cuts. Neither had read the code, the design or the other's report.

**Good enough**: no Blocker or Major on the second build (`snap` sha256 `fc4f6b63`, commit `bc233e5`), nor in the same
player's short replay of the final one (`a488b9b4`, commit `9c5482c`), where a double tap on Back from the houses stays
on the name page. The second player
tapped the grey pup in the box, met that same pup in its kennel ("the best moment"), looked through all seven, took the
Corgi home and could retell the goal: open the box, choose a puppy, choose a house, live there together. They would stop
at home, with the dog in it, which is a good place.

![the box, the kennel, the name, home](first-pup/pr.png)

## First build (`snap` sha256 `968e5863`, commit `4f49fe2`)

| Finding | What became of it |
| --- | --- |
| Major: tapping the husky in the box showed the Golden pup. `tap 82 90`, wait 2400, `tap 109 83` | Fixed: the tapped pup is the one on show, and a tap elsewhere shows the Golden one |
| Minor: a second tap on Pick me! typed, erased or changed letters under it. `tap 92 132`, wait 550, twice | Fixed: that spot takes a press only after the page has shown a second |
| Minor: a double tap on Back left the game. `tap 80 12`, wait 550, twice | Fixed the same way |

## Left as it is

- Leaving before a house is chosen starts again at the box. Nothing is saved until then, and it is about five taps.
- Picking the same pup again after going back puts its own name back.
- The name page has no dog and no heading while a name is filled in. The green OK carried both players on. Older than
  this change, and on the list for later.
- House roofs are drawn upside down and most pups' legs vanish in the dark doorway: older, fixed right after
  ([#807](https://github.com/dreamiurg/porthole/issues/807)).
- OK within 400 ms of Pick me! is ignored, as on every page here. A tap or swipe on the dog in the kennel does nothing.

Not covered: sound, real touch, a second profile, evening and night, long or Ukrainian names. The scripted play
`tests/playtests/b2_pets_first_pup.txt` covers a second profile and the double taps.
