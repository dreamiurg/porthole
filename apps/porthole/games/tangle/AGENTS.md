# Tangle: agent brief

A grown-up's game: up to four light trails on a round arena, each steered by tilting the board. A trail that runs
into any line or the wall is out. A round pays a point for each trail you outlast (the last one left gets 3), and the
first to 10 alone takes the match, so a player who never wins a round still sees the score move.
Solo against three bots, or two to four boards nearby in one match (Together, below). Namespace (store) `tangle`, game id 15. Only on the launcher of a Teen or Adult profile
(`App::minAge()` 13); demo mode shows it to the guest.

Look: Phosphor, neon vector lines on black (`render.*`). It is the flat vector exception in `docs/pixel-art.md`: no
pixel grid, no sprites, no bitmap font. Each line is a core and two flat glow bands written only where brighter
(no runtime blending); text is a stroke font on a 4x6 grid drawn with the same pens.

## Player contract

- Title: four bots play a round behind the name; PLAY starts a match. The home sign is a tap there. With Race together
  on (Admin's Device 3/3) PLAY sits a little higher and TOGETHER under it opens the lobby (Together, below).
- Count (1.5 s, `COUNT_MS`): "hold it like you play, then keep still", a ring, and an arrow on your head for the way
  you will go (players start on the diagonals, clear of the score row and the home sign). Straight ahead for the round
  is the hold of the count's last half second, still held at GO, if it is within 18 degrees of level on the steering
  axis (`controls::Stick`, `nearLevel`): a crooked hold is taken as it is; a board tilted further at GO is steering, so
  level is straight ahead. A board never held still starts at 3 s from where it is. A grip changed mid-round and held
  there (a wheel laid flat) becomes the new straight ahead.
- Play: tilt steers (rate control: the tilt sets how fast the trail turns), a tap anywhere but the home sign is the
  round's one hop (500 ms over any line, no trail). Your head's ring is white while the hop is yours and grey once it is
  used; a tap then says "HOP USED". "TAP TO HOP" shows for the first 6 s of a match's first round.
  The wall starts closing at 15 s ("WALL IN N") and stops at 70 px at 35 s, so no round stalls. Once you are out the
  bots finish three times faster, and a tap plays the rest at twelve times ("OUT   TAP TO SKIP"). The home sign needs a hold here (a hand on the case may brush it; a tap says
  "HOLD TO LEAVE"), and it lies under the trails, so nothing on the arena is hidden by it.
- The hints and the score row lie under the heads, in a dim grey every trail's core outshines, so a line is never
  hidden by words.
- Over (2.6 s: the crash alone for 0.6 s, then a card with "+N FOR YOU" and "FIRST TO 10", "TIED ON TOP" once a tie at 10 or more plays on, or "PINK HAS 10" on the round that ends the match), then the
  next round; Win: every player's points, tap to play again (together, the party's: Together, below).
