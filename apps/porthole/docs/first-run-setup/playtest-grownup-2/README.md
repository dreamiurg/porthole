# First-run setup: grown-up black-box retest 2

Emulator roleplay by an independent `playtester` agent (opus). This is not a test with a real parent or on a physical board.

## Setup

- Build: `/home/user/porthole`, branch `claude/project-thread-lru47q`, commit `ec58f17` ("fix(porthole): setup review and playtest fixes"); `make -C apps/porthole snap`.
- Driver: `apps/porthole/build/host/snap --fresh --script FILE`, each script starting with `reset`. The runner and every script are in `traces/` (`run.sh` converts the snaps to the PNGs here). Inputs were only `tap`, `down`/`up` holds, `wait`, `snap`, `ui`, `screen` and the `sys scan|joinok|joinfail` radio stand-ins. No dbg, profile, app, state queries or clock jumps were used to choose actions. `ui` and `screen` were used only to read the hit boxes of a frame that was already showing.
- Persona: a non-technical parent, 35, with no manual, whose fingers sometimes miss.
- Exact brief, from the coordinator: "Independent black-box retest, source-free... Goals, each from a fresh board: 1. 'Just me', then later add your 8-year-old from the picker: what screen time and play hours does the kid get? Did you choose them? 2. 'Me and my kids' with a daily limit and a grown-up code; add a kid. Then, as the parent, check the kid cannot just tap your profile to play without limits. 3. 'My kids', no limit vs 1 hour; then Settings > Device > Set up again: can you back out without changing anything? Does it warn what it replaces? 4. Wi-Fi step: press Back while it is scanning, then come forward again: can you still pick a network? Also try a wrong grown-up code then quickly retype the right one. Also judge the done screen's wording about where Settings is..."
- **Disclosure:** I read no source code, tests, scenarios, specs or briefs. Partway through, however, the harness injected `apps/porthole/CLAUDE.md` (the app brief) into my context automatically. That text describes the wizard's intended rules (for example, the gear needs a 5 s hold with kids and no code, and the Teen/Adult choice only appears with no kid). Every finding below comes from the frames. Still, from goal 1's gear hold onward this pass is not strictly source-free. A fresh agent should confirm the comprehension claims (M1, M2).
- **Concurrency:** other playtesters were using the shared `build/host/` folder at the same time. My runner deleted `build/host/*.bmp` before each run, which may have removed their in-flight snapshots, and some of their files leaked into this folder (since removed).

## Paths attempted

| Goal | Path | Result |
| --- | --- | --- |
| 1 | Just me > Wi-Fi scan > open "Library Free WiFi" > joined > OK > name "Mom" > done "Tap it to open" > Start playing > back > New > "Sam", owl, 8 > code skip > launcher; picker gear tap x2, then a 5.5 s hold > Settings > Screen time | Kid gets 15 min sessions / 30 min a day, Limits on, play any time. **Never asked.** |
| 2 | Me and my kids > Not now > "Dad" > 1 hour > Set a code 2580 x2 > Add a kid "Mira", bunny, 8, skip code; picker: tap Dad, wrong code, back, New, hold Dad 3.5 s, then the right code | Dad needs the grown-up code (g2_12); New needs it (g2_15); a hold leads to a code pad, then a delete screen (g2_19). Mira opens without a code (g2_21). |
| 3 | My kids > Not now > No limit (done says "Hold it 5 s") and, separately, 1 hour > Not now on the code > Add a kid > Settings (5 s hold) > Screen time 15/60 > Device 2/2 > Set up again: Cancel/back at the confirm, at "Who will play?", at Wi-Fi and at Screen time; then a full rerun with No limit | Warns clearly (g3_10). Backing out at every depth returns to Device 2/2 with 60 min unchanged (g3_23). |
| 4 | Me and my kids > back while scanning > forward > scan; open Home-Network-5G, sloppy "cat" > join fail > Try again (typing kept) > join ok; code set 2580, repeat mismatched, quick retype; at the picker, a wrong code then the right one 120 ms apart | A network can still be picked, but only after a second scan completes (g4_05 vs g4_08). The quick retype after a mismatch is accepted (g4_18/19). Wrong then quick right at sign-in opens Dad's launcher (g4_26-28). |

