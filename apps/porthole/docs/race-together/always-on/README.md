# Racing together always on: playtests (2026-12-17)

The Device 3/3 "Race together" switch is gone; Rally keeps the radio off through a solo race.

## Grown-up pass (Settings > Device 1/3 to 3/3)

Persona: a non-technical parent who reads every line and taps a few px off centre. Fresh sim; made a profile, held the
picker's top strip 5 s, Device, arrows both ways, Demo mode on, left it by holding the battery 5 s, Demo off, back out.

- No mention of Race together anywhere in Settings. Device 3/3 holds Demo mode alone, centred; every line inside the
  glass (widest caption x26-134 at y89). Every page has a way back.
- Nits, all from before this change: the "Demo mode off" toast covers the button for a moment; Device 3/3 says "hold
  battery" while the demo launcher's toast says "hold the top"; Device 2/3 has a gap between its buttons.

Verdict: acceptable.

## Kid pass (Rally together, two sims)

Persona: siblings of 7 and 9, each on a board, who know Rally solo; fast, imprecise taps, change their minds.
`tools/together.py` (2 and 4 players) passed, then two `snap --serve` sims driven by hand.

| One kid did | The other board drops them | Shown again on both |
| --- | --- | --- |
| Garage, back | 1.8 s | under 70 ms |
| Times, back | 1.8 s | under 200 ms |
| A whole solo race, back to the cards | 1.6 s | under 140 ms |
| Home, then Rally again | 1.25 s | under 140 ms |

- In! and then a track card: the other board drops the kid within one frame; with both In during "Go in 4", the
  countdown stops at once. No ghost In!.
- Two whole races together, before and after all the wandering: the same results on both boards.
- Minor, from before this change (handed to the Rally lead): "Ben left" shows under Ben's face and Race! after he picks
  Tracks on Results; the other board does not show that a kid is In and waiting; a third tap on Race! takes a kid out
  quietly.

Verdict: acceptable. After this pass the garage and Times were made to keep the radio on (no restart for a look at
the car); `soloRadioOff` in `host/test_racing_together.cpp` covers it and `tools/together.py` passed again.
