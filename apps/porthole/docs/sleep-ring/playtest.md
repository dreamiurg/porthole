# Battery hold ring: independent playtest

**Verdict: ready in the emulator.** No Blocker or Major. Four Minor findings to fix or defer; the thumb-cover one needs a look on a real board.

- Build: prebuilt headless sim, sha256 `b1e22a7a7478d0f094dc644cda4d91532e422a34667f153bdf94d1be1ee0dddf`. Source revision not known to the tester.
- Tester: independent agent, emulator roleplay. No source, diff, scenario or earlier report was read. The app brief, which describes the ring, came into view after all play was done and before this was written.
- Fixture: `reset`, `profile Oki 7`. All else through visible controls. No first-run wizard.

## Persona and brief

Marta, 41, set the board up once weeks ago. Fluent reader, not technical, impatient, big thumbs. She dimly remembers that holding the battery sleeps the board and that a longer hold opens Settings, but not how long.

Brief, summarised: (1) sleep from the picker; (2) wake, reach Settings by the hold alone; (3) turn on Demo mode, sleep from its launcher, get back to Settings by the hold; (4) both holds over a poster. Judge the ring's messages, legibility, colour-blind reading, early and late release, sliding, double taps and near misses. Then a short pass as a curious 7-year-old.

## What happened

1. Sleep: the hold draws a navy ring; at 1 s it is whole and green. Letting go blacks the screen. Worked first time.
2. Wake and Settings: a tap wakes to the picker. A new hold turns the green ring orange clockwise and opens Settings at 5 s with the finger still down. That finger's lift does not press the back arrow now under it.
3. Demo: Device 3/3 says "Leave: hold battery 5 s." and the demo launcher opens with "Hold the top 5 s to leave". Sleep, wake and the 5 s hold all work; the hold lands on Device 3/3.
4. Posters: Rally was up by 50 s. The battery is hidden until pressed, then it and its ring appear on a pale patch. Both holds work there. Waking shows the demo launcher.

![The hold on the picker, 0 to 5 s](playtest-hold.png)

## Questions

- **When to let go for sleep?** Yes, if she can see it: navy fills, then the whole ring turns green and starts to pulse thick and thin (about 2 a second). Nothing says "sleep"; that part is her memory.
- **After that, does letting go still look like sleep?** Mostly. The green pulse goes on to the end as an inner line. By 4 s the outside is nearly all orange, which could be read as "too late to sleep". It is not: 4.9 s still sleeps.
- **Is more coming, and how long?** Yes. Orange starts at once and its fill shows the share of the 4 s left. What it leads to is not said on the picker; the demo texts do say it.
- **Legible, inside the glass, clear?** Yes at native size. The ring is 141 x 48 px, its farthest corner 227 px from the centre (glass 240), clear of the picker rows and the demo's yellow button. On posters the patch hides the speed readout only while held.
- **Red-green colour-blind?** Works in simulated deutan and protan views: navy on cream is a strong light-dark step (12.5:1), green to orange is olive to yellow (2.3:1), and the pulse needs no colour.
- **Friction:** a 5 s hold is long for an impatient adult, but the moving ring explains the wait. The natural stopping point is the black screen or Settings.

![Native-size crops: picker, demo, posters, night](playtest-native.png)

## Gesture matrix

| Gesture | Result |
| --- | --- |
| Release at 0.08, 0.3, 0.7, 0.9, 0.96 s | Nothing; ring gone at once |
| Release at 1.0, 1.04, 1.1, 1.3, 2, 3, 4.5, 4.9 s | Sleeps |
| Hold 5.0, 5.1, 7 s | Settings; release does nothing more |
| Slide off at 0.7 s or 2 s, then release | Ring gone, nothing happens |
| Slide off at 2 s, back after 0.3 s | Ring resumes; release sleeps |
| Wobble inside the strip | Hold continues to Settings |
| Slide on from below; double tap | No ring, nothing |
| Beside the battery, x 45 to 115, y 5 to 26 | Counts as the battery; x 43 or 116, y 4 or 27 do nothing |
| Tap 0.1 or 0.3 s after sleeping / 0.5 s and later | Stays dark / wakes |
| Hold the waking touch itself for 6 s | Wakes; no ring, no Settings |
| Wake, press again after 0.2 s / 0.5 s, hold 5.5 s | No ring, nothing / Settings |
| Hold the orange back button 6 s (launcher, Settings) | Goes back on release; no sleep |
| Poster: tap or 0.7 s hold on the strip | Poster stays |
| Poster: slide off at 2 s, release | Demo launcher, no sleep |
| Poster: hold across the time it would change | Poster stays; sleeps on release at 4 s |

