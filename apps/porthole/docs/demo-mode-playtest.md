# Demo mode: independent playtest (2026-12-08)

Emulator roleplay only (headless `snap`), not a real stranger, a real child or the physical board.

## Verdict

Acceptable for a meetup table once the device has an admin code; not acceptable on a device without one (M1). Worth fixing: M1, then m1 (the loop leaves the launcher on the last visitor's page), m2 (any tap on the code closes it) and m7 (Admin and its code pad never fall back to the loop). Resolutions: see the end.

## Setup

- Build: branch `feat/porthole-demo-all-games`, commit `6a315c3`, `build/host/snap` sha256 prefix `1e01b8bce08b3d05` (built 16:44 PT, not rebuilt).
- Every script starts `profile Oki 7`, `wait 450`, `dbg demo`, `wait 600`, then the lines quoted below, run with `./build/host/snap --fresh --script`. Scripts: `build/host/dm2/<name>.txt`; snaps: `build/host/dm2/<snap>.bmp` (gitignored). `t5.txt` was reused in a loop, so only its 260 mg variant is on disk; the 100 and 180 mg lines are quoted below.
- Disclosure: no file under `shell/` or `tools/showcase_art.py` was read. The app brief `apps/porthole/AGENTS.md`, which describes demo mode (timings, the 5 s top-strip hold as the way out, baked card art), was loaded into my context automatically; m6 and the framing of M1 rely on it. `host/sim.cpp` was grepped for the `tilt` command and the default gravity (upright, `0 1000 0`). `debug` was read after actions for screen names and timing, and the poster waits (`wait 50000`, `wait 64000`, `wait 72000`) were chosen from that timing to land on a given poster. A `ui` dump of the launcher (`ui_launch`) ran before the launcher near-miss probes and gave their coordinates. So the mistake probes are supplementary QA, not blind first play; the first-play part is steps 1-5 below.

## Persona and brief

- Primary: a grown-up in their 30s at a tech meetup, never seen the device; sees it on a stand from two steps, picks it up for a few minutes, imprecise fingers, wants to know what it is and where to get one. Someone running the table sometimes reaches over to tap the QR key.
- Secondary: an 8-year-old dragged along, taps the most attractive picture.
- The brief (the yardstick): nothing to read on idle, the games sell it; each picture stays long enough; no fine print; a stranger can tell what to do; every game reachable, most popular first; a QR key from "anywhere"; a visible way back everywhere.

## What happened

1. Cold idle (`s1_idle`, `s2_timing`): launcher with a yellow "What is this?" button, six picture tiles, a yellow QR key and a page arrow (`s1_launch`). About 39-40 s untouched starts the loop: "Porthole / Pick me up" brand card (`s1_t14.png`), then six posters, Rally, Star Fighter, Tilt FC, Pets Club, Marble Kick, Invisible Life ("Turn to steer", "Tilt and fire", "Tilt to dribble", "Raise a pup", "Tilt to score", "Sort the trash", each with a QR key), about 7.5-8 s each, 7 pictures, a loop of about 54 s (`s1_t16.png`, `s1_t19.png`, `s1_t21.png`, `k1_a_poster.png`, `s1_t27.png`, `s1_t29.png`; `three480.png` puts three side by side at 480 px).
2. Text at 480 px: poster names about 40 px caps, hand lines about 25 px; readable at arm's length. Baked game HUD in the posters is smaller: Rally "II Hold" and Star Fighter "HOLD"/"WAVE" about 14-16 px, and Invisible Life's bin labels and "Pla.. ag" show faintly through the caption band.
3. Tap a poster (`s3_poster_tap`: `wait 50000`, `tap 80 60`): Rally's track cards. A tap on the caption band (`s6_band`, `tap 80 108`), a near miss right of the QR key (`s7_qr_near`, `tap 95 146`) and a 1 s hold (`p1`, `hold 80 60`, `p1_hold`) also open Rally. Tap the brand word (`s4_brand_tap`, `wait 43000`, `tap 80 48`): the launcher.
4. Poster QR key (`s5_poster_qr`, `tap 80 145`): "Make your own", the code, "porthole.games", orange back arrow (`s5_a_qr.png`). OpenCV decodes it as `https://porthole.games` at 480 px and downscaled to 160 px; about 25 modules, about 19 mm on the glass, quiet zone over 4 modules. Left alone: still there at 20 s, back in the loop by 60 s.
5. "What is this?" (`c1`, `c1_a.png`, `c1_b.png`): three cards, "A game console / for kids / 13 games. No ads.", "It gets harder / as they get better / Math, reading, spelling.", then the QR card; a tap anywhere advances; a QR key on the first two; the orange back arrow on each. Left alone (`c2b`): the launcher at about 30 s, the loop at about 40 s after the last touch (the launcher's idle counts from the last touch, not from its arrival). Orange back on card 2 (`c3`): launcher. QR key on card 1 (`c4`), and its low-left edge `tap 69 150` (`c5`): the code; back from that code goes to the launcher, not the card.
6. Pages (`l3`): `tap 108 135`, `wait 120`, `tap 108 135` turns one page. Page 2 six games, page 3 one (Times Cards). Gap between QR key and arrow `tap 94 135`, `tap 93 146` (`l2`, `l2b`): nothing. Tile gaps `tap 58 72`, `tap 80 88` (`d3`): nothing. Drag off a tile (`d2`): cancels. Double tap on "What is this?" (`d1`): card 1 once.
7. Page 2 game and home (`g1`, `g2`): Pumpkin opens (caption while pressed: "Spooky", `g1_a_finger`), its top exit returns to the launcher on page 2. Left alone in the game (`g3`): the loop by 91 s. Rally's Home and Star Fighter's EXIT return too (`e1`, `e2`).
8. Lift (`t1`..`t6`): the sim's `tilt X Y Z` fakes the motion sensor. During a poster, `tilt 0 -700 700` or `tilt 260 966 0` opens the launcher; `tilt 100 995 0` and `tilt 180 984 0` (a bump) do not. On the launcher a lift restarts the 40 s idle. On the QR page a lift leaves it showing.
9. Reboot (`r1`, `reboot`): demo stays on, launcher page 1, the loop again after 40 s.
10. Kid pass (`k1`): taps the Pets Club poster, sees "Knock knock!", the parcel, the puppy and the name keyboard. That is as far as it went; the pictures and big buttons were enough to get there without reading help.
11. Top-strip hold (`h3`, `h4`, `a3`, `a4`, `a5`): see M1 and m7.

## The brief, point by point

| Ask | Met? | Evidence |
| --- | --- | --- |
| Nothing to read on idle, the games sell it | Yes, mostly: one name and three words a poster | `s1_t16.png`, `three480.png` |
| Each picture stays long enough | Yes, about 8 s each | `s2_timing` |
| No fine print | Not quite: baked HUD bits (n3) | `three480.png`, `s1_t16.png` |
| A stranger can tell what to do | Yes: "Pick me up", "What is this?", tap a poster | `s1_t14.png`, `s1_launch` |
| Every game reachable, most popular first | Yes on a fresh start; not after a visitor (m1) | `l3_*`, `g4_after_attract_tap` |
| QR from anywhere | Yes except inside a game (m5); the code scans | `s5_a_qr.png`, `l1_a_qr`, `c4_qr` |
| A visible way back everywhere | Yes on every demo screen seen | `c1`, `s5_a_qr.png`, `g2_a_exit` |

## Findings

### Major

- M1. Without an admin code, the 5 s hold on the top strip opens Admin for any stranger. The hold is the designed way out of demo mode; the problem is the no-code case, which is how a device starts. Screen: launcher. Repro `h3`/`h4`: `down 80 12`, `wait 6000`, `up` shows Admin 3/3 with no feedback during the hold (`h3_a_2500`, `h3_c_admin`); `tap 80 70` turns demo off (`h4_a_off`); two back arrows show Info with the home wifi name (`h4_b_back`) and the kids' real picker (`h4_c_back2`). The strip is invisible, just above "What is this?", and a thumb on the top rim of a round puck is a natural grip. With a code set (`a3`: Admin 1/3, Set admin code, `1234` twice) the same hold shows "Admin code?" with a back arrow to the launcher (`a3_hold_pad`, `a3_pad_back`): safe. Fix ideas: require an admin code before demo mode can be switched on, or ignore the hold in demo mode without one; show hold progress so whoever holds knows it is working.

### Minor

- m1. After the loop, the launcher shows the last visitor's page, not page 1. Repro `g4`: `tap 108 135`, `tap 80 72`, `wait 93000`, `tap 30 80`: launcher on page 2 (`g4_after_attract_tap`). The next stranger should start at the most popular games.
- m2. Any tap on the QR page closes it, the code and the URL included. Repro `s8_qr_exits`: `tap 80 145`, `tap 80 78` shows the launcher (`s8_a_tapcode`); `s10_qr_url`: `tap 80 138` too. A stranger steadying the device or touching the code while aiming a phone loses it. Only the back arrow and the timeout should close it.
- m3. A swipe on a poster does nothing. Repro `p2`: `down 40 70`, `move` to 120, `up`: the same poster (`p2_drag`). The most phone-like gesture gets no response.
- m4. Posters hide their subject under the caption band: Pets Club's pup (`k1_a_poster.png`), Invisible Life's bins (`s1_t29.png`), Tilt FC's own players (`s1_t21.png`).
- m5. No QR key inside a game; the player needs the game's home, then the key. The design says "anywhere but a game"; the brief asked for "anywhere".
- m6. Card 1's "13 games" is baked into the art (per `AGENTS.md`); it goes stale when a game is hidden in Admin > Games or added. Not verified by play.
- m7. Admin and its code pad never fall back to the loop. Repro `a4`: with a code set, hold the strip and leave the "Admin code?" pad: still there after 120 s (`a4_pad_120s`); `a5`: with no code, Admin 3/3 still open after 120 s. A stranger who wanders off leaves the table showing a code pad, or an open Admin for the next one.

### Nit

- n1. Admin 3/3 still says "A guest, six games" now that every game is reachable (`h3_c_admin`). Doc mismatch with the 2026-12-08 change in `AGENTS.md`.
- n2. Pumpkin's tile caption reads "Spooky"; the game's title is "Pumpkin Hide & Seek" (`g1_a_finger`).
- n3. Posters keep game HUD bits that look like buttons or fine print (Pets Club's and Invisible Life's home buttons, Tilt FC's back arrow, Rally's "II Hold", Star Fighter's "HOLD"/"WAVE"). Tapping them opens the game, which is fine (`p3`, `p4`).
- n4. "Make your own" on the QR card may read as DIY-only to someone asking where to buy one. A copy question to decide.

## Qualitative assessment

- Can the stranger tell what it is and what to do? Mostly. The posters say what the hands do in three words, "What is this?" is the only text on the launcher and its cards answer the meetup question, and the code answers "where do I get one". Friction: tiles have no names until pressed, and lifting the device off a Rally poster lands on the grid, not in Rally.
- Do pictures carry it? Rally, Star Fighter and Marble Kick posters sell their games. Pets Club ("Raise a pup") shows an empty room; Tilt FC a near-empty pitch (m4).
- Pacing: 8 s a picture is enough to take a poster in; 54 s for the loop suits a table. 40 s idle on the launcher and 90 s in a game suit a stand.
- Where the adult stops: after the two cards and the code (about 30 s), or after one Rally race (2-3 min, not played here). The kid reached the pup's name keyboard; how long they would stay was not observed.
- Recovery: every demo screen seen has a way back (orange arrow, game exits, timeouts). Wrong taps are safe except the hidden hold (M1) and taps on the code (m2).

## Gesture and interruption matrix

| Case | Result |
| --- | --- |
| Tap poster / band / baked button | opens that game |
| Tap brand card | launcher |
| Hold on poster 1 s | opens the game |
| Drag on poster | nothing (m3) |
| Lift / bump (sim tilt) | lift: launcher; bump of 100-180 mg: nothing |
| QR key: poster, brand, card 1, launcher, near misses | the code; gap taps do nothing |
| Tap on the code / URL | closes to the launcher (m2) |
| Double tap page arrow / header | one page / one card |
| Drag off a tile | cancels |
| Hold "What is this?" 6 s | card 1 |
| Hold top strip 6 s | Admin with no code (M1); code pad with one |
| Leave card / QR / launcher / game | launcher at 30 s, loop at 40 s / loop by 60 s / loop 40 s / loop 90 s |
| Leave Admin or its code pad | never returns (m7) |
| Reboot | demo kept, launcher page 1 |
| Not tested | Admin > Games hiding a game; wrong admin codes; a full race; the real motion sensor, a real phone scan, glare and viewing angle on the board |

## Automated

`python3 tools/playtest.py c9` (no rebuild): PASS, 38 checks, UI 0 FAIL / 0 WARN. The full `make playtest` was not run (it rebuilds; the coordinator said not to). `ui` dumps: QR key 24x22 (the floor), back arrow 32x32; posters and cards are whole-screen taps outside the audit.

## Brief improvements

- Say whether the device under test has an admin code; it decides M1.
- Ask for the grown-up screens reachable from demo mode to be left alone too (m7 came from that).

## Resolutions (2026-12-08, after the first pass)

| Finding | Resolution |
| --- | --- |
| M1 Admin by the top-strip hold with no admin code | Not changed here: the hold is demo mode's designed way out (PR #307). Whether demo mode should require a code is an open decision. |
| m1 last visitor's page | Fixed: the attract loop puts the launcher back on page 1. |
| m2 any tap closes the code | Fixed: only the orange button or 60 s closes it. |
| m3 swipe on a poster | Not changed: a tap is the only gesture the shell has. |
| m4 caption covers the subject | Fixed: Star Fighter, Tilt FC, Pets Club and Invisible Life posters are moved up so the ship, players, pup and bins show. |
| m5 no QR key inside a game | Not changed: it would touch every game; from a game it is home, then the key. Reported. |
| m6 "13 games" on card 1 | Gone: the card now reads "Open source. Open hardware. / Round-screen console for kids" (a user decision). |
| m7 Admin and its code pad never return to the loop | Not changed here: same screens as PR #307; the code pad has a back arrow. |
| n1 "A guest, six games" | Fixed: "A guest, every game, no codes". |
| n2 "Spooky" caption | Not from this change. |
| n3 game HUD bits in posters | Partly: moving four posters up takes their home buttons and top HUD out of the picture. |
| n4 "Make your own" | Wording left as it is. |

Code review also found, and this pass fixed: a poster could flip under a held finger; a demo pick switched off in Admin > Games still showed; the code's timeout flashed the launcher for a frame.

## Retest (2026-12-08, commit 2142f1c)

Same playtester, same personas, emulator only (`build/host/snap` sha256 prefix `0d4ff286542b2743`); so not a fresh first-play check. Scripts and snaps: `build/host/dm3/` (gitignored). Verdict: acceptable for a meetup table with an admin code set.

| Item | Result | Evidence |
| --- | --- | --- |
| m1 launcher back on page 1 after the loop | Holds: after a brand-card tap, a lift, the poster's QR key and back, and a poster tap | `m1a`, `m1b`, `m1c`, `m1d` |
| m2 the code stays under a tap | Holds: taps on the code, URL, headline and empty space keep it; the orange button leaves; alone, the loop starts at about 58 s with no launcher frame between; a finger resting 90 s keeps it and it is not stuck after the lift | `m2a`, `m2b`, `m2f`, `m2d`, `m2e` |
| Cards | Holds: card 1, card 2, the code; more taps stay on the code; the orange button leaves; card timeout unchanged; the code decodes as `https://porthole.games` | `c1`, `c2`, `c3` |
| m4 posters show their subject | Holds at 480 px: the ship, the players, the pup, the three bins | `posters0.png`, `posters1.png`, `posters2.png` |
| A finger held across the 8 s flip | Holds: the same poster stays and its game opens on release; a 20 px drift opens nothing | `h5`, `h6`, `h7` |
| Card 1's new words | Fit the glass and read at arm's length; the third line is the smallest text on the cards | `cards480.png` |
| n1 "A guest, every game, no codes" | Fits | `a1_admin3` |
| Regressions | None: gap taps, double tap on an arrow, a page 2 game and its exit, 90 s in a game; `tools/playtest.py c9` PASS, 51 checks, UI 0 FAIL / 0 WARN | `r1`, `r2` |

New nits, left as they are: the rim cuts the baked "WAVE" on the Star Fighter poster to "AVE", and the score chip on the Tilt FC poster, whose baked back arrow still shows. Not retested: M1, m3, m5, m7, n2, n4; Admin > Games hiding a pick (unit test `demoMode` covers it); the physical board.

## Smoke replay (2026-12-08, commit 78f18a7)

After a refactor behind the cards' back button, the QR key and the demo launcher's arrows and header button (no intended change). Same playtester, emulator only, `build/host/snap` sha256 prefix `5c096e7df74e2ef0`; scripts and snaps in `build/host/dm4/` (gitignored). Everything holds, nothing new: launcher (gap taps, a double tap on an arrow, the QR key and back keeping page 2, a page 2 game and its exit; `L.txt`), cards (advance, the orange button on cards 1 and 2, edge taps on the QR key; `C.txt`), the code page (taps on the code and URL keep it, taps just outside the orange button do nothing; `Q.txt`, `Q2.txt`), the idle loop (brand card tap, a poster's QR key, a poster tap, a lift; `I1.txt`..`I4.txt`). Launcher page 1, card 1, the code page and the Rally poster are pixel-identical to the retest's snaps. Not replayed: the timeouts, a finger held across the flip, 90 s in a game.

## Replay after the main merge (2026-12-09, commit 918c488)

Emulator roleplay only (headless `snap`), not a real stranger, a real child or the physical board. Same personas as above: a grown-up at a meetup table who has never seen the device, imprecise fingers, a few minutes; then an 8-year-old for a short stretch. Not a fresh first-play agent: the app brief (which describes the battery strip, its 1 s sleep and 5 s Admin hold) was in context, `ui` dumps gave coordinates before the strip probes, and `debug` gave `dark=`, `attract=` and `screen=`. So this is supplementary QA of the changed flow.

- Build: `build/host/snap` sha256 prefix `73a11b9e9422eb85` (up to date with the sources; `make snap` had nothing to do). The worktree showed two unrelated modified files under the repo-root `tools/`, so the playtest report says `918c488-dirty`; no app source was modified.
- Every script starts `profile Oki 7`, `wait 450`, `dbg demo`, `wait 600`, run with `./build/host/snap --fresh --script`. Scripts and snaps: `build/host/dm5/<name>.txt`, `build/host/dm5/<name>_*.bmp` (gitignored).

### What was done

1. Launcher (`L1`): the battery and "85%" now sit above "What is this?"; nothing else changed. Pages 2 and 3 (`P1`) show the same strip.
2. Cards and code (`C1`, `Q1`): card 1, card 2, the code; the code is pixel-identical to the smoke replay's (`dm4/code.bmp`), card 1 too. A tap on the code keeps it; the orange button returns to the launcher. Tapping the orange button and pressing again at once on the battery beneath it (1.5 s) does nothing (`Q1_c_rest`).
3. Battery strip (`B1`, `T900`..`T3000`, `E1`..`E3`, `H2`, `H3`): a tap does nothing. Held, a navy frame fills around the battery; at 1 s it turns green (`T900_ring`, `T1000_ring`). Let go before 1 s: nothing. Let go at 1 s to 3 s: the glass goes black. Both ends of the strip (`down 112 10`, `down 46 24`) sleep too. Slid off after 1.5 s (`H2`) or slid onto from "What is this?" (`E3`): nothing. A 1.5 s hold on the top edge of "What is this?" (`down 80 29`, `H3`): nothing.
4. Asleep (`W2`, `W3`): a lift (`tilt 0 -700 700`) does not light it; still black after 2 min, no posters. A tap within about 450 ms of letting go is swallowed and it stays black; a later tap lights the launcher, without opening the tile under the finger (`W2_c_waketap`); the loop starts 40 s later.
5. 5 s hold (`H1`): green ring from 1 s, nothing more until Admin 3/3 opens at 5 s. With an admin code set (`A3`, `A4`: Admin 1/3, Set admin code, `1234` twice, two back arrows land on the demo launcher): a 1.3 s hold still sleeps, the 5 s hold shows "Admin code?", its back arrow returns to the launcher.
6. Idle loop and lift (`I1`, `I2`, `X1`..`X4`): brand card at about 41 s, Rally poster at 49 s; a tap on the poster opens Rally's track cards. During a poster, a one-frame jolt (`tilt 0 -700 700`, `wait 40`) and a 180 mg tilt leave the poster; a two-frame lift (`wait 80`) and a 260 mg tilt open the launcher, on page 1. A finger held on a poster through a lift keeps the poster and opens its game on release (`H4`).
7. Rally (`R1`..`R8`): track card, "How to race", "Hold like a wheel", Go, a race steered by tilt. A 1.5 s hold just above the lap chip (`43 25`) missed it; on the chip (`42 36`, 2 s) it paused. Home, "Go home? This race ends.", Yes: the demo launcher, whose strip still sleeps. Steering by tilt alone for 100 s keeps the race (`R7`); a race left untouched and untilted goes to the loop by 95 s (`R6`).
8. Kid (`K1`..`K5`): taps the ship, taps through calibrate and the mission card, fires and banks in the squadron stage. Then holds the battery to see what the ring does: green at 1 s, keeps holding, Admin 3/3 at 5 s, taps the big yellow "Demo mode: on": demo off (`K5_a_tap`).

### Findings

Major
- M1 (carried, unchanged). With no admin code, holding the battery strip 5 s opens Admin, and one tap turns demo mode off. Repro `K5`: `down 80 18`, `wait 5500`, `up`, `tap 80 70`: `demo=0` (`H1_b_5_2s`, `K5_a_tap`). The filling ring now invites a curious child to keep holding. With a code set, the same hold shows the code pad (`A4_a_pad`): safe.

Minor
- m8. A 1-3 s press on the battery and let go puts the table's board to sleep, and nothing brings it back but a touch: the attract loop stops, a lift does not light it, and the first tap within about 450 ms is swallowed. Repro `W2`: `down 80 16`, `wait 1300`, `up`, lift, `wait 120000`: still `dark=1` (`B1_d_release`, `B1_e_2s`). A slow press on the battery picture, or a thumb on the top rim while picking the board up, does it. One tap recovers, nothing is lost, but an unattended table shows a black puck. Options for the owner: in demo mode, wake back into the loop after a while, or let a lift wake it.
- m7 (carried). The "Admin code?" pad still shows after 120 s untouched (`A4`, `PAD120`).

Nit
- n5. Admin 3/3 says "To leave: hold Sleep on the games 5 s." The launcher shows a battery, not the word Sleep; the line also stays after demo mode is switched off (`H1_b_5_2s`, `K5_a_tap`).
- n6. Between 1 s (green ring) and 5 s (Admin) nothing changes, so whoever holds cannot tell a second thing is coming (`H1_a_3s`).
- n7. The QR key is not centered on page 1 or page 3; it moves to the middle only on page 2, where the left arrow appears (`P1_a_p2`, `P1_b_p3`, `L1_a`).

### Gesture and interruption matrix (this pass)

| Case | Result |
| --- | --- |
| Tap / hold under 1 s on the battery | nothing |
| Hold 1-5 s, let go (center or either end) | sleeps (m8) |
| Hold, slide off; slide onto the strip and hold | nothing |
| Hold 5 s | Admin with no code (M1); code pad with one |
| Back arrow then a quick second press on the battery | nothing |
| Asleep: lift; tap within 450 ms; later tap | stays dark; stays dark; launcher, tile not opened |
| Poster: one-frame jolt, 180 mg | nothing |
| Poster: two-frame lift, 260 mg | launcher page 1 |
| Rally: Home from pause, Yes | demo launcher |
| Rally: tilt only 100 s / untouched 95 s | race kept / loop |
| Not replayed | card timeout, brand-card tap, a poster's QR key, Star Fighter's exit, the left page arrow, reboot, the real motion sensor and touch panel |

### Automated

`make -C apps/porthole playtest` (both sims built): 115 of 115 scenarios pass, UI 0 FAIL / 0 WARN; `c9_demo_mode` 54 checks, and it covers the demo launcher's sleep ring and waking. No new scenario was added in this pass.

### Verdict

The changed flow works as described: the battery strip, its ring, sleep and wake, the lift from two readings, opening Rally and getting home. Acceptable for a meetup table with an admin code set and someone nearby to tap a dark board awake; M1 still blocks a device without a code, and m8 is worth deciding before an unattended table.

### Resolutions to the replay

- Admin 3/3's "To leave: hold Sleep" now reads "To leave: hold the battery on the games 5 s."
- Holding the battery 1 s sleeps the board until it is tapped: the same as on the picker, kept.
- M1 and m7 stay open, as before. The off-centre QR key on pages 1 and 3 is kept: it sits between the page arrows' places.
