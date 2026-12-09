# Rally "race together", four kids: black-box playtest (2026-12-09)

Emulator roleplay only (four `snap --serve` sims on one host over `SimLan`). This is not a study with real children and not a physical-device test.

## Build and setup

- Revision: `02d0b7e642f8c2ef267a235850c915ffac9abd22` (working tree dirty only by this folder). `build/host/snap` sha256 `8448aa523853b352be1eaf489930a20d558978a260c6b4f84a93b98c5acfeb59`.
- Driver: `herd/testing/rally4-polish-playtest/drive.py` in the project files (not in the repo; its serve loop is over the complexity gate) (four sims: Sam alone on his board, Zoe/Kai/Mia each as the last of 2-4 profiles, so every kid has a different face). Rooms: clean air (`/tmp/pt4`), `--chaos laggy:3` (`/tmp/pt5`), `--chaos venue:5` (`/tmp/pt6`). Fresh state dirs each time.
- Steering used the driver's `steer` helper (reads where the road is in the rendered frame, adds noise; reaction 200-400 ms per kid), standing in for a kid's eyes and hands. Every other action was a tap, hold or tilt chosen from the frames.
- No game source under `games/` or `os/` was read. I did read `host/sim.cpp`'s serve loop for one thing: to find out why holds through the driver never landed (see "Driver limitation"). That is harness code, not game logic. One supplementary solo raw script (`app racing`, a hold on the lap chip) confirmed that the solo pause works.

## Persona and brief

The brief as given: four 7-year-old friends (Sam, Zoe, Kai, Mia) in one room, each with their own Porthole. They read short words slowly and tap 5-8 px off centre. They sometimes double-tap or hold too long, they get distracted, and one of them is often slow to get ready. They want to race each other and know who won. Scenarios: (1) four race on clean air, (2) two kids with one slow, (3) the host's board off mid-race, a kid leaves, and a kid is left alone, (4) the four-kid race in laggy/venue chaos, (5) pausing together under chaos and a board turned off in the lobby. Also judge boredom, comprehension and fairness.

## Paths played (inputs)

1. **Clean, four kids.** Launcher: page arrow, then the red car tile. Sam taps the "Race!" chip at (84,17) and Zoe 0.4 s later. "In! Go in 5" (`j0_sam`). Kai and Mia tap and the lobby locks at once on Desert Canyon (`j1_kai`). Sam, Zoe and Kai tap Go, offset by 4-8 px. Mia waits 8 s, then double-taps Go. They race 3 laps and tap Rocket/Boost now and then. Results on all four (`m5_*`). Then Again: Sam taps it, Zoe holds it 1.5 s, Kai taps, Mia never does. After 30 s the three race without her (`a6_sam`). Mia taps Again late (`a8_mia`). The three finish (`b1_sam`).
2. **Two kids, one slow** (Sam and Zoe). Zoe is in but never taps Go for 35 s (`v1_sam`, `v1_zoe`), then taps Go.
3. **Host off and kids leaving.** Four race, and Sam's sim is killed in lap 2 (`h3_zoe`). The other three finish (`h4_zoe`). Sam's board starts again, he walks back into Rally, and the others tap Again (`s3_sam`, `s3_kai`). Next race: Sam pauses and taps Home, then Yes (`r1_sam`), Kai's board goes off, Zoe pauses and leaves, and Mia finishes alone (`r5_mia`).
4. **Chaos.** laggy:3: lobby faces sampled 8 times at 700 ms, then a four-kid race sampled every 132 ms (`laggy_strip_*`), finished to Results (`y3_*`). venue:5: lobby with Zoe's board off during "In! Go in 4" (`w2_kai`, `w3_kai`), a race with three, Mia pausing, then Kai pausing with Sam's board off during the pause (`z4_mia`). In a later lobby, Sam's board and then Zoe's and Kai's go off during Hold like a wheel, leaving Mia (`n5_mia`).
5. **Pause.** Holding the "1/3 II Hold" chip (42,40) 1.2 s pauses all boards. They see "Zoe paused, Go again in 10" (`q2_kai`) and Zoe sees the Paused menu (`q0_zoe` at 400 ms, then `q5_zoe`).

