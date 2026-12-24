# Windup: agent brief

A first programming puzzle: lay command tiles round the rim, wind up the robot, watch it walk to the star. Save namespace
`windup`. What was decided and why: `docs/windup/design.md`; the approved design:
`docs/specs/2026-12-23-windup/design.md` at the repo root.

- **A level that teaches repeating or jumping cannot be solved without it.** The test tries every program that fits. A
  level is not done until it passes.
- **A repeat tile repeats what comes before it.**
- **A bump is not an error**: no red, the robot stays where it stopped, the program is kept.
- **Two ways to run, all at once and step by step.** No third.
- **One sound**, for a solved level.
- **The font has digits, capitals, x and /.** Any other letter draws as a box until it is added.

Not checked on a board: the tiles on the rim under a small finger.