## Findings

**Blocker, Major:** none. **Minor:**

1. *A thumb may cover the whole ring.* At the documented 0.33 mm per logical px it is about 15.5 x 5 mm, the size of a big thumb, and it is the only feedback. Harm is small: any release from 1 to 5 s sleeps, and Settings opens by itself. Check on a board. Repro: any hold.
2. *A press soon after waking is dead for its whole length.* Impatient Marta taps, presses the battery at once, and holds 5 s with no ring. Repro: sleep, `wait 4000`, `tap 80 80`, `wait 200`, `down 80 16`, `wait 5500`. The same if she keeps holding the touch that woke it. Lifting and pressing again works.
3. *The ring is dim at night.* With the night tint, orange on green is 1.5:1 and the unfilled track on the background 1.2:1. The navy fill (3.2:1) and the pulse still read. Repro: picker, `skip 18000`, `wait 1000`, hold.
4. *The ring never names its two results on the picker.* Someone who forgot the gesture cannot tell green is sleep and orange is Settings. Low impact: either result is easy to undo.

**Nit**
- A tap on a poster's top strip does nothing, though a tap on its middle opens the game.
- Orange eating the green can suggest that sleep has expired.

## Curious 7-year-old

Taps and double taps on the battery do nothing. The filling ring invites a longer hold; the worst results are a black screen that one tap undoes, or Settings (the picker also shows a gear for it, not tried here). With a grown-up code set, the 5 s hold stops at "Grown-up code?". No profile was changed or lost. With no code set, a child who holds 5 s is in Settings.

## Limitations

- Emulator roleplay only: no real adult, child, thumb, glass, viewing angle or backlight. Real sleep, wake delay and battery states were not tested.
- Not tried: low or charging battery, evening tint, a grown-up code together with demo mode, more than one profile, sleep during an update.
- The night check moved the clock (`skip`); it was a separate probe, not part of the played goals. Colour-blind views are a simulation.

## Steps to reproduce

One sim command per `;`: `tr ';' '\n' < steps.txt > s.txt && snap --script s.txt`. Add `snap NAME` anywhere to see a frame.
The lines are: to the picker; sleep (change 1200 to any time in the matrix); wake, then Settings; Demo mode on; sleep over a poster (`wait 3000` instead of 55800 stays on the demo launcher).

```text
reset;profile Oki 7;wait 450;tap 80 12;wait 800
down 80 16;wait 1200;up
wait 4000;tap 80 80;wait 700;down 80 16;wait 5400;up
wait 600;tap 106 131;wait 800;tap 124 35;wait 800;tap 124 35;wait 800;tap 80 77
wait 55800;down 80 16;wait 1200;up
```

## Resolutions

| Finding | Decision |
| --- | --- |
| 1. A thumb may cover the ring | Deferred to a check on a board. Any release from 1 to 5 s sleeps and Settings opens by itself, so nobody is stuck |
| 2. A press soon after waking is dead | Kept, older than this change: a touch within 450 ms of the waking one is ignored on purpose, so waking never opens anything |
| 3. Dim at night | Accepted: the pulse and the navy fill still read, and the night tint dims every screen alike |
| 4. The ring names neither result | Accepted: demo mode says it in words, and the picker has the gear as the plain way into Settings |
| Nits | Kept: a strip press never opens a game, by design; the green pulse stays to the end to say sleep still works |
