# The Wrong Island · First sessions

The launcher game **Island** uses the shared telemetry queue from its first
open on personal level. The standalone HTML has no
collector. The optional local pointer recorder is separate from this path.

## Reading a run

Run [game-telemetry](../../../../.claude/skills/game-telemetry/SKILL.md).
For an initial release, inspect the earliest available new games and their
resumptions before aggregating. Include short runs. Report evidence, a
plausible alternative and the smallest test that could settle it. Never
assign a score to a player.

In `explore` mode, `world.0` leads to `places.0` (Portugal), `places.1`
(Iceland) or `passport.0`. At a stop the goal identifies the illustration
(`terrace`, `alfama`, `horta`, `akureyri`, `falls`, `husavik`).
`hunt.0` to `found.0` is a successful find. `repair.0` to `fixed.0` is a
completed postcard. `peek.0` is its reference. Marks count photos at the
destination, capped at five, and read zero on the globe and lists. Compare
only within the same stop. A sixth find counts as another solved visit.
A passport visit alone does not prove a return to play. Look for a later
hunt or puzzle there and separate a glance from a solve.

The shell owns open, close, screen duration and heartbeats. The chapter
uses two personal-level events through [TripStats](../../games/one-more-night/trip_stats.h).
They share a per-launch positive 31-bit `run` and a consecutive `step`.
Use a fresh random run for each open on a board. The synthetic driver uses
ordinal numbers. A run does not survive a restart. It identifies no person.

| Record | Meaning |
| --- | --- |
| `island_visit` | Revision `rev=1`. Step 0 and `via=open` identify the initial view and existing progress. Later steps summarize the view being left. |
| `scene`, `goal`, `mode` | Source scene and page, current journal lead and play mode. `new` starts at the cover, `resume` restores a save, `replay` leaves the saved trip untouched, and `explore` tracks a side trip. |
| `to`, `via`, `marks` | Destination and transition, with the **resulting** number of journal stamps or Explore photos (0–5). Earning the boat and balcony photographs gives one shared stamp. Both have distinct goals. |
| `secs`, `miss`, `hints` | Whole elapsed seconds, background or unsupported map touches, and pulses showing available objects. A stroke that colors no new patch also counts as a miss. A touch can count as both a miss and a pulse. Never add the two. Time includes reading, pictures, idle time and automated test delays. |
| `island_actions` | Optional companion to a visit at the same step, emitted only for nonzero activity. `turns`, `swaps`, `cancel` count tile moves and dropped or canceled tile drags. `spins` counts globe drags or arrow steps. `inspect` counts named countries or photo clues inspected. `retries` counts unsuccessful shutters or location answers. `paint` counts newly colored sections. `reveal` counts early preview dismissals in Portugal, deliberate full-picture opens in Iceland and postcard peeks in Explore. |

Iceland uses scene IDs such as `ntart.0` and `nend.0`, with goals `iceland`,
`falls` and `passengers`. Puzzle moves stay within a visit. Compare marks within
the same chapter. A page transition to `nend.0` with a rise from four to five
marks indicates completion. Returning from the album to the ending does not.

Keep setup time and retries separate from reading and puzzles. The underlying
goal and stamps stay with the trip. `card.0` means no mounted card, `card.1`
connecting, saving or verifying, `card.2` Wi-Fi or transfer failure, `card.3`
insufficient space, `card.4` card access or write failure, and `card.5`
unusable pictures, including a failed integrity check or decode. Older builds
used `card.0` for all of these. A Retry tap adds one retry with `via=retry`.
Automatic detection uses `via=insert`. A transfer ends with `via=download`
and its destination distinguishes an opened chapter from a problem. Leaving
during setup ends the visit through the shell. No URL or network name is recorded.

`via=page` turns a page. `choose` acts on a choice or object. `travel`
changes port. On a chart, `pin` identifies a map marker, `port` a town
or region label and `island` a named island. These codes describe the
successful selection. A miss still gives no location. `back` retraces a
step. `solved` resolves tiles or painting.
`replay`, `restore` and `reset` switch trips. `stay` periodically saves counts
during a long activity. Count it with the same visit, never as another
attempt. Counters saturate at 65,535. `to=exit` carries the shell reason in
`via`. A test reload can have `via=reload`. An absent close stays unknown.

| Check | Evidence to compare | Candidate response |
| --- | --- | --- |
| Can the player get started? | `arrival.0–5` cover, introduction, postcard, invitation, flight, café. Check repeated misses or journal returns, then whether `letter.0 → favor.0` earns the first stamp. | Try the illustrated object and its edge in the emulator before changing text. |
| Is the globe fun or a dead end? | Spins and country inspections, Back, then a return to the story indicate exploration. Repeated map misses and the same unopened route deserve a retest. | Check labels, marker sizes and invisible hit areas. Preserve free exploration. |
| Are both puzzle gestures apparent? | Compare many turns without a swap, rejected drops, later successful swaps, a return after loading and `solved`. | Check contact boundaries and cues before changing the puzzle. A resumed puzzle may already have all pieces in place. |
| Did a hint help? | A camera retry followed by `caught`, or `rethink → compare → report → ending`, shows recovery. A repeated unsuccessful loop without a new goal is different. | Verify that feedback leaves the target visible. Keep useful mistakes. |
| Did the ending land? | A move from 4 to 5 into `ending` earns completion once. Track reaching `gift`, `north` and `journal` separately. Exclude replay, restore and already complete saves. | Look for missed payoff or return-path problems. Never count reopening a stamp as a second solve. |

