# Lemon Lane illustrations

These nine square WebP backgrounds came from the built-in ImageGen tool. The game draws buttons, icons, letters and
receipts separately. The launcher uses the lemon sign in `cart.webp`, a 252×252 crop starting at (309, 0).

To repack replacement WebP art, run `python3 games/lemon-lane/tools/lemon_art.py --convert-source` from the app directory.
Keep the resulting indexed `scenes.png` and generated includes together. The `--check` command verifies the source
digest and repacks the indexed strip without rerunning color selection.

## First five scenes

Prefix each prompt with the following shared paragraph. Use `cart.webp` as the reference for `buyers.webp`,
`cafe.webp` and `picnic.webp`. Use `picnic.webp` for `dogs.webp`.

Create one SQUARE full-bleed 1:1 BACKGROUND ASSET for an original illustrated handheld game called Lemon Lane. Art
direction: a pocket-sized Italian seaside market made of cut colored paper. Professional midcentury Italian citrus
crate graphics meets a beautiful contemporary children's picture book. Sunlit creamy yellow, deep saturated petrol
blue shadows, tangerine, coral, inky teal, fresh mint and lagoon turquoise sea. Bold, delightfully irregular
silhouettes, crisp flat gouache shapes, sparse fine printed-paper grain and a few dry brush marks, controlled
two-tone shadows cast to the right, very readable at tiny sizes. Expressive simple animal faces with very dark ink
eyes, no heavy black outlines. Delicious, playful, beautifully composed, uncluttered. No text, numbers, letters,
logos, watermark, UI, framing, borders, circle, vignette, or typography at all. No photorealism or 3D. The world
must run right out to the edges of the square. For later round screen layout keep all crucial faces and the hero
inside the central 70% of the square. Extreme upper and lower fifths are quiet scenery for later UI overlay.

### `cart.webp`

SCENE: the very first lemonade stand. From a slightly raised straight-on viewpoint, one big charming homemade
honey-yellow wooden lemonade stand with two wheels and jaunty yellow-and-ivory scalloped striped awning, a big
cut-out WHOLE LEMON emblem with green leaf above it, on a warm apricot stone promenade. Behind its counter,
front-facing, a single charming brown river otter kid shopkeeper with pale round muzzle, round little ears, cobalt
blue neckerchief and tiny white apron smiles with eyes OPEN. A glass pitcher of yellow lemonade on the right and a
neat pile of real lemons on the left. A tiny single coral stool beside the stand and a curious white gull.
Background glimpses of the sparkling turquoise bay with a white sailboat at left, a distant pale hillside harbor, a
few big citrus branches framing the upper corners. Stand fills central 60 percent width of canvas, from y=19% to
y=74%. Keep the bottom quarter calm, simple warm empty sunlit paving. One iconic object in focus.

### `buyers.webp`

SCENE: in-game subjective point of view from inside the lemonade cart, looking OUT over its warm ochre wooden
counter at four adorable young animal friends waiting for lemonade. All FOUR are equally important. Four in a single
horizontal row, waist-up, tightly side by side: a small grey field mouse with pink ears in a red bandana, a little
honey-brown bear with a sailor cap, a cream rabbit in blue stripes, and a vermilion red fox in overalls. All four
have endearing open eyes and are looking at us expectantly. No otter in this shot. All four distinct faces centered
halfway up the artwork (eyes y=48% of height, at x=20%,40%,60%,80% respectively). Background quiet turquoise sea and
distant coast, upper part is open sky with just a hint of yellow striped awning at the very top edge. No accessories
blocking heads. The lower third is a flat wooden countertop with just lemons on the far edges. No lemonade stand
facade. Leave room for thought bubbles to be added later by UI artist. Delight and personality. Match the sample
illustration exactly in technique, colors and grain.

### `cafe.webp`

SCENE: several weeks later that very same lemonade cart has become the counter for a spectacular sunny little corner
lemon café on the harbor, a ONE-storey open-fronted pale buttercream little building with a terracotta tiled roof,
teal shutters, the original iconic yellow-striped awning, and the same large bright yellow lemon fruit as a
dimensional shop sign raised over it. Show the whole building front and a little right side. The same cute otter
with blue neckerchief behind the wooden counter, lemons and glass pitcher. On the right a small open arched door,
and in front of the door on the right, a clearly visible very inviting round coral red bistro TABLE and two blue
stools on the paving, just big enough for two readers to sit (empty seats). Table prominent, fully visible at x=70%,
y=64%. A view of the blue sea with the sailboat in the distance at left, a lemon tree in a pot. A quiet warm empty
paved foreground in bottom quarter, the building is centered and fully readable including the sign, no tall
apartment, no other shops, the building is not cropped. A delightful child's reward. Match the sample in technique,
colors and characters.

### `picnic.webp`

