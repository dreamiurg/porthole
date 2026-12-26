# Puck case v4 (beta)

**This is a beta. It is being tested and is not proven yet.** It fits together on the computer and slices without supports, but no printed copy has been checked. For a case that is known to work, print [v3](../).

[Download the H2D print plate](puck-H2D.3mf) or [see it on the build page](https://porthole.games/hardware/#v4).

What changes from v3:

- A power lever on the side moves the board’s own switch.
- Two halves and four screws hold everything: no inserts to melt in, no screws through the side.
- The microSD card goes in from outside.
- One USB opening, for the port that charges the board and takes new firmware.
- 32 mm tall instead of 26 mm. The round hole in the back is for a contact that a future accessory will use. It can stay empty.

It is drawn with the same twist lock as v3, but no printed copy has been tried in a wheel yet.

![The v4 case taken apart: front half, lever, board, battery cover, battery, back half and four screws](preview/exploded-wide.webp)

## Print

One plate makes four pieces, in one colour and with no supports. Bambu Studio 2.9.2 estimates **1 h 45 min and 54.2 g of PLA** on the H2D, with two 0.4 mm nozzles and 0.20 mm layers. The colours in the pictures only set the pieces apart.

| Piece | Mesh | Side on the bed |
| --- | --- | --- |
| Front half | [front.stl](parts/front.stl) | The lip around the screen |
| Back half | [back.stl](parts/back.stl) | The flat outside |
| Battery cover | [cover.stl](parts/cover.stl) | Either |
| Power lever | [lever.stl](parts/lever.stl) | Flat side, solid infill |

The meshes already lie the right way up. The lever’s fit depends on the printer: if it does not switch the board on and off every time, please [open an issue](https://github.com/dreamiurg/porthole/issues).

![The four pieces on the print bed](preview/printed-parts.webp)

## Parts for one puck

| Qty | Part | Where it goes |
| --- | --- | --- |
| 1 | Waveshare ESP32-S3-Touch-LCD-2.1, flat 2.1-inch version | Screen and controller |
| 1 | Protected single-cell 3.7 V LiPo pouch, two-pin 1.25 mm connector, about 34.5 × 56 × 10.3 mm | Between the cover and the back half. Check its plug polarity with a meter first. |
| 4 | M2 × 10 mm countersunk machine screws, length including head | Through the back half into the board’s metal standoffs. Longer ones can press on the board. |
| 1 | microSD card, formatted FAT32 (optional) | Through the slot in the side, at any time |
| | Thin foam tape and a piece of strong tape | Under the battery, and over the round hole |

## Assembly

1. Lay the front half face down on a clean, soft surface. Lower the board in with the glass down, and line up its USB port with the opening.

   <img src="preview/step-1-board.webp" width="480" alt="The board over the front half">

2. Drop the lever into its slot from behind. Its round barrel turns in the slot, and its fork goes around the small knob of the board’s switch.

   <img src="preview/step-2-lever.webp" width="480" alt="The lever over its slot">

3. Check polarity and plug the battery into the board. Lay the cover on the four standoffs with the lead out past its edge, then lay the battery on the cover with a strip of foam tape between them.

   <img src="preview/step-3-battery.webp" width="480" alt="The battery and its cover over the board">

4. Close the round hole in the back half from inside with strong tape, so that nothing can poke the battery through it. Put the back half on: three keys let it fit only one way. Keep the lead clear of the seam and the posts. Drive the four M2 × 10 mm screws in evenly and stop when they are snug.

   <img src="preview/step-4-back.webp" width="480" alt="The back half and its four screws">

5. If you use a microSD card, push it into the slot in the side, contacts toward the screen, until it clicks. Push again to let it out.

   <img src="preview/step-5-card.webp" width="480" alt="A microSD card in front of its slot">

6. Unplug USB and try the lever on battery power, because the switch cuts the battery only. Stop using the case if the battery gets warm, swells or is pressed by a part.

[Open the assembled model](preview/assembled.glb). The board follows Waveshare’s published 3D model. The model sources are kept separately; this folder holds the finished files.
