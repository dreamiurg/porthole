# Hardware

Print files for the handheld case and the steering wheels. [porthole-H2D.3mf](porthole-H2D.3mf) is the whole kit in one Bambu Studio project:

| Plate | What it prints | Filament 1, dark | Filament 2, accent |
| --- | --- | --- | --- |
| 1 | The puck, v3: bezel, middle plate and lower lid | Bezel, plate, lid lettering | Bezel pinstripe, lower lid |
| 2 | The kids’ wheel, upright | Wheel | Grips, socket-floor mark |
| 3 | The adult wheel, upright | Wheel | Grips, socket-floor mark |

Each plate keeps the settings of its own project below: the puck plate prints with no supports or brim, the wheels with tree supports and an automatic brim. Load dark PLA in slot 1 and the accent in slot 2. Bambu Studio 2.9.2 estimates the whole kit at **15 h 11 min and 335 g of PLA** (237 g dark, 98 g accent): plate 1 1 h 47 min, plate 2 5 h 37 min, plate 3 7 h 48 min. The kit uses the wheels’ filament profile (PLA Matte) on every plate; the puck’s own project keeps its PLA Basic profile and blue and orange colours.

- [puck/](puck/): the case, its replacement parts and the assembly guide
- [steering-wheel/](steering-wheel/): the kids' and adult wheels

Only the latest version of each piece is kept. Each part folder has the same shape:

| Path | What it holds |
| --- | --- |
| `porthole-H2D.3mf` | The whole kit, one plate per part |
| `<part>/<name>-H2D.3mf` | The complete Bambu Studio project for the H2D, for printing one part |
| `<part>/[<variant>/]parts/` | Individual meshes and single-piece projects for other slicers or replacements |
| `<part>/[<variant>/]preview/` | Assembled models and pictures |
| `<part>/<variant>/next/` | A candidate waiting on a test print, with the same names; it replaces its parent once it fits |

| Part | Variant | Current | Project |
| --- | --- | --- | --- |
| [Puck](puck/) | v3 | P026 bezel, P025 plate, P024 lid | [puck-H2D.3mf](puck/puck-H2D.3mf); kit plate 1 |
| [Puck](puck/next/) | v4 (beta) | Printed and assembled, but the front half can be pulled off | [puck-H2D.3mf](puck/next/puck-H2D.3mf) |
| [Steering wheel](steering-wheel/) | Kids’ | P027 | [wheel-H2D.3mf](steering-wheel/wheel-H2D.3mf), plate 1; kit plate 2 |
| [Steering wheel](steering-wheel/) | Adult | P030 | [wheel-H2D.3mf](steering-wheel/wheel-H2D.3mf), plate 2; kit plate 3 |

All projects use the H2D with two 0.4 mm nozzles, 0.20 mm layers and PLA. File names never change between versions. Every piece carries `porthole.games` and no part number: the number in the table above and in the part READMEs names the current version of each piece. Earlier versions stay in the git history. The model sources are kept separately; this folder holds the finished files.

## Design intent

- **The case** makes the board cordless in a child's hands, with no soldering and no changes to the board. The board's charger fast-charges at up to 2 A and cannot be changed, so use only a protected single-cell LiPo of at least 2000 mAh, and check its plug polarity with a meter: many cells ship reversed. The board's own slide switch is the power switch, and the flat back keeps the puck still on a table while a child taps.
- **The wheels** are for the tilt games, which are played by tilting the whole puck. Two hands on a wheel hold it steadier than the bare puck, and a thumb still reaches the glass for games that fire or kick on a tap. The puck twists out of the wheel to charge.
