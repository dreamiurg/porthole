# First-run setup, Settings and screen time by age

Status: approved by the owner, 2026-12-09 ("good enough, build"), v2 of the design artifact:
https://claude.ai/artifact/AvyDWT1KhzwqSS4ZsL9vzn. Code: `apps/porthole/shell/setup.cpp`, `shell/sysmenu.cpp`,
`shell/shell.cpp`, `shell/profiles.h`.

**One line:** a fresh board asks the grown-up who plays before anything else, screen time holds kids only, and the
grown-ups' menu becomes Settings, opened from a gear on the picker.

## Decisions

- **The answers.** NVS `"sys"/"setup"`, `shell::Setup` (4 bytes: version 1, `who`, `teens`, reserved; `who`: 0 Just
  me, 1 Me and my kids, 2 My kids). A bad version or size reads as missing. A board with profiles and no key is a
  board from before the wizard: it never sees it, plays on as My kids with teens free, and the key is written so at
  boot (so deleting every profile later still opens the kids' name keyboard, as before). A key with a higher version
  (a newer firmware's) is never written over, by the boot or by Teens too; a broken one of ours is rewritten; and a board with profiles never opens the wizard, even when that
  boot write fails.
- **When the wizard shows.** `land()` with no profiles, no `"sys"/"setup"` and not demo mode. The sim's `profile`
  hook (`Shell::createProfile`) bypasses it, so `reset` + `profile` scripts and the web emulator's Guest launcher are
  unchanged.
- **The steps** (each skipped forwards and back where it does not apply): `setup_who` (the root; back only when run
  again from Device 2/3, to Device with the answers, limits and hours put back as they were); Wi-Fi
  (only with a `System`: the menu's own `sys_wifi`/`sys_pass`/`sys_join` with a heading, a line and Not now); the
  grown-up's name (Just me, Me and my kids: the kids' name keyboard; OK makes an Adult profile with a free face and no
  code; skipped while a grown-up's profile exists); `setup_time` (kids: 30 minutes or 1 hour a day in 15-minute
  sessions, or No limit). The play window is saved off at the wizard's first write (the grown-up's profile, the
  time, or Just me's last screen), so hours nobody chose never block a family, even after a wizard cut short;
  `setup_code` (only after a limit: the grown-up code pad, or Not now); `setup_done` (saves the answers, sends
  `setup_finished {who, wifi}`, says where Settings is and how the gear opens it; a write that fails says "Could not
  save" and the button tries again; Start playing opens the grown-up's launcher, Add a kid the kids' own New, not
  behind the code just set, or the picker when kids are already there). The done screen calls the gear "the gear
  under the names": the picker has no title.
- **Just me, then kids** (grown-up retest, 2026-12-09): on a Just me board the New that makes the first kid goes on
  into `setup_time` (its back leaves for the picker with the kid kept and the board still Just me), `setup_code` and `setup_done`, and the board is saved as Me and
  my kids. Screen time is asked when kids start to play, not before.
- **Ages.** The age screen's 10+ is 10, and a third row adds Teen (13) and Adult (18) (`shell::AGE_TEEN`,
  `AGE_ADULT`, `KID_MAX_AGE` = 10). Every game reader already clamps an age. The Teen / Adult row shows only for a
  New no kid reached alone: no limited kid on the board, behind the grown-up code, or Add a kid in the wizard; the
  age asked once of an old profile (age 0) is always 5 to 10 (child playtest, 2026-12-09).
- **Screen time by age.** `Shell::unlimited()`: the session, daily total, play window and rest hold a profile aged
  `KID_MAX_AGE` or under (0, never asked, too), or a teen when Settings > Screen time's "Teens too" is on; never a
  grown-up. Usage still counts. Where kids play and a grown-up code is set, a profile screen time does not hold and
  with no code of its own opens behind the grown-up code (review, 2026-12-09), so a kid out of time cannot open it
  instead; with no code set, the grown-up chose no lock.
- **The picker's gear** replaces the version under the rows (kids' 24x22 button at {68,134}; only with a `System`):
  no kid on the board, a tap opens Settings; a grown-up code set, a tap asks it; kids and no code, a tap shows "For grown-ups"
  (no recipe for kids: the done screen told the grown-up) and a 5 s hold opens Settings. The battery strip's 5 s hold stays.
- **Settings** (`sys_info`): Players, Screen time, the version line, Wifi / Games / Updates, Radar home, Device.
  **Device 1/3**: battery, Clock, Sound, Math quiz, Usage stats, About (`sys_about`: the old Info rows).
  **Device 2/3**: Grown-up code, Remove code, Set up again (`sys_setup_again`: the wizard from who, every profile and save
  kept; its confirmation says the new answers replace screen time and play hours). **Device 3/3** (from main's Admin 3/3, merged 2026-12-12): Demo mode and Race together with their
  explanations. "Admin code" reads "Grown-up code" everywhere a grown-up reads it.

## Deviations from the mockups

- Teen's button is `C_DKWOOD`, not `C_WOOD`: no ink holds 4:1 on `C_WOOD`, which the UI audit fails.
- The wizard's Wi-Fi step pages three networks a screen between arrows beside Not now, and has no Rescan.
- Device has three pages: demo mode and Race together keep their own page and explanations; switching demo on also toasts how to leave.

## Accepted limits (playtests and review, 2026-12-09)

- **No grown-up code, no lock.** With limits on and no code, a kid can still tap a grown-up's profile, make a new
  profile for another session, or hold the gear 5 s. The code is the lock: the wizard offers it right after a limit
  is chosen, and with a code set the child retest could not get past limits, Settings, New or the grown-up's row.
- **Who answers.** On a Just me board with no code, whoever taps New for the first kid answers screen time, a kid
  included. Before that kid exists Settings is open to them anyway.
- **A reboot during a first kid's screen time** leaves the board Just me with the default limits (15/30) and does not
  ask again.
- **A reboot after the grown-up's name** keeps the answers given (they are stored with that profile); the steps
  after it (screen time, code) are not asked again.
- **Set up again** writes its answers over a newer build's record: it is an explicit grown-up choice. Teens too
  does not.
- Not changed here, older behavior: the kids' code pad's quick repeat after its first screen, a forgotten kid code
  has no "ask a grown-up" line, the delete hold's "Grown-up code?" pad does not say Delete, ages stop at 10.
