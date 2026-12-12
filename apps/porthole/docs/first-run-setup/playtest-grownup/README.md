# First-run setup: grown-up black-box playtest

Emulator roleplay by an independent playtester agent. This was not a session with a real parent and was not run on a physical device.

## Setup

- **Build:** branch `claude/project-thread-lru47q`, commit `18b7745`; `make -C apps/porthole snap`;
  `build/host/snap` sha256 `9d667da233826c02b4f878df18635c63375c1c6fc99fa265dfd2885ba4cae555`.
- **Driver:** `snap --fresh --script` with raw `reset / tap / down / up / wait / snap / ui / screen / reboot`, and `sys scan | joinok | joinfail`
  to act as the Wi-Fi radio (the stub needs these to finish a scan or join). No `dbg`, `profile`, `app` or clock jumps were used.
  `ui`/`screen` were read only afterwards, to get the geometry and screen names for this report. To read the list of `sys` subcommands
  I read the header comment of `host/sim.cpp`. That was the only source I read. Traces are in `traces/`; run them with `traces/run.sh <file>`.
- **Persona:** a 35-year-old parent, not technical, who has just unboxed the device and has no manual. Reads English fluently,
  has no patience for jargon, and sometimes taps a little off target.
- **Dispatch brief (verbatim goals):** from a fresh board each time: (1) "Just me", (2) "Me and my kids", for me and a
  7-year-old with a daily limit, (3) "My kids", for two kids aged 6 and 9 with a daily limit and a grown-up code. After each one, find the settings again from the
  profile picker (change the daily limit, or turn on Wi-Fi). Also try skipping Wi-Fi, Back at every step, a mistyped confirm code,
  No limit, taps just off the buttons, and Set up again. Judge how many screens there are, the plain language, whether the next step is clear, technical feel,
  any mention of data collection, polish on the round glass, dead ends, and whether the kids get the limit I chose. The brief was not revised.

## Paths played

| Path | Screens | Outcome |
| --- | --- | --- |
| Just me, Wi-Fi Not now, name "Dad" | Who, Wi-Fi, Name, Done (4) | Launcher. The gear opens Settings with no code. Wi-Fi joined from Settings > Wifi (open network). Dad played 35 min and was not limited. |
| Me and my kids: Back, re-enter, wrong Wi-Fi password, Not now, "Mom" (typo fixed with `<`), 1 hour, code 1234 with a mismatched repeat, kid "Ben" 7 | 8 + 4 for the kid | Settings > Screen time showed Daily total 60 min and "Play any time". Changed it to 61 and then 70 (hold), and the change was kept. |
| My kids: 30 minutes, code 2580, Nell 9, second kid via + New (asks for the code), "Tmo" (my typo for Tom) 6 | 7 + 4 per kid | Settings showed 30 min. Tmo got "is resting, back in 5 min" after 15 min of play and "played today. Back tomorrow!" at 30 min. |
| No limit, then Lock Settings skipped automatically | Done says "Hold it 5 s to open" | A tap on the gear shows the toast "Grown-ups: hold 5 s". A 5 s hold opens Settings. Screen time shows Limits: off. |
| Set up again (Device 2/2) on the Just-me board, then My kids, 30 min, code | Confirm, Who, ... | Players were kept. Dad stayed unlimited. |
| Interruptions | | Back at every step, reboot at Wi-Fi, reboot after the name, Back into Who after a name. |

Gesture/interruption matrix: tap, offset tap, hold (on the +/- buttons and the gear), Back on every wizard screen, Back mid-scan, wrong Wi-Fi password, wrong grown-up code,
mismatched confirm code, reboot (process restart) at two points. **Gaps:** I did not test drag-off-before-release, power loss during a Wi-Fi join, how the play window
behaves at a real time of day (that needs a clock jump), or a real radio.

## Qualitative assessment

- **Few screens / clear language?** Yes. "Hi! Who will play?" with three plain options needs no explanation. Just me is 4 screens; a family with one kid is
  12 screens including the kid's face and age. Each title asks one question ("Screen time / How long can kids play a day?", "Lock Settings? A 4-digit
  code keeps kids from changing screen time."). The Done screen tells you where Settings live, which is exactly the "how do I get back here" worry.
- **Next step obvious?** Mostly. Dead or unclear spots: the kid-profile "Pick 4 numbers" right after the grown-up code (finding 4),
  and "Codes did not match" quietly starting again from "choose" (P9).
- **Technical feel?** The wizard itself is not technical. Settings is: "Version dev", "Radar home", "Stable / Beta", "Battery 86%, 3.99 V, ~6 h left",
  "Reset usage", "Teens too", "Math quiz", "Demo mode", "ID 0100000000000000" (P5).
- **Data collection?** The wizard never mentions it. Settings > Device 1/2 shows "Usage stats: on" and a device ID. That matches the project's opt-out policy and is
  noted here for completeness (P6).
- **Round-glass polish:** nothing is cut off by the edge, and the buttons are well spaced. Taps in the gaps, or 3 px outside a button, did nothing (screen 13 probes). Small
  issues: the "N-Z" and "Й-Х" key labels touch their key edges, and the wizard changes look partway through: smooth navy question screens, then pixel-art beige name, face and age screens (P1).
- **Kids end up with the limit chosen?** Yes on every completed wizard path (60 min and 30 min seen in Settings and enforced in play; No limit gives Limits: off).
  **No** when the wizard is skipped by "Just me" or broken off by a power cycle: the defaults are 30 min plus a **2 PM to 7:30 PM play window** that the parent never saw or chose (finding 1).
