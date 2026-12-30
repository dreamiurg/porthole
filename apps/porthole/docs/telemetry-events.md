# Telemetry events

What a board sends when "Usage stats" is on (`os/telemetry_queue.h`, root `AGENTS.md` rule 4), and how a game gets it.
Every event is sent with `$lib = 'porthole'`.

Every event carries `app_version`, `device` (the board's id: a one-way hash of the chip's factory
id, the same across reinstalls; not the MAC), `player` (the kid's id, once a kid
is picked: a mix of a random salt kept on the board, the profile's slot and its name, so renaming a profile
gives a new id; never the name itself) and a `uuid` made from the board, the boot and a count, so a batch sent twice counts once.
An event holds at most 12 properties (`telemetry::MAX_PROPS`); a text is cut at 23 characters.

Events are sent when the board has wifi. Until then they wait on the board, with the time they happened: up to 1024
in memory, and every 30 s and before a sleep in a 32 KB flash log (`os/telemetry_log.cpp`, the coredump partition's lower half),
so a board played offline (a meetup table, a car ride) and switched off sends them on its next boot with wifi. A
full log or memory drops the oldest. The uuid stays the event's own across boots, so a resend still counts once. With
"Usage stats" Off nothing waits: the log is erased. `app_version` is the version that sends, not the one that recorded.

## Hardware playtests

At personal level, touch or tilt injected over serial marks shell and game events
with numeric `playtest=1` and omits the player ID. The mark survives idle frames,
the game's closing summary, offline storage and retries. A mixed run stays marked
after injection until exit. Return to the launcher and release any tilt override
before handing the device to a player. A cable, screenshots and status reads
alone have no effect. Manual tests on the glass are indistinguishable from play.

Exclude marked runs from player analysis, including any earlier steps of a mixed
run. Pre-marker firmware sent unmarked tests. Treat those as unknown unless the
test window is documented. A preview version alone does not identify a test.
The anonymous and Off levels collect no new fields.

## Free for every game (the shell)

`shell/game_telemetry.h` runs around the open game. A new game gets all of this without a line of its own, as long
as its `screenName()` names its screens (it must anyway: the sim and the playtests read it).

- `game_opened` {game}: a kid opened it from the launcher.
- `screen` {game, screen, secs}: a screen the game showed for a second or more, sent when it leaves it. `screen` is
  `App::screenName()`. Time on each screen, the path through a game, and its win and lose pages.
- `game_heartbeat` {game, active_s, where}: every minute in the game. A board unplugged mid-game still leaves its
  minutes; the last heartbeat tells where it stopped.
- `game_closed` {game, seconds, stars, exit, active_s, where}: `seconds` from open to close, `active_s` without idle
  stretches (a minute without a touch or a move), `stars` earned minus spent, `exit` is `home`, `rest` (the kid
  rested), `time_up` (the day's play time ran out) or `idle` (demo mode: a game nobody touched for 3 min), `where`
  the screen it was on: the quit point.

The shell also sends `player_selected` {avatar, age}; the firmware `device_started` {reset, channel},
`device_id_changed` {old} (personal level only; every boot while the settings still hold the random id an older build
made, `old`, so its events can be joined to the chip-made `device`) and `crashed`
{reset, code, stage, screen, job, ms, core0, core1} after a panic, a watchdog or a brown-out: where the run before was
(`firmware/crumb.h`, kept through the reset in RTC memory and in internal RAM, whichever is left; which resets below).
`stage` the main loop's phase (`input`, `update_screen`, `shell`, `render`, `present`, `light`, `radio`, `serial`,
`battery`, `sleep`, `end`, or `setup`), `screen` the shell's or the game's screen name, `job` the radio job on core 0 (`telemetry`, `clock`, `zone`, `nearby`, `radar`,
`check`, `scan`, `test`, `lookup`, or `none`); after a task watchdog only, `core0` and `core1` the task each core ran
when it fired and `ms` how long the loop had been in `stage` (else empty and -1). A build from before it sends `reset`
alone, and so does the anonymous level.

`code` is the chip's own reset number (`soc/reset_reasons.h`), and says what `reset` cannot. Which resets carry the
location, by the chip's manual (memory outlasts every reset but a power-off; not yet checked on a board):

| `reset` | `code` | Location |
| --- | --- | --- |
| `panic`, `task-wdt`, `int-wdt` | 3 or 12 (the panic handler's restart), 7 or 8 (a main watchdog's own) | yes |
| `wdt` | 9 or 13 (RTC watchdog, the RTC side untouched), 11 or 17 (a main watchdog, CPU only) | yes |
| `wdt` | 16 (RTC watchdog, the RTC side reset too), 18 (super watchdog) | from the copy in internal RAM: one such crash lost the RTC one |
| `brownout` | 3, 12 or 15 | if the memory kept its power |

A `wdt` with code 16 is a second failure: ESP-IDF arms that watchdog only around light sleep (1 s), while a panic or a
restart is handled, and in the bootloader. `stage` `sleep` then points at the sleep; any other, most likely at a panic or a restart that hung.
A power-on has no location, and sends no `crashed`.

The first-run wizard (`shell/setup.cpp`) sends `setup_finished` {who, wifi} once its last screen shows: `who` 0 (Just
me), 1 (Me and my kids) or 2 (My kids), `wifi` 1 when a network is saved. Set up again (Settings > Device 2/3) sends it
again. No name and nothing typed goes with it.

Demo mode (Settings > Device 3/3, `shell/demo.cpp`) sends `demo_mode` {on} when it is switched on or off and
`demo_attract` {} each time an idle board starts the attract loop. While it is on, `player` is the fixed id
`demo`, so a meetup table's plays never mix with a kid's.

## The battery (the firmware)

`battery` {mv, pct, vpct, charging, backlight, scale, full, usb, at, slept_s}: the battery as `os/battery.h` reads it from
its voltage (the only reading the board has). `mv` the voltage under load after the board's calibration, `scale` the
calibration (1/10000, 10000 = none; `battery::Calibration`; the raw reading is `mv` * 10000 / `scale`, sent as `raw`
until 2026-12-06), `full` the resting full in mV that reads 100 % (learned when the charger finishes or a charge ends
in a sleep, else 4100), `usb` 1 while a computer is on the board's own USB port (power for sure; `charging` is 1 then
too), `pct` the percent on screen (smoothed: a step a minute, the charger's lift taken off, and kept across sleeps; see
`battery::Gauge`), `vpct` the voltage's own percent against `full` (what the screen would say with no smoothing; since
2026-12-06), `charging` 1 or 0 (inferred: a jump, a steady rise, or a wake well over the sleep reading),
`backlight` 0-100. `at` is `awake` (every 5 min while the screen is lit), `sleep` (right before a light sleep, dark
and the radio idle), `wake` (right after it, at the same load, with `slept_s` from the RTC), or `charge_on` /
`charge_off` (the moment the bolt comes or goes, a computer's USB included: see `usb`; since 2026-12-06). Drain in sleep is a `sleep` and
the next `wake`; drain in use the `awake` series beside `game_heartbeat`; the charger's lift is a `charge_on`'s `mv`
less the reading before it.
`battery_charge` {minutes, from_mv, from_pct, to_mv, to_pct, full, usb}: one charge, sent when it ends (the charger's
stop or an unplug). `from_*` is the last reading before the plug-in, `to_*` the last one on the charger (`to_pct` 99
for a charge the charger finished; less, unplugged early). The charger's current is fixed, so `minutes` per percent
gained is the cell's capacity: watch it per `device` over the months. A charge under way at boot is not sent; `usb` 1:
a computer was on the USB port during it (its current, not the charger's: leave those out of the capacity). A charge
begun and finished inside one sleep sends none: the `sleep` and `wake` pair shows it (the wake at `pct` 100).
A dead battery shows as `device_started` and `crashed` with `reset` `brownout`.
Nothing about the kid; personal level only. Design: `docs/superpowers/specs/2026-11-28-battery-design.md`.

## One line per game: rounds

A game with rounds, races, matches or levels calls `telemetry::roundFinished(svc_, {...})` when one ends:

- `round_finished` {game, level, result, secs, score, + one of the game's own}: `result` is `won`, `lost` or `done`
  (no winner, or no losing); `level` how hard it was; `score` the game's own measure. A teaching
  round (the how-to card's rule, `AppEnter::teach`: a player's first round of a game, the first after 14 days away, or
  any in demo mode) that a game plays gentler adds `teach` = 1, absent otherwise: leave those out of balance numbers.
  Tilt FC and Star Fighter send it (`Round::teach`); Tilt FC's `level` is then the player's own, not what was played.

| Game | level | score | extra |
|---|---|---|---|
| Rally | the rivals' level on the track | place, 1 to 5 | `track`; a race together adds `players` (kids in it, 2-4), `drops` (kids who went mid-race), `host_moved` (0/1: the rivals changed board), `lost_pct` (the others' frames lost, %) |
| Goldwake | captain difficulty, 1 to 3 | flags won, zero on retreat | duel or fleet battle, only on the deciding shot |
| Star Fighter | 0 | points | `stage` reached |
| Tilt FC | difficulty, 0 to 4; -2 and -1 are the two easier steps a new player starts on | the kid's goals | `against` |
| Spooky | 0 | candies | |
| Marble Kick | level number | the level's stars | |
| Rimshot | the wave reached | points | `grip`: `wheel` or `hand` |
| Windup | level number, 1 to 24 | tiles in the program | `par`: the tiles a key takes. Only levels solved |
| Whereabouts | the way to play: 1 find it, 2 flags, 3 mystery, 4 trip of the day | of the 5 places, those found within two taps | `result` is always `done`; a round left early sends nothing |
| Fifty | the way to play: 1 find it, 2 shapes, 3 mystery, 4 road trip | of the 5 states, those found within two taps; of a road trip, the states driven beyond the shortest way | `result` is always `done`; one left early sends nothing |
| Dawn | 1 | total finds at the end of the grove | one win on each board, no warm-up while paired |
| Tangle | 0 | your points | `rounds` played in the match; a match together adds `together` (1) and `boards` (the boards in the party, 2-4) |

Tangle also sends `tangle_round` once a round the player played (solo, together, or the Lab's practice: each crash
there, and the round left by KNOBS, home or a new round), for tuning its tilt against how people actually play:
{control, grip, knobs, secs, end, tried, passed, full_pct, reversals, fps, lab, bots}. `control` is `grip` (the grip at
the count picks), `point` (the hand's tip), `wheel` (the wheel's roll), `speed` (the tip sets the speed too), `roll` (a marble) or `touch`; `grip` the grip at the count
(`wheel`, `hand`, `none` for touch); `knobs` the values the round ran at, `speed/hole/turn/full/dead/expo/smoothing`
(px/s, px, rad/s, degrees, degrees, expo x100, Hz: `50/32/2.1/22/2.5/35/1.5` are the defaults, and every round
together); `secs` the player's time alive; `end` `own` (their own line), `other` (another's, or the Lab's walls),
`wall` (the arena's) or `alive`; `tried` and `passed` the holes the head came within 20 px of and went through;
`full_pct` the share of frames steering at full (`|steer| >= 0.99`); `reversals` the times the steer changed side past
the dead zone; `fps` the mean frame rate; `lab` 1 in the Lab's practice; `bots` the bots in the round. Nothing else
about the player. Design: `docs/tangle/steering.md`.

Times Cards and Pets Club's Ukrainian send the older `level_finished` {game, what, ...} instead; count both. Times Cards'
`what` is `round`, `fast_round` for its fast round of 6, 8 and 9 facts, or `warmup` for the card between another
game's rounds (the Settings > Device "Math quiz" switch).

Rally's race together sends `together_party` {players, wait_ms, outcome} once a party: `outcome` is `raced` (its
first race started), `backed_out` (the kid took Race! back, left the cards or the grip page first) or `not_ready` (the
others raced on without this kid's grip) or `no_start` (a race was due and none came: "Race is off"); `players` the kids in it (1 for a kid who backed out before anyone joined),
`wait_ms` from the kid's tap on Race!. No names.

A shop sends `bought` {game, item, cost} (Pets Club's hats and collars, Rally's garage).

## Dawn

Only the personal level records these Dawn events. The usual usage switch and queue
apply. A level change discards pending Dawn summaries until a fresh pairing
attempt. Nearby play can keep Wi-Fi busy until the pair stops. Each board reports
its own view in the five events below, including `game` and `mode` (tap or tilt).
The three river summaries at the end come from the host alone.
There is no partner ID, pairing key, touch trace or sensor reading.

The existing screen events distinguish the picker (`dawn_trips`), the six
encounters (`dawn_bun`, `dawn_house`, `dawn_shadow`, `dawn_mine`, `dawn_echo`,
`dawn_giant`), the celebration (`dawn_bell`) and River trip (`dawn_river`).
River trip uses taps in either mode and shares the control bucket of the area
where the pair opened the picker. Finishing it earns the same House stamp as
the short crossing. Only a first stamp increases `new_bells`. The other encounters
share control buckets with their valley areas. A screen change alone cannot tell whether the two
players spoke to one another.

**dawn_pair** records one attempt from choosing a control to entering play
or leaving the lobby. `wait_ms` includes setting the grip. Only `result=ready`
has the starting `area`, `quest`, `lead`, `finds`, `bells`, `mail` and `awake`.
These are the totals **after** merging both saves. `shared` counts finds this
board gained from the other save.

**dawn_walk** records each started walk at the win or when play stops, before
the result screen. Several walks can fit into one game opening.

| Fields | Meaning |
| --- | --- |
| `result` | `won`, `leave` (local exit including a time limit), `peer_left` (the other board left or joined another party), `timeout` (silence) or `split` (wrong party size). An unfinished pairing uses the same exit reasons. |
| `secs`, `visits` | Elapsed play including Map, and area entries including the start and repeats |
| `quest`, `changes` | Final goal (bells, family, lights, gold, mail) and observed changes of the shared goal |
| `new_finds`, `new_bells`, `new_mail` | Gains since pairing. Bells are a subset of finds. |
| `first_s` | Seconds until the first new find or delivery, −1 if neither happened |

**dawn_controls** groups samples by `area` on each board. Short revisits
accumulate. A bucket flushes after two minutes of samples or at walk end.
The final crossing is Grove. These are totals for the interval, never a replay.

| Fields | Meaning |
| --- | --- |
| `play_ms` | Local field, bell encounter, River trip, celebration or crossing time including standing still, excluding Map, quest picker, grip setup and radio pauses. Frame time is capped at 66 ms. |
| `link_ms` | Time paused for a late radio update, including a pause reported by the other board |
| `apart_ms` | Field time within two pixels of full thread length |
| `gate_ms` | Field time with a hero on an exit, including a normal crossing. In Grove, time with different numbers of marks reached. |
| `stuck_ms` | Field time after 600 ms of steering within two pixels of the same spot. Tilt must exceed the dead zone. A tap target must still be over six pixels away and refreshed within two seconds. |
| `taps`, `misses` | Field movement taps and those aiming at blocked ground. A held tap counts once on release. Drags, menus, bell encounters and the crossing are excluded. |
| `gains` | New finds and deliveries observed together in this area |

For daily progress count walks and gains with `lead=1` (the board running the
world) to avoid counting the same play twice. This can undercount if that board
does not report. For controls use both boards. Divide summed apart, gate or
stuck time by summed play time. Divide link time by play plus link time,
and misses by taps. Skip zero denominators. These signals can overlap. Check short visits,
long gate waits and resets against playtest feedback before changing controls.
For returns count profiles with `game_opened` on separate local days. Exclude
demo and development builds. A missing end event can mean a power cut.

**dawn_visit** records each departure from an area or the end of play.
The final visit closes at the win even if the result stays open. Its earlier
`apart_ms` counter includes Map and Grove. Use `dawn_controls` for play ratios.

| Fields | Meaning |
| --- | --- |
| `game`, `area`, `mode` | Dawn, the area being left and this board's tap or tilt choice |
| `secs`, `apart_ms` | Elapsed seconds in that visit and active frame time in milliseconds near full thread length |
| `maps`, `resets`, `drop` | Map opens, grip resets and whether the pair broke up, including a partner leaving |
| `finds`, `bells`, `mail`, `awake` | Cumulative totals out of 192 discoveries, six story bells and 12 deliveries, then 1 once the deer is awake |

**dawn_step** says how far a pair gets inside a quest and where it gets stuck. Each board sends one when a step's last
action lands, or when the quest is left in the middle of a step. Story cards and the party after a step are not steps.

| Fields | Meaning |
| --- | --- |
| `game`, `mode` | Dawn and this board's tap or tilt choice |
| `quest` | `river` or `mine` |
| `step` | The board of the trip or the pile of rocks, from 1. The last one sent before `dawn_walk` ends is where the pair stopped. |
| `secs`, `tries` | Time in that step and the wrong tries in it, from either player |
| `job` | This player's: `steer` or `water` on the river, `dig` or `prop` in the mine |

Compare visits per area and mode. A large share of time at the limit could
mean players are testing the thread or stuck. Confirm it in play before changing
reach. The finale is part of Hollow. Its round time runs from the latest pairing.
A replayed area can have a higher starting count after the pair shares progress.

### River trip

The host applies both players' commands. Only it records these events, once for the pair.
All include `game=Dawn`, `lead=1`, `trip` (from 1 within a paired walk) and `stage`.
Read them in queue order between a ready `dawn_pair` and `dawn_walk` on the same board.
Trip numbers restart at pairing. A missing host upload can leave only the other side's
`dawn_step` reports. Do not add those times to the host's. A missing end is inconclusive.

**dawn_river_choice** records two kinds of decision.

- `choice=jobs`, stage 0. `first_host` and `first_peer` are the first choices
  (`steer`, `water` or `none`). `conflict=1` means both picked the same job at some point.
  When they have different jobs, `result=agreed` and `host_job` gives the host's final job.
  A departure before agreement gives `result=left` and `host_job=none`.
  `ms` runs from story entry and `vote_ms` from the first vote (−1 without a vote).
- `choice=channel`, stage 3. `result=upper` is the blocked channel and `lower` is the way home.
  The first steering command into a channel has `changed=0`. Switching to the lower channel
  has `changed=1`. Repeating the upper route adds no choice. `ms` runs from stage entry.
  Only the player steering chooses a channel.

**dawn_river_stage** closes each playable stage on arrival or interruption, before celebration.
Stages 1–4 are sand, bridge, fork and pond. `result` is `done` or a walk exit reason.

| Fields | Meaning |
| --- | --- |
| `ms`, `link_ms` | Elapsed milliseconds from launch including drift and radio pauses, and the part spent paused for the link |
| `steer`, `water` | Moves started by the pilot and gate changes made by the other player. A move that bumps still counts. |
| `tries`, `misses` | Sand or bridge collisions (capped at 255), and commands that changed neither course nor gate. These can include taps during motion. |
| `gap_ms` | Longest stretch without reaching a further pool, including the tail, excluding radio waits. Includes thinking and animation. |

**dawn_river_end** is sent at the final landing, or when leaving an unfinished trip.
`result` is `done`, `leave`, `peer_left`, `timeout` or `split`. `stage` is the last board
(0 on the story card). `arrived` distinguishes leaving during a celebration from stopping
mid-board. `start_stage` above 1 means a checkpoint was available after pairing.
`replay=1` means the merged book already had the river rim at entry, even on a resumed replay.
`ms` includes the story, job selection and intermissions up to the result. `mode` is the
walk control setting. A long gap alone cannot explain why a pair waited.

## Learning games

- `times_cards_answer` {fact, grade, correct, ms, box, retry, warmup} (warmup: 1 between another game's rounds)
- `uk_answer` {kind, word, step, rating, correct, ms}, `uk_sentence` {sentence, step, dir, misses, ms, rating,
  correct}, `uk_calibrated` {rating, answers}
- Pets Club's parrot (counts and kinds only, never a word, a line or a name): `parrot_stage` {look} (0 the egg came,
  1 chick, 2 young, 3 chatterbox), `parrot_tap` {look, learned, kind} (what it said: word, line, hello, made or kept, a
  made-up line that once got a seed), `parrot_object` {object} (the room thing tapped: ball, bowl, window,
  door, lamp, dog), `parrot_find` {right, of} (a Find it round), `parrot_tell_dog` {right} (a tile picked: 1 the trick
  asked, 0 another), `parrot_word_learned` {learned} (the count so far), `parrot_seed` {left, kind} (seeds left today; what it was for)
- `book_opened` {lang, pos, shelf, moves} (pos: its place on the shelf from 0; moves: picks since the shelf opened)
- `book_finished` {lang, level, paws, pages, secs, right, first, counted, rating, pace} (pace: the kid's careful ms a word, books.h). `pages` counts text pages only; `secs` is the whole read, picture pages included (2026-12-09), while the pace and the skim check leave the pictures out.

Before this page (when an event held 6 properties) `uk_sentence` lost `correct` and `book_finished` lost `first`,
`counted` and `rating`.

## Windup

- `windup_level` {level, result, tiles, par, runs, secs} once a run ends or a level is left: `result` `solved`, `bumped`
  (a block or the edge), `short` (the program ended away from the star) or `left` (tried at least once, not solved),
  `tiles` in the program, `par` the tiles a key takes, `runs` of WIND UP on this level this visit, one that goes on from where the robot stands too (a miss found with STEP sends nothing; one solved with it is `solved`), `secs` since it opened.

## Kiwi

- `line_made` {game, who, doing, seed, chars, tries, ms} once a line Kiwi says: `who` and `doing` the tiles picked
  (indexes into `games/kiwi/tiles.h`), `seed` the generation seed, `chars` the line's length, `tries` the
  seeds it took (1 to 3; past 3 Kiwi says its stock line), `ms` from the ask to the line shown. Never the line's text.

## The Wrong Island (Island)

The [chapter event dictionary](one-more-night/telemetry.md) covers
`island_visit` (a view, goal, outcome, time and missed touches) and
`island_actions` (optional counts for the same step). The game records them through
the device queue at personal level from entry through exit, including
missing SD media and retry. Demo, anonymous and Off omit both.
The standalone browser chapter sends no events. Rehearsals stay local.

## Adding an event

- Use `telemetry::emit(svc_, name, {telemetry::P(key, value)...})` (`svc_`: the `AppEnter::svc` the game was handed): a literal name, literal keys, a short text or a number.
  It is a no-op when telemetry is off or in the sim and tests. The shell and the firmware call `telemetry::emit(name, ...)` (`os/telemetry_queue.h`).
- Never a name, a typed word that could be one, or anything a kid typed.
- Prefer what the shell already sends; a new event answers a question the ones here cannot.
- Add it to this page in the same change. The anonymous level keeps only `device_started`, `game_opened`,
  `game_closed` and `crashed` with `game`, `seconds`, `reset`, `channel` (`os/telemetry.cpp`).
