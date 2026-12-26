# The harbor and game wheel

![Players, games and log](harbor.png)

Choose a portrait on the lower arc of the harbor. Each player can use the dice or pick a face and scarf.
Six games fit around the player. The center opens the log and the bottom arrows change pages.
The [art compiler](../../tools/harbor_art.py) packs the [illustrations](../../shell/harbor/README.md)
by permanent game ID. The original pictures remain in use on the demo grid.

The [playtest report](crew-playtest.md) includes the child and parent paths, native screenshots and input traces.
The [Settings walkthrough](controls.png) starts with an empty crew. [Home and Back](navigation.png) share a gold
rim across games. The house returns to the wheel and the arrow steps back once.

## Earlier launcher and demo pictures

![The launcher: page one, a press naming its game, page two](after.png)

### Original principles

1. **Fewer pages.** Six games share a page in two rows of three (`shell/launcher.h`), so ten games fit on two pages
   instead of five, and up to twelve fit before a third page appears. A short last row is centered.
2. **The picture is the name.** Each tile is a 38x28 picture filling its whole tile: one bold subject from that
   game's own world on that game's own background color, so two tiles never look alike and a kid who cannot read
   yet still finds their game. Names no longer fit under six tiles, so they are not drawn there.
3. **Names on demand.** A finger on a tile shows that game's name in the yellow caption over the header row; slide
   off and nothing opens. A tap opens the game, as before. The sim asserts every game's name fits the caption.
