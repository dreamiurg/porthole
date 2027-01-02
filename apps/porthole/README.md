# Porthole: games for a round screen

Porthole is the firmware for the **Waveshare ESP32-S3-Touch-LCD-2.1**: a small shared runtime
(`os/`: a 160×160 indexed framebuffer with a 32-color palette and an 8×8 font, a native 480×480
RGB565 surface with smooth text, touch and tilt input from the board's QMI8658 motion sensor),
the board layer (`firmware/`), a shell (`shell/`: who's playing, a profile per kid, the game
launcher) and the games built on it (`games/`): Pets Club, Biscuit, Marble Kick, Tilt FC, Pumpkin Hide & Seek, Radar, Starfighter, Kingdom, Toy Town, Rally, Sand Jar, Times Cards, Invisible Life, Rimshot, Tangle, Caledo, Kiwi, Windup, Whereabouts, Fifty, Lemon Lane, Dawn and The Wrong Island.

Jump to: [play it without the board](#play-it-without-the-board) · [build and flash](#build-and-flash) ·
[serial commands](#serial-commands-115200-baud) · [checks](#checks) · [hardware notes](#hardware-notes)

![Pets Club (row 1: home, a story, a trick lesson), Biscuit (row 2: home, a story, a discovery), Marble Kick (row 3: calibrate, a puzzle level, goal) and Tilt FC (row 4: a match, a goal, full time)](docs/screenshots.png)

## Pumpkin Hide & Seek: a cozy Halloween game

Open **Pumpkin** (the jack-o'-lantern) on the launcher's first page. Tap to start, hold the device comfortably,
then tap **READY** to set that grip as level. Tilt left and right to roll; near the chair,
table or plant, press and hold **HOLD TO HIDE**: the pumpkin stays hidden while your finger stays
down and comes out when you let go (away from cover the sign says **FIND COVER** and points the
way; when Grandma names the spot you're in, the pumpkin jumps out: roll to another one). Roll over all three candy corns,
then out the door on the left. A warning announces each of Grandma's moves: full or fast
flashlight sweeps, a sweep that turns back, and checks of one hiding spot ("THE TABLE?"),
when it's time to slip somewhere else. Hold still while hidden: a hard wiggle rustles the
spot and she comes to check it. Once a round, tap the ghost at the window to knock
something over and send Grandma off to look. Every round mixes her moves and candy spots. Getting
spotted pours orange frosting over the screen and shows the pumpkin, frosted with a cherry on top, with **TRY AGAIN** for an
immediate fresh round.

Original pixel art uses its own palette at 160×160, expanded exactly 3× on the RGB565
surface. There are no lives, saved progress or sounds. Hold the home button during play;
on other screens, tap it. Every new visit starts with calibration. In `make webemu`, use
the existing tilt pad (or arrow keys) and click the screen's buttons.

Design and state contract: [game brief](games/pumpkin-hide-seek/AGENTS.md).

## Starfighter: bank, battle, fly the trench

Open **Star Fighter** on the launcher's second page. Hold the puck upright like a small
steering wheel, keep it still, and calibrate your comfortable grip. Bank left and right
to steer; tap the glass to fire a pair of red lasers. The accelerometer reads that bank:
spinning the puck flat on a table cannot steer it.

Clear four fighter waves, then dodge turrets, green fire and obstacles in the trench.
Line up with the final port and tap to launch the torpedo. A missed shot gets another
pass. Three lives, a protective blink after each hit, and an immediate replay keep runs
forgiving. Hold the exit sign during flight; menu screens also have a visible way back.
The game is silent, runs offline, and starts fresh each time without changing saved
progress in any other game.

Original pixel sprites, a small dedicated palette and crisp 3× rendering carry the
space parallax, banking ship, perspective trench and station explosion. In the host
simulator or browser emulator, choose **Upright**, calibrate, then use left/right arrow
keys to bank and click the glass to fire.

![Starfighter squadron combat](docs/starfighter/squadron.png)

[Runtime screenshot tour and verification](docs/starfighter/README.md).
Design and state contract: [game brief](games/starfighter/AGENTS.md).

## Rally: steer the puck like a wheel

Open **Rally** on the launcher's second page and pick a track: Desert Canyon, Industrial Ruins,
Snow Track or Night Run. Hold the puck upright like a steering wheel and tap **Go**; turning it
clockwise steers right. The car speeds up by itself. Grab cyan bolts and orange rockets on the
road, then tap **Boost** (3 o'clock) or **Rocket** (9 o'clock) to use one; each holds up to
three. Ramps hop you over trouble. Bumps, rocks and rockets only slow a car down, and every
racer finishes all three laps, even in fourth. Hold the **1/3 Hold** chip to pause.

![Rally on its four tracks](docs/racing/preview.png)

Art: [Codex images matched to the approved reference boards](docs/racing/art.md) ·
Design and state contract: [game brief](games/racing/AGENTS.md)

## Sand Jar: a tilt toy

Open **Sand Jar** on the launcher's second page, hold the board and tilt it: what's inside moves
like it would in a jar. No goal, nothing saved, no sounds. The button at the bottom of the glass
switches between four jars: **Sand Jar** (warm sand that heaps and avalanches), **Rainbow Sand**
(colored layers to stir into patterns), **Beach** (sand sinks under water, bubbles rise) and
**Orbits** (stars circle a sun; a finger is a heavy star). A finger pushes the sand aside; a shake
scatters it.

Design and state contract: [game brief](games/sand-jar/AGENTS.md)

## Invisible Life: sort the trash

Open **Invisible Life** on the launcher's third page and pick your city: Seattle, Kirkland, Bellevue or Tacoma.
Ten things fall one at a time, a banana peel, a milk carton, a pizza box, toward the Compost, Recycling and
Garbage bins. Tilt the board to steer the falling item, or drag it, or tap a bin. A right bin hops and
sparkles; a wrong one says "Oops!" and spits it into the right one, so play never stops for a lesson. Each
city sorts a few things differently, as the real cities do. The end card shows the score, the stars and one
fact about something missed. Items and bins have googly eyes. Nothing is saved, and there are no sounds.

## Rimshot: a paddle on the rim

Open **Rimshot** and tap **Play**. Hold the
board still in your hands or upright in the wheel. Tip left or right to slide the paddle that way. Level it
to return to the bottom. You never need to tip it away from you. The blue guard bounces the ball back.
Start with eight bricks and a wide paddle covering part of a 120-degree opening. Each wave adds a ring and
widens the opening until the whole circle is in play on wave five. Three balls lost and the game is over. Bricks drop powers: a wide paddle, more balls, a slower ball. A tap launches a waiting ball; the score
in the middle pauses. No sounds.

Design and tilt tuning: [game brief](games/rimshot/AGENTS.md)

## Tangle: light trails

Up to four light trails race on a round arena; each
leaves a line behind it, and a trail that runs into any line or the wall is out. Each round pays a point for each
trail you outlast, and the first to 10 takes the match. Tilt the board to steer: held upright or in the wheel, turn
it like a wheel; held in the hands, tip it the way you want the trail to go. A tap is the round's one hop over a line.
The way you hold the board at the end of the 3, 2, 1 is straight ahead, so any comfortable grip works. You play
against three bots. Nothing is saved, and there are no sounds. LAB beside PLAY tunes the steering
live (speed, hole length, turn, full tilt, dead zone, expo, smoothing, or steering by touch), with a practice arena
of walls with holes; USE THESE keeps the values for every profile's solo rounds until RESET or a restart. How the steering
was tuned and tested, and how to record a session: [steering](docs/tangle/steering.md).

## Caledo: mirrored glass

Open **Caledo** and drag a finger over it, or tilt the board: glowing glass follows, and mirrors fold it into a rosette that
is never the same twice. Tap for new glass: **Jewels**, **Sunrise**, **Lagoon**, **Sweets**, **Aurora**, and round again.
Circle a finger to turn it, flick it and it glides on, hold a finger still to keep a picture, shake it to scatter the glass, or lay the board on a table and it drifts by
itself. Nothing to win, nothing to lose.

![Caledo: the five glasses, and Aurora after a shake](docs/kaleidoscope/pr.png)

Game brief: [games/kaleidoscope/AGENTS.md](games/kaleidoscope/AGENTS.md)

## Kiwi: finish my sentence

Open **Kiwi** and pick who: **The dog**, **Grandma**, **A big frog**... then what they do: **likes**, **eats**,
**sings**... and tap **Go, Kiwi!**. Kiwi the parrot thinks a moment and finishes the line ("The dog likes to swim at
the beach."). Tap the bubble to read it again, Kiwi or **Again** for a new ending, **New** for a new start. The ending
is written on the board itself by a tiny language model trained only on Kiwi's own lines, and it may use only the
words on its list; a line that comes out wrong is never shown. Nothing is saved, and there are no sounds.

Game brief: [games/kiwi/AGENTS.md](games/kiwi/AGENTS.md)

## The Wrong Island

Open **Island** on the launcher and choose **I · Portugal**. Explore Lisbon,
find the Azores on the globe and follow the clues to the right island.
Choose **II · Iceland** on the title or in the menu
to start [The Captain’s First Trip](docs/one-more-night/captain.md). Return via the
journal, **Title screen**, then **Portugal**. Each chapter keeps its place on the
board for each player. Only the art, animation and touch maps need the
microSD card.

Choose **Explore** on the cover or in **My trip** to visit either country.
Find five details and fix the postcard to earn a stamp at each stop. Tap
**Passport** to revisit a place, including a half-finished puzzle. After five
finds, try bonus close-ups. The chapters keep their places while you explore.

Insert a writable **FAT32 microSD** with at least **31 MB free**. With Wi-Fi set up
on the console, open **Island**. The first visit downloads the matching pictures
from GitHub, checks the copy on the card and opens the chapter automatically.
Later visits work offline. Both chapters install together. Updates reuse matching
chapters on the card and can copy unchanged picture data from earlier releases.
After a firmware update that changes the pictures, open **Island** once with Wi-Fi.
A card with the previous two chapters downloads about **4.46 MB**. A card with the
original Portugal download needs about **19.2 MB of Wi-Fi data** and **31 MB free** to
install both chapters. Keep the old files for earlier firmware.

If the transfer stops, check Wi-Fi and tap **Retry**. Completed files are checked
and reused. The interrupted file starts again. The console never formats the
card. Wait for the launcher before removing it.

### Building a local art pack

For development, use Node 22, ImageMagick 7 (`magick` on your path) and Playwright
with Chromium. An install under `build/` keeps these tools local.

```sh
npm install --prefix build/card-tools --no-save playwright
build/card-tools/node_modules/.bin/playwright install chromium
NODE_PATH="$PWD/build/card-tools/node_modules" make island-card
```

The native simulator reads `build/host/island.bin` by default. Set `PORTHOLE_ISLAND_PACK`
to use another file. To try first launch, set `PORTHOLE_ISLAND_SD` to an empty directory
and `PORTHOLE_ISLAND_SOURCE` to the [release directory](docs/one-more-night/design.md#releasing-the-art-pack)
or a local combined file. This mode uses the same
size and SHA-256 checks as the board. The [browser emulator](docs/one-more-night/native.md#browser-emulator)
can mount the same pack in memory. The regular launcher skips Island to avoid a download.

A manually supplied `/porthole/island.bin` is still a read-only fallback when
no usable versioned copy exists. Local builds must match the firmware layout.

## Dawn

Open **Dawn** on two Portholes running the same version. Choose **Tap** to walk to a point or hold
to keep walking, or **Tilt** and hold still to set level. A tap on the field in
Tilt resets that grip. The small arrow marks your hero. The gold star guides
you around bends, and a check marks a finished bell. Split up to catch lights
and the notes in Echo with your thread. The camera stays between you. Meet
at a door to enter. Level the board before tilting back through the same door.

Find the six bells that wake the deer. Follow the star or tap the gold bell
at the upper left on both boards and pick the same quest. Catch a runaway bun,
steer a house, cross a rabbit's shadow, dig out a badger, follow your ghost
and free a giant. Tell your partner what you see. Replay a finished bell
from the picker to try the other job. **Map** shows a dotted route and lets
either player change the pair's goal. Visit a family, hunt for treasure or take
a letter across the valley. **Tale** tells a story about the place. Tap the map
to close it. Hold the top arrow to stop playing. The two profiles share finds
when they pair and keep them for next time. Pair only with a friend nearby.
The local radio broadcasts unencrypted game state without names or avatars.

![Dawn in the Bakery, catching notes in Echo, checking the map and waking the deer](docs/dawn/return/pr.png)

## Windup: program a clockwork robot

Open **Windup** and tap the arrows under the board: each one lands in a slot on the brass rim. Tap **WIND UP** and a
clock hand goes round the rim while the robot does one tile at a time: forward, turn left, turn right. Reach the star
to solve the level; do it in few enough tiles and you win its gold key too. If the robot bumps or stops short it stays
there, with the hand on the tile it stopped at, so you can see what went wrong. Tap **STEP** to go through the program one tile
at a time; tiles you add ahead of the robot, or change after it bumped on them, leave it where it stands, and **RESET** takes it back to the start. Tap a tile
on the rim to take it out: the next one you pick goes in its place. The second world brings two tiles that say
"do that again": one repeats the tile just before it, the other everything before it, two, three or four times (tap it to
change the number). The third brings a jump: two squares at once, over a block. Twenty-four levels; no reading, no timer, and one short chime for a
level solved.

Game brief: [games/windup/AGENTS.md](games/windup/AGENTS.md)

## Whereabouts: find places on a globe

Open **Whereabouts** and drag the globe: it fills the whole screen, and a flick sets it spinning. **Find it** asks for a
place by name, **Whose flag?** by its flag, and **Mystery place** by up to three clues. Tap the place to pick it; where
countries crowd together the first tap zooms in. A miss says which country that was and which way to go, the next one
turns the globe to the place, and after that it glows, so every question ends with a find. Each find brings a flag, one
true fact and a stamp for the passport, with a gold rim for a first tap. **Trip of the day** joins five places with one
dotted line, the same five for everyone. Twenty places to start with, twenty more once fourteen are found. No timer, no
sound.

Game brief: [games/whereabouts/AGENTS.md](games/whereabouts/AGENTS.md)

## Fifty: the states of the USA

Open **Fifty** and drag the map: the states lie on a real globe, close enough for a finger, with Alaska and Hawaii where
they really are. **Find it** asks for a state by name, **Whose shape?** by its outline and **Mystery state** by up to
three clues. On a **road trip** you tap from neighbor to neighbor until the car reaches the star, then see the shortest
way; the first trip of a day is the same on every Porthole. A miss says which state that was and which way to go, the
next one brings the state to the middle, and after that it glows, so every question ends with a find. Where small states
crowd together the first tap looks closer. Each find brings one true fact and a licence plate for the wall, with a gold
frame for a first tap. Ten states to start with, more as the wall fills up. No timer, no sound.

Game brief: [games/fifty/AGENTS.md](games/fifty/AGENTS.md)

## Lemon Lane: a lemonade shop by the sea

Open **Lemon Lane** and run a lemonade cart, one morning at a time. Decide how many cups to make, then name a price for
each guest, who buys or says why not. Each guest waits as long as you need. Later mornings bring strawberries and
blueberries to mix in, a soccer team with more coins to spend, and a sign, a spot at the pier and a yard with a bench,
books and a goal to save up for. At closing a receipt shows the day's cash, and the trophy compares **Best day** and
**First 5 days** for the players on this board. **Town**, the first version of the game with its shop and stories, is
still there with its own coins. Each profile keeps its own cart, and no microSD card is needed.

Game brief: [games/lemon-lane/AGENTS.md](games/lemon-lane/AGENTS.md)

## Times Cards: the times tables, a few minutes a day

Open **Times Cards** and tap **Go!**: a card shows a fact like **3 × 5**. Say the answer out loud,
tap the card, then tap the answer among four. Each kid has their own deck. The game grades each
answer itself, from right or wrong and how fast it came compared with that kid's usual time, which
follows the kid as they get quicker. Spaced repetition decides when each card comes back: a missed
card returns a few cards later and again soon, a right one waits longer each time. Within a round the
difficulty moves card by card: fast right answers bring new facts sooner, then a quick test of the
next table (three fast right answers on its hardest facts and the kid skips it); a miss brings easy wins.
From 4× on, each known fact also brings its two divisions (6 × 7 known: 42 ÷ 6 and 42 ÷ 7).
A 6-year-old starts on 2×, an 8-year-old on 4×; no card has a 1 in it. Right answers earn stars, hard
ones most, to spend on hats in Pets Club. No countdown, no sounds.
For a grown-up: hold the Times Cards title for 2 seconds to see how it's going.

Design and state contract: [game brief](games/times-cards/AGENTS.md)

## Toy Town Life: a tiny town, your own stories

Open **Toy Town** on the launcher's second page. Create a doll, pack a bag, help at
School, compare pretend lunch budgets at the Cafe, and find a missing notebook
in the Park. Every profile keeps its own outfit, exact outing page and scrapbook.
All styling is free; there are no attendance rewards, needs decay or social scores.

[Gameplay and emulator guide](docs/toy-town-life/README.md) ·
[Save contract](games/toy-town-life/AGENTS.md) ·
[Native playthrough evidence](docs/toy-town-life/blackbox/README.md)

## Kingdom: Princess Pulverizer and the Living Kingdom

Open **Kingdom** on the launcher's second page. Chapter One, **Trouble at Willowbrook**,
is a complete, persistent story RPG for an advanced third-grade reader: explore six
places with Lucas and Dribble, investigate the bridge and food shortage, and choose
how to share the river. Forty authored encounters offer four resolutions with real
costs, delayed consequences and work to finish before earning a good deed.

Read with **Back** and **Next**; **Reread** returns from a decision to its first page.
**Menu** opens the party, six item pockets and the dated quest/evidence/promise journal.
Only choosing an action changes the world. Travel and camp advance world days;
time away changes nothing. Each profile keeps its own seed, decisions and exact page,
including through the shell's breaks. **Exit** saves and returns to the launcher;
**Continue** resumes the same pending story.

The original concept-art PNGs, GPT-generated additions and readable Atkinson
message text render at 480×480. The game runs offline and silently. This is an
unofficial private fan prototype with original prose.

[Game and save contract](games/living-kingdom/AGENTS.md) ·
[Design decisions](docs/design/living-kingdom.md) ·
[Emulator playthrough evidence](docs/living-kingdom/blackbox/README.md).

## Profiles and the launcher

Power on, pick who's playing, pick a game. Up to four kids share one board, each with a profile: a
name, one of twelve crew portraits with a choice of four scarf colors, an age (it picks the reading level)
and an optional 4-digit code. Pick a portrait to see six games around it. Tap the middle to see the star
balance and active play today, over the last seven days and in total. Older boards start with the one day
they already saved. Change avatar opens the crew again. The die tries a different look and Save keeps it.
Every game keeps its progress per profile. Grown-ups switch the buzzer on or off for the whole board in the
Admin menu, and the sun button in the log sets how bright the board is for everyone: a big, middle or
small sun (full, 65% or 40% backlight, always daylight colors and day scenes), or Auto (a sun and a moon: full
backlight, and the light follows the clock into evening and night, as before). Each kid plays up to 30 minutes a day across every game by default, then the board says "Back
tomorrow" until local midnight. Each player rests for 10 minutes after their session allowance (15 minutes by default),
even with only one profile. A minute without a touch or a move of the board does not count as play.
Holding a profile for 3 seconds (then its code, or the grown-ups' admin code) deletes
it and everything it made; any shorter press just opens it. Holding the battery at the top for a second (a ring fills
around it) and letting go turns the screen off and puts the board to sleep; a tap wakes it. Laying the board screen
down and leaving it still for two seconds does the same, on any screen, in a game too (Settings > Device 3/3,
"Sleep face down", on by default, turns it off). Only a tap wakes it: picking it up and turning it over does not.

The gear on the profile picker opens Settings, even before the first profile. With child profiles and no
admin code, hold it for five seconds. Holding the battery for five seconds also opens Settings. Tap **Admin** there. The adult menus use smooth, native-resolution Atkinson Hyperlegible text
for readability, with larger headings and code digits. Set an optional four-digit admin code
(digits 0–9), change it, or remove it there. Setting a code asks you to enter it twice;
once enabled, it is required each time you open the system menu, including after a restart.
It is separate from the kids' profile codes.
To recover a forgotten player code, open **Player PINs**, select the player, and confirm
**Reset PIN**. Their next login will not require a PIN. Only that player's PIN is removed;
their limits, game progress, the other players' PINs and the admin code are kept.

In **Admin → Screen time**, all play controls stay together:

- **Session:** 15 minutes by default, followed by a ten-minute break.
- **Daily total:** 30 minutes per player across all games, resetting at local midnight.
- **Play window:** enabled by default from 2:00 p.m. through 7:30 p.m. Turn it off or
  change both times, including an overnight window. At the cutoff, a running game saves
  and closes; the child sees when they can return.
- **Reset usage:** after confirmation, clears daily/session usage and rest timers for
  everyone. Settings, profiles, codes and game progress stay. The play window still applies.
- **Allow 30 min:** after confirmation, temporarily overrides all three restrictions for
  everyone. Play still counts. End it early in Screen time, or let it expire automatically;
  restarting the device clears the override.

Session and daily allowances range from 1 to 1440 minutes. Tap +/- for one minute or hold
for ten, then **Save**; Back discards edits. Changing settings keeps time already played.
Existing saved allowances survive firmware updates. Set an admin code to protect these
controls; opening Admin alone does not grant extra play.

**Clock**, on Admin page 2 (the right arrow), shows local time and Wi-Fi sync status. Named time zones handle daylight saving
automatically, including offline. The initial zone is **Pacific (America/Los_Angeles)**.
Automatic detection uses one HTTPS request to `ipapi.co/timezone/`. The service sees the
connection's public IP; no Wi-Fi name, address, coordinates or player data are sent. If it fails,
the last valid zone stays, and automatic mode retries after connectivity returns (at most
once per six hours). A manual choice takes precedence over detection. VPNs can make
the guess inaccurate, so parents can select the zone themselves.

Use **Sync now** to correct the clock immediately. With saved Wi-Fi, time sync also runs
after boot, periodically, and during successful connections. Offline, the device keeps
using its RTC. Play duration and the temporary override use elapsed time, so clock
corrections do not add play time. Physical RTC and live network behavior require testing
on a board; the host emulator supplies simulated network results.

## Pets Club: a pixel puppy

A touch-only, Tamagotchi-style puppy for the **Waveshare ESP32-S3-Touch-LCD-2.1** (round 480×480
IPS, capacitive touch, no buttons). Made for kids aged 5-10 who like dogs and books: the puppy
grows over real days, learns tricks, and above all loves being **read to**. Every profile gets its
own pup and a house on Paw Street.

Everything is drawn at 160×160 in a 32-color retro palette and scaled up 3× to the panel.

## What it does

* **Adopt.** A parcel of puppies arrives. The kid picks one of seven kinds, names it and picks the house
  colors.
* **Home.** One cosy room: a window with day, night, rain and a visiting squirrel, a bookshelf that
  fills up with the books your kid has read, a lamp to tuck the dog in, a food bowl, a toy ball. Four big
  buttons: **feed · play · read · tricks**. Tap the dog to pet it; hold for a belly rub.
* **Needs, gently.** Food, fun, sleep and clean decay slowly and **stop at a floor: the dog never
  dies, runs away or resets.** Poop shows up a few hours after meals (one tap cleans it); muddy
  paws after playing mean a bath you give by rubbing the mud off.
* **Read.** A library of original short stories on two shelves: 50 in English (levels 2 to 8) and 25 in
  Ukrainian (levels 1 to 5). Each shelf picks books at your kid's level in that language, from how they answer.
  The dog sits and listens, and each story ends with one comprehension question. Reading is the
  biggest source of bond hearts.
* **Play.** *Fetch*: slide to catch falling bones and dodge the bee. *Word Fetch*: read a clue,
  tap letter tiles to spell the word.
* **Tricks.** Eight tricks (sit, shake, speak, spin, roll over, play dead, beg, dance) unlock
  with bond hearts, each learned in three Simon-says lessons on three different days.
* **Day after day.** The real-time clock drives it all: a gift every new calendar day (treats, a
  hat, a party on day 7), a day streak, growing from puppy to dog to grown dog, sixteen stickers,
  bedtime at 8 pm. Time away counts for at most 12 hours and nights are slept through, so a
  weekend off never punishes anyone.
* **Paw Street.** The front door opens onto the neighbourhood: a house for every profile on the
  board, with that kid's pup at the door. Only your own house opens.
* **Reading level.** Stories follow how your kid reads; spelling words scale with the profile's age.
* **Quiet by design.** The buzzer is harsh, so it only sounds for rare moments (growing up, a
  new trick, a gift, a sticker). Grown-ups can turn it off in the Admin menu.

## Biscuit: a reading companion

A warm, doglike companion for the same kids, drawn full-color at the panel's native 480×480 with
smooth text. Biscuit grows through care, shared stories, curiosity and little tricks; he talks in
short, cozy lines and never makes anyone feel bad for being away.

* **Home.** A room that changes with the time of day, where the pup naps, eats, fetches and shows
  off his tricks. Feed, Play, Read and More; tap the pup to pet him, the window for a nap, the
  bookshelf and he pulls out a book.
* **Stories.** Seven branching stories that open over the first week together. Each ends on a
  question with two choices, and each choice has its own ending. The first finish earns three
  stars.
* **Discoveries.** 96 illustrated facts in 12 topics (space, physics, nature, history, art,
  languages...), each with a picture, two short pages, an "I wonder..." question to talk about and
  the source it was checked against. Three new ones every day; the ones you keep go in a notebook.
* **Today's adventure.** Three things to do together each day (a snack, a story, a nap...), a
  pocket word with its meaning, and a sticker for the album once all three are done.
* **Tricks.** Six tricks, three lessons each: watch the cues, then tap them back.
* **Nothing is lost.** Needs stop at a floor, time away counts for at most eight hours, and there
  are no streaks or countdowns. No sounds at all.

## Marble Kick: a tilt labyrinth

A wooden labyrinth toy seen from above: tilt the device and the ball rolls like a marble across a
felt pitch, drawn full-color at the panel's native 480×480. Tilt is the only control; a hand
holding the case can rest on the glass without doing anything.

* **Calibrate, then play.** Every visit starts by holding the device however feels natural and
  tapping the red button; that grip becomes neutral, so tilting always feels right no matter how
  it's held.
* **Twelve puzzle levels.** Levels 1-2 teach tilting straight at the goal. From level 3 on, tilting
  straight at the goal is not enough: walls and holes are in the way, then moving defenders, then a
  keeper and a goal that swings or spins. Three optional stars per level reward the long way round.
* **Nothing punishes.** No timer, no lives, no score. A wall only nudges the ball, a hole only
  sends it back to the level's start; a level is only not finished yet. Every level ships with a
  proven solution, so the ball is never stuck for good.
* **Its own look.** Walnut rim, maple tray, striped felt, red lacquered pegs and defenders, a brass
  keeper, wooden letter blocks for the few words it shows.

## Tilt FC: street football by tilting

Top-down street football, two a side plus a keeper each: tilt the device and your player runs that
way, tap anywhere to pass or shoot. First to three goals, or three minutes.

* **Tilt and tap.** Tilt sets which way your player runs, never how fast. With the ball, a tap
  passes to the teammate you aim at, shoots when the goal is in range (a sun-yellow dot in the net
  shows where), or rolls it on (in a new player's first matches: a long kick at the goal); without it, a tap slides for the ball. You always steer the player
  with the ball or the one nearest it.
* **A real opponent.** The other team presses the ball, stands in passing lanes and wins it back;
  their keeper covers his goal. Running straight at the goal rarely scores: dodge, pass, aim for a
  corner.
* **Nothing punishes.** No fouls, nobody falls, a lost match just shows the score and the next one
  is a little easier; a win makes the next one a little harder.
* **Its own look.** A sunny street court with chalk lines and long shadows, teal against coral,
  and one chunky font for GOAL! and the scores.

## Play it without the board

You need a C++23 compiler (GCC 11 or Clang 12 and newer, for `-std=c++2b`), Python 3 and zlib (`zlib1g-dev` on Debian and Ubuntu). From this directory (`apps/porthole/`):

```bash
make snap && python3 tools/webemu.py   # or: make webemu
```

Open http://127.0.0.1:8765 (`python3 tools/webemu.py 8766` for another port). The mouse is your
finger; the buttons under the screen skip time and force states (hungry, muddy, grown...) so you
can see a week of play in a minute. For Marble Kick and Tilt FC, a tilt pad stands in for the motion sensor.

With SDL2 installed, `make sim` opens a native window instead: `h` / `n` / `d` skip 1 hour, 8
hours, 1 day; `r` resets; `s` saves a screenshot to `build/host/shot.bmp`; `q` quits. The arrow
keys turn and lay the device flat, for the tilt games.

The easiest way to put it on a board: connect it over USB, open [porthole.games](https://porthole.games/#install) in
Chrome or Edge and press **Install**. Players and saves stay. By hand: [install.md](../../docs/install.md#by-hand).

## Build and flash

Needs [PlatformIO](https://platformio.org/). The board config is shared across the monorepo
(`../../platform/waveshare-round.ini`); the first build downloads the toolchain and takes a few
minutes.

```bash
make firmware                                # pio run -e firmware
make flash                                   # PlatformIO finds the port on its own
make flash PORT=/dev/cu.usbmodemXXXX        # ...or name it (Linux: usually /dev/ttyACM0)
make monitor                                 # serial log at 115200 baud
make flash-release                           # a published release instead, saves kept (VER=beta|stable|0.45.10)
```

The default source build (`dev`) stays on the board until a USB flash.
`make flash-release` returns to a published version and keeps both save stores.
For a test build that should receive subsequent releases, set
`PLATFORMIO_BUILD_FLAGS='-DPORTHOLE_VERSION=\"test-X.Y.Z\"'` with the newest
release tag included in the checkout. Only use this for changes compatible
with subsequent releases. The board identifies itself as a test build and
accepts a strictly newer release on its usual channel. That release can
remove unpublished features.

### Wireless update limits

Both OTA slots on shipped boards hold 8,323,072 bytes each. `make flash-report`
counts the complete firmware binary. Builds, release packaging and USB
installation check the slot size. The board streams a known-length image
into the other slot and verifies it before selecting it for the next boot.
A pending image must draw a frame and pass the update memory check before
confirming itself and opening the second save store. Rollback protects that
first boot up to confirmation. USB installs select the first slot directly.

Updates use internal flash. A microSD card adds room for game assets only.
Without matching media, Island offers Home and Retry. The launcher and the
other games remain available.

On first boot the clock is set from the build time. To set it exactly, send `T<epoch>` over serial
using local wall-clock seconds in the selected zone (the RTC stores UTC). For example, on a
computer set to the same zone, `python3 -c 'import calendar,time; print("T" + str(calendar.timegm(time.localtime())))' > /dev/cu.usbmodemXXXX`.
For normal use, prefer Wi-Fi time sync in Clock.

### Serial commands (115200 baud)

| Command | Effect |
| --- | --- |
| `S` | print the active profile, the open game's stats, free heap and the current epoch |
| `T<epoch>` | set the clock (local wall-clock seconds) |
| `RESET` | erase every profile and every game's saves, then reboot (the whole word on its own line; a lone `R` does nothing) |
| `P<n>` | clear the secret code of profile `n` (the parent escape hatch) |
| `D` | toggle touch-position logging |

## Checks

```bash
make check      # content fits its pixel boxes, sprites are current, -Werror build, pet and shell self-tests (seconds)
make playtest   # scripted playthroughs, a UI audit (target size, bezel, overlap, contrast), chaos monkeys under ASan
make ci         # lint + coverage + monkey playtests: what CI runs for this app, minus the firmware build
make coverage   # line coverage of os/, shell/, games/ and addons/ -> build/coverage/coverage.xml (needs gcovr, or uvx)
```

The playtest report lands in `build/playtest/report.md`, with contact sheets next to it if
Pillow is installed.

## Hardware notes

| Function | Where |
| --- | --- |
| LCD | ST7701, 16-bit RGB, pins per the Waveshare wiki; init over 9-bit SPI on GPIO1/2 with CS on the expander |
| Touch | CST820, I²C 0x15 on SDA 15 / SCL 7 |
| IO expander | TCA9554 @ 0x20: P0 LCD reset, P1 touch reset, P2 LCD CS, P7 buzzer |
| RTC | PCF85063 @ 0x51, set from build time on first boot, restored from the save if it stops |
| Motion | QMI8658 accelerometer, I²C 0x6B (0x6A also probed), +-4 g, read every frame as screen-frame gravity |
| Backlight | GPIO6 PWM; the log's sun sets the level while in use (100/65/40%); dims to 30% after 1 min idle (no touch, no move), off after 5 min (a tap or picking it up wakes it), off 20 s after bedtime |
| Storage | NVS (`Preferences`): a record per profile and one blob per profile per game, all with a checksum. How they may change: [saves.md](docs/platform/saves.md) |
| Serial | UART0 through the on-board CH343 USB bridge, 115200 baud |

Rendering: two 480×480 RGB565 framebuffers in PSRAM feed internal SRAM bounce buffers for the panel DMA.
A framebuffer is reused only after its complete copy into SRAM. The locally pinned RGB driver restarts only to
recover a missed transfer. Indexed scenes expand once through their palette; Pumpkin composes on its own logical
palette before the same expansion, avoiding repeated full-resolution overdraw.
Day / evening / night are palette variants applied at flip time (always day once a kid picks a sun).

## Layout

The folders, and which may use which: [docs/architecture.md](../../docs/architecture.md).

Contributing, or pointing an AI agent at it? Read [AGENTS.md](AGENTS.md) first: it has the hard
constraints and points to the workflows.

## Credits

* 8×8 font: `font8x8` by Daniel Hepper, public domain.
* Biscuit's text: Montserrat by the Montserrat Project Authors, SIL Open Font License 1.1.
* Panel init sequence and pin map: Waveshare ESP32-S3-Touch-LCD-2.1 demo code.
* Palette: PICO-8's 16 colors plus 16 extras.
* Stories, art rig and game design: written for this project.
* Pixel-art standard (`docs/pixel-art.md`): adapted from ["How to Make Real Pixel Art Games with AI"](https://mopan.ai/blog/how-to-make-real-pixel-art-games-with-ai) by the Mopan Team.
