# Rally: agent brief

A silent three-lap race for kids, steered by turning the board like a wheel. Save namespace `racing`. What was decided
and why: `docs/racing/design.md`; read it before changing play.

- **The difficulty level is never shown**, not even in the garage. A number would turn the race into a grade.
- **An obstacle hits exactly where it is drawn.** Kids were hit by rocks they had dodged. Change picture and hit box
  together.
- **Losing speed is the only penalty**, and every driver finishes, an idle one included.
- **Difficulty is held by simulated drivers in the rule tests.** If a tuning change breaks a band, the change is wrong;
  never widen the band to fit.
- **The race depends only on its inputs**, with no clock or global state. Replays, tests and races together need that.
- **Stars are paid in one place** (`purse.h`), so the rule for them is changed once.

## Save

Its size cannot grow: the old store has no room. Track, mode and look numbers are on kids' boards, so append only.

## Together

Four boards race over the radio. Boards on different versions must never share a lobby, so a change to the wire format
bumps its version. Everything heard from the air is held to a sane range, since a bad frame must not break a race.
Garage parts and best times stay out, so the cars are equal; the rivals race at the weakest kid's level. Test with `make
chaos` and `tools/together.py`.

Not checked on a board: frame time and comfort in the wheel.