- **Positive case:** the "My kids" path from an empty box took about a minute. Its wording is calm, a wrong Wi-Fi password gets "Try again / Save anyway", and the chosen 30 min was
  enforced in friendly kid language ("Tmo is resting. Back in 5 min. Let a friend play!").
- **First moment of confusion:** the orange **"UA"** key on the very first name keyboard. Tapping it switches to Cyrillic (screen 37). I recovered with "EN".
  **First annoyance:** after a wrong grown-up code I re-typed straight away, the first digit was dropped, and I got "Wrong code" a second time (finding 3).
- **Where the persona would stop:** after "You're all set!", and happy to. They would come back only to change the limit, which they could find in under 3 taps.

## Findings (Blocker > Major > Minor > Polish)

No Blocker or Major. Finding 1 is the closest to Major and needs a coordinator decision.

1. **Minor (borderline Major): unchosen 2 PM to 7:30 PM window + 30 min defaults outside the wizard.**
   Screen: Settings > Screen time. Concern: whether the parent gets the limit they chose.
   Repro A: reset, Just me, Not now, name, OK, Start playing, Back, gear, Screen time: "Limits: on, 30 min, Play 2 PM to 7:30 PM" (08). A kid added later with + New
   (no code is asked on a Just-me board) gets these limits, and any kid can open the gear.
   Repro B: `traces/g6-reboot-mid-setup.txt`. A reboot after the name step drops the wizard, so the screen-time and code steps are never asked (33, 34).
   The completed wizard sets "Play any time" (21, 23), so the two routes disagree.
2. **Minor: "Wifi is busy" is stuck after Back during a scan.** Screen: Connect to Wi-Fi (setup). Concern: recovery.
   Repro: `traces/g2-back-from-wifi-busy.txt`. Who > Me and my kids, Back before the scan ends, Me and my kids again: "Wifi is busy, or set it in Settings later".
   It stays that way after the scan completes, and setup has no Rescan (10). This may be a stub artefact; confirm on a board.
3. **Minor: digits are dropped after "Wrong code. Try again."** Screen: Grown-up code? Concern: feedback/recovery.
   Repro: `traces/g2-wrong-code-dropped-digit.txt`. Enter 9999, then type 1234 within about 1.1 s: only 3 dots appear (20). Taps are ignored for about 1.2 s while the screen already says "Try again".
4. **Minor: an unexplained second code for the kid.** Screen: kid "Pick 4 numbers" (19). Concern: comprehension. Straight after the grown-up code, the parent is asked for 4 more numbers
   with no word that this is the kid's own optional login PIN. "skip" is there but in small type.
5. **Minor: the name prompt says "Your name?" when adding a kid** (17), right after "Add a kid". Concern: comprehension.
6. **Minor: a stray grown-up profile after Back.** Screens 35, 36. Repro: `traces/g7-stray-grownup.txt`. Me and my kids, type "Mom", OK, Back, Back, My kids, ... The picker shows "Mom".
   The profile is created when OK is pressed on the name and is not undone by Back. Back from Screen time also skips past the name, so a typo cannot be fixed that way.
7. **Minor: no way out of Set up again once confirmed.** Screen: Who will play? (32) has no Back. The only exit is finishing the wizard (Add a kid > Back reaches the picker).
8. **Minor: the age picker has no 11** (18): 5-10, then Teen and Adult. The audience is 5-11.
9. **Polish:** the look switches mid-wizard (navy UI type vs pixel beige) (P1). The "UA" key is unexplained and "N-Z" touches its key edges (P2). The 5 s gear hold shows no progress (28) (P3).
   Daily total +/- moves 1 min per tap (22); holding repeats, but nothing shows that (P4). Settings jargon, and "Wi-Fi/Wifi/wifi" spelled three ways. The Settings Wi-Fi list, Updates,
   Games and Radar home screens have no title. Set up again is buried on Device 2/2 (30) (P5). "Usage stats: on" and the board ID on Device 1/2 (09) (P6).
   Players: tapping a row only shows a "No PIN set" toast over the list, and there is no rename for a typo (38) (P7). The password keyboard does not show which network (P8).
   "Codes did not match" restarts at "Choose 4 digits" with no "choose again" wording (15) (P9).

## Automated suite

`make -C apps/porthole playtest` at 18b7745: **118 of 118 pass, 0 UI FAIL, 0 UI WARN** (it includes `d0_setup_just_me`, `d1_setup_family`, `d2_setup_kids`,
`24_wifi_setup`). Log: `traces/make-playtest.log`. Per the brief, I did not read the scenario files.

## Disclosure

After all play and this report's findings were done, writing this file caused the harness to inject `apps/porthole/AGENTS.md` into my context.
No action or finding above was chosen from it. It does say that the age list (5-10, Teen, Adult) was a user decision of 2026-12-09 (finding 8 is
therefore a product question, not a bug), and that the default play window waits on a board's first day (finding 1 then bites from day 2 on, and the
on-screen "Play 2 PM to 7:30 PM" still shows from day 1). A fresh agent must re-verify any first-time comprehension claim made after a fix.

## Iteration history

One pass on 18b7745. No game fixes were made and no retest has been done yet. The findings above are handed to the owner. Re-run the affected traces after any fix.

## Judgment

**Needs another pass (light).** There is no blocker, and every completed wizard path gives the parent the limit they chose, enforced in play. Finding 1 (an unchosen play window
outside the wizard) and findings 3-6 are cheap to fix, and a parent would hit them on the first day.
