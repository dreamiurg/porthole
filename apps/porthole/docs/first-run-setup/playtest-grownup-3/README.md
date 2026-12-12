# First-run setup: grown-up playtest, round 3 (source-free)

## Setup

- Build: branch `claude/project-thread-lru47q`, commit `679acc0`
  ("fix(porthole): setup second round: a Just me board's first kid, Wi-Fi rescan, undo").
  `make -C apps/porthole snap`, then copied to a scratch folder and run from there.
  sha256 of `snap` = `877aa8fc5c07cca3deaf012437e179372edc7e76f242b12ae9ae04d60afe290f`.
- Persona: a non-technical parent, 35, has just unboxed a round touchscreen toy console. No manual.
  Fingers sometimes land off target (I used offsets of up to 3 logical px, plus some misses).
- This is a grown-up persona (the adult-persona exception for adult-only setup). It is emulator
  roleplay, not a test with a real parent or on a physical device.
- Dispatch brief (verbatim goals): (1) set up "Just me"; days later add the 8-year-old from the picker:
  can you choose their screen time and a lock, can the kid then tap your profile to play without
  limits once a code is set, can you find and open Settings again? (2) "Me and my kids" with Wi-Fi:
  press Back while it is scanning, then go forward again: does the list come up after one scan?
  Join a network. (3) "My kids", 1 hour, then Settings > Device > Set up again, go forward to screen
  time, then back all the way out: is the 1 hour unchanged? Also judge the done screen's wording and
  anything confusing, technical or unpolished on the round glass.
- Rules I followed: no source, tests, scenarios, specs or AGENTS.md read. Inputs were only `reset`,
  `tap`, `down/up` (long press), `wait`, `snap`, `reboot` and `sys scan|joinok|joinfail` (stand-ins for
  the radio). I picked every action from the frames I saw. After acting I used `ui`, only to measure
  hit regions and confirm a missing back region. After all play and this README's findings were finished, the harness injected `apps/porthole/AGENTS.md` (the app brief, including the wizard's design notes) into my context. I did not act on it. No finding, severity or play step was changed because of it. Any later first-time comprehension claim needs a fresh agent.
  Note: the tool session restarted once in the middle of Goal 2. The build and commit were checked
  again and were unchanged.
- "Days later" was simulated with `reboot` (no clock jumps).

Every `traces/*.txt` is the exact raw input script behind the screenshots it names. The scripts build
on each other: each one replays from `reset`.

## Paths attempted and outcomes

### Goal 1: "Just me", then add a kid from the picker

| Step | Screenshot | Observed |
| --- | --- | --- |
| Fresh board | g1_01 (after tapping Just me) | "Connect to Wi-Fi", "Looking for wifi...", Not now |
| Not now | g1_02 | Name keyboard "Your name?"; typed MOM (g1_04 in traces) |
| OK | g1_05 | "You're all set!", gear art, "Settings: the gear under the names. Tap it to open." |
| Start playing | g1_06 | Mom's launcher |
| reboot | g1_07 | Picker: Mom, + New, gear |
| + New | g1_08 | "Your name?"; typed ALEX |
| | g1_09, g1_10, g1_11 | Pick a face (dog greyed out: it is taken) / How old are you? / "Pick 4 numbers" with skip |
| skip | g1_12 | **Screen time: 30 minutes / 1 hour / No limit. No back arrow.** |
| 30 minutes | g1_13 | "Lock Settings? A 4-digit code keeps kids from changing screen time." Set a code / Not now |
| Set a code, 2468 twice | g1_14, g1_15, g1_16 | "Choose 4 digits" / "Repeat the code" / done: "Your code opens it." |
| Start playing | g1_19 | Picker: Mom, Alex, + New, gear |
| Kid taps Mom | g1_21 | "Grown-up code?" Mom is protected. |
| Wrong code 1111 | g1_22, g1_23 | "Wrong code. Try again.", boxes cleared. Gentle. |
| Back, tap Alex | g1_24, g1_25 | Alex's launcher |
| Tap gear, code | g1_26, g1_27 | Code prompt, then Settings |
| Mom with right code | g1_28 | Mom's launcher |
| Settings > Screen time | g1_29 | Daily total 30 min (my choice was kept) |
| Second kid after the code is set | g1_34, g1_35 | + New now asks for the Grown-up code first |
| Parent types a code on the kid's "Pick 4 numbers" | g1_30, g1_31 | "Once more!", then the screen time question again |
| Just me board, gear tap | g1_36 | Settings opens with one tap |
| Add a kid, 30 min, Not now | g1_37 | Done: "Hold it 5 s to open." |
| Quick tap on the gear after that | g1_38 | A "For grown-ups" tag is drawn over Mom/Alex and hides Alex's face |