- Grips: held upright or in the wheel puck (os/steer.h's WHEEL), turning the board about the glass steers like a car,
  right of the nose; held in the hands or lying flatter, the trail turns toward the way the board is tipped, on the
  screen (`controls::pointTo`), as a marble would roll. Why each number:
  `docs/tangle/steering.md`.
- Nothing saved (the device's `nvs` partition is nearly full and `nvs2` is not yet board-checked), no sound, no stars.
  Telemetry: one `round_finished` per match (won/lost, seconds, your points, `rounds` played; together adds
  `together` 1 and `boards`, the boards in the party, and is not a warm-up's cue).

## Together

Only while Admin's Race together is on (`lan::radio()` non-null at enter; demo mode never). Off, Tangle is the solo
game and never touches the radio. Code: `together.*` (the payload), `game_together.cpp` (the Game's side).

- Lobby (`tangle_lobby`): TOGETHER starts the radio (once a visit) and opens `os/party.h`'s lobby for game id
  `together::GAME`. It lists "YOU" and the boards on Tangle's lobby (their profile names, lime once in), then the
  gather's seconds. The board taps in by itself after `LOOK_MS` (1 s): a board whose radio just started must hear the
  others unlocked first, or a party of four, which locks at once, would be one it never saw gathering and would not take
  (found by `test_tangle_together`). BACK leaves for the title (the party hears it went); the home sign leaves the game.
- Seats: party slot i plays seat i (colour COLS[i]); `you_` is the slot. Seats past the party, and a board gone, are
  bots the host runs (a gone board's seat from the next round).
- Who is authoritative: each board moves and collides only its own trail (its tilt, its hop); the host also runs the
  bots. Every other trail is a puppet (`Player::remote`: `step()` leaves it alone): `place()` marks the grid all the way
  from its last point, so a gap of lost frames is a straight line, and `putOut()` takes it out when its board says so
  (with the crash). A head that runs into a puppet's line goes out on its own board, which then says so.
- What is sent (`together::Wire`, 164 bytes, `party::PAYLOAD` 180; magic `TNG1`, version 2 (2 added the stage `Again`), `valid()` registered with
  `setCheck`, every field held by `held()`): seq, stage, the host's round id and seed, the bots' seats, the host's
  scores, and up to three tracks this board moves: seat, alive/hopped/air, when it went out (its own round clock), the
  index of its newest point and its last `TAIL` (10) points as int16 x*8 (pen in the low bit) and y*8. Sent every 50 ms,
  so each point goes about four times. Nothing else about the player (root `AGENTS.md` rule 4).
- Rounds: the host starts each (`hostRound`: a new id and seed); a guest starts it on hearing the id (`followHost`), so
  every board has the same starts. Together the count is always `COUNT_MS`, held still or not, so the trails start
  together. A board's Over comes when its own view has one or none left; its "+N FOR YOU" is its own count, the score
  row the host's (`endRound` scores only on the host). The host moves on after `OVER_MS` and ends the match at
  `WIN_POINTS` alone; every board follows it to the Win page, whose scores are the host's.
- Again keeps the party (as Rally's): the host's AGAIN starts the next match for every board still in it (all go to the
  count together, scores from 0); a guest's AGAIN marks the button and sends the stage `Again`, and its Win page says
  "WAITING FOR <HOST>" while the others' say "<NAME> WANTS AGAIN". The host gone on the Win page, the next host's AGAIN
  starts it (one tapped while waiting starts it at once). Home leaves the party, as anywhere.
- Names: each seat's player's profile name beside its colour (`paint::label`): the Win rows (YOU for yours, bots their
  colour word), the Over card ("BRISA TAKES IT", "BRISA HAS 10", shrunk to fit), and the first three letters under
  each score in the score row. A name with any letter the stroke font has no glyph for (Ukrainian, a symbol) is its
  colour word; lowercase is drawn as capitals.
- Left: a member gone (quit or dropped) makes every board left say "<NAME> LEFT  A BOT PLAYS" for `LEFT_MS` (3 s),
  dim, under the trails above the centre (on the Win page in the line under AGAIN).
- Shared time: no fast-forward or skip while together; out, a board watches ("OUT" without "TAP TO SKIP").
- Drops: a member gone (`party::Member::gone`) is out at once on every board, and its seat is a bot from the next round.
  A puppet nobody has spoken of for `QUIET_MS` (3 s) in play is out here, so no round waits on a board in another round.
  The host gone mid-round: its bots go out with it (they are its trails); the next-lowest address hosts, scores the
  round if the old host never did, and runs the bots from the next round.
- Splits heal (`os/party.h`, Heals): a board that lost the rest for `party::DROP_MS` plays on as its own host with
  bots; when the two sides hear each other again, the side whose host has the lower address is the party and the other
  gives way (`Party::gaveWay`). A board that gave way drops what it played alone (`takeParty`): it takes the host's
  scores, seats and round at once, and sends no trail of its own until the party's next round. Back in a count whose
  seats the host dealt while this board was gone, it joins that round and watches the bot the host gave its seat play
  its colour ("A BOT PLAYS YOU  BACK NEXT ROUND"; the round card is the party's, the bot's points this seat's).
  Back mid-round, in a count it would play (it could only start late), or on its own Win page while the party plays
  on, it waits on the round card ("BACK NEXT ROUND", no points of its own) for the next. The party's Win takes it to
  the Win page, which names every board still there. A board that never hears the party again finishes its own match. Two heads crossing within a frame's
  latency can both pass.
- Sim: `tools/together.py OUT --game tangle --players N [--chaos ROOM]` (to the Win page, then with three or more one
  goes Home, the guests tap AGAIN and the host's starts the next count).

## Code

- `tune.h`: every number, steering included.
- `rules.*`: the simulation, a fixed 20 ms step, deterministic from a seed: a 4 px cell grid for collisions (`own`,
  `at`), a grace for your own newest line, random holes in every trail, the closing wall, and the bots (every 80 ms
  each looks seven ways for the longest clear run). Ink and effect rings feed the renderer.
- `controls.h`: the steer from gravity (grip, axis or way on the screen, dead zone, curve) and `Stick` (filter plus the round's neutral).
- `render.*`: a 480x480 layer holds the backdrop and every trail drawn so far; `canvas::Frames` repaints only the heads
  and effects that moved, and a `look` hash the rest. `host/test_tangle.cpp` checks every incremental frame equals a
  full repaint.
- `game.*`: the pages. `debugCmd`: `title`, `play`, `out`, `win`, `lose`, `won`, `wall` (together only `title` and
  `out`). `debug` prints `[tangle ... seat= joint= party_host=]` and the neutral and grip.
- `together.*`, `game_together.cpp`: playing together (above).

## Tests

`host/test_tangle.cpp`: the rules; the steering from IMU traces (a still hand on noisy sensors from the chaos rooms,
spikes, slow drift, a flick); a tilt bot that plays through the same input path with a human's reaction lag, on both
grips; and the renderer. `host/test_chaos_imu.cpp` holds Tangle to zero twitches of a still hand and plays it seeded.
`host/test_tangle_together.cpp`: two, three and four Games on an in-memory radio (`host/tangle_room.h`) through the
lobby, the lock and whole matches (same scores and winner everywhere, no round past the wall's end plus slack, heads out
on another board's trail), a board gone silent mid-round, the host gone mid-match, the payload check, and the radio
untouched with Race together off; names (eight letters and a Ukrainian one) on every page inside the glass, the left
notice on every board, Again's rematch with two and three boards, a guest's AGAIN waiting, and the host gone on Win.
`host/test_chaos_tangle.cpp`: the same room in `host/chaos.h`'s air (`make test` a fast set, `make chaos` the sweep). `host/fuzz.h`'s `tangle` target tampers with the frames of a session.
Playtests: `tests/playtests/e*_tangle_*.txt`.
