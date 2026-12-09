# Demo mode: independent playtest (2026-12-08)

Emulator roleplay only (headless `snap`), not a real stranger, real child or the physical board.

## Setup

- Build: branch `feat/porthole-demo-all-games`, commit `6a315c3`, `build/host/snap` sha256 prefix `1e01b8bce08b3d05` (built 16:44 PT, not rebuilt).
- Every script: `profile Zoe 7`, `wait 450`, `dbg demo`, `wait 600`, then the lines quoted below, run with `./build/host/snap --fresh --script`. Scripts and snaps: `build/host/dm2/` (gitignored; the script file is `build/host/dm2/<name>.txt`, snaps `build/host/dm2/<snap>.bmp`).
- `debug` was read after actions for timing and screen names (supplementary, not used to pick taps). `ui` dumps were used for geometry only after the first-play pass.
- Disclosure: no file under `shell/` or `tools/showcase_art.py` was read. The app brief `apps/porthole/AGENTS.md` (which describes demo mode, timings included) was loaded into my context automatically; findings m6 relies on it. `host/sim.cpp` was grepped for the `tilt` command and default gravity (upright, `0 1000 0`).

## Persona and brief

- Primary: a grown-up in their 30s at a tech meetup, never seen the device; sees it on a stand from two steps, picks it up for a few minutes, imprecise fingers, wants to know what it is and where to get one. The owner sometimes reaches over to tap the QR key.
- Secondary: an 8-year-old dragged along, taps the most attractive picture.
- Owner's ask (the acceptance yardstick): nothing to read on idle, the games sell it; each picture stays long enough; no fine print; a stranger can tell what to do; every game reachable, most popular first; a QR key from "anywhere"; a visible way back everywhere.

## What happened (first play)

1. Cold idle (`s1_idle`, `s2_timing`): launcher with a yellow "What is this?" button, six picture tiles, a yellow QR key and a page arrow. After about 39-40 s untouched the loop starts: "Porthole / Pick me up" brand card, then Rally, Star Fighter, Tilt FC, Pets Club, Invisible Life posters (name + "Turn to steer", "Tilt and fire", "Tilt to dribble", "Raise a pup", "Sort the trash" + QR key), about 7.5-8 s each, 7 pictures, a loop of about 54 s. Snaps `s1_t13`..`s1_t29`, `s1_t16.png` (Rally, native 480).
2. Text size at 480 px: poster names about 40 px caps, hand lines about 25 px; readable at arm's length. Baked game HUD in the posters is smaller (Rally "II Hold" about 16 px).
3. Tap a poster (`s3_poster_tap`: `wait 50000`, `tap 80 60`): Rally's track cards. A tap on the caption band (`s6_band`, `tap 80 108`) and a near miss right of the QR key (`s7_qr_near`, `tap 95 146`) also open the game. Tap the brand word (`s4_brand_tap`, `wait 43000`, `tap 80 48`): the launcher.
4. Poster QR key (`s5_poster_qr`, `tap 80 145`): "Make your own", the code, "porthole.games", orange back arrow. OpenCV decodes it as `https://porthole.games` at 480 px and downscaled to 160 px; about 25 modules, about 19 mm on the glass, quiet zone over 4 modules. Left alone: still there at 20 s, back in the attract loop by 60 s.
5. "What is this?" (`c1`): three cards, "A game console / for kids / 13 games. No ads.", "It gets harder / as they get better / Math, reading, spelling.", then the QR card; a tap anywhere advances; QR key on the first two; orange back arrow on each. Left alone (`c2`): launcher at 30 s, attract at about 70 s. Orange back on card 2 (`c3`): launcher. QR key on card 1 (`c4`), and its low-left edge `tap 69 150` (`c5`): the code.
6. Pages (`l3`): `tap 108 135`, `wait 120`, `tap 108 135` turns one page (good). Page 2 six games, page 3 one (Times Cards). Gap between QR key and arrow `tap 94 135`, `tap 93 146` (`l2`, `l2b`): nothing (good).
7. Page 2 game and home (`g1`, `g2`): Pumpkin opens (caption while pressed: "Spooky"), its top exit returns to the launcher, page 2. Left alone in the game (`g3`): the attract loop by 91 s.
8. Lift (`t1`..`t6`): the sim's `tilt X Y Z` fakes the motion sensor. `tilt 0 -700 700` or `tilt 260 966 0` during a poster opens the launcher; `tilt 100 995 0` and `tilt 180 984 0` (a bump) do not. On the launcher a lift resets the 40 s idle timer. On the QR page a lift leaves it alone.
9. Reboot (`r1`, `reboot`): demo stays on, launcher page 1, attract again after 40 s.
10. Kid pass (`k1`): Pets Club poster, tap, "Knock knock!", the parcel, the puppy, the name keyboard; an 8-year-old manages it. Star Fighter and Rally exits work (`e1`, `e2`).

## Qualitative assessment

