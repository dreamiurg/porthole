# Rally for four, on a nearby-boards link

Status: approved by the owner, 2026-12-09, with the recommended answers to the decisions at the end. Mockups: `mockups.png`, drawn over real sim screens from `apps/porthole/tools/together.py`.

**One line:** boards in the same room find each other by radio with no wifi at all (ESP-NOW), and up to four kids
(or adults) race one Rally race together: tap Race!, and everyone who tapped within a few seconds is in.

What exists today (read from the repo, `games/racing/AGENTS.md` "Together", `os/lan.h`, `firmware/net.cpp`):
two boards on the same **home wifi** race over UDP. The transport is already behind one small interface
(`lan::Radio`: start, stop, state, self, send, recv), the sim already runs four instances against each other
(`SimLan`, ports 47800..47803), and the race already has a host that runs the rivals and a guest that shows them.
So this is mostly a new transport under the same interface plus generalising 2 players to N, not a rewrite.

## Part 1. Tech design: the nearby-boards link

### Choice: ESP-NOW, not BLE

| | ESP-NOW | BLE |
| --- | --- | --- |
| Setup | none: every board listens on one fixed channel | none for advertising; a connection per pair for data |
| Many players | one broadcast reaches all boards | a central with 3 links, or advertising-only data (slow) |
| Latency | a few ms, no connection | 7.5 ms+ connection interval, more with 3 links |
| Payload | 250 bytes a frame (v1; IDF 5.4 allows more, we stay at 250 so every build interoperates) | 27-244 bytes |
| Cost on this board | the wifi stack we already link and already run as a "radio job" | a second stack (NimBLE): internal RAM we do not have (the static-RAM guard is at 96 KB) |
| Coexists with wifi jobs | same radio: Rally holds it like the UDP link does today | radio time-sharing with wifi, a known source of hiccups |

ESP-NOW wins on every line that matters for a 20 Hz race of four. BLE would only be worth it to talk to phones,
which nobody asked for.

### Transport

- `net::Nearby` replaces `net::Lan` as the `lan::Radio` behind Rally (firmware only; the interface is unchanged).
  While Rally is open and the screen lit it is one more radio job, exactly like today's UDP job: wifi in station mode
  **without joining any network**, fixed channel 1, `esp_now_init`, one broadcast peer. It lets go when Rally closes
  or the screen goes dark, as today, so the daily update and telemetry still run.
- `self()` is the low 32 bits of the board's MAC (stable, unique enough among four boards; 0 never).
- Frames are broadcast, never unicast: one send reaches every board, no peer table, no retries (a race sends its
  whole state 20 times a second, so a lost frame is replaced 50 ms later). Every frame carries magic + version; a
  board ignores other versions (old firmware simply does not see new boards).
- RX callback copies into the same small ring the UDP job uses today (PSRAM, 6 slots, bump to 12 for four senders);
  the RSSI of each frame is kept so the lobby can show the nearest boards first.
- No wifi network needed at home either: the home-wifi UDP path is removed (one transport, less code).

### Coexistence with wifi (updates, telemetry, clock)

Same rule as today: one radio job at a time. While Rally holds the radio, the update check, Check now, menu wifi jobs
and telemetry wait; telemetry events wait in their PSRAM queue and go out at the next send after Rally closes.
Nothing new to arbitrate. (At a venue with no saved wifi the queue is lost at power-off: see Part 3.)

### A shared "party" for any game: `os/party.h`

The lobby is not Rally-specific, so it lives in `os/` (header + one .cpp, host-tested), on top of `lan::Radio`:

- **Roster:** up to 4 members: address, name (12 bytes), avatar, in/ready flags, last heard, RSSI.
- **Discovery:** while a game's lobby page is open the board broadcasts `Here` every 250 ms with name, avatar, game
  id, and whether its kid tapped in. Other boards list it within ~0.5 s.
- **Join, zero roles:** a kid taps in. As soon as two are in, a short gather window opens (5 s, reset to at least
  3 s by each new joiner, ends at once at four). A tap again before it ends takes the kid out. When it ends the party
  is **locked**: members in tap order, session id = host address + counter.