Answers: yes, I could choose the kid's screen time and a lock. Yes, once a code is set, the kid
cannot play as Mom (the code is needed). Yes, Settings can be found (gear) and opened (with the code).

### Goal 2: "Me and my kids", Wi-Fi, Back while scanning

| Step | Screenshot | Observed |
| --- | --- | --- |
| Me and my kids | g2_01 | Looking for wifi... |
| Back during scan | g2_02 | "Who will play?" |
| Me and my kids again | g2_03 | Looking for wifi... |
| One `sys scan` | g2_04, g2_05 | The list shows after that one scan: Home-Network-5G-Up.., Mesh-Node, Library Free WiFi, < Not now >. It stays put 3 s later. |
| Variant: the scan finishes while backed out | g2_06, g2_07, g2_08 | When I came forward again: "Looking for wifi..." for over 5 s. The next scan fills the list. |
| Tap Home-Network | g2_09 | Password keyboard |
| Typed "sunflower" with taps off by up to 3 px | g2_10 (Show) | Typed right: no wrong keys |
| OK, joinfail | g2_11, g2_12 | "Connecting to ...", then "Could not connect ... Wrong password or no signal", Try again / Save anyway |
| OK, joinok | g2_13, g2_14, g2_15 | "Connected to ... Saved", OK. I first missed OK by tapping below it (no response, nothing went wrong) |
| OK, typed DAD | g2_16 | Screen time (this one has a back arrow) |
| 1 hour, Not now | g2_17, g2_18 | Done: "Hold it 5 s to open." + Add a kid |
| Add a kid: SAM, frog, 7, skip | g2_19..g2_23 | Sam's launcher |

Answer: yes, after Back during a scan and then forward, the list came up after one scan. Joined.

### Goal 3: "My kids", 1 hour, Set up again, back out

| Step | Screenshot | Observed |
| --- | --- | --- |
| My kids, Not now, 1 hour, Not now | g3_02 | Done: "Hold it 5 s to open." + Add a kid |
| Add KIM | g3_03, g3_04 | Kim's launcher, then the picker |
| Short `hold` on the gear | g3_05 | "For grown-ups" tag over the Kim row |
| Press the gear for 2.5 s | g3_06 | **Nothing on screen shows the hold is counting** |
| Keep holding to 5.5 s | g3_07, g3_08 | Settings |
| Screen time | g3_09 | Daily total 60 min |
| Device 1/2, Device 2/2 | g3_10, g3_11 | Battery 86%, 3.99 V, ID 0100...; page 2: Set up again |
| Set up again | g3_12 | Confirm text. Cancel is green, Set up again is blue |
| A tap just below the confirm button | g3_13/g3_14 | Missed, no response |
| Confirm | g3_15, g3_16 | "Who will play?" (with a back arrow) |
| My kids, Not now | g3_17, g3_18 | Screen time question. No option is marked as the current choice. |
| Back x5 | g3_19..g3_23 | Wi-Fi > Who will play > Device 2/2 > Settings > picker. A clean exit. |
| Hold gear > Screen time; also after reboot | g3_24, g3_25 | **Daily total 60 min: unchanged** |
| Undo probe: choose 30 min, then back out from Lock | g3_26..g3_30 | Still 60 min. Backing out undoes the choice. |

Answer: yes, 1 hour is unchanged, and it is still unchanged after a reboot.

## Findings (prioritized)

No Blocker or Major.

### Minor

1. **Screen time question has no way back when you add a kid from the picker.**
   Screen: setup_time (the add-a-kid path). Concern: dead screen / consistency. The same screen
   has a back arrow in the "Me and my kids" flow (g2_16) and in Set up again (g3_18). In this path
   `ui` shows only the 3 option regions. A tap at the top does nothing (g1_33). The parent has to
   pick a limit to get out.
   Repro: `traces/g1x.txt` (reset, Just me, Not now, MOM, reboot, + New, ALEX, fox, 8, skip, then tap
   80 12). Screenshots: g1_12.png, g1_32.png, g1_33.png.
2. **Long press on the gear gives no progress feedback.** After 2.5 s of a 5 s hold nothing on screen
   has changed (g3_06). A parent who forgot "5 s" lets go at 2-3 s. A quick tap shows "For
   grown-ups" but does not say to hold. Concern: feedback / comprehension.
   Repro: `traces/g3b.txt`. Screenshots: g3_05.png, g3_06.png, g1_38.png.
3. **The "For grown-ups" tag covers a player row** (it hides the face of Kim or Alex). Concern: overlap.
   Repro: `traces/g1n.txt` (tap the gear on the picker). Screenshots: g1_38.png, g3_05.png.
