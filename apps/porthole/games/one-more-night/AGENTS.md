# The Wrong Island

Island (ID 21) is a round-screen adventure for fluent first and third graders.
Read the [design and build guide](../../docs/one-more-night/design.md) for
chapter structure, map rules, art, the browser build and the SD pack.

- Give each screen one idea in short, natural English. Let puzzles carry the
  challenge. Keep clues visible when needed. Make detours playable. No timers,
  forced waits or lost discoveries. A returning player can use the journal.
- Keep the browser's round display on black, with the default arrow and no
  hover hints. A background tap briefly lights up the objects. Only an object
  or button advances the story. Every scene has a way back.
- Check the full tram path, rails, wire, wheel contact and pedestrian clearance
  at both stops. Inspect doors from both sides. Check foreground characters,
  animation and hints against both caption crops. Movement never changes the
  save or emits events.
- Keep place and scene IDs stable. Append to `tools/cards.mjs`. Update
  `trip.cpp` alongside `chapter.js`. Preserve older saves in `island`.
  Replay uses a temporary trip. Only the browser player writes its local save.
- Run `make island-card` in the app after changing panels or controls. Keep
  earlier pack releases intact. Verify the published bytes before flashing.
- Test both crossings, both photo routes, saved and new clues, and reload
  during a puzzle. Compare [native evidence](../../docs/one-more-night/native.md)
  with the browser. Exercise missing media and sleep.
- Retest [first sessions](../../docs/one-more-night/telemetry.md) after adding
  any action or page. Keep local gesture recordings private and the recorder
  out of the packed game. Use synthetic players for public evidence.
