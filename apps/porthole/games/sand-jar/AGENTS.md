# Sand Jar: agent brief

A silent tilt toy: sand, water and stars poured by the motion sensor. Save namespace `sandjar`, nothing saved. What was
decided and why: `docs/sand-jar/design.md`.

## Physics

The numbered physics rules in the design doc were judged by hand on a real board. A change to one needs a new hands-on
check, not only green tests.

- **Colours blend at run time here**, an exception to app constraint 2: the light is the toy.
- **Too slow? Use less sand, then slower steps**, before touching the rules.
- **The grid borrows the chip's fast memory while the toy is open.** Give it back on leaving and in the dark, or other
  games and the update run short.
- **A partial redraw must equal a full one**, pixel for pixel.
