# Porthole

A round handheld game console built around a Waveshare ESP32-S3 touchscreen board.

[Latest stable version](https://github.com/dreamiurg/porthole/releases/latest) · [All versions, betas included](https://github.com/dreamiurg/porthole/releases)

I wrote the firmware and designed a 3D-printable case and two steering wheels. My kids have been playing the games, and it’s been fun building this for them. I wanted to share it here.

<p align="center"><img src="docs/images/puck.webp" width="420" alt="The board in its 3D-printed case, with its orange pinstripe and the Porthole menu"></p>

## Start here

| You want to | Go to |
| --- | --- |
| Try the games now | [Play in your browser](https://porthole.games/#play). Nothing to install. |
| Build your own | [Hardware guide](https://porthole.games/hardware/): the parts list, print files and assembly steps. |
| Put the games on a board | [Install over USB](https://porthole.games/#install) from Chrome or Edge on a computer. [Details](docs/install.md) |
| Run it from source | [Three commands](#run-it-on-your-computer), no board needed. |
| Make a game or fix something | [Development guide](docs/development.md), then [CONTRIBUTING.md](CONTRIBUTING.md). |

I write about this and other projects on my [blog](https://dreamiurg.net/).

## Games

All of them run in one firmware. Each kid gets a profile, up to four per board. No game punishes a kid who is
away: nothing dies, and no progress is lost.

Click a picture to play that game in your browser. Dawn needs two boards, so its picture has no link.

| | | | |
| :---: | :---: | :---: | :---: |
| <a href="https://porthole.games/?game=pets-club"><img src="docs/games/pets-club.png" width="150" alt="Pets Club"></a><br>**Pets Club**<br>a pixel puppy that grows over real days | <a href="https://porthole.games/?game=biscuit"><img src="docs/games/biscuit.png" width="150" alt="Biscuit"></a><br>**Biscuit**<br>read stories with a pup, find 96 discoveries | <a href="https://porthole.games/?game=marble-kick"><img src="docs/games/marble-kick.png" width="150" alt="Marble Kick"></a><br>**Marble Kick**<br>tilt a marble through 12 mazes | <a href="https://porthole.games/?game=tilt-fc"><img src="docs/games/tilt-fc.png" width="150" alt="Tilt FC"></a><br>**Tilt FC**<br>street football: tilt to run, tap to pass |
| <a href="https://porthole.games/?game=pumpkin"><img src="docs/games/pumpkin-hide-seek.png" width="150" alt="Pumpkin Hide & Seek"></a><br>**Pumpkin Hide & Seek**<br>grab three candies before Grandma finds you | <a href="https://porthole.games/?game=radar"><img src="docs/games/radar.png" width="150" alt="Radar"></a><br>**Radar**<br>live planes over your home | <a href="https://porthole.games/?game=starfighter"><img src="docs/games/starfighter.png" width="150" alt="Starfighter"></a><br>**Starfighter**<br>bank to fly, tap to fire | <a href="https://porthole.games/?game=kingdom"><img src="docs/games/kingdom.png" width="150" alt="Kingdom"></a><br>**Kingdom**<br>a 40-scene story where choices matter |
| <a href="https://porthole.games/?game=toy-town"><img src="docs/games/toy-town.png" width="150" alt="Toy Town"></a><br>**Toy Town**<br>a doll town: school, café, park | <a href="https://porthole.games/?game=rally"><img src="docs/games/rally.png" width="150" alt="Rally"></a><br>**Rally**<br>hold it like a wheel and race | <a href="https://porthole.games/?game=sand-jar"><img src="docs/games/sand-jar.png" width="150" alt="Sand Jar"></a><br>**Sand Jar**<br>tilt sand, water and stars | <a href="https://porthole.games/?game=times-cards"><img src="docs/games/times-cards.png" width="150" alt="Times Cards"></a><br>**Times Cards**<br>times tables, a few minutes a day |
| <a href="https://porthole.games/?game=invisible-life"><img src="docs/games/invisible-life.png" width="150" alt="Invisible Life"></a><br>**Invisible Life**<br>tilt the trash into the right bin | <a href="https://porthole.games/?game=rimshot"><img src="docs/games/rimshot.png" width="150" alt="Rimshot"></a><br>**Rimshot**<br>tilt the board, break the rings | <a href="https://porthole.games/?game=tangle"><img src="docs/games/tangle.png" width="150" alt="Tangle"></a><br>**Tangle**<br>tilt a light trail, outlast the rest | <a href="https://porthole.games/?game=kiwi"><img src="docs/games/kiwi.png" width="150" alt="Kiwi"></a><br>**Kiwi**<br>start a sentence, a parrot finishes it |
| <a href="https://porthole.games/?game=caledo"><img src="docs/games/kaleidoscope.png" width="150" alt="Caledo"></a><br>**Caledo**<br>tilt glowing glass into a new picture every time | <a href="https://porthole.games/?game=windup"><img src="docs/games/windup.png" width="150" alt="Windup"></a><br>**Windup**<br>program a clockwork robot with tiles on the rim | <a href="https://porthole.games/?game=whereabouts"><img src="docs/games/whereabouts.png" width="150" alt="Whereabouts"></a><br>**Whereabouts**<br>find places on a globe, collect true facts | <img src="docs/games/dawn.png" width="150" alt="Dawn"><br>**Dawn**<br>explore a valley together on two Portholes |
| <a href="https://porthole.games/?game=fifty"><img src="docs/games/fifty.png" width="150" alt="Fifty"></a><br>**Fifty**<br>find the US states, drive from one to the next | <a href="https://porthole.games/?game=island"><img src="docs/games/island.png" width="150" alt="The Wrong Island"></a><br>**The Wrong Island**<br>follow clues through Portugal and Iceland, or just explore (needs a microSD card) | <a href="https://porthole.games/?game=goldwake"><img src="docs/games/goldwake.png" width="150" alt="Goldwake"></a><br>**Goldwake**<br>steer a pirate ship, follow clues and lead a fleet | <a href="https://porthole.games/?game=lemon-lane"><img src="docs/games/lemon-lane.png" width="150" alt="Lemon Lane"></a><br>**Lemon Lane**<br>run a lemonade cart and set the price for each guest |

More about each game: [apps/porthole/README.md](apps/porthole/README.md).

## Software

The firmware is C++ on Arduino and PlatformIO. A host simulator and a browser emulator run the same code on a
computer, so you can build and test a game without the board.

### Run it on your computer

On macOS or Linux, with `make`, Python 3, a C++ compiler (GCC 11 or Clang 12 and newer) and zlib (`zlib1g-dev` on
Debian and Ubuntu):

```sh
git clone --depth 1 https://github.com/dreamiurg/porthole.git
cd porthole
make -C apps/porthole webemu
```

The first build takes about a minute. Then open <http://127.0.0.1:8765>. The mouse is your finger, and a pad under the screen tilts the board. Ctrl+C in the terminal stops it.

### Put it on a board

- **From the browser:** plug the board into a computer over USB-C, open
  [porthole.games](https://porthole.games/#install) in Chrome or Edge and press **Install**.
  You do this once: after that, a board on your Wi-Fi updates itself. Details and the manual way:
  [docs/install.md](docs/install.md).
- **From source:** `make flash APP=porthole`, after the setup in
  [docs/development.md](docs/development.md). In the folder from the three commands above, run `git fetch --unshallow`
  first: flashing needs the full history.

### Make your own game

Point Claude Code or Codex at the repo and describe what you want.
[AGENTS.md](AGENTS.md) holds the rules it follows, [Add a game](apps/porthole/AGENTS.md#add-a-game) the steps, and
[apps/porthole/games/](apps/porthole/games/) every game made so far.

Every new feature or fix ships as a beta, and a beta becomes stable after three quiet days ([docs/releases.md](docs/releases.md)).

## Hardware

**The board** is the [Waveshare ESP32-S3-Touch-LCD-2.1](https://www.waveshare.com/esp32-s3-touch-lcd-2.1.htm):
a 2.1-inch round 480x480 touchscreen with an ESP32-S3, a motion sensor, a clock, a buzzer and a battery plug.
About $35 from Waveshare or $45 on [Amazon](https://www.amazon.com/dp/B0DDPQSKJD?tag=dreamiurg-20). Get the flat 2.1-inch
model; the other sizes and the curved 2.1B are not supported. Specs and pins: [docs/hardware.md](docs/hardware.md).

**The case**, called the puck in this repository, holds the board and a protected 3.7 V LiPo between three printed pieces. Its blue bezel carries a thin orange ring and `porthole.games` engraved above the side screw opposite the player. The orange lid locks into the wheel with a 40° clockwise turn. The middle plate has six short battery stops and leaves room at the sides for the lead. Choose a pouch that fits the 36.2 × 57.0 × 10.6 mm pocket and check the polarity of its 1.25 mm plug against the board. The reference cell is the [EEMB 103454 2000 mAh](https://www.amazon.com/dp/B08214DJLJ?tag=dreamiurg-20).

**Case fasteners** are four M2 × 4 mm countersunk board screws, three M2 × 6 mm flat-underside self-tappers for the bezel, and three M3 × 8 mm countersunk lid screws with three M3 brass heat-set inserts (3 mm long, Ø4.50 mm knurl, Ø3.90 mm pilot). Amazon: [heat-set inserts](https://www.amazon.com/dp/B0D5V3TZLB?tag=dreamiurg-20), [self-tapping screw kit](https://www.amazon.com/dp/B0H8CK9QVW?tag=dreamiurg-20), [insert pliers](https://www.amazon.com/dp/B08ZCCCV8V?tag=dreamiurg-20).

[Download the complete case](https://github.com/dreamiurg/porthole/raw/refs/heads/main/hardware/puck/puck-H2D.3mf), one plate for the Bambu Lab H2D · [Separate files for other printers](hardware/puck/parts/) · [Parts, screws and illustrated assembly](https://porthole.games/hardware/)

## Accessories

### Steering wheels for Rally

Both steering wheels fit the same Porthole and have `porthole.games` engraved inside the puck socket. Set the puck in the centre and twist it clockwise until it clicks. For younger children up to about age 10, start with the kids’ wheel. From around age 10, either size can work, depending on hand size and thumb reach.

| Kids’ steering wheel · 172 mm | Adult steering wheel · 215 mm |
| :---: | :---: |
| <img src="docs/images/wheel-kid-p027-mounted.webp" width="380" alt="Kids’ steering wheel in midnight blue and orange, with the puck mounted for Rally"> | <img src="docs/images/wheel-adult-mounted.webp" width="380" alt="Wider adult steering wheel in midnight blue with neon lime grip panels, with the puck mounted for Rally"> |
| **Plate 1.** Print the kids’ wheel upright in one piece. Remove the brim and tree supports from the grips and socket. | **Plate 2.** Print the adult wheel upright in one piece, like the kids’ wheel, with the grips in a second colour. Remove the brim and tree supports from the grips and socket. |

[Download both wheel sizes](https://github.com/dreamiurg/porthole/raw/refs/heads/main/hardware/steering-wheel/wheel-H2D.3mf), one project for the Bambu Lab H2D, and select the plate for your size. [Wheel print guide and individual models](hardware/steering-wheel/)

### Spool scanner

Add a PN532 NFC reader (the common V3 module, switched to I2C) to the board's I2C header and Spools appears on the
launcher's Workshop page, after the games. Touch a Bambu Lab spool's tag to it and the spool is logged: material, colours, weight, temperatures,
production date. Take the list to a computer as JSON or CSV, over USB serial or, while the app is open, from
`http://porthole-xxxx.local/spools.json` on your home network. The tags' key salt is not included: you set it once
over serial. Details: [apps/porthole/addons/spools/export.md](apps/porthole/addons/spools/export.md).

## Contact

Questions, ideas or a story about your build: [hello@porthole.games](mailto:hello@porthole.games). Bugs: [open an issue](https://github.com/dreamiurg/porthole/issues). More about the project and its maker: [porthole.games/about](https://porthole.games/about/).

## Contributing

Fixes, new stories and new games are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) has the workflow.

Try also: [Plateful](https://dreamiurg.net/plateful/) packs a Bambu Studio project onto fewer build plates, and [my 3D models on MakerWorld](https://makerworld.com/en/@dreamiurg) are free to print.

Porthole's home is [porthole.games](https://porthole.games/): play the games in your browser, build one, install the firmware.

<sub>Some links here are Amazon affiliate links: same price for you, a little Claude and filament money for me. I appreciate it if you use them when you pick something up. Thank you!</sub>

Like Porthole? [Buy me a coffee](https://buymeacoffee.com/dreamiurg) or [sponsor me on GitHub](https://github.com/sponsors/dreamiurg).