## Findings (prioritized)

### Major

**M1. Just me: the done screen says "Tap it to open", but once a kid is added a tap only says "For grown-ups"**
- Screen: setup_done (Just me), then picker
- Concern: comprehension / recovery
- Issue: With Just me, the done screen says "Settings: the gear on Who's playing. Tap it to open." (g1_10). After the parent adds their kid, a tap on the gear shows only a "For grown-ups" toast, which lies over the Mom/Sam rows (g1_19). Nothing says to hold it. A 5 s hold opens Settings, but nothing shows progress at 1.5 s or 3.5 s (g1_20, g1_21). The parent is the grown-up and was told to tap. They would tap again, then give up or reach for the manual they don't have. I found the hold only through persistence driven by the test brief.
- Repro: `traces/g1set.txt` (Just me > name > Start playing > back > New > kid > skip > back > tap gear (80,145)).
- Screenshots: g1_10_after_name.png, g1_19_gear_tap.png, g1_20_hold1500.png, g1_21_hold3500.png, g1_23_after_hold.png

**M2. Just me + a later kid: limits are applied that the parent never chose, and nothing protects them**
- Screen: picker New flow, then sys_time
- Concern: meaningful choice / comprehension
- Issue: Adding the 8-year-old from the picker never mentions screen time or offers a grown-up code. Settings > Screen time then shows Limits on, Session 15 min, Daily total 30 min, Play any time (g1_24). The parent did not choose these and was not told about them. With no code, the kid can also just tap "Mom" (an unlimited grown-up profile) or hold the gear for 5 s. The answer to the brief's question ("Did you choose them?") is no.
- Suggestion: when the first kid is added on a Just me board, show the wizard's Screen time and Lock Settings steps, or at least a card ("Sam gets 30 min a day. Change in Settings.").
- Repro: `traces/g1kid2.txt`, then `traces/g1set.txt` + tap (80,74).
- Screenshot: g1_24_screentime.png

### Minor

**m1. The done screen points at "Who's playing", which no screen shows**
- Screen: setup_done (all three modes)
- Concern: comprehension
- Issue: Every done screen says "the gear on Who's playing" (g1_10, g2_06, g3_02). The picker has no such title, only a battery reading and rows (g1_12). A new parent hasn't seen the picker yet and won't connect the two. Suggestion: "Settings: the gear under the names" or "on the start screen".
- Screenshots: g2_06_done.png, g1_12_picker.png

**m2. Back during a scan, then forward: the list needs a second scan**
- Screen: sys_wifi (wizard)
- Concern: feedback / pacing (needs a device check)
- Issue: Normally one scan completion shows the list (g1_04). After Back mid-scan and forward again, the first `sys scan` leaves "Looking for wifi..." showing (g4_05, still there 15 s later in g4_07). A second completion shows the list (g4_08). On a board this probably means about twice the wait. If the radio ever drops the queued scan, the parent waits forever with only Not now. It never got stuck in the sim.
- Repro: `traces/g4b.txt`
- Screenshots: g4_05_after_scan.png, g4_07_wait15s.png, g4_08_scan2.png

**m3. A slow press on the parent's row asks "Grown-up code?", then shows a delete screen**
- Screen: picker hold > sys_pin > delete
- Concern: comprehension / recovery
- Issue: Holding "Dad" for 3 s (an easy thing to do by accident) shows a "Grown-up code?" pad identical to sign-in (g2_17). Typing the code leads to "Hold to delete / No, keep!" (g2_19). It is recoverable, but the pad should say "Delete Dad?". The delete screen has no back arrow, and the tap at (80,10) did nothing, so "No, keep!" is the only way out.
- Repro: `traces/g2pre.txt` + `down 70 54`, `wait 3500`, `up`, then code 2580.
- Screenshots: g2_17_hold_dad_3500.png, g2_19_hold_then_code.png

