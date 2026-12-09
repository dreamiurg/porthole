# First-run setup: playtest record

Design: `docs/specs/2026-12-09-first-run-setup/design.md` (repo root). Emulator roleplay by independent `playtester`
agents, source-free; not real people and not a physical board. Each folder holds its README (persona, brief, findings),
native PNGs and input traces.

| Round | Build | Persona | Folder | Result |
| --- | --- | --- | --- | --- |
| 1 | 18b7745 | grown-up, 35, non-technical, first unboxing: all three paths | `playtest-grownup/` | no blocker; 8 minor (default play hours leaked, Wi-Fi stuck "busy", retype after a wrong code) |
| 1 | 18b7745 | child, 7: picker gear, New, age screen | `playtest-child/` | Major: Teen/Adult skipped limits with no check; the gear toast taught the 5 s hold; a grown-up's row opened for a resting kid |
| 2 | ec58f17 | child, 7, with and without a grown-up code | `playtest-child-2/` | with a code: nothing gets past limits, Settings, New or the grown-up's row; without one, accepted (design, "Accepted limits") |
| 2 | ec58f17 | grown-up, fresh | `playtest-grownup-2/` | Major: Just me then a kid later never asked screen time; done text wrong after kids |
| 3 | 679acc0 | grown-up, fresh: Just me then a kid, Wi-Fi Back, Set up again undo | `playtest-grownup-3/` | all goals pass, no blocker or major; minor: no back on a first kid's screen time (fixed after), gear hold shows no progress |

Resolutions: round 1 fixed in ec58f17 (grown-up rows behind the code, Teen/Adult only for a New no kid reached alone,
toast "For grown-ups", hours off at the first write, scan retry, undo for Set up again); round 2 in 679acc0 (a Just me
board's first kid is asked screen time and the code, done text "the gear under the names", one scan after Back);
round 3: a back on the first kid's screen time and no second code step when one is set. Deferred with reasons: the
design's "Accepted limits" section. Code review ran after each round (reviewer agent).
