# Dawn

Read the app brief first. Two players share one camera. Each board runs the same
game on the round 160×160 grid, expanded 3× with the palette in `art.cpp`.
The little arrow marks the local character. The title and world are silent.

- The fox and mole follow six bells and wake a deer. One player alone cannot
  use a door, ring a bell, open a final chest or complete the grove. Other
  tasks stay available afterwards. Map changes the pair's shared goal. Tale
  tells the local story. Hold Back to leave a walk.
- Both players choose a controller before the radio starts, even on a first
  visit or in demo mode. Each pairing teaches the chosen control while waiting
  for a friend. This replaces the usual optional lesson and level picker.
  `howto::Card` sets the grip, and the first completed grove marks the shell
  lesson complete. When the shell lesson is due and the deer is still asleep,
  Tap players see the six-bell objective. Everyone else using Tap gets a map
  reminder, including players returning to a completed save.
- `game.cpp` handles input, saves and the existing Party radio. Selecting Tap or
  Tilt starts discovery. Stop on leaving, including on loss of the other board.
  Exactly two seats, stable game ID 20. No name or avatar. The on-air frame in
  `game.h` is versioned. Seat zero moves both heroes and publishes a snapshot.
  Lobby 0x30 plus the protocol version keeps releases with different rules
  apart. Commands refer to a room epoch. Both displays center on the same rounded
  poses. Never predict a separate camera or drag a stationary partner.
- `world.cpp` has twelve maps with reciprocal exits. Each exit is a digit or
  letter identifying the destination. Each spot index and zone number is a
  save bit. Keep the order. Spot 0 is a family, 1 the bell or deer, 2–4 local
  supplies (moving notes caught with the thread in Echo), 5–7 babies,
  8–11 lights, 12–14 small chests and 15 the big one.
  `chapter.cpp` chooses tasks. `adventure.cpp` settles them and `walk.h`
  handles collisions, reach and the final three paired marks.
- Both profiles keep the union of their finds when they pair. The first seat's
  room and quest win if both have progress. A new first seat adopts the other's
  progress. A resume starts on safe ground. The final grove restarts at Hollow
  until both finish. No day or clock dependency. `dawn` uses NVS2 and a
  44-byte v1 save. Preserve its layout and the magic in `chapter.h`.
- `make run-test_dawn run-test_dawn_world` tests the in-memory pair, the
  ending and every location. `make snap sim` builds the ordinary emulators.
  Run one per working directory with a `build/host` subdirectory for saves.
  Give parallel pairs different `PORTHOLE_SIM_ROOM` digits (0–9, default 0).
  Both players in a pair need the same digit. This only affects host UDP.
  See [playtest](../../docs/dawn/README.md) and
  [event reference](../../docs/telemetry-events.md).
