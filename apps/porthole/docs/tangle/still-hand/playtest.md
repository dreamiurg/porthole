# Tangle still-hand steering: playtest record

Build: `67156b0` (fix(porthole): Tangle's trail no longer turns by itself while the board is held still), headless
`build/host/snap`, played 2026-12-19. Emulator roleplay only: not a real child and not a physical board. The sim's
tilt is noise-free unless a script adds tremor.

## Persona and brief

"Tovik", an invented 9-year-old. Holds the board flat in both hands, sometimes upright like a steering wheel.
Imprecise: small unintended tilts, sometimes holds a gentle tilt for a long curve. Goal: play solo matches. Checks
asked for: (1) still after GO goes straight, both grips; (2) still but 2-3 degrees off the count's hold drifts a
little, then straightens; (3) 6, 10 and 20 degrees held keep turning; (4) a slow, gradual tilt still steers;
(5) count, hop, out, next round, win page and home sign still work.

The dispatch told the tester what changed (straight ahead follows a hold within 4 degrees over about 6 s). This is a
feel check of a known change, not a first-play comprehension test. The tester also read `docs/tangle/steering.md`
(not source) after seeing the hand grip's steer fade under a 6-degree tip, to learn that the hand grip points the
trail toward the tip (the steer ending once the trail faces that way) while the wheel grip turns at a rate.

## How it was played

Entry from the visible launcher (page 3, the Tangle tile), PLAY, count held, then tilts. The steer, position and
heading came from the sim's `debug` line every 250 ms, by a throwaway driver (`build/host/still/run.py`,
gitignored). A normal round lasts only 3-4.5 s before the trail reaches the wall, which is shorter than the 6 s the
follow takes, so the longer holds were also played in LAB's practice course at its lowest speed (30 px/s, no bots,
about 7 s a life). LAB is a grown-up tuning page that Tovik would not open; it was used only to measure. Degrees below
are the hold's tilt away from the count's hold: the wheel's roll in the glass, the hand's tip on x or y.

## Results

| Check | Wheel | Hand |
| --- | --- | --- |
| 1. still after GO | steer 0 the whole round, straight (`still_wheel.png`) | steer 0, heading constant within quantizing jitter |
| 2. 2-3 degrees off | 2: never steers (dead zone). 3: steer 10, 0 by 0.75 s. 3.8-4.0: 37-45, 0 by about 2.5 s | 2.5: 0. 3 on y: -5, 0 by 0.5 s |
| 3. 6 / 10 / 20 held | 120 / 271 / 836, constant until the trail goes out (up to 8.75 s at 6 degrees in LAB), both directions | each turns the trail round to face the tip, then runs along it; no pull back |
| 4. slow tilt | see the Minor below | not measured separately (pointing) |
| 5. flow | count, hop (a tap leaves a gap), out "TAP TO SKIP", "PINK TAKES IT / FIRST TO 10", win page with AGAIN, a tap on the home sign stays, a 1 s hold leaves for the launcher: all fine over 4 minutes of play (`still_kid_sheet.png`) | same |

Tremor (1 degree standard deviation at 4 Hz) around a 0-degree hold: 0 steer in both grips. Around a 3-degree hold:
a few twitches up to 26 in the first 2 s, then mostly still.

## Findings

- Minor (feel, both grips by design; measured on the wheel). A slow, gradual tilt is mostly absorbed. When the tilt
  rises from 2.4 degrees at 0.5 degrees a second, the steer stays at 0-5 all the way to 5.9 degrees. A quick tilt to
  5.9 degrees gives 116. At 1 degree a second it gives about 60% of a quick tilt (151 against 245 at 9.4 degrees). At
  2 degrees a second it is close to normal. After that slow lean, straight ahead has moved about 3 degrees: levelling
  back to the count's hold gives a brief -12 that fades, and 3 degrees the other way now turns at 119, as hard as a
  quick 6-degree tilt. A kid who leans in very slowly to make a long curve would feel the game "fight" it. A real turn
  at the speed a 9-year-old usually tilts (10 degrees or more in under a second) is not affected. Worth a look on a real
  board before tuning. Repro: `run.py lq wheel 0:0 "2.4>5.9:7000"` with `SLOW=10`, against step holds.
- Nit (feel). There is a cliff at 4 degrees. A 4.0-degree hold fades to 0 in about 2.5 s, but 4.2 degrees turns at 53
  for as long as it is held. After GO, a hand that sags 4-5 degrees still circles gently, as before the fix. Repro:
  `run.py lb wheel 0:0 4.2:7000` with `SLOW=10`.
- Nit (overlap, existed before this change). On the first frames of a round, the "YOU" label sits over "TAP TO HOP",
  which then reads "TAP TO H[YOU]P". Screenshot: `build/host/still_wheel.png` (left frame), `still_play0.bmp`.
- Note (pacing, not this change). Tovik's random flailing scored 0 in all three matches, and he was usually out first.
  That is expected for a script that steers at random, so it says nothing about the fix.

No Blocker or Major. Checks 1, 2, 3 and 5 pass. Check 4 passes for ordinary tilts and has the Minor above for very
slow ones.

## Evidence

Screenshots (build/host/, gitignored): `still_launcher.png`, `still_pages.png`, `still_s3.png` (title, count, play),
`still_lab.png`, `la_death.png`, `still_wheel.png` (straight trail held still, hop, 3 s on), `still_kid_sheet.png`
(4 minutes of play, the win pages). Scripts: `build/host/still/*.txt`, driver `build/host/still/run.py`.

Regression scenario added: `tests/playtests/e4_tangle_still_hand.txt` (3 degrees off goes straight within 2 s, a
6-degree tilt still turns, both grips). `make playtest` at `67156b0` with it: 132 of 132 scenarios pass, 0 UI FAIL,
0 UI WARN.
