# Demo mode: fewer taps to play (2026-12-09)

In demo mode (`AppEnter::demo`) each game skips its setup so a stranger at a meetup table plays at once.

## Taps from the demo launcher to play (emulator)

| Game | Before | After |
| --- | --- | --- |
| Rally | 4: tile, track, Next, Go | 1: tile, then hold it like a wheel |
| Star Fighter | 4: tile, Start, Continue, Fly | 2: tile, Fly (hold it upright) |
| Tilt FC | 2: tile, play | 2 (the play tap sets the tilt) |
| Pets Club | 7: tile, parcel, puppy, a letter, OK, house, Welcome card | 1: tile (a Golden pup, Connor) |
| Marble Kick | 2: tile, play | 2 (the play tap sets the tilt) |
| Invisible Life | 2: tile, city | 1: tile (Seattle) |

## Independent playtest

Persona: an adult stranger at a meetup table, first time with the device, impatient, imprecise taps, the puck
sometimes flat on the table and sometimes held like a wheel. Black-box on the host emulator (`build/host/snap`),
every script starting `reset`, `profile Guest 8`, `dbg demo`.

First pass findings and resolutions:
- A Rally race steered gently, with no taps, never counted as activity and was closed by the 90 s in-game idle
  timer on its last lap. Resolved: the in-game attract timeout is 3 min, longer than a whole race (`shell/demo.cpp`).
- Star Fighter still asked Continue on its grip page. Resolved: a steady grip goes on to the mission by itself after
  1.5 s on the page; Fly stays, it teaches tap to fire.
- (code review) Rally's grip page flashed for 0.3 s when already held upright. Resolved: it shows 1.5 s first.

Retest: all three verified (a gently steered race reached Results at about 2:04 and the posters came about 3 min after
the tap; Star Fighter's mission after 1.5 s; Rally's countdown at 1.6 s). Verdict: satisfactory. Left as a nit: Rally's
grip page says "Ready! Turn to test" a moment before the race starts by itself.
