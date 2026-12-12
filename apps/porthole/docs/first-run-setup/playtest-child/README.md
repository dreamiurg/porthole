# First-run setup: child black-box playtest (picker gear, New profile, ages)

Emulator roleplay by an independent playtester agent. This was not a test with a real child and not a test on the physical board.

## Setup

- Build: branch `claude/project-thread-lru47q`, commit `18b7745` ("feat(porthole): first-run setup wizard, ages for teens and grown-ups, Settings gear"), `make -C apps/porthole snap`, headless `build/host/snap --script`. Every script starts from `reset`, so each one replays deterministically from a clean board.
- Fixture (disclosed in the brief): `reset`, `profile Mom 18`, `profile Kid 7`. Screen time limits are on (default 15 min session, 30 min daily), and no grown-up code is set. Note: the fixture leaves the board on Kid's launcher, not on the picker. The kid tapped the orange back arrow to get to "who's playing".
- Persona: a 7-year-old. Reads short words slowly, is curious, presses things for 1-3 s, taps a little off target and likes pressing pictures.
- Brief (verbatim intent): notice and tap the gear under the names, read it, try holding it, holding other things and double-tapping. Can the kid get into grown-up settings? Make a new profile through New (name, face, age). Would a kid pick Teen or Adult, and what happens if they do? Pick your real age once too. Play a game a little and come back. Judge comprehension, what looks tappable, accidental activation, anything confusing or scary, and fun or boredom.
- Source-free disclosure: I read no source, tests, scenarios or specs. However, the harness auto-injected `apps/porthole/AGENTS.md` into my context partway through, after I had already seen the picker and the gear toast. That brief describes the gear and its 5 s hold, and says Teen and Adult are not screen-time limited unless "Teens too" is set. So my "first comprehension" judgments after the gear probe are not strictly first-time. All conclusions below rest on observed frames. `debug` was used only after the fact, to confirm which age was saved (supplementary QA, `traces/long_*.out`). No `dbg`, `app` or state query was used to choose an action.

## What the kid did (first play)

1. Picker (`pt_01_picker.png`): Mom, Kid, a green "+ New" and a small gear at the bottom. Everything looks tappable. The gear looks like a button (raised cream tile).
2. Tapped the gear slightly off-centre: a toast says "Grown-ups: hold 5 s" (`pt_02_gear_tap.png`). It sits over the Mom/Kid rows and is gone after about 1.1-1.5 s (`sheet_gear.png`, `sheet_hold.png`). A slow reader gets through "Grown-ups" and maybe "hold". But "hold 5 s" is also an instruction, and a curious kid follows it.
3. Holding the gear: nothing changes for 1, 2, 3 or 4 s except the button looking pressed (`crop` in `sheet_hold.png`, `pt_06_hold_3s.png`). There is no ring and no progress. Letting go after 3 s shows the same toast again (`sheet_probe.png`, first frame). At about 5 s, Settings opens (`pt_06_hold_5_2s.png`).
4. Double-tap on the gear: shows the toast, nothing else. Holding the gear 4 s and sliding off: nothing (safe).
5. Holding the battery at the top: a green ring appears at 1 s. Letting go at 2 s puts the board to sleep (black screen, `sheet_probe.png`), and a tap wakes it. Holding the battery 6 s opens Settings too (`sheet_bat.png`).
6. Inside Settings (`pt_06_hold_5_2s.png`) the kid can open Screen time (`pt_13_screentime.png`). There they find a bright green "Allow 30 min", a "Limits: on" toggle and +/- buttons. Nothing stops them.
7. New: "Your name?" keyboard (`pt_14_new.png`). Typed M, I, A with off-centre taps, and all landed (`pt_15_name_mia.png`). OK turns green once there are letters. Good.
8. "Pick a face!" (`pt_16_face.png`): the dog and cat (Mom's and Kid's) are on gray tiles. The kid tapped the gray dog: it was accepted at once and went to the age screen (`pt_17_taken_dog.png`), so Mia and Mom would share a face.
9. "How old are you?" (`pt_19_age_frog.png`): 5 and 6 green, 7 and 8 blue, 9 and 10 plum, then "Teen" (brown) and "Adult" (navy). It is clear, big and readable. A 7-year-old reads "Teen" and "Adult" and is very tempted. Being a grown-up is aspirational, and the buttons are the odd ones out.
10. Each of 7, Teen and Adult goes to "Pick 4 numbers" (code; skip) and then the same launcher (`sheet_ages.png`). Nothing looks or feels different, so nothing tells the kid (or a parent glancing over) that the choice mattered.
11. Played Biscuit (`sheet_biscuit.png`): the press shows the game's name in a yellow caption, the default name "Biscuit" with OK, a friendly "Hi, Mia! I'm Biscuit. A cuddle?" and hearts on petting. House button to launcher, back arrow to picker, and Mia is on the list. Fun and clear.
12. About 20 minutes of steady petting in each branch (`traces/long_*.txt`, `sheet_20min.png` is an older, wrongly-built run; see the iteration note):
    - Age 7: "Mia is resting. Back in 5 min. Let a friend play!" at 15 min (`pt_23_seven_20min.png`). It is gentle, not scary.
    - Teen: no rest after 1211 s of play. Age saved as 13 (`traces/long_teen.out`).
    - Adult: no rest after 1211 s of play. Age saved as 18 (`traces/long_adult.out`).
