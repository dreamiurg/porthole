# Tangle Lab: independent grown-up playtest

Emulator roleplay by an agent, not a real-player study and not a physical-device test.

## Setup

- **Persona:** "Quillon", an invented grown-up (profile age 18) who wants to tune how Tangle steers. Treated as having
  imprecise fingers and no patience for reading a manual. Second persona for the age gate: "Brindle", a teen (age 13).
- **Dispatch brief (as given):** independent adult playtest, source-free, of Tangle's new Lab page. Reach the Lab from
  the title (LAB beside PLAY); judge findability, labels and units, minus/plus response, button size and placement on the
  round glass, the practice arena (walls with holes, HOLES n/m), crash recovery, touch steering and double-tap hop
  (reliability and unwanted swerves), whether USE THESE changes an ordinary round and RESET restores, a way back
  everywhere, and that a teen has no LAB. No code edits.
- **Build:** `9575ebf` (`git rev-parse --short HEAD`), host simulator `build/host/snap` from `make -s snap`.
- **Source-free:** no game source or game `AGENTS.md` was read. Disclosure: after the visible pass I read the existing
  fixture `tests/playtests/e3_tangle_lab.txt` and used the sim's `debug` stat line (`you_x`, `hopped`, `control`,
  `board_control`) to put numbers on the swerve and double-tap window. Near the end the app brief
  (`apps/porthole/AGENTS.md`) was shown to me, which affected how I read m6 and n3. No solution was needed to reach
  anything.
- **Inputs:** raw sim scripts (`tilt`, `tap`, `down`/`up`, `wait`, `snap`, `ui`, `debug`, `reboot`, `profile`), tilt
  held like a wheel (`tilt 0 1000 0`) and flat (`0 0 -1000`). Taps aimed off-centre, at box edges, in gaps between
  buttons, held 0.3-5 s, and double taps with 120-300 ms gaps and 100-150 ms presses.

## Paths tried

Title -> LAB -> every knob on pages 1/3, 2/3, 3/3 (minus, plus, hold to repeat, clamp at both ends, page wrap 3 -> 1)
-> PLAY practice by wheel tilt (steer left/right, crash, respawn) -> KNOBS back -> CONTROL to TOUCH -> practice (hold
each half, double tap, single tap, hold on KNOBS) -> USE THESE (card) -> BACK -> ordinary round by touch -> Lab ->
RESET -> title back to tilt -> change without USE THESE -> BACK -> ordinary round (unchanged) -> home from Lab (tap) and
from practice (tap, hold) -> sim `reboot` -> teen profile, both fresh and after the adult's USE THESE.

## What worked

- LAB is easy to find on the title, inside the glass (26x24 px), and only for the grown-up: a fresh teen's title has
  PLAY alone, centred (`ui`: 1 region).
- Every minus/plus changes the value in place, immediately; holding repeats (speed 50 -> 80 in 2 s, hole 12-60 px in
  2 px steps) and clamps quietly at the ends. Page arrows wrap. The right-hand button reads IN USE when the knobs match
  what rounds use and USE THESE when they do not: a clear, honest state cue.
- Practice reads as a drill: a grid of walls with gaps, your line, a 3-2-1 with "HOLD IT LIKE YOU PLAY THEN KEEP
  STILL". A crash bursts and respawns at the start in about 1.2 s with the counter reset; no menu, no penalty.
  Lengthening HOLE LENGTH visibly widens both the wall gaps and the breaks in your own line, which is how I worked out
  what "hole" means.
- Touch steering works: holding the left or right half turns that way; a double tap hops (ring around the head).
- USE THESE shows a card, "KEPT FOR EVERY SOLO ROUND ON THIS BOARD UNTIL RESET OR A RESTART / TAP TO GO ON"; the title
  then says "HOLD LEFT OR RIGHT / DOUBLE TAP TO HOP" and an ordinary round with three bots steers by touch at the new
  speed. Changes left without USE THESE do not leak into rounds, and the Lab remembers them on return.
- RESET puts every knob back and the title back to "TILT TO STEER".
- A way back exists everywhere: BACK and home on the Lab, KNOBS and home (hold) in practice.

## Findings

### Major

**M1. Touch double-tap hop swerves the line 20-48 degrees.**
- Screen: tangle_lab_play (and ordinary tangle_play with touch in use).
- Concern: feedback / recovery (unwanted steering).
- Each tap of the double tap also counts as holding that half, so the hop comes with a turn. Measured over 0.7 s after
  the input, relative to no input: quick sim taps 120-150 ms apart turn about 19 degrees; a realistic double tap of
  two 100-150 ms presses turns 39-48 degrees (left half: x 334 -> 291; right half: x 334 -> 385). Threading a 32 px hole
  after a hop is then luck. Tapping near the centre line or one finger on each half still turns a little.