Mistake probes: taps 4-8 px off centre on every button, double-taps on Go and Race! (`d5_mia`: second tap harmless), a 1.5 s hold on Again (works like a tap), a tap carried onto a new screen (Mia's Go tap landed on the track cards and silently switched Rivals Auto to Easy), a tap on a solo track while friends wait (`t2_zoe`, Back returns), and Back out of the together calibrate (friends see "Zoe left").

## Qualitative assessment

- **Goal and actions.** Clear enough at the start. The green "Race!" chip with friends' faces is the obvious thing to tap, "In! Go in 5" counts down, and "Waiting for Mia 29" / "Friends are ready! 29" (`c1_kai`, `c1_mia`) tell both sides what is happening. Less clear: the together flow skips "How to race" (`t2_zoe`), so a first-timer never learns about boosts, rockets or "Hold 1/3 to pause". The track is never chosen (Desert Canyon all four times), and friends on the calibrate screen are grey dithered faces with "..." (`j1_kai`) that a 7-year-old cannot match to a friend.
- **Decisions and feedback.** Steering, boost and rocket give real skill and racing play. The friend faces over cars and the place badge make a race feel shared on clean air. Results are excellent: all four boards gave the same order every time (clean and laggy). "You" is in yellow, places have ordinals, and a kid who left shows greyed as "Sam left". The rival that beat them is listed, but every rival is just "Rival" (`b1_sam`: "1st Rival", "2nd Rival"), told apart only by a tiny car colour.
- **Where it drags or confuses.** (a) The slow kid on Results after Again gets only "Kai wants again!" with no countdown. Then the line disappears and her friends are gone (`a3_mia` to `a7_mia`). She learns why only after tapping Again (`a8_mia`). (b) A kid whose board restarted sees no chip while his friends get ready again (`s3_sam`). (c) In laggy air, friends' cars blink in and out next to you and your place flicks between 2nd and 5th several times a second (`laggy_strip_zoe.png`). (d) Four races on the same track. The voluntary stopping point is after about 2-3 races. A 1:35-1:40 race is a good length, but with the same desert every time a kid would ask for snow or night and get no answer.
- **Recovery.** Good for boards going off: "Lost Sam, keep racing!" (`h3_zoe`), a fair result with "Sam left" (`h4_zoe`), and a lone finisher still gets her real place (`r5_mia`: "2nd You", friends listed as left, not "no winner"). "Race is off" is readable and inside the glass (`n5_mia`) but gives no reason. A kid who pauses is left behind when the others' 10 s runs out, and nothing on her Paused menu warns her (`q5_zoe`).

## Findings (ranked)

### Major

1. **Screen**: race_play (laggy:3). **Issue**: when the pack is close, friends' cars pop in and out every 132 ms and the place badge jumps 3rd, 5th, 3rd, 4th, 5th, 2nd within about 1.5 s on Zoe's board. In the same instants Sam, Kai and Mia all read "2nd". **Concern**: comprehension / fairness ("who is winning?"). **Repro**: serve `--chaos laggy:3`, four kids join and Go, `steer`, then snap every 132 ms about 8 s into lap 1. **Screenshot**: `shots/laggy_strip_zoe.png`, `shots/laggy_strip_4boards.png` (rows: Sam, Zoe, Kai, Mia). Results still agreed afterwards (`y3_sam`, `y3_zoe`).
2. **Screen**: race Results after Again. **Issue**: the kid who hasn't tapped Again sees only "Kai wants again!" (just the last name, no countdown, no "friends are waiting for you"). After 30 s friends start without her and her line disappears silently (`a7_mia`). Contrast this with the calibrate screen, which says "Friends are ready! 29". **Concern**: comprehension / feedback / fairness. **Repro**: clean, finish a race, Sam/Zoe/Kai tap Again and Go, Mia does nothing for 35 s, then taps Again. **Screenshot**: `shots/a3_mia.png`, `shots/a6_sam.png` ("Mia is not ready"), `shots/a7_mia.png`, `shots/a8_mia.png`.
3. **Screen**: race_tracks after a board restart. **Issue**: Sam's board comes back and he re-enters Rally while the others are on Results. When they tap Again, his track cards show no Race! chip or invite, and their calibrate shows only three faces. He is shut out until every friend taps Back. **Concern**: recovery / dead screen for the rejoining kid. **Repro**: clean, `kill sam` mid-race, finish, `start sam`, Sam taps Sam, page arrow, car tile, Kai/Zoe/Mia tap Again. **Screenshot**: `shots/s3_sam.png`, `shots/s3_kai.png`.

### Minor

4. **Screen**: race_pause (together). **Issue**: the kid who paused gets the plain Paused menu with no "friends go again in N". When the others' 10 s ends they race on and she stays paused, falling behind. **Concern**: feedback / fairness. **Repro**: Zoe holds the lap chip 1.2 s and waits 12 s. **Screenshot**: `shots/q5_zoe.png`.
5. **Screen**: race_play. **Issue**: holding the lap chip shows no progress (no ring or fill) at 400 ms, so a kid can't tell the hold is working. **Concern**: feedback. **Repro**: `zoe down 42 40`, `zoe wait 400`, snap. **Screenshot**: `shots/q0_zoe.png`.
6. **Screen**: race_play overlays. **Issue**: "Zoe paused" covers the place-faces row, and the "Lap 2" / "Ready" banner shows through behind it ("Kai paused" over "Ready" reads "Kaipaused"). **Concern**: overlap. **Screenshot**: `shots/q2_kai.png`, `shots/z4_mia.png`.
7. **Screen**: Results, last kid in. **Issue**: Mia raced 2 laps with three friends, but because they left before the end she gets no "+2 stars" and "Races together" doesn't count it. To a 7-year-old that feels unfair. **Concern**: fairness. **Screenshot**: `shots/r5_mia.png`.
8. **Screen**: race_calibrate (together). **Issue**: the together flow never shows "How to race" (steer, boosts and rockets, "Hold 1/3 to pause"), which solo players get. **Concern**: comprehension. **Screenshot**: `shots/t2_zoe.png` (solo), compare with `shots/j1_kai.png`.
9. **Screen**: lobby lock. **Issue**: together races are always Desert Canyon. No one picks a track and nothing says who picked it. Four races in a row on one track. **Concern**: meaningful choice / boredom. **Screenshot**: `shots/j1_kai.png`.
10. **Screen**: Results. **Issue**: rivals are all named "Rival"; two rows read "1st Rival", "2nd Rival". **Concern**: comprehension. **Screenshot**: `shots/b1_sam.png`.

### Nit

11. Calibrate: friends not yet ready are grey dithered faces with "...", hard to recognise (`shots/j1_kai.png`).
12. "Race is off" gives no reason ("Friends left") (`shots/n5_mia.png`).
13. "Go home? This race ends." can read as ending everyone's race (`shots/r1_sam.png`).
14. The "Race!" word sits under the faces' chins in the lobby chip (`shots/j0_sam.png`).
15. A tap carried from the calibrate screen onto the track cards changed Rivals Auto to Easy with no confirmation (Mia, after `a8_mia`; no screenshot kept).

### Works well (evidence)

- All four boards agreed on Results order in clean air (`m5_sam`, `m5_mia`) and in laggy (`y3_*`).
- Slow kid on calibrate: "Waiting for Mia 29" and "Friends are ready! 29" (`c1_*`). With two kids it waits without a timer: "Waiting for Zoe..." and "Sam is ready!" (`v1_*`).
- Host off mid-race: "Lost Sam, keep racing!" and a fair result with "Sam left" (`h3_zoe`, `h4_zoe`). Alone at the end: the real place (`r5_mia`).
- Board off in the lobby: the face clears in about 3 s and the countdown carries on (`w2_kai`, `w3_kai`). Lobby faces in laggy and venue never vanished across 8-12 samples.
- A double tap on Race! or Go is harmless (`d5_mia`).

## Gesture / interruption matrix

| Probe | Result |
| --- | --- |
| Taps 4-8 px off centre | tested, all landed |
| Double tap (Go, Race!) | tested, harmless |
| Over-long press (Again 1.5 s) | tested, acts as a tap |
| Hold on lap chip (pause) | tested (via `<kid> wait`), works, no progress feedback |
| Tap carried across a screen change | tested, changed Rivals silently (nit 15) |
| Drag off a button | **gap** |
| Board off: lobby / calibrate / mid-race / during a pause | tested |
| Board restarted and rejoining | tested (Major 3) |
| Leaving via pause > Home / Back from calibrate | tested |
| `outages` chaos room, `hostile` | **gap** |
| Physical device, real radio | **gap** (emulator only) |

## Driver limitation (brief improvement)

`<kid> hold X Y MS` and `<kid> down` + `all tick` do not hold: the serve `tick` steps with its own finger state, so the script finger from `do down` is released. Holds landed only through `<kid> down`, `<kid> wait MS`, `<kid> up`, which freezes the other sims for that time. Fix the driver (send raw `down`/`up` serve commands), or tell the next playtester. Also: on page 1 of the launcher the lone next arrow sits right of centre (about x=96), which the brief could mention as a coordinate tip. Neither is a game finding.

## Automated suite

`make -C apps/porthole playtest` at this revision: 115 of 115 scenarios pass, 0 UI FAIL, 0 UI WARN (`build/playtest/report.md` read in full). No single-sim scenario covers race together. Multi-board play is covered by `make chaos` (`test_chaos_rally`), which I did not run. I added no scenario, because `tools/playtest.py` drives one sim.

## Verdict

**Needs another pass.** Three Majors remain: places and friends' cars flicker in laggy air, the slow kid on Results is left behind with no warning, and a kid whose board restarted can't get into the friends' Again. Results agreement, leaver handling and the lobby are in good shape. No fixes were made by me. After fixes, replay scenarios 1 (Again with a slow kid), 3 (restart and rejoin) and 4 (laggy places) on the new build.

## Resolutions (implementer, after this pass)

- Major 1, flicker in laggy air: fixed. Late frames heard after a newer one were taken as news, so a friend's
  car dropped back to the grip page's state for a frame (gone from the road) and its place stepped back. Every
  frame now carries a sequence number (`Wire::seq`) and a stale one is skipped; the live place is taken from where
  the friend's car is drawn (`liveDist`). The chaos test now counts a friend's car vanishing mid-race like a jump
  (a hard failure in every room but hostile): 54 vanishes in 40 laggy seeds before, 0 after, and 0 in 20,000 seeds.
- Minor 6, pause banner over the place row and the lap banner: fixed. "<Name> paused" and "Go again in N" now sit
  alone over the road, under the place and its faces (`docs/racing/rally4-polish/pr.png`).
- Major 2 (Again with a slow kid), Major 3 (a restarted board rejoining), Minors 4, 5, 7-10 and the nits: these
  change the approved design ("Not built: rejoining a race", the Again flow, pause and results copy). Handed to
  Lead · Rally, not changed here.

## Retest (2026-12-09, same persona, black-box)

Build: `build/host/snap` sha256 `292b18cc0f3f0503bb8164180f911ff4f1c4edeafd20467383365e224c1dfdca`. It was built from `0ccf3ce` plus the working-tree fix, which is now committed as `7e963ca` ("friends' cars never blink out in laggy air"). Driver: `/tmp/claude-0/drive4.py`, fresh state dirs `/tmp/rt1` (`--chaos laggy:3`) and `/tmp/rt2` (`--chaos laggy:11`). The joining path is the same as before: launcher, page arrow, car tile, Race! chip (taps 4-8 px off), Go, then the `steer` helper. I read no source. Holds again used `<kid> down`, `<kid> wait 1200`, `<kid> up`. One more harness note: a lone client invocation once deadlocked on the FIFO (the server missed a write), so I sent each burst in one client call.

**Major 1 (laggy flicker): fixed for what a kid sees on their own board.**

- Inputs: laggy:3 for 21 frames 132 ms apart, starting about 3 s into lap 1, then 12 more frames 20 s later. laggy:11 for 16 frames from the start line. Each run was raced to Results.
- Friends' cars no longer blink out. On Zoe's board, Mia's fox car and Kai's bunny car stay drawn in every frame while the pack is together (`shots/RL3a_strip.png` row 2, `shots/RL11a_strip.png` row 2). Kai sees Sam's dog car steadily beside him (`RL11a_strip` row 3). Cars appear and leave only at the edges of the view as they pass.
- Places no longer swing 2nd to 5th. Zoe's place moves 5, 4, 3 in steps, matching cars passing on screen.
- Two small residues remain:
  - Once, Zoe read 3, 4, 4, 3 over about 1 s while Kai's car went behind her and back ahead. Kai's own board read 2nd through most of that.
  - While the pack is bunched, boards still disagree with each other. In the first seconds of both seeds, Sam, Kai and Mia all read "2nd" at once (`RL3a_strip`, `RL11a_strip`, rows 1, 3 and 4). Twenty seconds later in laggy:3, Zoe and Mia both read "4th" (`RL3b_strip`). Each board seems to put the laggy friends slightly behind itself.
  - Once the pack spreads out, places are distinct (3/5/2/4). Results agreed on all four boards in all three races (`RL3end_mia`, `RL11end_sam`).
- New rating: **Minor**. No kid sees cars vanish or their own place jump. Two friends comparing screens while neck and neck could both say "I'm 2nd!", and Results sort it out.

**Minor 6 (pause banner overlap): fixed.**

- Inputs: laggy:11, Zoe holds the lap chip mid-lap (`RP1_mia`). In the next race, Zoe holds just after Sam's and Kai's boards show "Lap 2" (`RV0_sam`), then a snap 132 ms after the pause (`RV1_sam`, `RV1_kai`).
- "Zoe paused" and "Go again in 10" now sit alone over the road, under the place and its faces. The "Lap 2" banner is gone, with nothing behind the text. Both lines are inside the glass, between the Rocket and Boost circles.
- A separate nit remains: the lap banners themselves ("Lap 2", "Final lap") still sit on the place-faces row and cover a friend's face for about 2 s (`RV0_sam`, `RT6_kai`). This was seen before too and is not part of the fix.

**Status after retest.**

- Major 1 is now Minor (fixed as reported, residue above). Minor 6 is fixed.
- Major 2 (Again with a slow kid) and Major 3 (a restarted board rejoining) are unchanged and handed to Lead · Rally. They still keep the overall verdict at **needs another pass** for this flow's acceptance, unless the coordinator and reviewer accept them as design deferrals.