13. After the 7-year-old's rest, OK goes to the picker. "Let a friend play!" plus a Mom row with no code: one tap on Mom opens Mom's launcher with no limits (`pt_25_mom.png`).
14. Back-outs: the age screen's back arrow goes to the face picker, then name, then picker (`pt_27_back_from_age.png`). Holding your own name 2.5 s shows a plum bar under it, and letting go opens the profile (`pt_28_hold_kid_2_5s.png`). Tapping on the gear toast falls through to the row under it (opens Kid).

Where the persona would stop on their own: around 10-15 minutes into Biscuit, not at the picker. The picker itself is not boring. It is quick: one screen, then into a game. The only "toy" there is the gear, and its toast is a dare.

## Qualitative assessment

- Comprehension: the picker, New, the name keyboard, face and age screens are clear for a 7-year-old with no adult help. The gear toast is understood well enough to act on ("hold"). Teen/Adult are understood as "older", not as "no screen time".
- What looks tappable: everything that is tappable looks it. Gray face tiles look disabled or "already taken" but are tappable and accepted (Minor).
- Accidental activation: a 1-3 s press on the gear does nothing (good). A 1-2 s press on the battery sleeps the board (surprising but harmless, and a tap wakes it). A deliberate 5 s hold opens grown-up Settings, and the toast tells the kid to do exactly that.
- Confusing or scary: nothing scary. The sudden black screen from the battery hold could look like "I broke it" for a moment. The rest screen is kind.
- Fun and boredom: the picker is fast and does not try to entertain, which is right. The face picker and Biscuit's greeting by name were the delight moments.
- Meaningful choice: the age choice has a large hidden consequence (limits off) and no visible one.

## Findings (prioritized)

### Major 1: a kid who picks Teen or Adult on their own new profile gets no screen time limits
- Screen: age (New profile), then rest.
- Issue: a 7-year-old taps "Adult" or "Teen". Nothing asks for a grown-up, and the profile plays 20+ minutes with no rest, while the same flow with 7 rests at 15 min.
- Concern: meaningful choice / recovery (parent control bypass). The buttons are also the most attractive ones on the screen for a kid.
- Repro: `traces/long_teen.txt`, `traces/long_adult.txt` vs `traces/long_seven.txt` (base fixture, back arrow, New, M I A, OK, frog, Teen (57,130) / Adult (103,130) / 7 (121,69), skip, Biscuit, pet every 20 s for 20 min).
- Screenshot: `pt_19_age_frog.png`, `pt_20_teen_b.png`, `pt_20_adult_b.png`, `pt_23_seven_20min.png`.
- Suggestion (for the owner): when no grown-up code is set, Teen/Adult on New should still need the grown-up gate (for example, the same 5 s grown-up hold, or the setup asking a grown-up to confirm), or should stay limited until a grown-up confirms the age in Settings > Players. With a code set, New is already behind it.

### Major 2: the gear's own hint teaches the kid how to open Settings, and Settings has "Allow 30 min" and "Limits: on/off"
- Screen: picker, then sys_info, then sys_time.
- Issue: the toast "Grown-ups: hold 5 s" is a plain instruction a 7-year-old can follow. 5 s on the gear (or the battery) opens Settings with nothing more, and Screen time's bright green "Allow 30 min" is one tap further.
- Concern: comprehension (the gate is understood by the person it gates) / recovery.
- Repro: `traces/s4.txt` (tap 80 145, then down 80 146, wait 5200, Settings) and `traces/s7.txt`. Battery: `traces/s6.txt`.
- Screenshot: `pt_02_gear_tap.png`, `pt_06_hold_5_2s.png`, `pt_12_bat_6s.png`, `pt_13_screentime.png`.
- Note: this is the documented no-code behavior, and the fixture chose no code. The finding is that the hint wording invites the kid and the gate has no other friction. Options: word the hint without the recipe (e.g. "For grown-ups"), and/or push the grown-up code harder in the wizard and on first Settings entry.

