# Star Fighter: agent brief

A two-minute retro shooter held upright: bank to steer, tap to fire, then a trench and one torpedo. Save namespace
`starfighter`, nothing saved, no sounds. What was decided and why: `docs/starfighter/design.md`.

- **One tap is one shot.** A finger resting on the glass never fires.
- **A board lying flat steers nothing**, because the sensor cannot feel it turn. The card will not start on it.
- **Leaving a flight takes a hold on the home sign**, or a kid firing fast falls out of the game.
- **Rules run in fixed steps from a seed**, apart from input and drawing, so a run can be replayed.
- **Debug stages reach a screen.** They do not prove a kid can get there.

Not checked on a board: steering comfort and frame time.