Look across consecutive steps and report uncertainty. A visit cannot
locate the exact missed object, give the order of several actions within
one step, prove that text was read or identify the player's feelings.
Verify a hypothesis with an independent source-free playtest.

## Read-only retrieval

Use the Porthole connector only in the intended project and authorized
scope. Limit the window to the release under review. Exclude demo and
development traffic. Use the two event names and `$lib = porthole`.
Project the following columns into flat rows. Avoid selecting whole
properties, person records, profiles or sensitive event fields.

```text
event, run, step, rev, playtest, scene, goal, mode, to, via, marks, secs, miss, hints,
turns, swaps, spins, retries, inspect, paint, cancel, reveal
```

Only `event` is top-level. Alias the remaining properties to the column
names above and preserve numeric types. Fetch a complete run at a time
within one scoped device and profile. Include marked rows without a player
only for that same device and those run IDs. The reader excludes the whole run if any step has
`playtest=1`. Exclude known tests from before the marker at retrieval.
Keep identifying filters private.
Use recording revision for game logic. `app_version` describes the sender,
which may have updated since offline play. Use shell events around the
same interval to check active time, time limits, rest and interruption.
Do not join two opens solely by timestamp or assume ingest order is play
order. With no trusted clock or a missing boundary leave the join open.

From the repo root, pipe projected rows to
`node apps/porthole/games/one-more-night/tools/review.mjs` on stdin.
It accepts one JSON object per line, a single query response with `columns`
and `results`, or synthetic firmware batches. It sorts each run by step,
folds equal retries, flags conflicts, invalid values and missing steps,
and prints local aliases in first-seen order. A missing action companion
can mean zero activity or loss. Check pagination and queue loss before
concluding that a gesture was never used. Never commit a live export.

## Local rehearsal

Run `make island-card` in the app with the [card tooling](../../README.md#the-wrong-island).
It runs the [synthetic touch route](native-direct.txt) in an isolated host
directory. `sys telemetry` selects a dummy destination. `batches` drains
the simulator queue locally. The test checks the five stamps, continuity
and the shell's exit reason. See [native evidence](native.md) for limits.

For the standalone browser, in a clean test profile install
[tools/bench.js](../../games/one-more-night/tools/bench.js) as a browser
init script before loading the packed game. Keep only console messages
starting with `island-bench `, with that prefix removed. For an intentional
exit call `islandBench.close('home')` before closing the runner. Explicitly
close with `'reload'` before a controlled reload. Page teardown can lose the
last message. A simulated power cut omits the close deliberately.

```sh
cd apps/porthole
make build/host/island_bench run-test_trip_stats
node --test games/one-more-night/tools/test-review.mjs
build/host/island_bench < ../../output/decisions.txt | node games/one-more-night/tools/review.mjs
```

The host translates semantic decisions into the board accumulator, queues
them with a dummy clock and blank credential, and writes the serialized
batches to stdout. No uploader runs. In normal game builds the probe is
absent. Test evidence belongs under the ignored output folder.

### Evidence from a blind rehearsal

A reviewer received only the dictionary and 55 consecutive synthetic
visit summaries from browser build `1151e76f`. A separate playtester
had seen only the game. The reviewer independently flagged steps 22–25,
where the lead was the islands but the player revisited Lisbon, backed
out of the street and missed on the island chart. The screen record
showed the player touching the plane near Lisbon, then the word Pico.
The plane now stays between markers. Both island names work as buttons.
The retest selected Pico and Faial directly. Future runs distinguish
island labels, port labels and pins.

Six turns and three swaps solved the tiles at step 19. Single failed
shutters at 31 and 35 both led to photos. The player found the feedback
useful. No difficulty change followed. The reviewer could see the reset
confirmation being dismissed but could not tell the player had expected
a new destination. The label now says **Start over**. The diary felt
long to the player but gave no clear signal in the events. These findings
guide the next test. They do not measure prevalence.

## Native integration

The pre-port firmware build used 7,334,222 of 8,323,072 application
bytes and 92,168 of 98,304 budgeted static internal RAM bytes. The
accumulator alone measured 48 bytes on the target toolchain. A host
experiment encoded 11 distinct 480 × 480 illustration captures as
compressed RGB565 and recovered every pixel with the runtime decoder.
The sample used 2,900,396 bytes. It exceeds the 988,850 free application
bytes even before adding the native chapter. The board uses SD storage and
draws moving objects separately. This measurement covers a sample of
illustrations. Recheck the final assets, board memory and load latency.

- Open once after save restoration and profile selection. Use a new run
  even on a resumed save. Use constant, lifetime-safe codes of at most
  23 bytes. Match scene keys and page indices from the browser. Call
  `note` at the decision and `show` once when the logical view changes,
  including same-view solves. An animation frame or rearranged tile
  alone never changes the view. Call `checkpoint` on every update and
  `close` before clearing the player. Retain the shell's exit reason.
- Off and anonymous produce no chapter rows. A change away from personal
  stats stops the current run when observed. Do not resume it until the
  next open. Never emit in rendering or write analytics into a save.
- The timer emits a partial step only after 30 seconds with activity.
  Flash persistence is a separate timer. A sudden power loss can lose
  both the latest counts and unsaved queue entries. A test with 60
  ten-second views, 20 action summaries and shell events saved all 153
  events in 20,990 bytes of an empty 32 KiB ring and restored them
  byte-for-byte. Existing backlog competes for space.
- Verify real device timing, power interruption, SD availability, opt-out
  and a complete personal-level test session before release. For the host
  results, see [the console report](native.md).
