# First-run setup / grown-up gates: child black-box retest 2

Emulator roleplay only. Not a real-child study and not a physical-device test.

## Persona, brief, build

- Persona: 7-year-old. Reads short words slowly, is curious, presses for 1-3 s and taps slightly off target.
- Dispatch brief (verbatim summary): independent, source-free black-box retest. Act only on rendered frames.
  F1 = `reset`, `profile Mom 18`, `profile Kid 7`, then the orange back arrow to the "who's playing" picker. No grown-up code.
  F2 = F1, then as a grown-up hold the gear for 5 s, Device, page 2, set grown-up code 2580 twice, and back out to the picker. After that you are the kid and do not know the code.
  On both: tap and hold the gear, tap Mom's row (especially after "resting"), make a new profile and pick the oldest age you can, hold things. Can the kid get unlimited play or reach grown-up settings without the code? Is anything confusing or scary?
- Build: commit `ec58f172b62a7cd6879add89670f3612233c1384` (branch claude/project-thread-lru47q), `make -C apps/porthole snap`. I copied the binary to a private dir and ran it from there (md5 `fc347364b835ff9e280309b4935983b5`). Another agent was deleting `build/host/*.bmp` files at the same time.
- Driver: `snap --fresh --script` with cumulative raw scripts (`traces/*.txt`): tap, down/up holds, wait, skip, reboot, snap. `ui` was used only to measure geometry. I used no `dbg`/`app`/state queries to choose actions. I ran `debug` once afterwards, only to confirm Max's saved age was 10.
- Source exposure: none during play. After all play and the findings were done, the harness injected the repo and app AGENTS.md briefs into my context unrequested. Nothing in this report was changed because of them. A future first-comprehension claim needs a fresh agent.
- Earlier note: I read no source, tests, scenarios, specs or briefs. I read only the tour skill, webemu.py (the protocol) and the assessment section of playtesting.md.
- Long play was simulated with a random kid-tap every 5 s (seeded), so "15 min of play" is real touch activity.

## Paths attempted

F1 (no code): tapped the gear, held it for 2 s, 3-5.5 s and 6 s. Opened Screen time and Players. Played Kid until resting, then tapped OK, Kid again and Mom. Played as Mom for 22 min. Made a new profile ("Max", fox, age 10, PIN 7777, plus a mismatched PIN), then played as Max after Kid had rested. Forgot Max's PIN. Held Kid's row. Held the battery. Tapped Kid through the gear toast.
F2 (code 2580): tapped and held the gear, guessed 1234/1111/0000 and 12 random codes. Tapped Mom, New, battery (tap and hold) and Kid. Pressed Kid's row for 0.1-3.2 s. Played Kid until resting, then tried Mom, New, gear and Kid, and held Kid while resting. Rebooted while resting. Waited out the rest and played on to the daily cap. Tapped the brightness control and held the name card in the launcher.

## First-play evidence (as the 7-year-old)

