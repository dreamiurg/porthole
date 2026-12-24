# Rimshot: agent brief

A paddle on the rim, bricks in the middle, steered only by tilting. Save namespace `rimshot`, for the best score. What was
decided and why: `docs/rimshot/design.md`.

## Tilt

- **The paddle goes where the tilt points**, in both grips. Steering its speed made players overshoot.
- **Never add touch steering.** The hand would cover the round screen. A tap only launches a held ball.
- **A new grip is taken at every start and resume**, so the paddle never jumps.
- **A simulated hand in the rule tests sets the floors** for still hands, flicks and catches. Tune against it, then on a
  board: it compares settings, it does not predict people. The open board checks end the design doc.