- Repro (build/host): Lab, CONTROL minus once (TOUCH), PLAY, wait 2600, `down 120 100`, `wait 130`, `up`, `wait 150`,
  `down 120 100`, `wait 130`, `up`, `wait 700`, snap.
- Screenshot: `apps/porthole/docs/tangle/playtest-lab/5-touch-double-tap-swerve.png` (kink in the line at the hop).
- Suggestion for the owner: ignore steering from a press until it outlasts a tap, or undo the turn of a press that
  becomes the second half of a double tap.

### Minor

**m1. Double-tap window is about 240 ms; an ordinary-tempo double tap silently does not hop.**
- Screen: tangle_lab_play. Concern: feedback / challenge.
- Release-to-press gaps of 150-240 ms hop; 250 and 300 ms do not (`hopped=0`), and the two presses still steer (see M1),
  so a missed hop is a swerve with no hop. Common phone double-tap windows are about 300 ms.
- Repro: as M1 with `tap 40 100`, `wait 250`, `tap 40 100`; `debug` shows `hopped=0`.
- Screenshot: `apps/porthole/docs/tangle/playtest-lab/5-touch-double-tap-swerve.png` (same control, same issue).

**m2. USE THESE carries into every profile on the board, including a teen who has no LAB to undo it.**
- Screen: tangle_title (teen). Concern: consistency / recovery.
- After the grown-up keeps TOUCH, a teen profile's Tangle says "HOLD LEFT OR RIGHT / DOUBLE TAP TO HOP" and plays by
  touch; the teen has no Lab and no RESET. The card says "on this board", but a grown-up tuning for themselves will not
  read that as "for the kids too".
- Repro: adult Lab -> TOUCH -> USE THESE -> tap card -> BACK -> hold home; `profile Brindle 13`, `app tangle`.
- Screenshot: `apps/porthole/docs/tangle/playtest-lab/4-use-these-card.png` (the card's wording).

**m3. RESET has no confirmation and sits 2 px from BACK.**
- Screen: tangle_lab. Concern: recovery / target size.
- RESET (55,133 24x22) and BACK (81,133 24x22) are the two smallest controls on the page, side by side at the bottom
  edge. One slightly-left tap on BACK wipes all nine knobs and the kept settings at once, with no undo and no message
  (the card that USE THESE shows has no RESET counterpart). Both meet the 24x22 floor; the risk is the irreversibility.
- Repro: Lab, change any knob, USE THESE, tap card, `tap 67 144`.
- Screenshot: `apps/porthole/docs/tangle/playtest-lab/1-lab-page1.png`.

**m4. Labels and units need a manual.**
- Screen: tangle_lab pages 1-3, tangle_lab_play. Concern: comprehension.
- "TURN AT FULL 2.1 RAD/S", "EXPO 0.35", "SMOOTHING 1.5 HZ" (does more Hz mean more or less smoothing?), and the
  CONTROL values BY GRIP / TILT POINT / TILT WHEEL / TOUCH have no hint of what differs. "HOLE LENGTH" only made sense
  after I changed it and watched both the wall gaps and my own line's breaks grow. "HOLES 1/2" is not explained; I
  inferred "cleared / tried" from when each number ticked. FULL TILT and DEAD ZONE still show with TOUCH, where they
  presumably do nothing.
- Repro: Lab, `tap 145 74` for each page; practice for the counter.
- Screenshot: `apps/porthole/docs/tangle/playtest-lab/2-lab-page2-tight-labels.png`,
  `apps/porthole/docs/tangle/playtest-lab/3-practice-holes-hud.png`.

**m5. In touch practice, KNOBS sits inside the steering halves; a low thumb leaves practice.**
- Screen: tangle_lab_play with TOUCH. Concern: overlap / input.
- Holding at (70,140) to steer left opened the Lab instead (KNOBS is 56-104 x 132-154).
- Repro: TOUCH, PLAY, wait 2600, `down 70 140`, `wait 600`, `up`; `screen` = tangle_lab.
- Screenshot: `apps/porthole/docs/tangle/playtest-lab/3-practice-holes-hud.png`.

**m6. "Until a restart" could not be confirmed in the emulator.**
- Screen: tangle_title. Concern: consistency (gap).
- After the sim's `reboot` and picking the profile again, TOUCH was still in use. The app brief (shown to me after the
  pass) says Lab values are kept in RAM, so the sim's `reboot` most likely does not model losing RAM. Needs a power
  cycle on a real board to confirm the card's "until a restart".
