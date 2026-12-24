# Marble Kick: what it is and why

A wooden tilt labyrinth with a goal instead of a hole. It was the first tilt game, built to learn whether tilting feels
good to a small kid holding the case. Original design:
`docs/superpowers/specs/2026-09-27-marble-kick-design.md` at the repo root.

- **Tilt is the only control in play.** A hand holding the case touches the glass all the time, so taps do nothing and
  leaving takes a hold.
- **Level is however the kid holds it**, lying flat or sitting upright. Asking for a level board first was the thing
  kids failed at.
- **A puzzle, not a funnel.** From the third level, tilting straight at the goal must fail. Walls catch the ball, holes
  swallow it, keepers and moving goals ask for timing.
- **Nothing punishes.** A hole sends the ball to the start with its stars kept. There is no clock.
- **The ball can always be freed.** Any resting place has a tilt that moves it, and no gap is exactly ball-sized. A ball
  that is stuck looks like a broken toy.
- **Stars reward the long way round** and are optional.
- **Solvable is proven by a bot with a kid's hands**: slow, a little off, on a noisy sensor. A recorded perfect solution
  only shows that the physics has not changed.
- **The tray is drawn with the goal at the bottom**, so the home sign never covers it.

Known gap: held within about twenty degrees of face down, which way the ball rolls depends on the exact grip, because
the maths has no answer at exactly face down.