4. **Two different "4 numbers" screens one after the other when you add a kid.** The kid's "Pick 4
   numbers" (pixel font, 1-9, no 0, no Del, skip) comes right before the grown-up "Lock Settings?
   ... Choose 4 digits" (0-9, Del). A parent can easily think the first one is the lock (I did,
   g1_30/g1_31). The first screen does not say whose code it is or what it does. Concern:
   comprehension. Repro: `traces/g1p.txt`. Screenshots: g1_11.png, g1_13.png, g1_30.png.
5. **Re-setup screen time does not show the current choice.** During Set up again, 30 min / 1 hour /
   No limit look the same. The parent cannot see that 1 hour is already set. Concern: comprehension.
   Repro: `traces/g3i.txt`. Screenshot: g3_18.png.
6. **Wi-Fi password keys are 12x18 logical px** (`ui`, `traces/u1.txt`). My 3 px misses still
   worked, but this is small for an adult's thumb on a 2.1" screen. Concern: target size (adult
   screen; it is not a kid floor violation). Screenshot: g2_09.png.

### Polish

7. Done screen: "Hold it 5 s to open." would read better as "Hold it for 5 seconds" (g2_18, g3_02).
   The three versions ("Tap it to open." / "Your code opens it." / "Hold it 5 s to open.") are
   otherwise clear and short. They fit inside the circle.
8. The Wi-Fi name is spelled three ways: "Wi-Fi" (titles), "wifi" ("Looking for wifi...") and "Wifi"
   (the Settings button). Screenshots: g1_01.png, g1_26/27 (Settings).
9. Set up again confirm: "replace screen time and play hours": a parent does not know what "play
   hours" means. Screenshot: g3_12.png.
10. Technical text for a non-technical parent: "Save anyway" after a failed join (g2_12); Device 1/2
    "3.99 V" and "ID 0100000000000000" (g3_10); "Version dev" (a dev build, expected).
    Screen time settings: "Teens too: off", "Allow 30 min", "Reset usage" have no explanation (g1_29).
11. The battery reads 85% on the picker and 86% on Device 1/2 at the same moment (g3_04 vs g3_10).
12. The "Connecting to" progress is a single small dot (g2_11). It looks stalled or unfinished.
13. Screen time settings: the bottom row's outer corners sit right at the circle edge (`ui`: region
    27,122,52,18 and 81,122,52,18; corner radius ~80.0). Screenshot: g1_29.png.
14. A kid-facing prompt in a grown-up flow: "Add a kid" leads to "Your name?" and "How old are you?".
    That is fine if the kid holds the device; it is slightly odd if the parent is typing.
15. A scan result that arrives while you are backed out of the Wi-Fi screen is not used. Coming
    forward shows "Looking for wifi..." again until the next scan (g2_06..g2_08). On real hardware this
    is fine only if coming forward starts a new scan. The stub cannot show me that: check it on a
    device.

## Positive cases

- Back works on every setup screen except finding 1, and backing out undoes a choice (the undo probe
  kept 60 min). Backing out of Set up again leaves Device 2/2 and the picker intact.
- After the code is set, the parent's profile, + New and the gear all ask for it. A wrong code says
  "Wrong code. Try again." and clears the boxes, with no penalty.
- Wi-Fi: after Back mid-scan, one scan is enough. Typing with imprecise taps was accurate. Show/Hide
  works. The failure screen explains the likely cause.
- Choices survive a reboot.

## Qualitative assessment (grown-up persona)

- Understood without a manual? Mostly yes. "Who will play?" with three plain choices is excellent.
  So is the "Lock Settings?" explanation. The one real confusion: two different 4-digit screens in a
  row (finding 4), and a hold gesture with no feedback (finding 2).
- Where would I stop? I would not give up. I would hesitate at "Pick 4 numbers" (whose code?). If I
  forgot "5 s", I would think the gear is broken after one short tap.
- Tedium: the setup is about 6-8 screens. That is acceptable. Wi-Fi first, before naming, feels
  slightly front-loaded, but "Not now" is clear.
- Polish on the round glass: clean, nothing clipped. The text is readable. The settings pages are
  dense and technical next to the friendly setup.

## Automated suite

`make -C apps/porthole playtest` at 679acc0 (2026-12-09 23:21 UTC): 119 of 119 scenarios pass, UI audit 0 FAIL / 0 WARN, no sanitizer reports. That includes d0_setup_just_me, d1_setup_family, d2_setup_kids and d3_setup_just_me_kid. The audit does not catch finding 1: it checks geometry, not whether a back control exists.

## Judgment

**Ready**, with Minor follow-ups. The three asked goals all pass. No Blocker or Major remains.
Finding 1 (no back on one screen) breaks the "every screen needs a visible way back" rule, but it does
not trap the parent: every choice moves forward and can be changed in Settings. It should still be
fixed.
