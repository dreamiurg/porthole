# Steering wheels

Open [wheel-H2D.3mf](wheel-H2D.3mf) in Bambu Studio and select the plate for your size. Both wheels fit the [R9 handheld puck](../puck/).

| Plate | Wheel | What to print |
| --- | --- | --- |
| 1 | Kids’ P027, 172 mm wide | One upright wheel, Deep Midnight PLA with Hot Orange grips |
| 2 | Adult P028, 215 mm wide | Two Deep Midnight PLA halves and four alignment pins |

### Kids’ wheel

The crossbar stands on a flat about 144 mm long. The H2D project uses two 0.4 mm nozzles, 0.20 mm layers and tree supports from the bed. Map filament 1 to dark PLA and filament 2 to orange PLA. Remove the brim and supports from the finger openings and bayonet socket. The three catches are already part of the wheel. Remove the puck to see the recessed domain and P027 part number. Bambu Studio estimates **6 h 4 min and 124 g of PLA**. [Assembled P027 model](kids/preview/assembled.glb)

### Adult wheel

The plate prints in one filament. Bambu Studio estimates **5 h 27 min and 172 g of PLA**. Dry-fit the four pins and both halves. Check that the puck seats and locks upright before gluing the halves together. The front contains the three catches and the recessed domain beside part number P028. For the optional Midnight Lime finish, paint the ribbed areas on both halves in the slicer before printing. [Adult STLs](adult/parts/), with the [alignment pin](parts/alignment-pin.stl) on its own

### Mount the puck

With the screen facing you, line up the three groove openings with the catches. Press the puck into the socket and turn it clockwise about 40° to the stop. Turn counterclockwise and lift to release. Remove the puck to connect a USB cable.

## Layout

The two sizes are the only variants: `kids/` and `adult/` each hold their parts and preview, and `parts/alignment-pin.stl` is shared. The one H2D project, `wheel-H2D.3mf`, has a plate for each size.

| Variant | Current | Files |
| --- | --- | --- |
| Kids’ | P027 | `wheel-H2D.3mf` plate 1, `kids/preview/assembled.glb` |
| Adult | P028 | `wheel-H2D.3mf` plate 2, `adult/parts/front.stl`, `back.stl`, `pins-4.stl` |
| Adult, next | P030, not yet print-tested | `adult/next/`: `wheel-H2D.3mf`, assembled model and previews |

`adult/next/` holds the candidate that replaces P028 once a test print fits. It uses the kids’ recessed puck socket and is one piece that prints upright on a flat and in two colours, like the kids’ wheel: grips and the `porthole.games` floor mark with its globe on filament 2. When it is accepted it replaces the two halves and pins above and `next/` goes away.

[Earlier wheels and fit trials](https://github.com/dreamiurg/porthole/tree/d47fbd24c4dcc3b658761fa85bf64104faded53a/hardware/steering-wheel/archive) are kept in the history.
