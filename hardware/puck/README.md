# Puck case v3

This is **v3**, the current case, printed and in use. [v4 (beta)](next/) has a power lever, a microSD slot and fewer screws. It is being tested and is not proven yet, so print v3 if you want a case that is known to work.

[Download the complete H2D print plate](puck-H2D.3mf) or [view the illustrated assembly guide](https://porthole.games/hardware/). The same plate is plate 1 of the [whole kit](../porthole-H2D.3mf), with both wheels. One plate makes three pieces. The P026 blue bezel has an orange face ring and `porthole.games` recessed into its outer wall. The lettering faces the person across from the player. The middle plate is blue, and the lower lid is orange, with a globe and `porthole.games` in blue on its outer face: the lettering is a separate part on the blue filament that fills the lid’s first three layers flush. The lid fits the V13 wheel with a 40° clockwise turn.

Bambu Studio estimates **1 h 47 min and 50.5 g of PLA** on the H2D, with 28.9 g of blue (`#164678`) and 21.6 g of orange (`#FF7900`). The project uses two 0.4 mm nozzles, 0.20 mm nominal layers, a textured PEI plate and no supports. Match the two filament slots to your loaded spools before printing.

![The puck taken apart: bezel, board, middle plate, battery and lid](preview/exploded-wide.webp)

In the pictures the middle plate is orange, so that it stands out from the bezel. The print project has it in blue.

![The engraved domain viewed from across the table](preview/far-side.webp)

To add the lettering to a P014 puck, replace only the bezel. Earlier pucks, fit rings and print kits are in the [last tree that kept them](https://github.com/dreamiurg/porthole/tree/d47fbd24c4dcc3b658761fa85bf64104faded53a/hardware/puck/archive).

## Replacement parts

| Print | Bambu Studio project | Individual mesh | H2D estimate |
| --- | --- | --- | --- |
| P025 middle plate | [Middle plate](parts/plate.3mf) | [Plate STL](parts/plate.stl) | 26 min, 9.2 g |
| P024 lower lid | [Lower lid](parts/lid.3mf) | [Lid](parts/lid.stl) and [lettering](parts/lid-lettering.stl) | 41 min, 20.2 g |
| P026 two-colour bezel | [Pinstripe bezel](parts/bezel.3mf) | [Body](parts/bezel.stl) and [pinstripe](parts/bezel-pinstripe.stl) | 40 min, 18.5 g |

For a puck with the P023 plate and P024 lid, print just **P025**. It adds six short, 2 mm-high stops around the pouch, with a 26.5 mm opening on each long side. The lid and the three M3 screw positions match R8.

For other slicers, import the two bezel meshes as parts of one object, keep their alignment, and put the screen-side lip on the bed. Do the same with the lid and its lettering, the lettering on the second filament. Put the middle plate’s broad board-facing surface on the bed with the insert holes facing up. Print the lower lid flat exterior down.

## Part numbers

The pieces carry `porthole.games` and no part number. File names stay the same when a piece is revised; this table names the current one.

| Number | Piece | Files |
| --- | --- | --- |
| P026 | Two-colour bezel with `porthole.games` lettering (its orange ring is the P014 pinstripe) | `parts/bezel.stl`, `parts/bezel-pinstripe.stl`, `parts/bezel.3mf` |
| P025 | Middle plate with six battery stops | `parts/plate.stl`, `parts/plate.3mf` |
| P024 | Lower lid with countersunk M3 seats and `porthole.games` on its outer face | `parts/lid.stl`, `parts/lid-lettering.stl`, `parts/lid.3mf` |

## Parts for one puck

| Qty | Part | Where it goes |
| --- | --- | --- |
| 1 | Waveshare ESP32-S3-Touch-LCD-2.1, flat 2.1-inch version | Screen and controller. [Amazon](https://www.amazon.com/dp/B0DDPQSKJD?tag=dreamiurg-20) |
| 1 | Protected single-cell 3.7 V LiPo pouch, two-pin 1.25 mm connector | The pocket is 36.2 × 57.0 × 10.6 mm. The model uses the EEMB LP103454 pouch, about 34.5 × 55–56 × 10.3 mm. Check the wrapped pack, lead exit and connector polarity against your board. [Amazon](https://www.amazon.com/dp/B08214DJLJ?tag=dreamiurg-20) |
| 1 | microSD card, formatted FAT32 (optional) | In the board’s slot, before the board goes into the bezel. The Wrong Island keeps its pictures on it and needs 31 MB free; every other game runs without a card. |
| 4 | M2 × 4 mm countersunk machine screws | Through the middle plate into the board’s metal standoffs |
| 3 | M2 × 6 mm self-tapping screws for plastic, flat underside, about Ø3.5 × 1.8 mm socket-cap head | Through the bezel side into the middle plate’s Ø1.8 mm pilots. [Screw kit on Amazon](https://www.amazon.com/dp/B0H8CK9QVW?tag=dreamiurg-20) |
| 3 | M3 brass heat-set inserts, 3 mm long, Ø4.50 mm over the knurl and Ø3.90 mm at the pilot | In the ends of the three P025 posts facing the lid. [Amazon](https://www.amazon.com/dp/B0D5V3TZLB?tag=dreamiurg-20) |
| 3 | M3 × 8 mm, 90° countersunk machine screws, length including head | Through the lower lid into the inserts. The seats accommodate Ø6.0–6.7 mm heads. |

## Assembly

The pictures show the puck battery side up, and the dashed lines show where each piece goes. The [guide on the site](https://porthole.games/hardware/) has the same steps with a model you can turn and take apart.

1. With the middle plate out of the device, insert each brass pilot into a post from the battery side. Press it in square with a heated insert tip until flush. Let the plate cool. The nominal pockets are Ø4.10 mm and 4.00 mm deep.

   <img src="preview/step-1-inserts.webp" width="480" alt="Brass inserts over the three posts">

2. If you are using a microSD card, push it into the board’s slot now, contacts toward the board, until it clicks. The slot faces the bezel wall, so a card cannot go in or come out once the board is in the bezel. The fit is close: if the card’s edge catches on the bezel in the next step, press the card further in while you lower the board. The wall then keeps it in.

   <img src="preview/step-2-card.webp" width="480" alt="A microSD card beside the board’s slot">

3. Place the bezel screen-side down on a clean, soft surface. Lower the board glass-first into the bezel so the screen faces down. Align both USB ports with their openings.

   <img src="preview/step-3-board.webp" width="480" alt="The board over the bezel">

4. Set the smooth side of the middle plate against the board’s four metal standoffs, with the six battery stops facing up. Align the wire opening over the battery connector. Drive the **four M2 × 4 mm countersunk machine screws** from the battery side into the standoffs to attach the plate to the board.

   <img src="preview/step-4-plate.webp" width="480" alt="The middle plate and its four screws over the board">

5. Attach the plate to the bezel with **three M2 × 6 mm self-tapping screws**. Start them straight through the side of the bezel into the plate’s radial pilots and stop when the heads seat.

   <img src="preview/step-5-side-screws.webp" width="480" alt="Three screws around the bezel">

6. Check polarity, then pass the lead through the plate opening and plug the battery into the board. Lay the pouch between the stops and route the lead through the side gap, clear of the pouch face and screw seats.

   <img src="preview/step-6-battery.webp" width="480" alt="The battery with its lead plugged into the board">

7. Lower P024 onto the posts. The lid should seat without pressing the pouch or pinching the wire. Fit the **three M3 × 8 mm countersunk machine screws** from the outside and tighten by hand until the heads are flush. The [fastener section](preview/fastener-section.svg) shows the screw and insert fit.

   <img src="preview/step-7-lid.webp" width="480" alt="The lid and its three screws over the battery">

## Power switch

The board has its own small slide switch, behind the rectangular opening in the side of the bezel. The opening is about 6 × 4 mm and the switch sits about 7 mm inside, too deep for a finger. Reach in with a wooden toothpick or another thin tip that is not metal, and push the switch gently sideways. It moves about 2 mm. It cuts the battery only: with a USB cable plugged in, the board stays on.

<img src="preview/switch.webp" width="480" alt="A toothpick in the opening in the side of the bezel">

Earlier versions of this case had a printed power slider here. It did not move the switch reliably, so it is no longer part of the case.

## Models

[Open the assembled model](preview/assembled.glb). Every piece carries its place in the exploded view (`explode`, in metres). The board follows Waveshare’s published 3D model. The model sources are kept separately; this folder holds the finished files.

<sub>Some links here are Amazon affiliate links: same price for you, a little Claude and filament money for me. I appreciate it if you use them when you pick something up. Thank you!</sub>