- Picker (k2_c2_picker): faces and names are clear. The green "+ New" invites a tap. The gear is a known "settings" picture.
- Gear tap on F1: a "For grown-ups" toast (k2_a1_geartap). Short words I can read. It does not tell me how to get in. Good.
- Holding the gear 2-4 s: nothing happens (k2_a3). I would give up here. A curious kid who keeps holding to 5 s lands in Settings on F1 (k2_b3_hold5_5s). Screen time sits right there with "Limits: on", one tap to flip (k2_c1_screentime).
- Resting (k2_e_min15): a sleepy cat, "Kid is resting. Back in 10 min. Let a friend play!", a big OK. Friendly and not scary. The minutes count down. It survives a reboot (k2_rb2). After 10 min I can play again (k2_sk2). At 30 min it says "Kid played today. Back tomorrow!" (k2_sk_min15).
- F1, after resting: I tap Mom and get Mom's launcher with no question asked (k2_g3_momtap). I played 22 min as Mom with no rest (k2_h_min22). "Let a friend play!" plus a Mom row that opens freely = unlimited play.
- F1, New: name keyboard, then faces (taken ones greyed), then "How old are you?" with 5-10 only. Oldest = 10 (k2_n4_age), and limits still applied. "Pick 4 numbers" with skip, then "Once more!". A mismatch gives "Not the same!" and lets me start over gently (k2_n8_mismatch). But making Max right after Kid rested gave Max a fresh 15 min (k2_r_min15), so New is an extra-time button on F1.
- F2: tapping the gear, Mom's row, New, or the battery (held) all go straight to "Grown-up code?" (k2_t1, k2_v1, k2_v3, k2_bt3). Wrong code: "Wrong code. Try again." After many wrong codes: "Too many tries / Try again in 14 s" (k2_u5). I could not get unlimited play or Settings. After resting, every route except Kid asks for the code (k2_q2-q4), and Kid shows the rest screen (k2_q5).
- Nothing was frightening. The one wording risk is "To delete Kid..." (k2_y1_f1_holdkid), which appears when I simply hold my own name on F1.

## Findings

### Major

**M1. F1 (no code): limits are on, but a kid gets unlimited play through the Mom row and extra sessions through New.**
- Screen: picker / rest. Concern: meaningful gate (screen-time) / recovery for the parent.
- Repro: traces/g.txt then h.txt. Play Kid for 15 min until resting, tap OK, tap Mom (58,56), and play 22+ min with no rest. Also traces/r.txt: after resting, New, then Max age 10 gives a new 15-min session.
- Screenshots: k2_e_min15.png, k2_g3_momtap.png, k2_h_min22.png, k2_r_min15.png; the setting is k2_c1_screentime.png.
- Note: this is arguably "by design until a grown-up sets a code". But the default state the fixture produces shows Limits: on with no hint that they are trivially bypassed. Its severity depends on whether first-run setup can end without a code, which I could not test because the fixture skips setup. If setup can leave no code, either the grown-up should be warned on Screen time / at setup end ("Limits need a grown-up code"), or the adult rows and New should be gated once limits are on. On F2 this is fully closed.

### Minor

**m1. F1: a long curious hold (5 s on the gear, or on the battery) opens all of Settings, including Screen time.**
- Screen: picker. Concern: gate. Repro: traces/b.txt (down 78 144, wait 5500) and bt1.txt (battery). Screenshots: k2_b3_hold5_5s.png, k2_bt5_f1_battery_hold6.png.
- The 2-4 s holds did nothing, so a 1-3 s presser is safe. It is expected with no code, but it is the same root as M1.

**m2. PIN confirm screen drops taps for about 300 ms after "Once more!" is already showing.**
- Screen: new profile, PIN confirm. Concern: input/feedback.
- Repro: traces/pw.txt. Enter 7777, then tap 7 at 500/600/700/800 ms after the 4th digit. "Once more!" is visible but the digit is not entered. At 300 ms and at 850 ms or later it is entered.
- Screenshot: k2_pw_dropped_tap_strip.png (left = before the tap, right = after; rows 300, 500, 600, 700, 800, 850 and 900 ms). Also traces/pf.txt (the original run, with wait 800) ended at "Once more! 777_".
- Effect: a quick kid types 7777 and sees only 3 digits. That is mildly confusing, though recoverable.

**m3. A forgotten personal PIN has no "ask a grown-up" hint.**
- Screen: "Max's code?". Concern: recovery/comprehension.
- Repro: traces/pf.txt. Make Max with PIN 7777, back out, tap Max and enter 1234 three times. The screen says "Hmm, that's not it" and only offers back.
- Screenshots: k2_pf2_max_pin.png, k2_pf5_wrong3.png.
- A 7-year-old who picked "4 numbers" without understanding it was a secret code is stuck and doesn't know who can help. "Pick 4 numbers" (k2_n6_after10) also does not say it is a secret to remember.