4. **Nothing else moves.** Home, who is playing, the sun and the page arrows keep their places, sizes and behavior.
   (Since then the mute button moved to the grown-ups' Admin menu and the arrows closed up under the grid.) Every tile is a whole 40x30 (13 x 10 mm) target inside the glass (`host/test_shell.cpp`).
5. **Each game owns its picture.** `games/<game>/art/launcher.png` -> `games/<game>/launcher_icon.h` through
   `tools/launcher_icons.py` (shell palette, integer cell voting, `--check` in `make lint`); `App::icon()` returns it.

## How the pictures were made

Codex CLI 0.160's built-in image tool, 2026-10-31, one request per game with that game's own screen attached
(`snap` after `app <store>`), so each picture keeps its game's colors and style. Originals were downscaled with
nearest-neighbor to 256x256 before committing. Shared prompt, with SUBJECT filled per row:

> The attached image is a screen from one of our kids' games. Use your built-in image generation tool to create ONE
> launcher icon for this game, matching that game's own colors and art style, then copy the resulting PNG into the
> current directory as a.png. Do nothing else. The icon: SUBJECT Style: chunky retro pixel art drawn as if on a tiny
> 38x28 pixel grid (every art pixel a big square block), very bold simple silhouette, thick dark outline, flat colors,
> high contrast, about 10 colors. Full bleed: the background color fills the whole image edge to edge. No border, no
> frame, no rounded corners, no text, no letters, no logos, no UI. Keep everything important inside the middle
> horizontal band (the top and bottom 13% will be cropped off). Square image.

| Game | Subject |
| --- | --- |
| `pets-club` | A happy golden-brown cartoon puppy face with big floppy ears, shiny black nose and a red collar, centered and large, on a bright sky-blue background with a strip of green grass at the bottom. |
| `biscuit` | A warm tan-and-cream puppy head and front paws resting on top of an open book, the whole puppy head fully visible in the vertical middle of the picture, on a plain flat cream background. Very few colors. |
| `marble-kick` | Seen from above: a shiny silver marble rolling across a round green wooden tilt-table football pitch with a little white goal, warm wood rim around it, on a light wood background. |
| `tilt-fc` | Top-down street football: a kid footballer in a red shirt kicking a white soccer ball on a grey asphalt pitch with white lines, a bit of sandy brick around the pitch. |
| `pumpkin-hide-seek` | A grinning orange jack-o'-lantern pumpkin with a little green stem and two candy corns beside it, centered and large, on a deep purple cozy-night background. |
| `plane-radar` | A round dark-green radar screen with glowing green rings, a bright sweep line and one yellow airplane blip, on a dark navy background. |
| `starfighter` | A white-and-blue starfighter with red stripes and twin engines flying upward, centered and large, over deep blue space with a few bright stars. |
| `living-kingdom` | A brave princess-knight girl with brown hair, a gold crown and a raised sword, shown from the chest up, centered and large, with a small castle silhouette behind her on a twilight blue background. |
| `toy-town-life` | ONLY the big smiling face and shoulders of a doll girl with two brown pigtails, rosy cheeks and a pink dress collar, filling most of the picture, on a plain flat mint-green background. Nothing else: no house, no flowers, no details. Very few colors. |
| `racing` | ONLY the back of one big red rally car filling most of the picture width (two round red tail lights, black tires, dark rear window), on a plain flat sandy road with a plain flat blue sky above. No rocks, no scenery details. Very few colors. |

Toy Town, Rally and Biscuit were regenerated once: the first pictures were too busy at 38x28, or cropped the
puppy's head. The second prompts above ask for one big subject and few colors.

![Before: five pages of one to three named tiles](before.png)
## Black-box pass (emulator)

Played on the final build with ordinary input through `snap --serve` (fixture: `reset`, `tilt 0 1000 0`,
`profile Kid 8`; then only `down/move/up/tick/tilt/frame`). Each step was chosen from the rendered frames:

- Picked **Kid** on Who's playing?, landed on page one: six pictures, the right arrow, mute, sun and Home.
- Pressed each picture and read its name in the yellow caption (Pets Club, Biscuit, Marble Kick, Tilt FC, Spooky,
  Radar), sliding off each time: nothing opened.
- Right arrow to page two (Star Fighter, Kingdom, Toy Town, Rally, centered), the same press-and-slide for each, left
  arrow back to page one.
- From a fresh emulator each time, tapped every one of the ten pictures: each opened its own game's first page.

![Every step of the pass, in order](playthrough.png)

Inputs: [playthrough-inputs.jsonl](playthrough-inputs.jsonl) (each `start` is a fresh `snap --serve` after the
fixture). Observation, not changed here: Pumpkin's launcher name is "Spooky" while its title says Pumpkin Hide &
Seek. Not checked: a child finding a game by picture alone, and the device itself.

## Sound moved to Admin (2026-10-31)

Kids never used the launcher's mute button, and the games barely use the buzzer, so sound became one device-wide
switch on the grown-ups' Admin page 2 (`"sys"/"sound"`, on by default, read back after saving). The launcher's bottom
row is now just the page arrows, closed up under the grid. Emulator pass with ordinary input: launcher pages without
mute, Home, the 5 s title hold into Info, Admin, page 2, Sound on to off.

![Launcher pages, then Info, Admin 1/2, Admin 2/2 with Sound on and off](sound-in-admin.png)

Inputs: [sound-in-admin-inputs.jsonl](sound-in-admin-inputs.jsonl).

## Rimshot and Invisible Life redrawn (2026-12-21)

Playtest feedback: at tile size Rimshot's whole ring of bricks read as a colour wheel or a dartboard, with the ball
and paddle as specks, and Invisible Life's pale haze of three small bins and a skyline looked switched off. Both are
now drawn pixel by pixel on the tile's own 38x28 grid by a script in the game (`games/<game>/tools/launcher_art.py`),
to the rule the clearest tiles follow: one big subject caught in the act, filling the tile, on a strong ground.
Rimshot is the bottom of its arena close up (the cream paddle on the rim, the ball just off it, an arc of bricks
with one breaking, on its dark ground); Invisible Life is the green Compost bin, big and smiling with its mouth open,
a banana peel falling into it, on a full-strength green.

![Before (top) and after (bottom), at their real size on the glass](tiles-two.png)

![Page three before and after](tiles-two-page.png)

Source-free pass: an independent tester saw only the three launcher pages, playing a 7-year-old who cannot read well
and a parent, and was asked what each tile's game is about. Before: Invisible Life "no idea" from both and the palest
tile on any page ("looks dimmed or locked"); Rimshot "a candy wheel" (child), "round Breakout, or a spin-and-match"
(parent), the busiest tile on its page. After, in two fresh passes: Invisible Life "feed rubbish to the hungry bin" and
"a recycling or sorting game", the child's first tap; Rimshot "bounce the ball and break the colours" and
"Breakout, sure". Left as found: the ball and paddle are still small at arm's length, and the bin reads to a child as
a green monster more than a bin.
