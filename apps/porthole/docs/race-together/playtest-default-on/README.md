# Race together on by default: black-box playtest

Emulator roleplay by an independent playtester agent, 2026-12-17. Not a study with real children or a physical-device
test: the radio was the simulator's UDP stand-in on one computer.

## Build

- Tree: `9f77d04b7865253076b3633fb93a8077e7fe2df8` + dirty working tree.
- Played executable: a copy of `build/host/snap`, sha256 `f455df004c00bf644d27df341af4d3efa86e00a83aaeda878ab4798652aa201f`.
- Update-path check: `snap` built from clean `9f77d04` (no change) made the "before" saves.
- The working tree changed during the session (12 modified files at the start, 15 when `make playtest` ran); the
  automated suite ran a rebuilt `snap` (sha256 `1e4e42f6...`). The black-box frames below are from the copied
  `f455df00...` executable.

## Dispatch brief (exact, as received)

> Independent black-box playtest for a small Porthole change. What changed (player-visible): "Race together" (play
> Rally with boards nearby over a short-range radio) is now ON by default on a fresh board. Settings > Device 3/3 keeps
> a switch "Race together: on/off" as the grown-up's off switch, with a new caption under it saying what goes out. Kid
> news gets one new entry "Race 3 friends!" for Rally. Nothing about the race itself changed.
>
> Pass 1, persona: a 7-year-old who reads simple words, has played Rally alone before, imprecise fingers. On a fresh
> board: pick yourself, look for news, open Rally from the launcher. (a) Alone: the track cards should look like a
> normal solo board. (b) With a friend: a second fresh sim with its own kid also opens Rally's track cards; check the
> first board shows the friend's face and a "Race!" pill, tap in, and play into a race together far enough to see it
> works, then get back home. Also judge the Kid news card ("New for <name>!") if it appears.
>
> Pass 2, persona: a parent setting up the board, reasonably tech-comfortable, privacy-minded. Get to Settings, Device,
> page 3/3. Is it clear Race together is on and how to turn it off? Does the caption answer what is shared and with
> whom? Is all text inside the round glass and readable? Turn it off, reboot, confirm Rally then shows no friends/Race!
> even with a second board on its cards, and turn it back on.

Personas (invented): **Pip**, 7, reads short words, has raced Rally alone, taps a bit off-center and sometimes twice;
friend **Juno**, 8, on a second board. **Kit**, 7, a kid who already had a profile before the update.
**Robin**, a parent who is comfortable with tech and cares about privacy.

## Setup and inputs

Each sim ran `snap --serve --fresh` in its own directory. Fixtures: `profile NAME AGE`. Ticks were sent to both sims in
step so they heard each other. All choices came from visible frames. Taps in logical px.

1. Board A: `profile Pip 7`, `reboot`, tap Pip (50,71) on the picker. No news; a kid made after the update has
   nothing new, as the app brief says. Launcher arrow (98,132), Rally tile (40,100): normal solo cards
   ([a04_rally.png](a04_rally.png)); unchanged after 6 s.
2. Board B: `profile Juno 8`, arrow, Rally. After 3 s both boards show the friend's face and a green **Race!** pill
   instead of the RALLY title ([a06_friend.png](a06_friend.png)).
3. Pip taps off-center (96,27): **In!** with own face plus a greyed one ([a07_in.png](a07_in.png)). Juno double-taps
   (70,22): **In! Go in 5**, two faces ([b03_in.png](b03_in.png)); the double tap did not undo it.
4. Countdown runs out and both go to "Hold like a wheel". Pip taps Go (104,122): "Waiting for Juno..." with ok/...
   under the faces ([a11_go1.png](a11_go1.png)). Juno taps Go: countdown, then a race together with the friend's face
   over the rival car ([a12_race.png](a12_race.png), [b06_race.png](b06_race.png)).
5. Pip holds "II Hold" for 1.5 s, then taps Home, then Yes, and is back on the launcher. Juno's screen says "Pip left.
   Keep racing!" ([b08_friendleft.png](b08_friendleft.png)).
6. Update path: the old build made kid Kit; the new build then booted on that save. Picking Kit shows "New for Kit!"
   with exactly one card, Rally's car and "Race 3 friends!" ([u02_news.png](u02_news.png)). OK leads to a red dot on
   the page arrow ([u03_launch.png](u03_launch.png)), then on the Rally tile ([u04_page2.png](u04_page2.png)), then on
   the Race! pill once a friend's board is there ([u06_friend.png](u06_friend.png)); tapping in clears it. Race
   together was on for this updated board too.
7. Parent: from Rally, Home, then the launcher's back arrow to the picker. A tap on the gear only shows "For
   grown-ups"; holding it 5.5 s opens Settings. Then Device, ">" twice. Device 3/3 shows **Race together: on** on a
   light-blue button with the caption ([p05_dev3.png](p05_dev3.png)). A tap at the button's lower-right edge (124,120)
   turns it **off** on a grey button ([p06_off.png](p06_off.png)).
8. `reboot`, pick Juno, open Rally next to board Kit on its cards: neither board shows the other
   ([p07_off_rally.png](p07_off_rally.png)). Turned back on through the same path; Rally shows Race! again without a
   reboot ([p10_on_rally.png](p10_on_rally.png)).
