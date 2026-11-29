# Picker sleep button and battery strip: independent playtest

Date: 2026-11-28. Emulator roleplay by an independent `playtester` agent (no implementation history). This is not a
real-child study and not a physical-device test: the firmware's real sleep/wake (light sleep, panel settle,
wake latency) was not exercised; the sim's "black glass until a touch" stands in for it.

## Build

| | Revision | `build/host/snap` sha256 (first 16) |
| --- | --- | --- |
| First visible pass (superseded) | `5bab44f` / `def0135` | `bc97155ac6685447` |
| Final, every result below | `0ae2d9f` (+ uncommitted docs/uv.lock edits) | `da922a5212bf9b81` |

`0ae2d9f` landed mid-session (sim `reboot` now clears the dark glass; firmware sleeps on a computer's USB too). Every
probe was replayed on the final binary; the outcomes were identical, and every screenshot below comes from it.

## Dispatch brief (verbatim scope)

Independent playtest of the profile picker: the "Who's playing?" title is replaced by a battery icon with a percentage
(a bolt while charging); holding that top strip 5 s still opens Admin. A new navy button with a yellow moon and a "z"
under the rows turns the screen off; the next touch wakes it and is swallowed (it must not pick a profile). The
version label at the bottom is gone. Setup: `reset`, `profile Sam 8`, `profile Kai 6` (also 4 profiles with Ava 7,
Mia 9, and 1 profile), `reboot`; battery `sys battery 3990`, `sys charging 4120`, `sys battery 3720`, `sys nobattery`.
Personas: (a) a 6-7 year old who reads a little, imprecise fingers, curious; (b) a grown-up who wants to put the
device to sleep and to find Admin. Run `ui-check` / `c4_battery`. Do not read the implementation; do not change game code.

Personas as played:

- **(a) Kai, 6.** Reads own name and a few short words, not sentences. Has used the picker before (knows their cat
  face). Taps with a fingertip about 8-10 mm wide (24-30 logical px), often low or off-center, double-taps anything
  that does not answer at once, holds 1-3 s. Curious about any new button; low patience for a screen that "does
  nothing".
- **(b) A parent.** Knows from the brief that Admin is "hold the top 5 s"; wants to put the device down for the night.

## Disclosure

I did not read `shell/` or any implementation file. What I saw beyond plain frames: the `ui` dump on the first picker
frame (hit boxes), `screen`/`debug` lines to read outcomes, the sim's `[sim] sleep` stdout line, the auto-loaded
`apps/porthole/AGENTS.md` (which describes the moon and the 5 s hold in prose, same as the brief), and
`tests/playtests/c4_battery.txt` / `c5_battery_taps.txt`, read after the visible pass. No `dbg`, no stage jumps.

## Paths played

Native 480x480 frames inspected after every action. Scripts: `docs/battery/scripts/sleep-*.txt`; the boundary sweep
and its outcomes: `docs/battery/scripts/sleep-boundary.log`.

1. First look, 2 profiles (`sleep-picker-two.png`).
2. Kid taps the moon, waits, wakes by tapping their own row, then taps it again (`sleep-moon-wake.png`, script `p2`).
3. Wake gestures: press, 1 s hold, 3.5 s hold on a row (the delete hold), drag, tap on the moon again
   (`sleep-wake-gestures.png`, `p3`).
4. Double taps: on dark glass over a row at 40/80/120/200/330 ms gaps (`g*`, `sleep-double-tap-wake.png`); on the lit
   moon; on the dark moon spot (`p7_*`, `p9_*`, `sleep-moon-double-tap.png`).
5. Off-center taps between New and the moon, around the moon's edges, a drag off the moon, a long press on it
   (`boundary.log`).
6. 4 profiles: the bottom row against the moon (`p8_*`, `sleep-mia-moon-edge.png`); battery states; 1 profile
   (`sleep-layouts.png`, `p4`).
7. Grown-up: hold the top 5 s at y = 8/14/22/25/30, a 3 s hold, holding with no battery reading, back from Info
   (`sleep-admin-hold.png`, `p5`, `p6`).
8. Interruptions: dark across a 2 h `skip`, `reboot` (process restart) while dark (`sleep-time-reboot.png`, `p6`).

## Outcomes

| Probe | Result |
| --- | --- |
| Tap moon (80,143) | glass goes black at once (no transition) |
| Single wake tap on a row (40,78) | lit picker, nothing opened. Pass |
| Wake press held 1 s / 3.5 s on a row | picker; no delete bar, no `no_delete`. Pass |
| Wake with a drag across rows | picker. Pass |
| Wake tap on the moon | picker, stays lit. Pass |
| Dark, tap a row, second tap 40-330 ms later | **opens that kid's launcher** (every gap tested) |
| Lit, moon tapped twice 100 ms apart | **sleeps and wakes at once: the button looks dead** |
| Dark, moon spot tapped twice 100 ms apart | **wakes, then sleeps again: the screen "won't turn on"** |
| Taps at y=117..131 between New (ends 116) and moon (starts 132) | nothing. Pass |
| Moon edges: (62,143), (63,133), (97,153) hit; (60,143), (98,143), (80,156) miss | hit box = drawn box |
| Drag off the moon (up or sideways), long press on it | drag cancels; long press sleeps. Pass |
| 4 profiles: tap (65,128) / (65,130) / (65,132) | Mia's launcher / nothing / **sleep** |
| Admin: hold (80,8), (80,14), (80,22) 5.2 s | `sys_info`. (80,25) nothing. 3 s hold: nothing |
| Admin hold with `sys nobattery` (blank strip) | `sys_info` (invisible target) |
| 4 profiles, grown-up holds (80,30) 5.2 s | Sam's row: `no_delete` card after 3 s |
| Back arrow on Info | picker |
| Dark, `skip 7200`, tap | woken in evening tint, nothing opened. Pass |
| `reboot` while dark | lit picker; next tap acts normally. Pass |

## Qualitative assessment

**Can the persona see the goal and the actions?** Yes for the main goal. Without "Who's playing?" Kai still sees a
column of faces with names, including their own cat, and taps it: one tap to the launcher
(`sleep-moon-wake.png` frame 4). The title was a sentence a 6-year-old reads slowly anyway; the faces carry the
screen. The moon with a "z" is a cartoon sleep sign a 6-year-old knows from books; it sits apart from the rows on a
dark navy plate, so it reads as "a different kind of button", not as another kid. The battery number means little to
Kai; a parent reads it at a glance, and 15% turns the outline orange (`sleep-layouts.png`).

**Does Kai tap the moon, and is the dark screen scary?** Yes, out of curiosity, early. The glass goes black with no
fade or moon animation, which for one second reads like "I broke it", but a 6-year-old's instinct is to tap again,
and a single tap brings the picker back exactly as it was. Nothing is lost. A kid will likely play "off, on" a few
times as a toy; that is harmless.

**Where it breaks: double taps.** A 6-year-old double-taps a black screen. Three outcomes follow from one rule
(only the very first touch after waking is ignored, with no grace period after it, and none after sleeping):
on a row, the second tap opens that kid's launcher, and on black glass Kai cannot see whose row it was; on the moon
spot (where the finger already is after putting it to sleep), the second tap puts it back to sleep, so the screen
seems not to turn on; on the lit moon, a double tap sleeps and wakes in one go, so the button seems broken. The shell
already promises "a double tap acts once" (`ui::FreshGate`, 450 ms on every screen change); waking and sleeping skip it.
All three recover (tap again, or the launcher's back arrow), so none is a Blocker, but the dark re-sleep is the exact
"is the dark screen confusing, do they recover" moment the brief asks about, and it fails there.

**Imprecise fingers.** With 1-3 profiles there is a 16 px (5 mm) dead band between New and the moon, so a low tap on
New or a high tap on the moon does nothing, which is safe. With 4 profiles the last row ends at y=129 and the moon
starts at y=132: about 1 mm. Kai aiming at Mia's name but a millimeter low gets a black screen instead
(`sleep-mia-moon-edge.png`). Recoverable, but surprising, and the audit passes it only because its spacing WARN is
under 2 px.

**Grown-up.** The moon is findable and its meaning is clear. Admin: the 5 s hold on the battery works anywhere in the
strip (y 3-24); there is no progress feedback, which is fine for a hidden grown-up gesture. Two frictions: with no
battery reading the strip is blank, so the parent holds an invisible target (it still works); with 4 profiles the
strip's lower edge is 2 px from Sam's row, and a hold slightly low gives the kid-facing "To delete Sam, ask a
grown-up..." card after 3 s (`sleep-admin-hold.png` frame 3), which is confusing for the parent but safe (OK returns).

**Pacing and stopping.** The picker is a gateway, one tap deep; nothing to be bored by. Kai's voluntary stop is the
launcher. The moon is a short novelty, not a reason to linger.

**Recovery and interruptions.** Every case recovered without adult help and without loss. Gesture/interruption matrix:

| | Tested | Result |
| --- | --- | --- |
| Single tap, hold 1 s, hold 3.5 s, drag to wake | yes | swallowed |
| Double tap to wake (row, moon spot) | yes | leaks (finding 1) |
| Double tap on lit moon | yes | sleep+wake (finding 1) |
| Off-center taps, drag off, long press on moon | yes | ok |
| Wall-clock skip while dark | yes (2 h) | ok |
| Process restart while dark | yes (`reboot`) | ok |
| Profiles with a kid PIN, admin code set | **gap** (expected: a leaked double tap lands on a PIN pad) |
| 3 profiles + New | **gap** (layout seen only for 1, 2, 4) |
| Real firmware sleep/wake, wake latency, touch during panel settle | **gap**, emulator only |
| Night tint, brightness Soft | **gap** (evening tint seen) |

## Findings

### Major

- **Screen**: picker (asleep / just woken / just slept)
- **Issue**: Only the first touch after waking is ignored and sleeping has no grace period, so a double tap opens a
  kid's launcher from black glass, re-sleeps the screen at the moon spot, or makes the moon look dead.
- **Concern**: recovery / comprehension / consistency (with `FreshGate`'s "a double tap acts once")
- **Repro**: (1) `docs/battery/scripts/sleep-g_snap.txt`: 2 profiles, `tap 80 143`, `wait 1000`, `down 40 78`,
  `wait 40`, `up`, `wait 40`, `tap 40 78` -> `screen=launcher` (Kai). Same at 200 and 330 ms gaps
  (`sleep-g200.txt`, `sleep-g330.txt`). (2) `sleep-p9_2.txt`: `tap 80 143`, `wait 1000`, `tap 80 143`, `wait 100`,
  `tap 80 143` -> dark again. (3) `sleep-p7_2.txt`: lit, `tap 80 143`, `wait 100`, `tap 80 143` -> lit picker,
  `[sim] sleep` printed.
- **Screenshot**: `apps/porthole/docs/battery/sleep-double-tap-wake.png`, `apps/porthole/docs/battery/sleep-moon-double-tap.png`
- **Suggested fix (owner's call)**: treat waking like a screen change (ignore presses for 450 ms after the wake
  touch), and ignore touches for the same window after the moon's tap before sleeping counts. Proposed regression
  lines for `c6_sleep_wake.txt` once fixed: after sleep, `tap 40 78` / `wait 100` / `tap 40 78` / `wait 450` /
  `expect-screen picker`.

### Minor

- **Screen**: picker, 4 profiles
- **Issue**: The last row (ends y=129) and the moon (starts y=132) are about 1 mm apart; a tap a hair low on Mia
  sleeps the screen.
- **Concern**: spacing / target size (audit passes: its WARN is under 2 px)
- **Repro**: `docs/battery/scripts/sleep-p8_65_128.txt` (Mia's launcher) vs `sleep-p8_65_132.txt` (sleep)
- **Screenshot**: `apps/porthole/docs/battery/sleep-mia-moon-edge.png`

- **Screen**: picker, 4 profiles (grown-up)
- **Issue**: The 5 s Admin strip's bottom (y=24) is 2 px above Sam's row; a parent's hold slightly low opens the
  kid's `no_delete` card after 3 s instead of Admin.
- **Concern**: spacing / comprehension (adult)
- **Repro**: `sleep-p5.txt`: 4 profiles, `down 80 30`, `wait 3500`, `up` -> `screen=no_delete`
- **Screenshot**: `apps/porthole/docs/battery/sleep-admin-hold.png` (frame 3)

### Nit

- **Screen**: picker, `sys nobattery`
- **Issue**: With no reading the top strip is blank but still the Admin target; the parent holds empty sky.
- **Concern**: comprehension (adult)
- **Repro**: `sleep-boundary.log`, line `sys nobattery;...down 80 14;wait 5200;up` -> `sys_info`
- **Screenshot**: `apps/porthole/docs/battery/sleep-layouts.png` (frame 5)

- **Screen**: picker -> dark
- **Issue**: Sleep is an instant cut to black with no moon/fade cue; one beat of "did I break it?" for a 6-year-old.
- **Concern**: feedback
- **Repro**: `sleep-p2.txt`
- **Screenshot**: `apps/porthole/docs/battery/sleep-moon-wake.png`

- **Screen**: picker vs launcher
- **Issue**: A crescent moon means "sleep" on the picker and is half of the "Auto" brightness icon on the launcher
  next to the kid's name.
- **Concern**: consistency
- **Repro**: `sleep-p2.txt`, frames 3-4
- **Screenshot**: `apps/porthole/docs/battery/sleep-moon-wake.png`

## Automated suite

`make -C apps/porthole playtest` at `0ae2d9f`: 110 of 110 pass, 0 UI FAIL, 0 UI WARN. With the new
`tests/playtests/c6_sleep_wake.txt` (single wake swallowed incl. a 3.5 s row hold and a drag, the New/moon dead band,
drag-off cancel, 4-profile bottom row): `python3 tools/playtest.py` 111 of 111 pass, 0 FAIL / 0 WARN. `c4_battery`
13 checks and `c5_battery_taps` 9 checks pass; their `ui-check`s show no clipping of the battery label (100% plus
bolt included) or the moon against the round glass. `c4`'s wake check cannot tell dark from lit (screen is `picker`
either way) and has no double-tap case; `c6` has the same limit.

## Iteration history

- Round 1 (`5bab44f`/`def0135`, `bc97155a`): visible pass and probes.
- `0ae2d9f` landed mid-session (sim reboot clears dark; firmware USB sleep). Round 1 replayed in full on
  `da922a52`: identical outcomes. No game fixes requested yet; no brief changes.

## Verdict

**Needs another pass.** Kai understands the picker without its title and recovers from a single moon tap with nothing
lost; the grown-up finds the moon and the Admin hold. The double-tap leak/re-sleep (Major) breaks the brief's
"next touch is swallowed" intent the way a 6-year-old actually touches a black screen. After a fix, replay
`sleep-p7_*`, `sleep-p9_*`, `sleep-g*` and `c6`, and decide on the 4-profile spacing.

## Suggested brief improvements

- Say that "the next touch" includes a double tap and a repeated tap at the same spot, and ask for both explicitly.
- Name 3 profiles + New and a kid PIN / admin code as required layouts.
- Ask for a way to assert dark in a scenario (`debug` key for the sim's dark glass), so regression tests can check it.

## Resolutions (2026-11-28, after this pass)

- **Major, double taps:** fixed. `WakeGate` (`os/input.h`) swallows the waking touch and any touch that starts within
  450 ms after it, or after the sleep tap; each swallowed touch restarts the window when it lifts. Regression lines are
  in `tests/playtests/c6_sleep_wake.txt` (double tap on black glass, double tap on the sleep target), which now checks
  the glass with `expect dark=` (the sim's `debug` prints `[sim dark=]`, as this report asked).
- **Minor, the last row 1 mm above the moon:** gone with the moon. The user found the button too big; a short tap on
  the battery strip now sleeps the board, a 5 s hold there opens Admin, and the version is back under the rows.
- **Minor, a low Admin hold reaching Sam's row:** kept: the strip is where it was before this change (44,5 72x22, 2 px
  above the first row), and the card that shows says to ask a grown-up, which is harmless.
- **Nits:** the instant cut to black is kept (it is what sleep is); no battery reading leaves an invisible strip, as
  the Admin hold always was.

## Retest 2 (battery strip sleeps; moon removed)

### Build and change under test

| | Revision | `build/host/snap` sha256 (first 16) |
| --- | --- | --- |
| Retest 2 | `67b2173`; `d1c0b3c` landed during the retest (one line in `firmware/main.cpp`, no sim/shell change; the snap hash did not change) | `a25b7e495e530120` |

The change as the coordinator described it: the moon button is gone. A **short tap** on the battery strip at the top
sleeps the board. A 5 s hold there still opens Admin, and a press held past about 0.6 s and then let go does nothing.
The version label is back under the rows. A 450 ms `WakeGate` follows the waking touch and the sleep tap, and each
swallowed touch restarts it on lift. The sim's `debug` prints `[sim dark=0|1]`.

Retest brief additions: the same two personas, plus three questions. Does a kid tap the battery by accident, whether out
of curiosity or while aiming for Sam's row with 4 profiles, and is the result OK? Can a grown-up who knows "tap the
battery to sleep" do it reliably? How do double taps behave at various gaps? Replay `sleep-g*`, `p7` and `p9` against
the new target.

Disclosure: I am the same agent as round 1, and the coordinator described the new gesture, so this is not a fresh
first-time-comprehension pass for the grown-up's "how do I sleep it" question. I did not read any implementation.
I read `c5_battery_taps.txt` and `c6_sleep_wake.txt` (rewritten by the owner) after the probes below. I used `ui`,
`screen` and `debug` (`dark=`) to read the outcomes.

Scripts and logs are in `docs/battery/scripts/`: `sleep2-r*.txt` and `sleep2-{boundary,press,double,back}.log`.

### Outcomes

| Probe | Result |
| --- | --- |
| Tap anywhere on the strip x 44..115, y 5..26 (2 or 4 kids, at 75%, charging, low, or no reading) | dark |
| Tap at x 40 or 116, or at y 28 | nothing |
| Press lengths of 40-560 ms on (80,14) | dark every time. A press of 590 ms, 700 ms or 3 s, then let go, does nothing. A 5.2 s hold opens `sys_info` |
| Drag from the strip onto a row, or from a row onto the strip | nothing |
| Dark, wake press on a row, second tap 40/120/200/330 ms after the lift | swallowed, stays on the picker (old `sleep-g*`: **fixed**) |
| Same, with the second tap 440/460/600 ms after the lift | opens that kid (a deliberate tap) |
| Dark, double tap on the strip, 40-330 ms apart | wakes and stays lit (old `p9`: **fixed**) |
| Dark, the same two taps 440+ ms apart | wakes, then sleeps again (deliberate) |
| Lit, double tap on the strip, 40-330 ms apart | stays dark (old `p7`: **fixed**) |
| Sleep tap, then a row tapped 40-330 ms later | stays dark, nothing opens |
| Dark, 4 taps on a row 300 ms apart | all swallowed, lit picker |
| Dark, wake press held 3.5 s on a row | picker, no delete |
| Dark, 5.2 s hold on the strip | wakes only, no Admin (the grown-up has to hold again) |
| **Launcher back arrow (64..96, -4..28), then the same spot again 500/700 ms later** | **dark**. At 200/400 ms: picker (FreshGate) |
| **4 kids: tap at (80,26), 1 px above the strip's bottom and 3 px above Sam's row** | **dark**. (80,30) opens Sam |
| 4 kids: grown-up holds (80,30) for 5.2 s | `no_delete` card (unchanged) |

### Personas

**Kai, 6.** The picker reads the same as before: faces and names, then tap your own. Kai's ordinary goal of reaching
the launcher still takes one tap. The battery is a small picture with a number that does not look like a button.
Kai might poke it once out of curiosity, and the glass goes black. Unlike the moon, nothing told Kai that this means
"sleep", and at 15% the icon is an orange, almost empty outline (`sleep2-states.png`). A 6-year-old may well conclude
the battery ran out. One tap brings everything back and nothing is lost; the wake is swallowed even when Kai
double-taps (`sleep2-wake.png`). The double-tap problems from round 1 are gone at every gap a kid would produce.
Removing the moon also removed the round-1 Mia/moon mis-tap at the bottom.

Two new accidental paths:
- **The back arrow.** Every way back to the picker uses the orange back arrow at the top, and the launcher's arrow
  sits exactly over the sleep strip. A kid mashing "back" to get out, or tapping it again because they are unsure,
  half a second or more after the picker appears, turns the screen off (`sleep2-back-arrow.png`).
- **The strip's hidden lower edge.** With 4 kids, the strip's hit area reaches about 7 px below the drawn icon, to
  3 px above Sam's row. A tap aimed at the top edge of Sam's row sleeps the screen (`sleep2-sam-edge.png`).

Both recover with one tap, and both are less likely than the round-1 double tap, which fired on every double tap on
black glass.

**Grown-up.** A grown-up who knows "tap the battery" gets a reliable sleep: anywhere on a 72x22 strip (24 x 7 mm),
with any ordinary press up to about 0.55 s, at every charge state, including no reading. Holding for Admin is
unchanged. A press of 0.6-5 s does nothing and gives no feedback, which is fine for a hidden gesture. Nothing on the
screen tells a grown-up who has not been told that the battery sleeps the board, so this relies on the README or
word of mouth.

### Retest 2 findings

**Round-1 Major: fixed.** I replayed it at 40-330 ms gaps on a row, on the strip while dark and on the strip while lit.
Evidence: `sleep2-wake.png`, `scripts/sleep2-double.log`.

**Round-1 Minor (Mia/moon): resolved** by removing the moon.

**Minor (new).**
- **Screen**: picker, reached from the launcher (and any screen whose back arrow returns to the picker).
- **Issue**: The back arrow sits on the same spot as the sleep strip. A second "back" tap 0.45 s or more after the
  picker appears turns the screen off.
- **Concern**: consistency / recovery.
- **Repro**: `scripts/sleep2-r_back.txt`. With 2 profiles: `tap 40 55`, `wait 800`, `tap 80 19`, `wait 500`,
  `tap 80 19` gives `dark=1`. `sleep2-back.log` covers gaps of 200/400/500/700 ms.
- **Screenshot**: `apps/porthole/docs/battery/sleep2-back-arrow.png`.
- **Suggestion (owner's call)**: ignore a sleep tap until the picker has been up for about 1-1.5 s, or until a press
  that began on the picker itself.

**Minor.**
- **Screen**: picker, 4 profiles.
- **Issue**: The strip's hit box (y 5..26) extends about 7 px below the drawn icon, to within 3 px of Sam's row. A
  tap a hair high on Sam sleeps the screen.
- **Concern**: spacing.
- **Repro**: `scripts/sleep2-r_edge.txt`. `tap 80 26` gives dark; `tap 80 30` opens Sam's launcher.
- **Screenshot**: `apps/porthole/docs/battery/sleep2-sam-edge.png`.

**Minor (carried over).**
- **Screen**: picker, 4 profiles (grown-up).
- **Issue**: A 5 s hold slightly below the strip lands on Sam's row and shows the kid's `no_delete` card.
- **Concern**: spacing (adult).
- **Repro**: 4 profiles, `down 80 30`, `wait 5200`, `up` gives `screen=no_delete`.
- **Screenshot**: `apps/porthole/docs/battery/sleep-admin-hold.png`, frame 3 (this behavior did not change).

**Nits.**
- Nothing shows that the battery sleeps the board. A kid at a low charge may read the blackout as "the battery died".
  See `sleep2-states.png`.
- With no reading, the strip is invisible but still sleeps the board and opens Admin. See `sleep2-states.png`,
  frame 4.
- A 5 s hold on black glass only wakes the board; Admin needs a second hold.
- The version label ("dev") is back at the bottom. It is not tappable, the audit found no contrast or clipping issue,
  and it means nothing to a kid. Neutral.

### Automated suite (Retest 2)

`make -C apps/porthole playtest` at `d1c0b3c`, snap `a25b7e495e530120`: 111 of 111 scenarios pass, 0 UI FAIL and
0 UI WARN. `c4_battery` ran 14 checks, `c5_battery_taps` 16 and `c6_sleep_wake` 15. The rewritten `c5` and `c6` now
assert `dark=`, and they cover the double tap on black glass, the double tap on the strip, a 1.5 s and a 3 s press
let go, and a row tapped right after a sleep tap. Neither covers the back-arrow-then-strip path or the 4-profile
strip/Sam edge. Proposed lines for `c6`, once the owner decides the intended behavior: `tap 40 55`, `wait 800`,
`tap 80 19`, `wait 500`, `tap 80 19`, `wait 600`, `expect dark=0`.

### Gaps (unchanged)

- Profiles with a kid PIN or an admin code set.
- The night tint.
- Real hardware wake timing: `d1c0b3c` changes the firmware's wake window, and this sim cannot see that change.

### Retest 2 verdict

**Ready, with two Minor deferrals the coordinator must accept or fix.** The round-1 Major is fixed at every gap a
child produces. The picker still reads without a title, and a sleep is always undone by one tap with nothing lost.
The remaining Minors (a back arrow over the sleep strip, and the strip's lower edge 1 mm from Sam's row with 4 kids)
cause a surprise blackout, not a loss, and recover in one tap. For the back-arrow path, a short "picker settled" delay
before a sleep tap counts would be a cheap fix, and I recommend it. This is emulator roleplay only, with no real
child and no physical board.

## Resolutions after retest 2

- **Back arrow over the strip:** fixed. A tap on the strip sleeps only after the picker has been up 1 s
  (`SLEEP_TAP_AFTER_MS`, `shell/sysmenu.cpp`); `c6_sleep_wake.txt` replays back, then a second tap 0.5 s later.
- **Strip reaching below the icon, and a low Admin hold reaching Sam's row:** kept. The strip is the Admin hold box it
  has always been; a tap at its bottom edge sleeps, a tap 4 px lower opens Sam, and either is undone by one tap.
- **Nits:** kept: the gesture is for grown-ups who know it (the README says so), and Admin needs the screen lit.
