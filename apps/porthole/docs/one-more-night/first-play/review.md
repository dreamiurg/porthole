# The Wrong Island, both trips on the round screen

![Chapter choice, clues, camera, whale watch and album](pr.png)

## First encounters

Two independent agents played synthetic profiles from the launcher, with
only the 480 × 480 screen, taps, drags and waits. Neither had a walkthrough.
Both picked the intended chapter immediately. These observations describe
the simulator. They do not measure children's reading speed or board latency.

- [Ash, 8](portugal.txt), fluent, curious, new to quests. Follow Dad's
  clues, try plausible mistakes and continue into Iceland. Ash finished
  Portugal unaided, wanted to stop at the birthday gift (0099) and went
  on to the tickets (0117). The opening felt long before the tiles. The
  shop sign, postcard and seal gave Ash things to investigate.
- [Wren, 7](iceland.txt), fluent, impatient, imprecise touch. Start with
  Iceland and see what Jón wanted. Wren wanted a break at the duck rescue
  (0078), resumed and reached The End (0225) unaided. Wren could explain
  Jón's first trip as a passenger and why the old photos identified Star
  while the two whales at sunset remained unidentified.

## What changed and how to check it

| Observation | Check on the revised trip |
| --- | --- |
| The white star mattered only after revisiting the shop. The second breakfast looked like a restart. | Ash 0038 names the tail mark. The reply at 0105 leads to breakfast at 0108, then Inês connects the painted whale with the real one. |
| A detour could leave the Horta goal unclear. | Follow the journal to the striped balcony, take the sunrise picture, then visit the wall. Ash recovered from wrong whales, early shutters and the wrong view. |
| Two sailors wore red caps. The camera hid a guest and later showed the wrong cover. | Find the anchor, match the portraits to their names, try Snap too early, tap the empty space. Check both Falls and Harbour on the page Jón receives. |
| The duck flag, ticket marks and open seats were hard to read. | Wren 0152 and 0159 tried a wrong punch and a seat against the wall. Both were recoverable. |
| The cabin gave away a tail and the question hid a whale. | Both backs stay visible below the question, even after a wrong answer. The cabin faces the sunset. A tap 550 ms into the dive speeds it up and shows open water before the next line. |
| Back advanced from the nest. Closing the photos could put Start over under a finger aiming for Home. | Test Back at the nest and open Trip memories from both The End and My trip. Each returns to its source. |

## Pixel art

An independent reviewer read 165 ordered captures. We checked the round crop
and the revealed art, including the wheel, the tripod and clock, the flag
and the cabin window. The camera uses the subjects from the corresponding
prints. The clock and stand repeat the controls' shapes. The question and
hint now sit in the sky. Check the same pictures with captions hidden.

## Replaying the evidence

Each row starts with the frame number. The remaining numbers are pairs of
panel coordinates from touch down through drag, then an optional wait in
milliseconds (default 1100). A lone number is a wait. Use a fresh profile
for each route. These are synthetic test inputs. The game does not collect
gesture traces.

The first runs used pack `f90a7dac9dacbdaf`. Replacing a simulator file
during the test interrupted Wren's run. We replayed the first 164 inputs
against an isolated copy of `e2743f429b11f53d` and continued there.

Run [the full Iceland route](../captain-native.txt) and the
[direct Portugal route](../native-direct.txt) with the native simulator.
Both reach 5/5 and close through Home with a local telemetry queue.
The old two-chapter build saved a partly turned road puzzle. The new
simulator loaded that profile after a process restart and reproduced the
puzzle pixel for pixel. All 219 stored puzzle positions retain their meaning.

The final pack is `d40eee5d06a90e89` on simulator `01ecd14657a5b197`.
Ash's replay reached the Iceland tickets, with the breakfast handoff clear.
Wren replayed through 0078 and tapped (147,402) instead of Next. Back
returned to Jón. Reopening the rescue showed all six ducklings at home.
The Iceland trace above takes Next at 0079 so it can continue to the ending.
After inspecting a photo, Back returned to The End at 0230. Home and
relaunch restored The End, and the journal's own album returned to My trip
at 0237. Both independent reviewers cleared the affected routes on replay.
