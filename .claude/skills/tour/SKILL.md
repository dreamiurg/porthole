---
name: tour
description: This skill should be used to see what a Porthole screen looks like without a board - "take a screenshot", "show me the screen", "does the text fit", "walk through the flow", checking a layout while building it, or shooting pictures for a PR. It covers scripting the headless simulator and reviewing the frames.
---

# Tour the screens

1. Write a script, one command a line. The header of `apps/porthole/host/sim.cpp` lists them all. Coordinates are
   logical pixels, 0 to 160.
   ```text
   reset
   profile Sam 7
   app pets-club
   wait 1000
   ui
   snap home
   ```
   Start from `reset`, so the run does not depend on an old save. `profile` makes a player; `newgame KID PET` goes
   straight to an adopted pup. Use invented names.
2. Run it. Each `snap NAME` writes `build/host/NAME.bmp`.
   ```bash
   cd apps/porthole && make snap && ./build/host/snap --script /path/to/tour.txt
   ```
3. Put the frames on one sheet and look at them:
   `python3 tools/gallery.py --cols 4 /tmp/sheet.png apps/porthole/build/host/*.bmp` from the repo root.
4. Look for glyphs cut by the round edge, controls that overlap, a missing way back, and taps with no visible answer.
   `ui` prints exact boxes, text and colours; use it for sizes instead of judging by eye.

`dbg` commands jump to a state. They are fine for a picture and prove nothing about whether a kid can get there.

Playtest scenarios use a richer language that compiles to this one; the simulator does not read it directly.