### Major 3 (related, fixture-dependent): an Adult profile with no code is one tap from a resting kid
- Screen: rest, then picker.
- Issue: "Let a friend play!", then OK, then tap Mom opens an unlimited launcher.
- Concern: recovery / parent control.
- Repro: `traces/s15.txt`.
- Screenshot: `pt_25_rest.png`, `pt_25_mom.png`.
- Note: the wizard's own grown-up profile is created with no code. The owner can decide whether this is accepted. Flagged because the new Adult age widens it (any kid can make one, see Major 1).

### Minor 4: gray (taken) faces look disabled but are accepted
- Screen: new_avatar.
- Issue: tapping the gray dog (Mom's face) goes straight on, and two profiles share a face on the picker.
- Concern: comprehension / consistency.
- Repro: `traces/s10.txt` (tap 35 58 on the face screen).
- Screenshot: `pt_16_face.png`, `pt_17_taken_dog.png`.

### Minor 5: holding the battery 1-2 s puts the board to sleep with no warning text
- Screen: picker.
- Issue: a kid pressing "the battery picture" for 1-3 s sees a green ring, then black.
- Concern: feedback / accidental activation (harmless, a tap wakes it).
- Repro: `traces/s5.txt` (down 80 14, wait 2000, up).
- Screenshot: `sheet_probe.png` (black frame), `pt_10_battery_1s.png`.

### Polish 6: no progress feedback during the 5 s gear hold
- Screen: picker.
- Issue: unlike the battery (ring) and the name rows (plum bar), the gear shows nothing for 5 s, so a grown-up is unsure it is working. Note the trade-off with Major 2: adding a visible progress ring would also guide kids.
- Concern: feedback / consistency.
- Repro: `traces/s4.txt`.
- Screenshot: `pt_06_hold_3s.png`.

### Polish 7: the gear toast is short and sits on the name rows
- Screen: picker.
- Issue: visible for about 1.1-1.5 s, over Mom/Kid. A slow reader does not finish it, and a tap on it opens the row beneath (`traces/s19.txt`).
- Concern: comprehension / overlap.
- Screenshot: `pt_02_gear_tap.png`.

## Positive case

New, then name, face, age, skip code, launcher took about 8 taps, with no dead ends and a back arrow on every step that unwinds one step at a time. Off-centre taps all landed. Biscuit greeted the kid by the name they had just typed. The 7-year-old's rest screen is gentle and clear.

## Automated suite

`make -C apps/porthole playtest` at 18b7745: 118 of 118 scenarios pass, 0 UI FAIL, 0 UI WARN (`build/playtest/report.md`, read in full: all rows PASS with 0/0). The automated audit cannot see Majors 1-3; they are policy and flow issues.

## Gesture and interruption matrix

| Check | Result |
| --- | --- |
| Gear tap, off-centre tap, double tap | toast only |
| Gear hold 1-4 s and release | toast, no entry |
| Gear hold 4 s then slide off | nothing |
| Gear hold 5 s | Settings |
| Battery hold 1-2 s | sleep, tap wakes |
| Battery hold 6 s | Settings |
| Name row hold 2.5 s | plum bar, then opens profile on release |
| Back from age, face, name | unwinds to picker |
| Game, then home, then back | picker, profile kept |
| Process restart (`reboot`) / save-resume across restart | not tested (gap) |
| Code set (`sys_pin`) path | not tested; out of fixture (gap) |

## Iteration history

- Run 1 of the 20-minute branches was built wrongly: my script tapped 7 first, and the "Teen/Adult" taps fell on the code pad. All three rested (`sheet_20min.png`, superseded). Caught with `debug` age readback and rerun correctly (`traces/long_*.txt/.out`).
- No game fixes have been requested or made yet. Majors 1-3 go to the owner. A retest of the age, gear and New flow is needed after any change.

## Suggested brief improvements

- State that `profile Kid 7` lands on Kid's launcher, not the picker.
- Add a run with a grown-up code set, and a run through the real wizard (fresh board), so the New and Teen/Adult paths are seen behind and not behind a code.
- Stop auto-injecting `apps/porthole/AGENTS.md` into a source-free playtester, or warn about it in the brief.

## Judgment

Needs another pass. The flow is usable and friendly, but a 7-year-old can lift their own screen-time limits by choosing Teen or Adult, and the gear hint tells them how to reach Settings, when no grown-up code is set.
