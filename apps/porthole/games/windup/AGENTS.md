# Windup: agent brief

A first programming puzzle: lay command tiles round the rim, wind up the robot, watch it walk to the star. Save
namespace `windup`. What was decided and why: `docs/windup/design.md`; the approved design:
`docs/specs/2026-12-23-windup/design.md` at the repo root.

- **A level that teaches repeating or jumping cannot be solved without it.** The test tries every program that fits. A
  level is not done until it passes.
- **A repeat tile repeats what comes before it.**
- **A bump is not an error**: no red, the robot stays where it stopped, the program is kept.
- **Three controls**: WIND UP and STEP go on from where the robot stands, RESET takes it back. No fourth.
- **The robot is always where the program on the rim would have brought it.** It goes home only
  when asked, or when a tile it has already done changes; one that bumped is not done. STEP never sends it home.
- **Par is the shortest program there is**; the test proves it.
- **One sound**, for a solved level.
- **The font has digits, capitals, x and /.** Any other letter draws as a box until it is added.

Not checked on a board: the tiles on the rim under a small finger.
