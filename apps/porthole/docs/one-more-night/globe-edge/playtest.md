# Island: globe playtest

**Ready**, after one fix. Two independent plays of both globes, in the simulator and in the browser. Each player was a
simulated child who was told only to find the game and travel, not what had changed. No real child, and no board: touch
noise, glide smoothness and frame rate are not covered here.

![Before on top, after below](before-after.png)

## First play: Mira (invented), 7

**Needs another pass.** Simulator `ce507257`, pictures `c54ffc616b4847c0`.

- **Major:** a tap whose finger slipped 3 px turned the globe and lost the tap, on a country, the top button and the
  ring. Now a slip of up to 5 px still counts as the tap, and the land follows the finger meanwhile.
- **Minor:** "North of Lisbon" stayed while the globe showed India.
- Double taps, slides off a button, long presses, waiting, leaving and coming back all behaved.

## Second play: Oskar (invented), 8

**Ready.** Simulator `ca1139fe`, same pictures. A fresh player. No Blocker or Major.

He got lost over the Arctic, came back with "Find Portugal" and travelled to Horta. On the second globe one drag down
brought up Iceland. [inputs.txt](inputs.txt) holds the way to each globe, from a fresh device, in 160x160 px.

| Slip, px | Console | Browser |
| --- | --- | --- |
| 0 to 5 | Counts as the tap | Counts as the tap |
| 6, 8 | Turns the globe | Turns it from a country, still counts on the top button |

A short flick glides for under a second. A tap 60 ms after a flick only stops the globe. Sliding off a button never
presses it.

| Finding | Answer |
| --- | --- |
| "North of Lisbon" is hard when the marker says "Portugal" | The first hint is now "Drag down to go north" |
| Two taps 500 ms apart on "Find Iceland" open Iceland before it is seen | Kept: 450 ms already guards a double tap |
| A full flick coasts little | Kept: the glide is meant to be small |
| A tap just past the Portugal dot names Spain | Kept: Spain is there |
| Tapping the sea leaves no hint | Kept: the hint returns after a pause |

Two changes came after this play: that hint, and the top button, which on the console now stays lit and counts for a
slip of up to 8 px, as every other button does. The native tests cover both, the picture above shows the hint, and
there was no third play.
