# Invisible Life: falling items and tilt, kid playtest (5 passes)

This is emulator roleplay by independent playtester agents. It is not a study with a real child, and it was not run on a physical device.

## Setup

- Binary: the host `snap` build of each iteration, copied to a scratch folder and driven with `snap --script FILE` (taps, drags and `tilt X Y Z` accelerometer readings in milli-g).
- Mode: source-free. The playtester did not read the game's source; it judged only from the screen, the progress dots and snapshots.
- Persona: a simulated 7-year-old. Slow reader, imprecise taps, curious taps on the cute item, over- and under-tilts, puts the board on a lap or shifts their grip.

## Dispatch brief (summary)

> You are an independent playtester. Play a children's game as a simulated 7-year-old and judge it as that child would. Do not read source code; work only through the black-box simulator. The game: a piece of trash falls; the child sorts it into a bin by tilting the board, tapping a bin or dragging the item. 10 items a round, then an end card with stars. Play a full natural round, then probe what a child does by accident: curious taps, taps between bins, idling, grip bumps, a crooked lap, a held tilt across items, "Hold to go home". Report findings as Blocker/Major/Minor/Nit with repro scripts, and give a Met / Not met verdict.

Re-tests 2 to 5 added "read the previous report, verify these player-visible changes, re-check everything".

## Iterations

| Pass | Build sha256 | Verdict | Major found | What changed after it |
| --- | --- | --- | --- | --- |
| 1 | `b7f0e6c9…` | Not met | An idle item landed by itself and scored a miss. | An untouched item now hovers over the bins until the kid chooses; the hint comes back. A held tilt no longer carries into the next item. |
| 2 | `c6902097…` | Not met | A curious tap on the item counted as an answer. | A tap on the item, the sky or between bins only makes the item giggle. A home tap always shows "Hold to go home". |
| 3 | `be93e81b…` | Not met | A 6° bump of 0.3 s decided the answer. | A tilt must be past a dead zone and carry the item a real distance before it counts. |
| 4 | `ff37d667…` | Not met | A 7° nudge of about 1 s, then level, dropped the item 1.5 to 3 s later into the bin under it. | A tilt chooses a bin only while it is still held. A tilt held into the next item steers again after levelling, pushing further, or about 1 s. |
| 5 | `d3672f1e…` | **Met** | None. | — |

Evidence from the failing passes: `idle_autoland_strip.png` (pass 1), `09_tap_item_counts_as_answer.png` (pass 2), `MAJOR_7deg_1s_pulse_item1.png` and `traces/retest4_p7_800_i2.txt` (pass 4).

## Pass 5 results

- **Full round** (`traces/round.txt`, `round_full.png`): Seattle, 8 of 10, 2 stars. Tilt, bin taps, drags, a sloppy tap beside a bin, a curious tap near the item, a deliberate wrong answer (chip bag) and an honest wrong guess (shredded paper, "In Seattle: Compost!"). "Hold to go home" works.
- **Nudges and wobbles decide nothing** (`MAJOR_fixed_pulses.png`, `traces/p7_800*`, `traces/hold7_then_level_i1_3000.txt`): 7°/0.8 s, 7°/1 s, 8°/0.8 s, 10°/0.6 s and 10°/1 s pulses, a 7° grip wobble both ways, 0.3 s bumps of 3 to 10°, 5° and 6° holds, a flat lap level, at 5° or with 7° pitch, all watched for 15 s on items 1 and 2.
- **Deliberate tilts land** (`delibL20_i1.png`, `traces/delibL20_i1.txt`): 15, 20 and 25° both ways move the item over the leaned-to bin within 0.25 s and drop it there every time.
- **Held tilt across items** (`carry_R20_into_item3.png`, `traces/carryR20_i2.txt`): the next item waits about 1 s, then steers.
- **Taps** (`taps.png`, `traces/earlytap.txt`): sky and item taps wiggle the item and show "Tilt or tap a bin!"; nothing is decided.

## Remaining findings and resolutions

| Finding | Severity | Resolution |
| --- | --- | --- |
| A steady 7° lean (crooked lap) picks a bin in 2.5 to 5 s; 6° never does. | Minor | Accepted. The item visibly slides to the low side first, so the kid sees it coming and can level. |
| Deliberate tilts take 2.25 s from hover (4.25 s on the first item, which still falls from the top); a 25° tilt is no faster than a 7° one. | Minor | Follow-up: scale the drop with tilt strength. Taps and drags are instant meanwhile. |
| A tilt still held from the last item steers the next one after about 1 s and can score an Oops the kid did not mean. | Minor | Accepted. The slide is visible for about 2.5 s and levelling recovers it; ignoring a held tilt longer made tilt feel broken in pass 4. |
| A sky tap while the opening hint is up only hides the hint. | Nit | Follow-up. |
| "Tilt or tap a bin!" overlaps the item. | Nit | Follow-up. |
| The end card explains one miss only. | Nit | By design: one lesson per round keeps reading short. |

From earlier passes, accepted by design: a drag released above the bins drops into the nearest bin; leaving with Home discards the round (nothing is saved mid-round); first-round items repeat in the simulator only, because the device seeds from the clock.

## Qualitative (pass 5)

The reacting bins and "Yes!"/"Oops!" read instantly, and "In Seattle: Compost!" teaches. Taps and drags work with sloppy fingers, and small wiggles no longer cost answers. Tilt feels a bit floaty. The surprising answers (foam, shredded paper, chip bag) are the fun part. The simulated 7-year-old would replay 1 to 2 rounds to beat the stars.
