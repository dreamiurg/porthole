# Rally race together: black-box chaos playtest (2026-12-09)

Independent emulator roleplay by a `playtester` agent. This is not a study with real children and not a test on physical boards: four `snap --serve` sims on one computer over SimLan UDP, some runs with `--chaos`.

## Build
- Played on git `0663f3b9` (branch `claude/project-thread-vw8lzd`), `build/host/snap` sha256 `8797a76b622d830ff0cef6db2d6368eaa9511c658e7c078d9111a174f30fbe3c`.
- During the session HEAD moved to `91e6831` ("docs(porthole): session id shortcut note", a one-line comment in `os/party.cpp`). `make playtest` rebuilt snap as sha256 `fccb9a160c995100a6c6406e59dca53daf52b823592e6730fc75f1da831220f4`. On that final binary I replayed F1 and F2 (`final-*` folders): both still reproduce.

## Persona and brief
Four friends aged 7-10, one Porthole each, in one room. I played each kid in turn: curious, sometimes slow, imprecise taps (2-6 px off centre), sometimes slow to set the grip, sometimes walking away from a board. Brief from the coordinator, verbatim in substance:
> Independent black-box playtest of Rally's "race together" after networking fixes. Persona: four friends aged 7-10 ... Judge only what the screens show. What changed: (1) the grip page gives up with "Race is off" if a due race has not started 35 s after the first grip; two kids still wait for each other as long as it takes; (2) rival cars on a guest's screen never jump, also when the host is killed mid-race; (3) every board agrees on places; a kid who finished before the others dropped sees a real result; (4) a board restarted mid-party lands on the cards and can start a new race. Also exercise ordinary play: Race!, grip, full race, Again, Tracks/back paths, backing out on the grip page.

## Evidence
Raw per-frame snapshots were trimmed on 2026-12-09 to keep the folder small (about 3 MB). The labelled contact sheets in this folder are the evidence: `F*` for findings, `M_`/`N_` for minor findings and nits, `ok_*` for flows that worked on the first build, `R*` for the retest. The run names in the tables below are the daemon runs those sheets came from.

## Setup and method
- `drive.py` (kept outside the repo, in the project files under `herd/testing/rally-chaos-playtest/`, since its one long dispatch function is over the complexity gate) is a daemon in the style of `tools/together.py`. It runs four sims (Sam, Zoe, Kai, Mia; Sam has the lowest port, so he is the host), each with `--fresh` and a fixture `profile NAME 8`. It sends only taps, down/up, tilt, `tick`, kill/restart and `snap`. No `dbg`, no `app` shortcut and no screen-state queries were used to choose actions. Each kid entered from the launcher: the page arrow, then the red car tile.
- Steering helper (disclosed): the `steer` command reads each kid's rendered frame. It finds the middle of the grey road on one row and tilts toward it, with a per-kid reaction time (200-900 ms), its own gain and random noise. It stands in for continuous hands on a wheel. It reads pixels only, no hidden state, and I reviewed frames throughout.
- Chaos rooms used: `lossy:1` (run6), `laggy:5` (run7), `outages:3` (run8). Every other run was clean air.
- The fixture gives every profile the same dog avatar, so I could not judge whether kids can tell the faces apart. That is a gap.