- **Host election:** the lowest address among the locked members. Nobody sees it. On a drop, the lowest address left
  takes over (see "host leaves" below).
- **Game payload:** each member's frame carries up to 180 bytes of the game's own state; the party adds a 24-byte
  header. The game reads `party.member(i)` and its last payload, and `party.host()`.
- **Drops:** a member silent for 3 s is gone; the game is told (Rally: "Lost Kai, keep racing!").
- **More than four boards in a room:** a party fills to 4 in tap order; boards outside it keep seeing each other and
  can form a second party.

Rally is the first user; a later 2-4 board game would be the second, with no radio code of
its own.

### Rally's sync model

- **Authority:** each board owns its own car (as today). The host owns the rivals and sends them in its frame. Each
  board decides its own finish and time; places come from everyone's finish times.
- **Rate:** 20 Hz (`SEND_MS` 50) plus an immediate send on a change of stage, as today. Four boards x 20 Hz x
  ~200 bytes is well under 1 % of the channel at ESP-NOW's 1 Mbps.
- **Frame (≤ 250 bytes):** party header 24 + stage/track/raceId/levels 12 + own car 16 + rocket hits 4 + host's
  rivals 3 x 28 = 84 → ~140 bytes, like today's 144-byte `Wire`.
- **Start:** the host's countdown frame starts everyone's 3-2-1 on receipt (a few ms apart; a lost frame costs at
  most 50 ms of skew, invisible at a 3 s countdown).
- **Between frames:** other cars are carried forward on their last speed (`GUESS_MS`, as today); a car not heard
  for 300 ms freezes in place rather than drifting.
- **Host leaves mid-race:** the next-lowest board takes the rivals from its last received copy and keeps simulating
  them (the race is a pure function of state and inputs, so the rivals carry on where they were). The others switch
  to it by address. Tested in the host tests with a host pulled at every lap.
- **Rockets:** a kid's rocket only hits rivals (no kid hurts a kid, as today); hits go to whoever hosts the rivals.

### Privacy

Same content as today: **the profile name and avatar**, sent only while Rally's track cards or a race together are
open, plus race state. What changes is the reach: today it stays on the home wifi; over ESP-NOW anyone in radio
range (a room or a house) with a radio on channel 1 could read it, and ESP-NOW broadcast cannot be encrypted.
AGENTS.md rule 4's Rally exception is reworded to match (decision 2 below).

### Test paths

| What | Where |
| --- | --- |
| Party rules: discovery, gather window, lock, election, drops, host hand-over, 5th board | `host/test_party.cpp`, an in-memory hub of N radios with loss (0/10/30 %), delay and jitter |
| Rally with 2, 3, 4 players: a whole race, places, tailwind, host pulled every lap, a frame lost every n | `host/test_racing_together.cpp`, same hub |
| Four sims on one computer, black-box | `tools/together.py --players 4` (SimLan already binds 4 ports); playtester plays one of them |
| Browser emulator | no radio, shows the solo cards (unchanged). Later: tabs pairing over BroadcastChannel |
| Only real boards can show | range through walls, channel 1 noise at a venue, real loss and skew, battery draw with the radio on, the radio handed back to wifi after Rally (next night's update) |

## Part 2. Game design: Rally for up to four

![Six round Rally screens: alone, friends near, joining, grip, race, results](mockups.png)

1. **Alone:** nobody near, the cards exactly as today. A solo board never waits, never sees an empty lobby.
2. **Friends near:** the title gives way to their faces (up to three, nearest first) and a green **Race!**. Same
   place and same button as today's two-board invite, so a kid who knows it knows this.
3. **Tap Race!:** the kid's face lights; faces of those who tapped are lit, others dim; "In! Go in 4" counts down
   once a second kid is in. Tap again to back out. At four it goes at once.
4. **Grip page:** everyone sets their grip; a row of faces shows who is ready. Go waits for all, but a board not
   ready in 30 s is left out ("Kai is not ready") so three kids are never stuck waiting on one.
5. **Race:** the **track is the first kid in's last track** (shown on the grip page). Today's single face marker
   under the place becomes two: the nearest friend ahead (green up) and behind (orange down). Every friend's car
   wears its avatar flag, as today.
6. **Results:** every kid's row in finishing order, "<Name> racing..." for those still going, no cutoff; stars as
   today (`STARS` for the first `STAR_RACES` together a day); Again keeps the party (everyone back on the grip
   page), Tracks leaves it.

**Field:** always five cars: the kids plus rivals to fill (2 kids + 3 rivals as today, 3 + 2, 4 + 1). There is always
a rival to chase and to rocket, and the road never holds more cars than the renderer draws today plus one.

**Catch-up (visible, as today):** tailwind for any kid behind the leading kid (1 s → 5 s, up to +8 % top speed); the
rivals race at the weakest kid's level; the grid puts kids weakest-first. Together times never enter Best times and
never move the adaptive level (as today). The garage is ignored together (everyone stock and red, as today); the
flags tell the cars apart.

**Wheels:** the printed wheels need nothing from the game: grip, dead zone and lock are as today. Adults on wheels
simply race the weakest level, which is the point of a mixed table.

**Unchanged by design:** no sound, no contact between kids' cars, no restart mid-race, pauses (each kid 2 holds; a
hold pauses everyone, "<Name> paused").

