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

## Replay: touch control after the middle-band redesign

Emulator roleplay by a fresh agent, not a real-player study and not a physical-device test.

- **Build:** `bcaaefd` (`git rev-parse --short HEAD`, "Tangle's Lab touch steering hops without swerving"), host
  simulator `build/host/snap` from `make -s snap`.
- **Persona:** an invented grown-up, profile "Quillon", age 18 (the name happens to match the first pass's persona),
  with imprecise thumbs: presses land a few px off, drift mid-hold, last 40-400 ms. Teen check: "Tamsk", age 13, on the
  same board after the adult's USE THESE.
- **Dispatch brief (as given, condensed):** fresh, source-free replay of the Lab's touch flow. Reach it from the title's
  LAB, set CONTROL to TOUCH, PLAY; find out how to steer and hop. Judge whether the hop is discoverable from the screen,
  whether hopping (single, double, sloppy 100-150 ms, off-centre presses) ever turns the line, whether left/right holds
  steer reliably, whether a low thumb can accidentally leave practice, whether KNOBS and RESET read as holds, whether
  USE THESE carries touch into an ordinary round for the adult, and whether a teen still plays by tilt.
- **Source-free:** no game source or game `AGENTS.md` read. The context line in the brief said the old double tap had
  swerved and that the touch control was redesigned; nothing said how. Disclosure: after the visible pass I used the
  sim's `debug` line (`you_x`/`you_y`, `hopped`, `control`, `tried`/`passed`) to put numbers on headings, and only then
  read this file's earlier sections to append here.
- **Inputs:** raw sim scripts, wheel tilt `tilt 0 1000 0`. Scripts and frames are kept (gitignored) in
  `build/host/tangle-replay/`: `probe.py`, `multi.py` (hop matrix), `steer2.py` (hold traces), `k.py`/`k2.py` (KNOBS and
  home holds), `n.py` (ordinary round), `o.txt` (round to the end, leave, teen), `rb.txt`/`rb2.txt` (restarts).

### What the adult saw and did

1. Title -> LAB (tapped at 128,113, a few px low-left of centre): opens page 1/3 with CONTROL at the top. Three `+`
   taps cycle BY GRIP -> TILT POINT -> TILT WHEEL -> TOUCH; the right button flips IN USE -> USE THESE.
2. PLAY: the 3-2-1 says **HOLD LEFT OR RIGHT / TAP MIDDLE TO HOP** and the middle is a faint darker column.
   In practice the line says **TAP MIDDLE TO HOP**. Steering and hopping were understood from the screen alone, first
   try (`replay-1-touch-practice-band.png`). A hop shows a ring and the dot clears a wall arm; then **HOP USED** until it
   recharges (about 1.5-2 s in practice).
3. Ordinary round (after USE THESE): the title itself now reads HOLD LEFT OR RIGHT / TAP MIDDLE TO HOP, the column is
   there, and the one hop per round ends in HOP USED (`replay-3-round-hop-used.png`). A full round played to "PINK TAKES
   IT"; home hold leaves to the launcher.

### Hop and steer measurements (heading before vs 0.6 s after, practice)

| Input | Turn | Hopped |
| --- | --- | --- |
| tap 80,80; double tap 40 ms and 80 ms gap; triple tap | +1.4 deg (= no input) | yes |
| press 100, 150, 250, 400 ms at 80,80 | -0.5 to +1.4 deg | yes |
| tap at x 66, 70, 90, 94 (inside the column); at 80,40 and 80,120 | +1.4 deg | yes |
| press 120 ms at 67,85; 150 ms at 95,70; 130 ms drifting 80 -> 68 | -0.5 to +1.4 deg | yes |
| tap at x 58 or 62 (just left of the column) | -8 deg | no |
| tap at x 98 (just right) | +11 deg | no |
| press 150 ms at 60,80 | -23 deg | no |

Ordinary round, same inputs (tap, double tap, 140 ms at 70,95, 120 ms low at 85,128): no turn beyond the free-run
baseline, hop taken. **No hop in the column ever turned the line.**

Holds: left or right anywhere outside the column (high, middle, low, at the column's edge) turn at a steady ~150
deg/s, identical traces at y 30, 80 and 125. Drifting a left hold into the column stops the turn; dragging on across
to the right side turns right. Holding into a wall crashes and respawns about 1.2 s later, as before.

### Leaving by accident

- KNOBS (64-96 x 132-154) sits in the bottom of the column. A tap does nothing but relabel it **HOLD**; a press up to
  550 ms stays in practice; 600 ms or more opens the Lab, with a fill bar along its foot (`replay-2-knobs-hold-leaves.png`).
  A left or right steering hold can never reach it (it is in the column), but a low thumb that rests on the middle for
  0.6 s does (repro: `down 66 150`, `wait 1200`, `up` -> `tangle_lab`). The Lab keeps the knobs; PLAY returns in one tap.
- The home sign behaves the same at the top: tap -> HOLD TO LEAVE, 600 ms -> launcher.
- RESET on the Lab: tap -> label reads HOLD, nothing changes; a 1.2 s hold fills its foot and restores defaults,
  CONTROL included (back to BY GRIP).

### Restarts and the teen

- USE THESE shows a card: "KEPT FOR ADULT PROFILES' SOLO ROUNDS ON THIS BOARD UNTIL RESET OR A RESTART". A fresh sim
  process over the same save opens the adult's Tangle back on BY GRIP (matches the card). The sim's `reboot` command
  (to the profile picker) kept TOUCH; this may be a soft restart in the sim, not a power cycle; untested on a board.
- Teen (13) after the adult's USE THESE: title TILT TO STEER / TAP TO HOP ONCE, PLAY alone (no LAB), no column, tilt
  steers (`steer=656` at a 0.3 g roll), a tap anywhere hops. Correct.

### Findings (ranked)

No Blocker, no Major. The first pass's M1 (double-tap hop swerve) is resolved.

- **Minor r1. Screen:** tangle_lab_play. **Issue:** a 0.6 s rest on the bottom of the hop column (KNOBS) leaves practice.
  **Concern:** recovery. **Repro:** Lab, CONTROL TOUCH, PLAY, `wait 1700`, `down 66 150`, `wait 1200`, `up` ->
  screen `tangle_lab` (`build/host/tangle-replay/k.py`, k2.py). Mitigated by the HOLD label, the fill bar and a
  one-tap way back; an adult would hit it at most once. **Screenshot:** `playtest-lab/replay-2-knobs-hold-leaves.png`.
- **Minor r2. Screen:** tangle_lab_play, tangle_play (touch). **Issue:** a sloppy hop 2-4 px outside the faint 32 px
  column (x 58-62, 98) turns the line 8-23 deg and does not hop. **Concern:** target size / comprehension. Working as
  designed and the column is visible, but it is low-contrast against the arena; a stronger edge would help thumbs.
  **Repro:** practice, `tap 62 80` (`multi.py`). **Screenshot:** `playtest-lab/replay-1-touch-practice-band.png`.
- **Nit r3. Screen:** tangle_lab_play, tangle_play. **Issue:** the grey TAP MIDDLE TO HOP line is drawn where the
  player's own dot starts; the dot sits over "HOP" for the first second. **Concern:** overlap.
  **Screenshot:** `playtest-lab/replay-1-touch-practice-band.png`.
- **Nit r4. Screen:** tangle_lab_play. **Issue:** HOLES n/m still has to be guessed; in one run it went 0/1 -> 1/1 with
  no hop pressed. **Concern:** comprehension. **Repro:** `build/host/tangle-replay/e.txt`.
- **Nit r5. Screen:** tangle_lab (USE THESE card). **Issue:** the top of the CONTROL label peeks out above the card's
  top rule. **Concern:** overlap. **Repro:** Lab, CONTROL TOUCH, tap USE THESE.
- **Gap r6.** Sim `reboot` keeps TOUCH while a fresh process clears it; confirm on a board which a power cycle does.
- **Tooling r7.** The first `make -C apps/porthole playtest` failed linking `snap-asan` (`undefined reference to
  main`); the identical second run passed. Possibly a build race; for the build owner.

### Assessment

- **Is the hop discoverable?** Yes: the count, the practice line and the title (once touch is in use) all say TAP
  MIDDLE TO HOP, and the column shows where "middle" is.
- **Does hopping ever turn the line?** Not from the column, for any tempo or press length tried. Only presses outside
  it steer, which is the control working.
- **Do holds steer reliably?** Yes, same rate at every height, and drift into the column stops the turn cleanly.
- **Can a low thumb leave practice?** Only by resting about 0.6 s on KNOBS (r1); steering holds cannot.
- **KNOBS and RESET as holds?** Understandable: a tap relabels each HOLD, and a fill shows progress.
- **USE THESE into an ordinary round?** Yes, for this adult: title text, column, steering and HOP USED all follow.
- **Teen afterwards?** Plays by tilt with the default title, no Lab.
- **Where this persona would stop:** after two or three practice runs once hopping felt dependable, then into ordinary
  rounds; touch felt usable rather than tiring. Nothing here would make them give up on touch.
- **Brief improvement:** say whether the sim's `reboot` is meant to model a power cycle, so the "until a restart"
  promise can be judged, and ask for a physical-board check of thumb reach on the column.

### Automated suite

`make -C apps/porthole playtest` at `bcaaefd`: 131 of 131 scenarios pass, 0 UI FAIL, 0 UI WARN (report read in full,
`build/playtest/report.md`). Tangle: `e1_tangle_play` (19 checks), `e2_tangle_together` (9), `e3_tangle_lab` (43) PASS.

### Verdict

**Ready** for the touch flow: the hop no longer swerves, steering is dependable, exits need deliberate holds. r1 and r2
are Minor polish for the owner to accept or tune (column contrast, KNOBS placement); r3-r5 are Nits. Emulator
roleplay only; no physical board, no real player.
