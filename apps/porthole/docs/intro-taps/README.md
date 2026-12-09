# Quick taps in the first-time intro: playtest record (2026-12-09)

Fix: two deliberate taps were swallowed by the 450 ms screen-change gate (`ui::FreshGate`).
- Pets Club's parcel: a tap within 450 ms of the parcel screen (after the splash's tap, or after the splash moved on
  by itself at 1.8 s) did nothing. The parcel now takes any new press at once; the house still waits 450 ms.
- The shell's faces: a face tapped within 450 ms of the name's OK did nothing. The faces now take a quick tap away
  from where OK lifted (`shownAt`, as the code pads do); a slow double tap on OK still picks nothing.

Persona: a 6-year-old making their profile and opening Pets Club for the first time, quick and imprecise fingers
(off-centre taps, double taps, taps right after a screen changes). Independent `playtester`, black-box headless sim,
visible taps only, final build (snap sha256 `5cdf800d5d8cc73e`).

| Check | Result |
| --- | --- |
| Parcel tapped 40-400 ms after it shows, splash tapped or left, on and off the box, double taps | 29 / 29 open |
| Face tapped 100-400 ms after OK, all 8 faces, up to 12 px off | 24 / 24 picked |
| Slow double tap on OK (100-500 ms) | 7 / 7 pick nothing |

Findings left as they were (not this fix): age, the pup's name, the house picker and the launcher still ignore every
tap for 450 ms after they show (the gate's design); a slow re-tap on a face can land on the age screen's "6" (back
recovers); a tap on the parcel screen's house in its first 450 ms opens the parcel instead (harmless, home works after).
Tests: `parcelTapsCount` in `host/test_pet.cpp`, `quickTapAfterName` in `host/test_shell.cpp`.
