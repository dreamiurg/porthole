# Marble Kick: agent brief

A tilt labyrinth: roll the ball round walls, holes and keepers into the goal. Save namespace `marblekick`. What was
decided and why: `docs/marble-kick/design.md`.

- **Tilting straight at the goal must fail** from the third level on. In the first version it won every level.
- **The ball can always be freed, and no gap is ball-sized.** A stuck ball looks like a broken toy.
- **Levels are saved by position.** Append only; what is inside a level may change.
- **A changed level has to pass `build/host/test_marble --levels` and `make chaos`**, where a bot plays it with a kid's
  hands. Then refresh the recorded playthroughs with `--write-playtests`.
- **Levels are written with the goal at the top and drawn turned round**, so the home sign never covers it.

## Grip

The board may be flat, upright or overhead, for a kid lying on their back. The sleep rule relies on this: only a board
that is face down and perfectly still may sleep. Nearly face down stays ambiguous, a known gap.
