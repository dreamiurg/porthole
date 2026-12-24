# Sand Jar: what it is and why

A jar of sand that behaves like one. Ported from an approved browser prototype, then corrected where the prototype was
wrong. Nothing to win and nothing saved: a kid plays with it the way they would with a jar on a shelf.

## Physics rules

These were judged by hand on a board. They are why the toy feels right, so treat them as fixed.

1. **Nothing moves uphill.** Directions are ranked by their true angle to gravity, not by the grid, so a tilt of a few
   degrees matters.
2. **Water finds its level at any angle**, not only along the grid.
3. **Lying flat, nothing slides.** Below a small tilt the sensor only has noise.
4. **Sand stops where it lands.** It loses its speed and does not bounce.
5. **A heap holds, then flows**, like damp sand, a little past the angle where it would look stuck. In the prototype a
   level heap ignored a tilt of 45 degrees.
6. **Sand slides under water** instead of standing in it like a wall.
7. **The finger is solid.** It pushes grains out of the way and squeezes them along the glass; it never traps them.
8. **A shake scatters everything.** It loses nothing.

## The rest

- **The mode button takes the nearest dot**, so a finger that lands between two never falls through into the sand.
- **A press that begins on a button stays the button's**, so changing mode does not shove the sand.
- **Too much work slows the sand down, not the picture.** Half-speed sand after a shake looks natural; a stuttering
  frame does not.
- **Light is mixed while it runs.** Every other game keeps to flat colour. Here the glow, the depth of the water and the
  wet sand are the toy.
- **Buried grains sleep** and cost nothing, which is what makes a full jar possible on this chip.

On a board, all modes ran near 30 frames a second, and about 20 while shaken.