**m4. The first kid added on a Just me board is offered Teen and Adult**
- Screen: age (New from the picker)
- Concern: meaningful choice / limits bypass
- Issue: The age screen offers Teen and Adult (g1_15). A kid making their own profile could pick Adult. Once a kid exists, the choice is gone (g1_26), which is correct.
- Screenshot: g1_15_age.png

### Polish

- **p1.** The Wi-Fi spelling varies: "Connect to Wi-Fi", "Looking for wifi...", the Settings button "Wifi", the canned "WiFi" (g1_03, g1_24).
- **p2.** The password keyboard doesn't name the network being joined (g4_09).
- **p3.** On Screen time, "With short breaks." sits under the No limit button. It is unclear whether it applies to No limit, and it gives no length (g2_02).
- **p4.** The done screen has no back arrow, so a wrong choice (for example 1 hour instead of 30 minutes) can only be fixed in Settings (g3_04). In the family modes it offers only "Add a kid", even on a rerun where kids already exist (g3_24). Back from the name keyboard does reach the picker (g3_26).
- **p5.** After a mismatch, "Codes did not match" returns to the first entry and doesn't say to pick the code again. It works, because the next prompt says "Repeat the code" (g4_17).
- **p6.** The delete screen puts its question ("Delete Dad?") below its two buttons (g2_19).
- **p7.** On Screen time, the green "Allow 30 min" looks like the screen's main confirm button (g1_24).
- **p8.** The adult wizard switches to the kids' pixel keyboard for the grown-up's own name ("Your name?", g1_07). It works, but the change of style is jarring.

## Positive cases

- Me and my kids with a code is solid. The kid can't open Dad (g2_12), make a New profile (g2_15) or delete without the grown-up code. The parent signs in with it, and a wrong code then a quick right one 120 ms later works (g4_26-28).
- Set up again warns exactly what it replaces ("replace screen time and play hours. Players and saves stay.", g3_10). Back from any step (confirm, Who, Wi-Fi, Screen time) returns to Device 2/2 with nothing changed (g3_23 shows 60 min kept).
- A failed join keeps the typed password on Try again (g4_13) and offers Save anyway (g4_12).
- The "Lock Settings?" screen explains the code in one plain sentence (g2_03).
- The No limit done screen correctly says "Hold it 5 s to open" (g3_02).
- Every wizard step has a back arrow, and every target I tried was easy to hit with an off-center tap.

## Qualitative assessment

- **Could this parent set up without help?** Me and my kids and My kids: yes, in about 6-8 taps plus names, with clear wording. Just me: yes at first, but adding a kid later leaves them unable to open Settings by tapping (M1) and unaware of the limits (M2).
- **Where would they stop?** At the gear after adding a kid on a Just me board: two taps that say "For grown-ups", and they would assume they are locked out.
- **Confusing or technical:** "Who's playing" (m1). "play hours" on Set up again maps to the "Play any time" button, a different name. "Session" and "Daily total" are fine for an adult.
- **Polish on the round glass:** nothing clipped. The adult wizard looks clean and calm. The gear toast covering the profile rows looks unfinished (g1_19).
- **Pacing:** short. The Wi-Fi password on 12 px keys is the slowest part, as expected.

## Automated suite

`make -C apps/porthole playtest` at ec58f17: 118 of 118 scenarios pass, UI findings 0 FAIL / 0 WARN (including d0_setup_just_me, d1_setup_family, d2_setup_kids). I read the full report at `apps/porthole/build/playtest/report.md`.

## Gaps

Not covered: a rerun with Wi-Fi already saved; a process restart (`reboot`) in the middle of the wizard; the Wi-Fi password "Save anyway" path; a physical board; a real parent.

## Judgment

**Needs another pass.** M1 and M2 are both in the Just me flow, and both need a fix and a replay by a fresh agent (this pass was contaminated mid-run, see the disclosure). Goals 2-4 are ready apart from the minor items.
