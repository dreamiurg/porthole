# Hardware

Print files for the handheld case and the steering wheels:

- [puck/](puck/): the case, its replacement parts and the assembly guide
- [steering-wheel/](steering-wheel/): the kids' and adult wheels

Each folder has a complete Bambu Studio project for the H2D, individual meshes for other slicers in `source/`, and earlier print kits and fit trials in `archive/`. The model sources are kept separately; this folder holds the finished files.

## Design intent

- **The case** makes the board cordless in a child's hands, with no soldering and no changes to the board. The board's charger fast-charges at up to 2 A and cannot be changed, so use only a protected single-cell LiPo of at least 2000 mAh, and check its plug polarity with a meter: many cells ship reversed. The board's own slide switch is the power switch, and the flat back keeps the puck still on a table while a child taps.
- **The wheels** are for the tilt games, which are played by tilting the whole puck. Two hands on a wheel hold it steadier than the bare puck, and a thumb still reaches the glass for games that fire or kick on a tap. The puck twists out of the wheel to charge.