- Repro: USE THESE with TOUCH, `reboot`, tap profile, `app tangle`, `debug` (`board_control=touch`).
- Screenshot: none separate (title reads "HOLD LEFT OR RIGHT").

### Nit

- **n1. Values touch their buttons.** "TILT POINT", "TILT WHEEL", "TURN AT FULL" and "2.1 RAD/S" span x 56-105 against
  minus/plus boxes ending at 56 and starting at 104: no padding, reads cramped. The automated ui-check does not flag it.
  Screenshot: `apps/porthole/docs/tangle/playtest-lab/2-lab-page2-tight-labels.png`.
- **n2. Practice HUD is drawn over the walls.** "TAP TO HOP", "HOLES n/m", the countdown hint and KNOBS overlap wall
  lines, which cut through the digits. Screenshot: `apps/porthole/docs/tangle/playtest-lab/3-practice-holes-hud.png`.
- **n3. First tap after arriving is swallowed.** A tap within about 400 ms of opening the Lab or returning to the title
  does nothing, with no feedback (at 600 ms it works). The app brief describes this as the shared 450 ms screen-change
  guard, so it is by design; listed only because a brisk grown-up does hit it. Repro: title, `tap 131 108`,
  `wait 400`, `tap 117 47`: CONTROL unchanged.
- **n4. Home behaves differently per screen.** On the Lab a single tap on home leaves the game for the launcher, without
  a confirmation; in practice a tap does nothing (no hint that it needs a hold) and a hold also skips past the Lab to
  the launcher. KNOBS is the way back from practice, which is fine once found.

## Assessment

- **Could a grown-up find everything?** Yes: LAB, pages, PLAY, KNOBS, USE THESE, RESET, BACK were found by looking.
- **Labels and units:** page 1 is clear; pages 2 and 3 and the CONTROL choices assume a game-feel engineer (m4).
- **Minus/plus:** reliable, immediate, repeat on hold, clamp quietly. Good.
- **Sizes and the circle:** every Lab region is 24x22 or larger and inside the glass (closest corner 79.1 px from the
  centre, the page arrows and RESET/BACK). Tight but legal.
- **Practice arena:** understandable as "thread the gaps"; HOLES n/m needed guessing (m4).
- **Crash recovery:** quick (about 1.2 s), no friction.
- **Touch steering:** works; the hop is the weak point (M1, m1).
- **USE THESE / RESET:** both do what they say; scope is wider than a grown-up expects (m2), and RESET is unguarded (m3).
- **Where this persona would stop:** after 3-4 double-tap hops that each swing the line into a wall, the grown-up would
  switch back to tilt and stop tuning touch. Tilt tuning itself held interest: the practice loop is fast.
- **Brief improvement:** name the expected double-tap tempo and whether Lab settings are meant to apply to every
  profile, so the next pass can judge against intent rather than guess.

## Automated suite

`make -C apps/porthole playtest` at `9575ebf`: 131 of 131 scenarios pass, 0 UI FAIL, 0 UI WARN, no sanitizer report.
Tangle scenarios: `e1_tangle_play`, `e2_tangle_together`, `e3_tangle_lab` all PASS. `e3_tangle_lab` double taps with no
gap between taps, so it cannot catch M1 or m1.

## Verdict

**Needs another pass**: M1 (touch hop swerve) should be fixed and replayed; m1-m3 want an owner decision. Iteration
history: one pass, no fixes yet. Emulator roleplay only; no physical board or real player.

## Resolutions (the next commit, not yet replayed by an independent pass)

- **M1, m1:** the double tap is gone. Touch steering splits the glass into three bands: held left of the middle turns
  left, right of it right, and a press in the middle band (32 logical px) is the hop and steers nothing. The band shows
  as a faint column on the count and in play. `host/test_tangle.cpp` `middleBand` plays a 100-150 ms double tap there
  and checks the heading does not move; `e3_tangle_lab` does the same through the sim.
- **m2:** the kept values apply to Adult profiles only; a teen plays the defaults. The card says "KEPT FOR ADULT
  PROFILES' SOLO ROUNDS ON THIS BOARD UNTIL RESET OR A RESTART".
- **m3:** RESET takes a hold (a fill along its foot; a tap makes it say HOLD) and sits 6 px from BACK.
- **m4:** the knob labels and values shrink to clear the minus and plus. No help lines: they did not fit cleanly.
- **m5:** KNOBS is narrower, inside the middle band, and takes a hold like the home sign; a tap makes it say HOLD.
- **Count by touch** goes at 1.5 s; it no longer waits up to 3 s for the board held still.