## Paths played and outcomes
| Run | What | Outcome |
| --- | --- | --- |
| run1-clean | 4 on the cards; Race! one by one; 3 set the grip, Mia idles | "Friends are ready! 23..3" on Mia's board. The race left without her; she sees "They started. Join the next race!" OK |
| run2-clean-race | full 3-lap race, 4 kids | Lasts 1:36-1:39. Every board shows the same places. Again ("Sam wants again!") and Tracks work. Sam presses Back on the grip page: OK. Zoe set + Mia unset waited 95 s: OK. Then Mia sets her grip: **"Race is off" / "Mia left"** (F1) |
| run3-slow-grip | 2 kids, 2nd grip 60 s after the 1st | **F1** repro. At 30 s the race starts normally. Host Sam killed mid-race: the green rival glided, "Lost Sam, keep racing!" appeared after ~3 s, and Zoe finished alone: **"Connection lost: no winner"** (F4) |
| run4-drop-restart | 3 race; Kai killed and restarted; Zoe finishes; host Sam killed | Zoe sees "3rd You, Sam left, Kai left, +2 stars" (item 3 OK). Restarted Kai lands on the picker, then the cards (OK), taps Race! with Mia, and is **pulled into the old race** (F2). Mia is left with "Kai left" |
| run5-restart-repro | dense repro of F2 | Kai+Mia "In! Go in 5..1", then Kai jumps straight to the countdown with no grip page. Mia: "Kai left" |
| final-restart-rejoin(2) | F2 on the final binary | Kai+Mia: "In! Go in 2", then **"Race is off" / "Kai left"**. A second try also gets nowhere. Sam/Zoe's results list "Kai left" |
| control-two-parties | 2nd party (Kai+Mia, not restarted) while Sam+Zoe race | Works: grip, countdown, GO! So F2 is specific to a restarted board |
| run6-chaos-lossy | full 4-kid race | Results agree on all 4 boards. Friend cars glide. Sam's first Go tap did not register (Nit N3) |
| run7-chaos-laggy | 4 kids, host killed 22 s in, sampled every 132 ms | Others keep racing and results agree on 3 boards. **A friend car on Mia's screen jumps forward and back** in single frames, before and after the kill (F3) |
| run8-chaos-outages | lobby | Race! / "In! Go in N" flaps back to Race! with no message. Zoe is left "In!" alone. No party formed in ~30 s (M3) |

## Findings (prioritized)
**F1 Major: the patient kid is kicked out when the slow friend finally sets the grip** (Grip page together; fairness/recovery)
- What happens: one kid sets the grip and the friend sets theirs more than ~35 s later. Both boards drop back to the cards within 300 ms. The slow kid sees "Race is off" and the waiting kid sees "<friend> left", though nobody left. It happened in all 3 tries (60 s, 95 s, 40 s); at 30 s the race starts normally.
- Why it matters: the "wait as long as it takes" promise ends in failure exactly when the friend arrives. A 7-year-old who waited a minute will read this as the game being broken.
- Repro: 2 kids tap Race!, Sam taps Go, tick 40 s, Zoe taps Go.
- Evidence: `F1_slow_grip_race_is_off.png`.

**F2 Major: a restarted board cannot start a new race while its old party still races** (Cards / new lobby; item 4)
- What happens: Kai's board restarts mid-race. He goes through the picker, the launcher and Rally, and lands on the cards (good). He taps Race! with Mia. On build 0663f3b he was pulled into the old party's race: straight to a countdown with no grip page, raced alone, and was listed "4th You" in Sam/Zoe's results. On build 91e6831 the new party fails ("Race is off" on Kai, "Kai left" on Mia), and it fails again on a retry. A fresh pair races fine in parallel (control run).
- Repro: run5 or final-restart-rejoin command lists in the input trace below.
- Evidence: `F2_restart_slips_into_old_race.png`, `F2b_restart_new_party_fails.png`.