SCENE: the late-game open air shopping arcade from slightly above, like a wonderful miniature model on the
waterfront. A tiny European crescent of exactly THREE different, equally important, adorable independent small shop
fronts next to one another curving gently around a little paved square. All three should be immediately legible at
thumbnail. LEFT a teal blue bookstore with large dimensional sign in the shape of an OPEN BOOK, stacks of colorful
books on shelves. CENTER a bright distinctive lemonade café with yellow stripes, a giant dimensional lemon fruit
sign, the small brown otter in cobalt blue scarf at counter, pitcher and lemons. RIGHT a coral pink bakery with a
giant CROISSANT sign and breads for sale. The three shop signs should form a shallow arc and stay below the top
fifth of the canvas. Keep all 3 iconic shop fronts within the middle 84% width and the middle 50% height. Small café
table at the center of the plaza with a little bunny reading a book and a friendly bear cub with bread. Bunting,
terracotta rooftops, glimpse of turquoise sea and harbor and a few sailboats beyond. The paving occupies the lower
quarter. Italian festive, a little busy but clear. No words, letters, numerals, plaques, posters or banners with
writing. Match the sample technique and world perfectly, but zoomed out.

### `dogs.webp`

Create an alternate play state of this exact location, preserving the background sea, hill, the otter and lemon cart
and the bakery on the right. The kid has MOVED A NEW BUSINESS into the LEFT store and a new story happens. Replace
the left bookstore and all its books with an unmistakable pet supply store in vibrant sea-green with a huge ivory
PAW PRINT as its arched shop sign, with a small collar and a ball on display. Keep the lemon cart and the bakery. In
the foreground, entirely replace the whole reading scene including the table with a memorable dog parade. A cute
small floppy-eared caramel colored puppy with a blue polka dot bandanna is drinking from a shiny turquoise water
bowl. A little white terrier with a red collar and a slightly bigger black-and-cream shaggy dog are trotting in from
the sides toward the bowl. Three dogs total. The dogs should be big at the front of the image in a row, cute,
lively, simple, extremely legible on a tiny device. A couple of wet paw prints lead onto the warm paving. Still just
one otter at the cart. No figures obstructing any dog faces. Same scale as the reference. Top quarter ocean clear.
Absolutely no text, no book, no reading, no table or chairs.

## Additional scenes

### `pair.webp`

Edit this square illustration of four friends in line to make an alternate group of exactly TWO. Only the mouse with
a red scarf and the fox in blue overalls are waiting for lemonade. REMOVE the bear and rabbit completely. Bring the
mouse and fox slightly closer to the center, equally large and prominent, eyes at 53% height, x=32% and 68% across.
Same sea, boat, yellow striped canopy and counter. No items in the paws. Exact same perspective and look, same two
faces. Square blank sky above them, no text or decorations. Match the reference's paper-cut picture book style,
grainy vintage Italian travel poster, clean large shapes, warm clear cutouts, very restrained pressed paper texture.
No writing, no numbers or letters, no border, no UI, no captions, no logos. Full bleed.

### `map.webp`

Create a separate square, 1:1 game ASSET for the same original seaside town, a charming illustrated toy map seen
from high up. Very clear distinct destinations in an upside down triangle, big clean silhouettes, cream-colored
winding path linking three landmarks. Exactly THREE landmarks. The LEFT at (24% x,43% y) a tiny warm red-roofed
SCHOOLHOUSE with an unmistakable golden bell and red flag. The RIGHT at (76% x,43% y) a wooden PIER with a blue and
white moored sailboat on bright teal water. In the LOWER CENTER at (50% x,70% y) a small PARK with a leafy
umbrella-shaped tree and red picnic blanket. Hillside of green grass, hamlets and a curved blue coastline. Top 28
percent is very quiet blue sky for UI, bottom 15% is just a path. Keep all 3 landmarks totally within the central
circle of the image. No real border and no actual circle. No text or labels, no characters or shops from the
reference; reference is for style only. Match the reference's paper-cut picture book style, grainy vintage Italian
travel poster, clean large shapes, warm clear cutouts, very restrained pressed paper texture. No writing, no numbers
or letters, no border, no UI, no captions, no logos. Full bleed.

### `press.webp`

Edit this square illustration precisely. Keep the exact cafe, otter, cart, counters, sea, lemon sign, perspective,
lighting, colors and framing unchanged. Completely REMOVE THE BISTRO TABLE AND BOTH BLUE STOOLS at bottom right. In
that space put one substantial beautiful hand-operated blue and red mechanical citrus juicer (press) with a big
diagonal lever pointing up, a half lemon and a glass collecting juice under it, sitting on a small wooden pedestal.
Make the new object obvious and cute and readable, to the RIGHT of the cart. No stools. No bistro table. No other
changes. Match the reference's paper-cut picture book style, grainy vintage Italian travel poster, clean large
shapes, warm clear cutouts, very restrained pressed paper texture. No writing, no numbers or letters, no border, no
UI, no captions, no logos. Full bleed.

### `both.webp`

Create the combined equipment state for the handheld game. Start from the FIRST image EXACTLY. Preserve the exact
camera, smiling otter, wood cart, bright lemon, blue shutters, counter, glass pitcher, ocean, buildings and the
entire original bistro table with two blue stools at the RIGHT. Make just one change: on the LEFT instead of the
potted lemon tree, put a smaller version of the blue mechanical citrus press with a red lever from the SECOND image.
Put its base on a short wooden pedestal left of the cart (x=17%, y=65%). Make sure BOTH press and table are visible
and distinct with the otter still in the middle. No typography, no numbers, no captions or UI. Same square shape.
Keep the same vintage paper art style and warmth.