## Part 3. Verification and watch

**Before merge (build threads):** the host tests above green under ASan; `tools/together.py --players 4` black-box run;
an independent playtester as a 7-year-old on one of four sims (find friends, join late, back out, lose the grip,
finish last); `/simplify` + `/code-review`; screenshots in the PR.

**The owner's 4-board test (about 20 minutes, after the beta, USB-flashed):**
1. Open Rally on all four: each shows the others' faces within 2 s.
2. Two tap Race!, a third joins in the window, the fourth stays out: three race, the fourth sees nothing change.
3. Race three laps on wheels. Note any car that jumps or freezes.
4. Pull the host's power mid-race (the lowest board; any is fine): the others keep racing, rivals keep driving.
5. Walk one board to the next room: does it drop cleanly ("Lost ..."), and at what distance?
6. Close Rally: next morning all four still took the night's update check (radio handed back).

**Telemetry to add (no names, as today; `docs/telemetry-events.md`):**
- `together_party` {players, wait_ms, outcome: raced | backed_out | not_ready}.
- `round_finished` for a race together gains `players`, `drops`, `host_moved` (0/1), `lost_pct` (frames lost).

**Watch after launch:** share of Rally races run together and players per race; median `lost_pct` (bad: over 10 %);
races with a drop (bad: over 10 %); host hand-overs that end the race. Meetup boards: the telemetry queue lives in
RAM and is lost at power-off, so save a phone hotspot on the four boards (SD card `wifi.txt`) and events go out
between races; otherwise the meetup leaves no numbers again.

## Build plan (after approval)

Two briefs, run in parallel against the in-memory hub; about 4-5 build days in all, well before Jan 12:
- **A. Radio + party:** `net::Nearby` (ESP-NOW job, replaces `net::Lan`), `os/party.h/.cpp`, `test_party`, SimLan
  kept for sims, AGENTS.md rule 4 wording, telemetry `together_party`. 1-2 days.
- **B. Rally for four:** `Wire` v3 on the party, N players in `game_together.cpp`, field of five, host hand-over,
  the lobby and HUD changes in the mockups, `together.py --players 4`, playtest, news entry ("Race 3 friends!").
  2-3 days.

## Decisions (approved 2026-12-09)

1. ESP-NOW replaces home-wifi Together: no wifi needed anywhere; a board on old firmware no longer races a new one.
2. The profile name and avatar go over the air to boards nearby while Rally's cards or a race together are open,
   as today's content, with a wider reach than the home wifi.
3. Four-player Rally as in the mockups: tap Race! to join within a gather window, the first kid in picks the track,
   a field of five, a 30 s grip timeout.
