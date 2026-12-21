# Rally first race: independent black-box playtest

Emulator roleplay by an independent playtester agent, on the final build of the change that starts a kid's first race
with no taps (the how-to card on the ring page, Rocket and Boost hidden until a charge, the home sign at 12 o'clock).
This is not a study with real children and was not run on a physical board.

## Build

- The branch's final game code; `snap` sha256 `ee9f7060b2414b4f36ce8bb5048b0a4f1175b8225fa02765852197b2ac869392`.
  After the pass two changes landed: the track cards' second name line moved up inside the card (finding 7), and a
  race together now always starts with both buttons (a code-review finding, not player-visible in this pass).
- Run as `snap --serve --fresh`, one scratch folder per pass.

## Brief

The playtester read only `.claude/agents/playtester.md`, `docs/playtesting.md`, the `tour` skill and the serve
protocol in `host/sim.cpp`. No Rally source, tests, scripts or docs.

- **Pass 1, first play.** Persona: **Mila** (invented), age 7, reads short words slowly, plays tablet games, never
  seen this game or a steering-wheel game, impatient, imprecise fingers, the puck in two hands. Find Rally, do what the
  screen invites, race to the finish, try the edge buttons, pause, the puck flat mid-race, use Results, a second race,
  Times and Car.
- **Pass 1b, imprecise fingers.** (a) hold the "1/3" lap counter 1-2 s in a race; (b) a steering grip brushing 12
  o'clock: 200-400 ms touches on and around the sign, slides off and onto it, holds next to it; (c) offset and double
  taps, a finger held across a page change, a flat and a shaken puck on the ring page and its way back.
- **Pass 2, demo mode.** A curious adult at a meetup table opens Rally from the demo launcher.

Fixtures (disclosed): `do profile Mila 7`; `do dbg demo`. Lap steering by a script that reads only the rendered
frame (the road's centre in rows 280-320, 0.15 degrees a pixel, clamped to 22 degrees); every tap by hand.

## Tap counts

| From | To a race moving | Taps |
| --- | --- | --- |
| Launcher, first race | the tile, then the ring fills, then a turn | 1 (the tile; 2 with the page arrow) and a turn |
| First Results | Race again | 1 |
| Launcher, later race | the tile, then a track card; the ring starts it | 2 (tile, card) |
| Demo launcher | the tile, then the ring and a turn | 1 and a turn |
| A friend's cards near (sim, `tools/together.py --players 4`) | Race!, then the ring | 1 after the cards |

## Checks

- **(a) PASS.** Holding "1/3" 1.8-2 s at four spots did nothing.
- **(b) PASS.** Ten brief touches on and around the sign, two brushes in a row, a slide off and a slide on, and 1.5 s
  and 3 s holds at (60,18) and (100,18) never paused. A hold of 0.6 s on the sign, or within its hit circle, pauses,
  with the ring filling.
- **(c)** Taps between buttons were safe; a double tap on a card opened it once; a finger carried from a card through
  the countdown did nothing; a double tap on Boost spent one charge; the ring page's arrow goes back.

## Findings and what happened to them

| # | Finding | Resolution |
| --- | --- | --- |
| 1 Major | "Turn to start" is drawn as a pill and read as a button; taps on it do nothing (3 wasted taps in pass 1, 1 in pass 2), and a 10 degree turn is not enough | Open: the shared how-to card's drawing and its turn rule (`os/howto.h`), for every game that uses it, not Rally alone; sent to the card's owner |
| 2 Major | A rocket shows "Hit!" with no visible effect; once the kid's own car slowed at the same moment (off-road, likely) | Open, not changed by this work (the first pass on the old build saw it too); sent to Rally's owner |
| 3 Minor | Boost's "Tap!" shows only at the first pickup | By design (the approved design: the first pickup, until pressed or 4 s) |
| 4 Minor | Puck flat on the ring page: "Hold it like this / Keep still" with no word about standing it up | Open, the shared card's text; sent with 1 |
| 5 Minor | Pausing needs a hold nobody teaches | By design (one way home, a hold during play) |
| 6 Minor | "It drives itself" invites letting go; the car then runs wide and drops to last | Partly: the card's "Turn to start" makes the first move a steer; the wording is the approved one; sent to Rally's owner |
| 7 Minor | Track cards' second name line ran 2 px past the card | Fixed: the picture is 6 px shorter and both lines sit inside |
| 8 Minor | "Stock", "Tuned", "P0" on Results, Times and Car | Not changed by this work; sent to Rally's owner |
| 9 Minor | The pause hold works up to the sign's hit circle, a little past the drawn sign | By design (`ui::SIGN_HIT_R`, shared by every game) |
| 10 Nit | "Race again" after the first race, "Replay" after later ones | Kept: later Results keep their two equal buttons |
| 11 Nit | A tap within 300 ms of a new page is ignored | By design (the fresh-touch rule) |
| 12 Nit | Stars feel far from the first paint | Not changed by this work |

## Evidence

`shots/`: the ring page and its card (01), the turn that starts the race (02), Boost's "Tap!" and its boost (03), the
rocket capture (04), the sign's held ring and pause (05), the flat puck on the ring page (06), a hands-off race (07),
the card labels before the fix (08), the demo pass (09). The PR's screenshots show the final build.
