# Caledo: agent brief

A silent toy: glowing glass and mirrors, moved by tilt and finger. It was first called Kaleidoscope, and the folder, the
save namespace `kaleido` (nothing saved) and the picture files keep that name. What was decided and why:
`docs/kaleidoscope/design.md`.

- **The bar is beauty.** Look at every set at full size before calling a change done.
- **Colours blend at run time here**, an exception to app constraint 2: the light is the toy. Nothing flashes.
- **Every pixel is folded every frame**, so count the cost before adding even one instruction to that loop.
- **The simulator does not predict the board's speed.** Measure with serial `M`, or say it is not measured.
- **Both cores draw.** Their halves must never write the same bytes.
