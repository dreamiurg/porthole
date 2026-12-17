# Lab trials and LAB on every profile: independent playtest

Build: this PR's head (emulator, `snap`), black-box, no game source read. `make playtest` 131/131, 0 FAIL, 0 WARN.

Personas (invented): a grown-up tuner, about 35, comparing the new controls with imprecise tilts and drags; a curious
8-year-old who opens LAB by accident and pokes the knobs.

What was seen:
- TILT SPEED: about 13 px/s held level, 17 at a small tilt, 31 at a medium one, 53 at a big one; the same flat or upright.
- TILT ROLL: speeds up while tipped, to about 50 px/s, and coasts slowly when level, like a marble.
- TOUCH: a tap never hops; a drag right, left or up steers that way; a 2 px wobble does nothing; lifted, straight on.
- USE THESE: the card explains it; the title then says "DRAG A FINGER / THE WAY TO GO" and a round runs on touch.
- The 8-year-old: BACK returns to the title, nothing sticks without USE THESE, the home sign's hold leaves; the knob
  labels mean nothing to them and they lose interest in about 30 s.

Findings and resolutions:
1. Minor: anyone, a kid too, can press USE THESE and change the board's solo rounds for every profile until RESET or a
   restart. Kept: no feature is gated by profile (product rule); the title's hint says what the control is.
2. Minor: taps in the first 0.4 s after the Lab opens are ignored (the shared touch gate every screen has). Kept.
3. Nit: "TAP TO HOP" can sit near the YOU label on an ordinary round's first seconds. Left for a later polish.
4. Nit: practice crashes often (3 to 6 s) among its walls; that is its job (a hole every 2 s).
