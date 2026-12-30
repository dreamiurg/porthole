# Pixel art on Porthole

How a pixel-art game on this board should look, and how to check it. It applies in full to the games drawn on an
art grid (the table below); the parts marked "every game" apply to all of them. It adds to the app brief's hard
constraints (`../AGENTS.md`: round screen, flat colours, each game's own look) and never overrides them.

Credits: adapted from ["How to Make Real Pixel Art Games with AI"](https://mopan.ai/blog/how-to-make-real-pixel-art-games-with-ai)
by the Mopan Team. It follows that guide's eight principles; the wording and the numbers are our own, fitted to this
board.

## Which games are pixel art

The panel is 480x480 physical px under a round bezel. A pixel-art game draws on a smaller **art grid** and enlarges
it by a whole number with nearest-neighbour, so each art pixel is a square block of panel pixels.

| Game | Art grid | Scale | Palette | Known differences |
| --- | --- | --- | --- | --- |
| Shell (demo grid, profile keyboard, rest) | 160x160 | 3x | 32, shared (`os/api/palette.h`) | The harbor and grown-ups' menu use RGB565 and native type |
| Pets Club | 160x160 | 3x | 32, shared with the shell | Ukrainian words are native anti-aliased text over the grid (the 8x8 font has no Cyrillic) |
| Spooky (Pumpkin Hide & Seek) | 160x160 | 3x | 19, its own | |
| Dawn | 160x160 | 3x | 32, its own | |
| Star Fighter | 160x160 | 3x | 24, its own | |
| Kiwi | 160x160 | 3x | 19, its own (not checked on screen) | Words are native anti-aliased Andika Bold (the books' reading font) on solid panels (the bubble, the tiles) |
| Rimshot | 160x160 | 3x | 26, its own | Bricks rasterised once a wave from their ring data; a 3x5 pixel font |
| Sand Jar | 160x160 cells | 3x | no cap | Grains are lit and blended at runtime (approved); its buttons are native circles |
| Goldwake | 240x240 scenes | 2x | 64 scene and sprite colours | Native labels, reticle and controls |
| Lemon Lane | 240x240 scenes | 2x | 128 shared across scenes | Native controls, labels, stamps, cups and coins over the scenes |
| Toy Town | 240x240 scenes | 2x | 64 per source image (not checked on screen) | Native text and buttons over the scenes |
| Kingdom | 240x120 scenes | 2x | not reduced, on purpose | Native text panels beside the scenes |

Rally, Biscuit, Marble Kick, Tilt FC, Radar, Times Cards, Invisible Life, Tangle, Caledo, Windup, Whereabouts and Fifty are drawn at native
resolution and are not pixel art; only the "every game" parts apply to them. Caledo is the glass exception:
its light is blended, smoothed and dithered at runtime, every pixel, because that is the toy. Tangle is the flat vector exception: neon lines on
black, each a core and two glow bands of flat colour (a pixel is written only where the new one is brighter, so
nothing is blended at runtime), and a stroke font drawn with the same pens instead of a bitmap face. Rally's skyline and road share one 2x grid and each track's
pictures one 64-colour palette (the cars and pickups another of 128; the car itself is drawn by hand in three frames,
straight and leaning into each turn, `docs/racing/art.md`), but its sprites scale with depth on its
pseudo-3D road and its smooth Russo One type replaced a pixel face that read poorly, so it is checked as native.

`LOOKS` in `tools/pixel_audit.py` holds the grid and cap for the checks. A new game, or one that changes its grid or
palette, updates both tables, and a game that knowingly differs says so in its own `AGENTS.md`.

## 1. One grid

- Choose the grid before drawing anything, and draw every asset for it: 160 (3x) for a whole screen of pixel art,
  240 (2x) for detailed scenes. Those are the only two; 480 is native and not pixel art. The 160 grid is the indexed
  framebuffer's own (`gfx::fb`, enlarged once by `gfx565::expandIndexed3()`), so it costs no extra RAM.
- One pixel size on a screen. Sprites, tiles, effects, icons and the play area's own buttons all sit on the same
  grid. Pixels of two sizes side by side ("mixels") are the most common way pixel art goes wrong.
- Smooth native text or UI is allowed only kept apart from the pixel world: on its own screen or its own solid panel,
  never drawn over a sprite or a scene. Text over the scene is a mixel; the table lists where a game still does it.
- Size things to the grid. On the 160 grid a tile is 8 or 16 art px and a character one to two tiles tall. A face
  at that size is a few deliberate pixels: draw characters in code or a rig (Pets Club's dog), and keep generated
  pictures for set pieces (principle 7).
- The round glass is the canvas. Compose around the centre; nothing that matters goes where the circle cuts the
  grid; every target and glyph stays inside the circle (hard constraint 1).

## 2. Crisp scaling, steady motion

- Enlarge once, by a whole number, nearest-neighbour. Never draw a sprite at a fractional scale or with a smooth
  filter; 480 divides by 3 and 2 exactly, so there is never a reason to.
- Step the game on a fixed timestep, so its speed does not depend on the frame rate (Tilt FC's match does).
- Pick one way to move things and keep it per game: whole art pixels (crisp, steps of 3 panel px on the 160 grid) or
  smooth movement at panel resolution. A sprite that moves sometimes by panel pixels and sometimes by art pixels
  looks like it stutters.

## 3. One palette

Every game: its own fixed palette (root rule 7), named in one place (its art tool or render file).

- A pixel-art game draws only its palette, UI and effects included. Budget by grid: 16 to 32 colours on the 160 grid,
  up to about 48 on the 240 grid. The cap in the table is what the check holds.
- Each material gets a ramp of 4 to 6 colours from dark to light, and the hue turns along it, about 20 degrees a
  step: shadows toward blue or purple, lights toward yellow. A ramp that only darkens reads as mud.
- Value before hue (every game): the player, hazards and anything tappable must stand apart in grayscale, at least
  15 L* (CIE lightness, 0 to 100) from the background behind them and from the other side's players.
- RGB565 has 32 levels of red and blue and 64 of green. Two palette colours closer than one 565 step are the same
  colour on the panel, so keep neighbouring swatches at least 8 apart in red and blue (4 in green, 8-bit values).
- Colour computed at runtime (a tint, a fade, night) snaps back to the palette, as the indexed tint tables do. A
  variant, a flash or day and night is a palette swap.
- Dither rarely, and anchor the pattern to the world, never to the screen.

## 4. One light

- Shade in flat clusters of one colour; a lone pixel reads as noise. Avoid pillow shading (darker toward every
  edge), banding (stair-steps of equal width) and uneven jaggies.
- One light direction per game, top left unless the game has a reason, and every asset agrees with it.
- Outlines are selective: lighter on the lit side, darker in shadow, taken from the fill's own ramp, on characters
  and pickups; none on backgrounds. Black lines on everything flatten the picture.
- Light is painted into the art. A glow is two or three flat rings, each darker than the last, never a
  semi-transparent circle.

## 5. Depth from layers (every game)

- Far layers are paler and lower in contrast; the play layer has the most contrast and detail; a foreground never
  covers something the kid must see or tap.
- UI stays put: it never shakes, bobs or scrolls with the scene.
- A kid's hand covers part of the glass while playing: keep what changes during play visible around it.

## 6. Motion in whole pixels

- Animate with drawn frames, each with its own duration, few and well timed: 2 to 4 for an idle, 6 to 8 for a walk
  or run. Hold key poses a little longer; draw squash and stretch as frames. Keep each cycle's frames and holds in
  one table every screen uses (Pets Club's dog: `dogcycle` in `game.cpp`).
- Never rotate or stretch a sprite in code. A mirror (`flipx`) and turns of 90 degrees are fine; draw anything else.
- A hit or a catch flashes white for a frame. Particles are small squares that step a whole art pixel and darken
  through the palette, never fading with transparency.
- Give characters idle life (a blink, a breath, a sway) so a still screen is never a frozen one.

## 7. Generated art on the grid

Generated pictures imitate pixel art without a real grid: uneven pixel sizes, soft edges, thousands of colours, half
transparent backgrounds. Every one goes through a converter in its game, never straight in: Pets Club's
`games/pets-club/tools/covers.py` and `pictures.py`, Spooky's
`games/pumpkin-hide-seek/tools/gpt_art.py`, Rally's `games/racing/tools/pictures.py`.

1. Brief with numbers: the size in art pixels, the palette's hex values, the light direction, the outline rule, a
   flat key colour behind it.
2. One style sentence per game, reused word for word in every prompt; keep the prompts in the tool.
3. The first approved asset is the reference image for the next.
4. The same cleanup for every asset: find the picture's own grid; give each cell its **most common** colour, never
   an average, which invents colours; reduce to the palette; make each pixel fully opaque or fully transparent.
5. Match the grid to the picture: shrinking a detailed picture far below its own pixel density destroys it. If a
   picture needs more pixels than the game's grid gives it, it is the wrong picture for that grid.
6. Judge converted assets side by side, composited into the real screen, never the raw images.

## 8. Rules as numbers, and look

- Every art brief, to an agent or a tool, states the numbers: grid and scale, sizes in art pixels, the palette, the
  light, the outline rule, frame counts, the font. "Pixel art" alone pulls in an average look.
- Leave out the stock "retro" clichés: scanline filters, synthwave sunsets, neon rain, glowing mushrooms, black
  outlines on everything.
- Check by measuring, then by eye (below). The first working version is a blockout; polish comes in rounds after.

## Checks

- `make playtest` measures every RGB565 `snap` against its game's entry in `LOOKS` and adds a **Pixel art** section
  to `build/playtest/report.md`: colours on the glass over the palette cap, and the share of art pixels that are not
  one flat colour on the game's grid (native text, a smooth shape, a blend or a second pixel size). Indexed frames
  are on the 160 grid in 32 colours by construction and are not measured. It is report only and never fails a run;
  read it when you change a pixel-art screen.
- `python3 tools/pixel_audit.py "Game name" build/host/a.bmp ...` measures your own `tour` shots the same way.
- By eye, in every review of new art: the screenshot in grayscale (`Image.open(p).convert("L")`), the busiest area
  cropped at 1x and zoomed, reviewed by a fresh agent that has not seen the game, and the table above for
  what the game is allowed to differ on.

## Further reading

The guide points to open pixel-art agent skills and cleanup tools (MIT) worth reading before building more tooling
here: codixel, pixel-art-studio, pixelcore and sprite-stacking; Pixel Snapper, unfake.js and proper-pixel-art.