- Can the stranger tell what it is and what to do? Mostly yes. The posters say what the hands do in three words, "What is this?" is the only text on the launcher and answers the meetup question in two cards, and the QR card answers "where do I get one". Friction: launcher tiles have no names until pressed, and lifting the device off a Rally poster lands on the grid, not in Rally.
- Do pictures carry it? Rally and Star Fighter posters sell their games. Pets Club ("Raise a pup") shows an empty room: the pup sits under the caption band (`k1_a_poster.png`). Invisible Life hides its bins and Tilt FC shows a near-empty pitch.
- Pacing: 8 s a picture is enough to take a poster in; 54 s for the whole loop is fine for a table. 40 s idle before the loop and 90 s in a game feel right for a stand.
- Where the adult stops: after the two cards and the code (about 30 s), or after one Rally race (2-3 min). The kid would stay in Pets Club or Star Fighter until called away; no frustration seen.
- Recovery: every screen seen has a way back (orange arrow, game exits, timeouts). Wrong taps are safe except the hidden admin hold (M1) and taps on the QR code (m2).

## Findings

### Major

- M1. Hidden 5 s hold at the top of the glass opens Admin with no code on a fresh device. Screen: launcher. Repro `h3`/`h4`: `down 80 12`, `wait 6000`, `up` gives Admin 3/3 with no feedback during the hold; `tap 80 70` turns demo off; two back arrows show Info (home wifi name) and the kids' real picker. A thumb on the top rim of a round puck is a natural grip. Snaps `h3_a_2500`, `h3_c_admin`, `h4_a_off`, `h4_b_back`, `h4_c_back2`. With an admin code set this becomes a code pad (not tested). Fix ideas: require the admin code before demo mode can be turned on, or refuse the hold in demo mode without one; show a hold progress so the owner knows it is working.

### Minor

- m1. After the loop, the launcher shows the last visitor's page, not page 1. Repro `g4`: `tap 108 135`, `tap 80 72`, `wait 93000`, `tap 30 80`: launcher on page 2 (`g4_after_attract_tap`). The next stranger should start at the most popular games.
- m2. Any tap on the QR page closes it, the code and the URL included. Repro `s8_qr_exits`: `tap 80 145`, `tap 80 78` gives the launcher; `s10_qr_url`: `tap 80 138` too. A stranger steadying the device or touching the code while aiming a phone loses it. Only the back arrow and the timeout should close it.
- m3. A swipe on a poster does nothing. Repro `p2`: `down 40 70`, `move` to 120, `up`: still the same poster (`p2_drag`). The most phone-like gesture gets no response.
- m4. Posters hide their subject under the caption band: Pets Club's pup, Invisible Life's bins (`k1_a_poster.png`, `s1_t29`, `s1_t19`).
- m5. No QR key inside a game; the owner needs home, then the key (two taps). The design says "anywhere but a game"; the owner asked for "anywhere".
- m6. Card 1's "13 games" is baked into the art (per `AGENTS.md`); it goes stale when a game is hidden in Admin > Games or added. Not verified by play.

### Nit

- n1. Admin 3/3 still says "A guest, six games" now that every game is reachable (`h3_c_admin`).
- n2. Pumpkin's tile caption reads "Spooky"; the game's title is "Pumpkin Hide & Seek" (`g1_a_finger`).
- n3. Posters keep game HUD bits that look like buttons or fine print (Pets Club's home button, Tilt FC's back arrow, Rally's "II Hold", Star Fighter's "HOLD"/"WAVE"). Tapping them opens the game, which is fine (`p3`, `p4`).
- n4. "Make your own" on the QR card may read as DIY-only to someone asking where to buy one. A copy question for the owner.

## Gesture and interruption matrix

| Case | Result |
| --- | --- |
| Tap poster / band / baked button | opens that game |
| Tap brand card | launcher |
| Hold on poster 1 s | opens the game |
| Drag on poster | nothing (m3) |
| Lift / bump (sim tilt) | lift: launcher; bump under about 200 mg: nothing |
| QR key: poster, brand, card 1, launcher, near misses | the code; gap taps do nothing |
| Tap on QR code / URL | closes to the launcher (m2) |
| Double tap page arrow | one page |
| Drag off a tile | cancels |
| Hold "What is this?" 6 s | card 1 (no admin) |
| Hold top rim 6 s | Admin, no code (M1) |
| Leave card / QR / launcher / game | launcher 30 s / loop by 60 s / loop 40 s / loop 90 s |
| Reboot | demo kept, launcher page 1 |
| Not tested | an admin code set; Admin > Games hiding a game; real motion sensor, real phone scan, real glare and viewing angle on the board |

## Automated

`python3 tools/playtest.py c9` (no rebuild): PASS, 38 checks, UI 0 FAIL / 0 WARN. The full `make playtest` was not run (it rebuilds; the coordinator said not to). The `ui` dumps: QR key 24x22 (the floor), back arrow 32x32, every poster/card a whole-screen tap outside the audit.

## Verdict

Not yet acceptable: M1 lets a stranger reach Admin and the kids' profiles on a fresh device. With M1 fixed, the rest is acceptable for a meetup table; m1 and m2 are worth fixing in the same pass. Resolutions pending.
