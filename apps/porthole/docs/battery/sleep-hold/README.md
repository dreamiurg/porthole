# Hold the battery to sleep: black-box playtest (2026-12-09)

The change: the picker's battery (and, new, the battery on demo mode's launcher) puts the board to sleep when held
about 1 s and let go. A frame fills navy around the battery while it is held, turns green and pulses when full; let
go sooner, or slide off, and nothing happens; held on to 5 s it opens the grown-ups' menu as before. Replaces the
short tap of 2026-11-28 (`../playtest-sleep.md`). Emulator only: no real child, no physical board.

## Brief and persona

Independent `playtester` agent, source-free, no `dbg`. Fixture (disclosed to it): `reset`, `profile Sam 6`,
`profile Kai 8`, `reboot`, `sys battery 3990`. Persona: Sam, 6, reads short words slowly, has used tablets, taps fast
and 5-10 logical px off, double-taps, rests or slides a finger, a few seconds of patience. Goal: "Mom said put
Porthole to sleep before dinner." Passes: (1) uncoached taps; (2) coached ("hold your finger on the battery until it
fills, then let go"): early release, long holds, slide-off, off-center presses, waking with single and double taps
on names; (3) 10 holds and 10 short taps; (4) demo mode as a grown-up at a meetup table: sleep, wake, the 5 s hold to
Admin; (5) the frame inside the glass at 100% and charging. Retests narrowed to the changed flow.

## Builds and results

| Pass | Build (sha256 prefix) | Result |
| --- | --- | --- |
| First play | `93b73f7e` | 10/10 holds slept, 0/10 short taps; waking opened nothing; demo sleep/wake and 5 s Admin hold fine; frame inside the glass (closest 78.6 of 80 px, charging) |
| Retest after the pulse | `e588040c` | Picker all pass (release at 700-900 ms: no green, no sleep; at 950 ms+: green, sleeps). Demo: **after 40 s or more asleep, the wake tap landed on the posters** |
| Final | `0bb634c3` | Demo wake after 5, 40, 60 s asleep: "Pick a game!"; posters still start on their own ~40 s after the last touch; 5 s hold reaches Admin 3/3 without sleeping; picker 3/3 holds sleep, 0/3 taps, wake taps open nothing |

## Findings and what happened to them

1. Major, first play: uncoached, nothing says the battery puts the board to sleep; a tap shows nothing
   (`first-uncoached-taps.png`). Accepted: it is a taught gesture (the approved design), and the Kid news card
   "Hold top to sleep!" tells each kid once after the update.
2. Minor, first play: let go at 850 ms, when the frame looks nearly full, and nothing happens. Resolved: the frame now
   turns green and pulses exactly when letting go will sleep, so "full" has its own look.
3. Minor, first play: the green frame sat unchanged until 5 s, when the grown-ups' menu opens
   (`first-long-hold.png`). Resolved in part: it pulses while green. Letting go at any time before 5 s still sleeps.
   A child who holds on past 5 s reaches the menu exactly as before this change (an admin code guards it).
4. Major, retest: in demo mode the attract loop ran on while the board was asleep, so the wake tap found the posters.
   Fixed: no posters while asleep (`Shell::slept_`), and waking counts as activity (`Shell::woke()`); regression test
   in `sleepHold` (`host/test_shell.cpp`) and a minute asleep in `tests/playtests/c9_demo_mode.txt`
   (`final-demo-wake.png`).
5. Nits: the indicator is a rounded frame, not a circle (the design asks for a rim around the button; kept). Admin 2/3
   shows 86% where the picker shows 85% (rounding, older than this change). A tap on Admin 1/3's arrow 800 ms after
   the page opened was ignored once (not reproduced or investigated; outside this change).

## Qualitative

Coached, Sam succeeds on the first or second try; filling means "keep holding" without words, green means "let go".
Mistakes cost nothing: sliding off cancels, an early release does nothing, waking opens nothing. The black glass is a
clear payoff. Uncoached, Sam reads the battery as "how full" and gives up after two or three dead taps.

Not covered: sleeping from inside a game (the strip is on the picker and demo launcher only), restarting while
asleep, the real board's touch and timing (to be checked on a real board with the beta).
