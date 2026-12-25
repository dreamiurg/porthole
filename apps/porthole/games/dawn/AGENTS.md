# Dawn: agent brief

A top-down adventure for two boards that share one camera, each player steering by touch or tilt. Save namespace `dawn`.
Playtests and pictures: `docs/dawn/`.

- **Maps, spots and zones are saved by position.** Append only.
- **The shared camera is never predicted.** Both boards show the host's, or the two players argue about what is there.
- **Progress is merged when two boards pair.** An empty save must never wipe out a full one.
- **A change to the wire format bumps its version**, so old and new boards never share a lobby.
- **A two-player quest is tested by two players**, one agent per screen, who pass each other only what they would say
  aloud. One tester driving both seats hides a quest nobody understands. Its rules: `docs/dawn/quests.md`.
- **The radio runs only from choosing Tap or Tilt until leaving the pair**, and sends no name or avatar.
- **Pairing and the merge are swept in bad air.** Run `make chaos` after changing either, or the shared camera.
- **Two simulated pairs at once need different `PORTHOLE_SIM_ROOM` values**, or they find each other.