**F3 Major (acceptance item 2) or Minor (by user impact): friend cars jump in laggy air** (Race, guest screen)
- What happens: on Mia's screen a friend car moves about a car length toward her and back within single 132 ms frames (k26→k27→k28, k20→k21→k22). It is seen before and after the host kill and the place readout stays put. No jumps were seen in clean or lossy air, or for AI rivals after a host kill in clean air (run3 hk*). The owner should decide whether `laggy` is excusable.
- Evidence: `F3_laggy_friend_car_jump.png` (Mia's frames k20-k23 and k25-k28).

**M1 Minor: finishing alone after the host left says "Connection lost: no winner"** (Results)
- What happens: Zoe raced on after "Lost Sam, keep racing!" and finished, but gets no place and "no winner". The button changes to "Replay". The message is told to her as a failure after she was told to keep racing.
- Evidence: `F4_alone_after_host_no_winner.png`.

**M2 Minor: the results list starts at "2nd"** (Results)
- What happens: when an AI rival wins, the top line is "2nd You". The kid never sees who was 1st.
- Evidence: `M_minor_findings.png` (1st tile).

**M3 Minor: in the outages room the lobby falls apart silently** (Cards)
- What happens: "In! Go in 4" goes back to Race! with no message, or one board stays "In!" alone. The kids just keep tapping.
- Evidence: `M_minor_findings.png` (bottom row).

**M4 Minor: the unready kid with one friend waiting gets no prompt** (Grip page)
- What happens: with 3+ boards, the unready kid sees "Friends are ready! N". With 2 boards they see only "Ready! Turn to test" and a small green "ok" under a face.
- Evidence: `M_minor_findings.png` (2nd tile).

**M5 Minor: "Race is off" / "X left" is small yellow text under the buttons and fades** (Cards)
- What happens: the message is easy to miss, and it does not say why. Tapping Race! again right away works (run3 b*).
- Evidence: `M_minor_findings.png` (3rd tile).

**N1 Nit: the lobby countdown briefly differs between boards** (Cards)
- What happens: at the same moment some boards show "Go in 2" and another shows "Go in 3".
- Evidence: `N_nits.png` (top row).

**N2 Nit: two boards show the same place during the laggy countdown** (Countdown)
- What happens: Zoe and Kai both show "3rd" at the same time.
- Evidence: `N_nits.png` (row 2, first two tiles).

**N3 Nit: Sam's first Go tap did not register in lossy air** (Grip page)
- What happens: probably the grip page had only just opened. It is not reproduced, and a retap worked.
- Evidence: `N_nits.png` (last tile).

**N4 Nit: faces overlap when friend cars bunch up** (Race)
- What happens: the face markers over close friend cars sit on top of each other, so it is hard to tell who is who.
- Evidence: not kept (raw frames trimmed).

## Qualitative assessment
- **Comprehension.** The cards make "Race!" with friends' faces obvious, and "In! Go in N" counts down clearly. The grip page reads simply: "Hold like a wheel", "Waiting for Zoe...", ok marks. It does not show names next to faces, and with identical avatars nobody can tell who is who (fixture gap). The race HUD is clear (lap, place, Finish!). Results are clear apart from the missing 1st place (M2).
- **Fairness.** For 3+ kids, the 30 s "Friends are ready!" countdown feels fair, and the kid left behind gets a kind "Join the next race!". F1 is the opposite of fair: the kids who did everything right are punished at the moment of success.
- **Boredom and pacing.** A race takes about 1:36-1:40 for 3 laps, a good length for 7-10. The grip wait of up to 30 s with a visible count is fine. The open-ended "Waiting for Mia..." with no count would make a 7-year-old wander off after about 30-60 s; that is the natural place to stop or press Back. After a finish, Again is the natural stopping or continue point. The steering is simple, so 3 laps with little else to do might bore a 10-year-old. Boost/Rocket pickups help.
- **Recovery.** Back on the grip page, Tracks, Again and Race! after "Race is off" all recover immediately. A host loss mid-race keeps everyone racing with "Lost X, keep racing!", and results agree (clean, lossy, laggy). Weak spots: F2 (a restarted kid cannot get back in with a friend until the old party ends) and M1.
- **Where the persona would stop.** I would stop voluntarily after the first or second Again. I would stop with frustration at F1 (after waiting a minute) and at F2 (Mia and Kai stuck tapping Race!).

## Gesture / interruption matrix
| Case | Result |
| --- | --- |
| off-centre taps (2-6 px) on Race!, Go, tile, Again | OK |
| Back on the grip page | OK |
| Tracks from results | OK |
| board idle on the grip page (3+ kids) | OK |
| board idle on the grip page (2 kids) | waits, then F1 |
| host process killed mid-race | others race on; F4 if alone |
| guest killed mid-race | "Lost Kai, keep racing!", "Kai left" in results |
| process restart then new party | F2 |
| finish before the host dropped | real result OK |

Not tested (gaps): double-tap on Race! toggling, long-press on Race!/Go, drag off a button, pause ("Hold") during a race together, Home from results, a restart while on the grip page, screen dark/sleep, the bursty/hostile/home rooms, other tracks, faces that differ.

## Automated suite
`make -C apps/porthole playtest` at 91e6831: 115 of 115 scenarios pass, UI 0 FAIL / 0 WARN, report read in full (`build/playtest/report.md`). No automated scenario covers race together; the multi-sim flow is outside the playtest runner, so no fixture was added.

## Input trace
All commands for every run are in the daemon logs, reproduced by the shell lines in this session. In short:
- F1: `start`; launcher taps `96 131` then `36 103` on Sam and Zoe; `sam tap 80 20`; `zoe tap 80 20`; tick 7 s; `sam tap 106 124`; tick 40 s; `zoe tap 106 124`; tick 300 ms.
- F2: three kids race; at 15 s `kill kai`; `start kai`; `kai tap 78 68` (picker); `96 131`; `36 103`; `kai tap 80 20`; `mia tap 80 21`; tick 5-9 s.

## Retest on 03a9623 (snap sha256 dc5602f6debb55856c3b3ef0361587c1095b60db5766198e50595ab1535e1f1e)
I used the same persona and the same `drive.py`, source-free, in clean air, rebuilt with `make -C apps/porthole snap`. The coordinator said F1 and F2 were fixed. It excused F3 because of the laggy air, and said M1-M5 are design questions or leftovers that need no retest, so I did not retest them.

| Check | Steps | Result | Evidence |
| --- | --- | --- | --- |
| F1, 40 s | Sam and Zoe tap Race!; Sam taps Go; 40 s on "Waiting for Zoe..."; Zoe taps Go | Countdown starts at once (3, GO!) and both race. **Fixed** | `R1_f1_fixed_40s_95s.png` (left half) |
| F1, 95 s | Same, with a 95 s wait | The same: the race starts. **Fixed** | `R1_f1_fixed_40s_95s.png` (right half) |
| 30 s leave-out | Sam, Zoe and Kai in; Sam and Zoe set the grip; Kai never does | Sam and Zoe see "Waiting for Kai 19..."; Kai sees "Friends are ready! 19". At the end they race with "Kai is not ready", and Kai gets "They started. Join the next race!". **Still works** | `R2_three_kids_one_never_grips.png` |
| F2 | Sam, Zoe and Kai race; Kai's sim is killed 15 s in and restarted; Kai goes picker, launcher, Rally, then taps Race! with Mia | Both show "In! Go in 4". Then their own grip page with two faces, Go, a countdown and a race of their own, while Sam and Zoe are on lap 2. Sam and Zoe's results: "3rd/4th ... Kai left". Kai and Mia's results: "3rd Mia 1:38.8, 5th Kai 1:39.1" on both boards. **Fixed** | `R3_f2_fixed_restart_new_party.png` |
| Smoke, 4 kids | Launcher to Rally on four boards; Race! one by one; three set the grip, Kai a little later; a full 3-lap race | Results agree on all four boards (2nd Zoe, 3rd Mia, 4th Sam, 5th Kai), with +2 stars. **Pass** | `R4_smoke_4kids_results.png` |
| Host kill | All four tap Again; all set the grip; Sam (the host) is killed about 20 s in; frames sampled every 132 ms | Zoe, Kai and Mia keep racing and see "Lost Sam, keep racing!". Friend cars glide; in my reading of Mia's frames none snapped. Results agree on all three boards: 2nd Zoe, 3rd Mia, 4th Kai, Sam left; "Races together: 2". **Pass** | `R5_host_kill_mid_race.png` |

Gaps in the retest: chaos rooms were not replayed for F1 and F2, and a restart while on the grip page was not tried. Everything else in the first pass's list of untested cases is still untested.

## Judgment after retest
**Ready, if the coordinator accepts the deferrals.** F1 and F2, the two Majors that were fixed, are verified fixed on 03a9623, and the 30 s leave-out, a full four-kid race and a host kill mid-race all still work. Still open, to be accepted or fixed:
- F3: the coordinator excused it because of the laggy air; the jitter is cosmetic.
- M1-M5: deferred by the coordinator as design questions or leftovers, not retested.
- Nits N1-N4.

After my retest, `dcb9f01` landed ("refactor(porthole): split awaitStart under the complexity gate", which touches `games/racing/game_together.cpp`). On that build (snap sha256 `e7cc4ce1b6e651f000aea20adf4a8f7eba2bb0bc1c16509e54c067166aceecac`) I replayed the flows the refactor could affect:
- F1 at 40 s: still fixed, the race starts with GO!.
- The 30 s leave-out: still works ("Kai is not ready" / "They started. Join the next race!").

Evidence: `R6_after_refactor_dcb9f01.png`. F2, the smoke race and the host kill were not replayed on dcb9f01.

`make -C apps/porthole playtest` at dcb9f01: 115 of 115 scenarios pass, 0 FAIL / 0 WARN, report read. The first pass, at 91e6831, gave the same result.