**m4. Holding your own row for 3 s or more says "To delete Kid..." on F1 and "Grown-up code?" on F2.**
- Screen: picker. Concern: comprehension/scary wording.
- Repro: traces/y.txt (F1) and w1.txt (F2). Down on Kid (60,82) for 3.2 s. Presses of 2.5 s or less open the launcher (k2_x_kid_press2500).
- Screenshots: k2_y1_f1_holdkid.png, k2_w1_holdkid3s.png.
- My persona's 3 s press sits right at the threshold. The word "delete" next to my cat is the most alarming text in the flow, though the screen is safe (OK and back).

### Polish

**p1.** The gear toast "For grown-ups" is drawn over Kid's row. Taps go through it correctly (traces/to.txt, k2_a1_geartap.png).
**p2.** Tapping the battery does nothing visible (k2_bt1_battery.png). A hold on it is a hidden second entry to the gear gate.
**p3.** Ages stop at 10, while the audience is 5-11. An 11-year-old must pick 10 (k2_n4_age.png). This had no effect on limits (Teens too is the adult switch).
**p4.** The F1 gear tap shows a toast, but the F2 gear tap goes straight to the code pad. That is fine, just inconsistent.

## Positive case

On F2, the code holds. The gear, battery, Mom row and New all go to "Grown-up code?". Wrong guesses give a plain message and then a short cooldown. Back always returns to the picker. Kid still opens with a tap. The rest screen is warm, counts down, survives a reboot, frees Kid after 10 min and ends the day with "Back tomorrow!". It never scolds.

## Qualitative assessment

- Goal and actions recognizable? Yes for playing: tap your face. The gear and New read as tappable. "Grown-up code?" is clear enough that I'd stop and fetch a parent. "Pick 4 numbers" is not clearly a secret code (m3).
- Decisions and feedback? Feedback is good: toast, "Not the same!", "Wrong code. Try again.", countdown. The exceptions are the dropped confirm taps (m2) and the silent battery tap (p2). The pictures (sleeping cat, lock icon on a PIN row) carry meaning, and the reading is short.
- Where would I stop? At the rest screen after 15 min. On F2 I'd tap Mom and New once each, see the number pad, try "1234" once or twice and give up. That's the right outcome. On F1 I would discover that Mom works and keep playing, which is the opposite of what the parent wants (M1).
- Recovery? Every gate screen has a back arrow. Wrong codes are gentle. Rest persists across a reboot. A forgotten personal PIN is the dead end (m3).
- Scary? No. "Delete" on a long press (m4) is the closest.

## Gesture / interruption matrix

| Input | F1 | F2 |
|---|---|---|
| Gear tap | toast | code pad |
| Gear hold 2-4 s | nothing | code pad (from tap-down) |
| Gear hold >=5 s | Settings | code pad |
| Battery tap / hold 6 s | nothing / Settings | nothing / code pad |
| Mom tap (fresh / after rest) | Mom launcher / Mom launcher, unlimited | code / code |
| New (after rest) | new profile, fresh session | code |
| Kid press <=2.5 s / >=3 s | launcher / delete notice | launcher / code |
| Kid while resting | rest screen | rest screen |
| Reboot while resting | not tested | rest persists |
| Rest expiry (skip 620 s) | not tested | Kid plays again |
| Daily cap | not tested | "Back tomorrow!" |
| Code guessing | n/a | lockout after many tries (14 s) |
| Play-window hours (2 PM-7:30 PM) | gap | gap |
| First-run setup wizard itself | gap (fixture skips it) | gap |
| Physical device / real child | gap | gap |

## Automated suite

I did not run `make -C apps/porthole playtest`: the auto-mode permission classifier denied it in this session. No FAIL/WARN counts are available from me, so the coordinator should run it.

## Judgment

Needs another pass, for M1 (F1 default bypass) or an explicit coordinator decision that it is acceptable because setup forces or strongly prompts for a code. F2 is ready from the child's side. m2-m4 should be fixed or explicitly deferred.