9. Updated board with the switch turned off before the kid picked themselves: Kit still gets "Race 3 friends!"
   ([q02_news_off.png](q02_news_off.png)). The tile dot clears when Rally is opened.

## Findings

No Blocker or Major.

- **Minor, comprehension. Screen: news, then Rally's cards.** The "Race 3 friends!" card and its dots lead to
  Rally's cards, which look exactly like a solo board until a second Porthole is near with Rally open. Nothing tells
  a kid with one board how to get the promised race, and "3 friends" may read as "you need three". Repro: step 6
  without board B. Screenshots: [u02_news.png](u02_news.png), [a04_rally.png](a04_rally.png).
- **Minor, consistency. Screen: news.** With Race together turned off by a grown-up, the kid still gets "Race 3
  friends!" and a dot to Rally, where it cannot happen. Repro: step 9. Screenshot: [q02_news_off.png](q02_news_off.png).
- **Minor, comprehension (parent). Screen: Device 3/3.** The caption says what goes out (name, avatar), by what
  (radio) and where (boards nearby, not the internet), which mostly answers the question. It does not say:
  - when it is sent: only while Rally's cards, a race, or Tangle together is open;
  - that "boards nearby" means any Porthole in range, strangers' too, and that the broadcast is unencrypted;
  - that the switch also covers Tangle.

  When the switch is off, the caption still reads "Sends ..." in the present tense. Screenshots:
  [p05_dev3.png](p05_dev3.png), [p06_off.png](p06_off.png).
- **Not a finding, target size. Screen: Device 3/3.** The `ui` dump gives the "<" page button a 20x18 hit region and
  each switch 100x18. That meets the 18 px floor `apps/porthole/AGENTS.md` sets for grown-up menu screens (`GROWN_UPS`,
  which includes `sys_admin`), so `make playtest` correctly reports no WARN.
- **Nit, comprehension. Screen: Rally's cards.** The pill shows only a face, and two kids on the default avatar look
  the same, so Pip sees "his own" dog. The name only appears on the grip screen ("Waiting for Juno..."). Screenshot:
  [a06_friend.png](a06_friend.png).
- **Nit, layout. Screen: Device 3/3.** "For a table of strangers" sits right under the page title and could read as a
  heading for the whole page, Race together included.
- **Observation, recovery (pre-existing).** Tapping **In!** a second time does not step out; the kid leaves with Home
  or waits for the party to lapse ([u08_in.png](u08_in.png)).
- **Observation, environment.** Another agent's concurrent automated sims on the same machine appeared as extra faces
  on board Kit's pill ([u06_friend.png](u06_friend.png)) and dropped off when those runs ended. This matches the
  design (any board in range joins), so it is not a defect. It shows what a parent should expect in a room of boards.

All text was inside the circle. The tightest line is "never the internet." at y 143-151, x 47-113, with about 4 px to
spare. Contrast was light grey C6C3C6 on navy 182852.

## Verdicts

- **Pip (7):** The solo cards are unchanged and calm. With a friend, the face and green Race! pill are the most
  attractive thing on screen, so a tap is natural. In!, the countdown "Go in N", "Waiting for Juno..." and the friend's
  face in the race all say what is happening. Pip would stay to finish the race; he did not get bored. The weak point
  is the news card when no friend's board is around: he would open Rally, see nothing new, and give up on it.
- **Robin (parent):** The switch is easy to find, its state is clear (on is light blue, off is grey) and the change
  applies straight away and survives a reboot. The caption answers "what" and "with whom", not "when" or "with any
  board in range". A privacy-minded parent would want those two facts. Acceptable as is, with the wording finding
  above.

## Automated suite

`make -C apps/porthole playtest`: 129 of 129 scenarios pass, 0 UI FAIL, 0 UI WARN (`build/playtest/report.md`, read
in full; the pixel-art notes there are report-only and outside this change). `d5_race_together` passes 18 checks.

## Gaps

- Rally never reached a natural finish together; I left at about lap 1. Results together were not covered.
- No three- or four-board party, no physical radio, no real children.
- The process-restart check used the sim's `reboot`, not killing the process.
- No fix iterations; I changed no code.
- Disclosure: before play I read `tools/together.py`, which names Rally's Race!/Go tap points. I also saw two caption
  lines in a `git diff` and read `news.toml` and the Kid news section of `AGENTS.md` to learn when news shows.

## Resolutions (implementer, same day)

- Finding 1 (comprehension, "3 friends" may read as "you need three"): the new entry's text is now "Race your friends!". Checked on the final build with a kid made on the previous build: one card, "Race your friends!" with Rally's car.
- Finding 2 (news shown while a grown-up has the switch off): not changed here. It reaches only boards where a grown-up turned Race together off on purpose, and hiding news by a setting would be a new rule in the shared Kid news code; raised with the Rally lead as a follow-up.
- Finding 3 (caption leaves out when it sends, that any board in range can read it, and Tangle): not changed. The caption has three lines inside the glass; the full rule stays in the root `AGENTS.md` rule 4. Raised as a follow-up.
- Nits 4 and 5: unchanged, outside this change.
