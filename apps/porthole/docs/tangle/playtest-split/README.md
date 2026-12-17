# Tangle together: a board that drops out and comes back (independent black-box playtest)

Date: 2026-12-17. Emulator only (three `snap --serve` sims linked over UDP on one computer). Not physical boards, not a real
radio, not real players.

## Persona and brief

- **Persona:** "Rena", an invented grown-up in her 30s who plays casual phone games. She reads English fine and is not
  technical. It is her first time playing Tangle together with two friends in a living room where the radio is patchy.
  Rena watches all three boards: her own and her friends' (the fixture's `sam`, `oki` and `kai`; `kai` is the board
  that drops out).
- **Dispatch brief (verbatim summary):** a black-box playtest of Tangle played together on several boards. Do not read
  game or party source. A board that loses the others for a few seconds plays on alone with bots. When it hears them
  again, it should rejoin their match: its solo round is dropped, it shows the party's standings on the next page
  between rounds, and it joins the party's next round. Every board should end with the same scores and winner. The
  radio cut is a disclosed fixture (`apart 1` / `apart 0`, like walking out of range), not a game action. Judge whether
  it is clear what happened and what the score is, and whether anything flickers, stalls or contradicts another board
  (names, scores, who won, a vanishing round, a wrong "LEFT" notice). Check that the final Win page is the same on
  every board. Give a verdict: acceptable, or needs a fix.
- **Build:** working tree `8e42ad2-dirty`. `build/host/snap` sha256 was `9f8b3d1f...c99c` at first. `make playtest` then
  rebuilt it to `b0b67067...c043`. Both repros below were replayed on the rebuilt binary, and their frames are
  byte-identical to the first build's.
- **Disclosure:** I read no game or party source. I read `tools/together.py` (the fixture driver) to copy how it drives
  the sims and to see when it takes its shots. Its comments mention design facts such as "the last goes Home there".

## Setup and paths played

1. `python3 tools/together.py OUT --game tangle --players 3 --apart`, run 3 times. Each run exited 0 with matching
   scores.
2. `--players 2 --apart`, run 2 times. Both exited 0.
3. `--chaos bursty:5 --players 3`, and that plus `--apart`. Both exited 0.
4. `watch.py` (in this folder) is my own driver, built on together.py's `TangleSim`. Every board holds straight. Kai's
   board goes `apart 1` at a chosen moment for a chosen time, then `apart 0`. Every 500 ms each board takes a snap and
   reports `do screen`. Optionally Kai taps the stalled card, and all three tap AGAIN at the end. Cases:
   - 6 s cut during round 2 play (`play 6`)
   - 6 s cut on the round-over card (`over 6`, which is what the fixture does)
   - 15 s cut during round 2 play (`play 15`), with and without Kai tapping the card, and with a rematch afterwards
   - 15 s cut during round 1 play (`early 15`)
   - 6 s cut on the Win page (`win 6`): nothing visible changed, and the Win page stayed the same.
5. A failed attempt, kept on record: my first `watch.py` run gave every board all three profiles. As a result every
   name read KAI. The run was discarded as a fixture error, not a game finding. A second failed attempt ran three
   experiments at once. Nine sims then shared one UDP room and never left the lobby. It was rerun one at a time.

Inputs were only taps, ticks and the apart fixture. No other `dbg` command was used, apart from the `dbg together`
switch the fixture itself sets.

## What works (first-play evidence)

- **Final scores and winner agree on every board** in every run: 3 fixture runs, 2 two-player runs, chaos, chaos with
  apart, and all 5 of my timing cases. See `01-fixture-3p.png` and `08-consistent-wins.png`. The old problem, where a
  board ended with its own winner, did not happen once.
- When the board drops out during play, or for a short cut on the card, Kai is back in a shared round within one round.
  From then on all three arenas show the same trails, and the SAM / OKI / KAI labels come back (`02-ghost-round.png`,
  bottom row of the 6 s case; rounds after it in `w2`).
- On the other boards, "KAI LEFT  A BOT PLAYS" is accurate while Kai is out of range, and it goes away.
- A rematch after a long cut works, and all three boards start the same round (`05-win-names.png`, bottom row).
- A cut on the Win page changes nothing.

## Findings, ranked by how much they would bother Rena

### 1. Major: after a long cut, the boards show different names on the Win page, and Kai's rematch line names "CYAN"
- **Screen:** `tangle_win`
- **Concern:** consistency / comprehension
- **Repro:** `python3 watch.py OUT play 15 26` with `AGAIN=1`. That is a 15 s cut during round 2, and the match ends
  before Kai is back in a round.
- **What it shows:** the scores agree (4 / 2 / 8 / 10), but the names do not.
  - Sam's board: YOU, OKI, **LIME**, AMBER.
  - Oki's board: SAM, YOU, **LIME**, AMBER.
  - Kai's board: **CYAN, PINK**, YOU, AMBER.
  - After AGAIN, Kai's board says "WAITING FOR **CYAN**".
  - Sam's board says only "OKI WANTS AGAIN", although Kai tapped too.
- **Rena's view:** "Who is Cyan? Did my friend get replaced? And Lime came third with 8, is that me?" The rematch puts
  the right names back.
- **Screenshot:** `05-win-names.png` (top row)

### 2. Major: Kai's board waits 20+ s on a frozen, stale round card
- **Screen:** `tangle_over`
- **Concern:** dead screen / feedback / pacing
- **Repro:** the same 15 s cut (`play 15`). Kai comes back just after the party's next countdown has started.
- **What it shows:** Kai's board sits on "AMBER TAKES IT / 1 FOR YOU / FIRST TO 10" for about 21.5 s. The frames are
  pixel-identical from t=34.0 s to t=54.5 s, and taps on the card do nothing (`w_tap15`).
  - Meanwhile Sam's and Oki's boards play a long round of bots only, and Lime (Kai's bot) takes it.
  - The card's headline is from Kai's dropped solo round, but its score row shows the party's numbers.
  - The labels SAM and OKI are missing from the card's score row.
  - Nothing says "waiting for the others' round".
- **Rena's view:** she would think the board had frozen, and would tap Home or reboot it.
- **Screenshot:** `04-frozen-wait.png`. Tiles 1-2 are Kai's board 20 s apart, with the same card. Tile 3 is Sam's
  board at the same time. Tile 4 is the party's "LIME TAKES IT".

### 3. Major: right after coming back, Kai plays a "ghost" round that doesn't count, and is credited with a round he saw himself lose
- **Screen:** `tangle_play` / `tangle_over`
- **Concern:** comprehension / consistency / meaningful choice
- **Repro:** `python3 watch.py OUT play 6 18` (a 6 s cut during round 2 play; the heal lands during the countdown).
- **What it shows:**
  - In the next round, Sam's and Oki's arenas match each other.
  - Kai's arena is different: his own lime trail goes straight into the wall and the screen says OUT, while cyan and
    pink curve like bots.
  - On the party's boards, Kai's lime is bot-driven (no KAI label), curves, and wins: "LIME TAKES IT".
  - Kai's board never shows a round-over card for that round. It stays on the arena with OUT.
  - Kai's score jumps 2 -> 5, for a round he saw himself crash in.
  - His tilt in that round mattered to nobody.
- **Rena's view:** "I crashed but got 3 points?" In a close match, a bot playing for Kai could decide the winner, while
  Kai thinks he is playing.
- **Screenshot:** `02-ghost-round.png`. Columns are Sam, Oki, Kai; rows are t=27 s, 29 s, 31 s.

### 4. Minor: the "LEFT" notice on the out-of-range board names the wrong person, and only one person
- **Screen:** `tangle_play`
- **Concern:** comprehension
- **Repro:** any cut while the match is playing, for example `play 6`.
- **What it shows:** Kai is the one who walked away. His board says "OKI LEFT  A BOT PLAYS" and nothing about Sam,
  whose label also disappears silently. The notice stays through the next countdown. Meanwhile Sam's board correctly
  says "KAI LEFT".
- **Rena's view:** Kai would look across the room at Oki, who is still playing. Something like "Can't hear the others,
  playing on with bots" would be true.
- **Screenshot:** `03-left-notice.png` (Kai, Sam, Kai at the countdown)

### 5. Minor: the "standings page" mixes the solo round's headline with the party's live scores, and the scores change underneath it
- **Screen:** `tangle_over`
- **Concern:** comprehension / feedback
- **Repro:** `python3 watch.py OUT early 15 60`
- **What it shows:**
  - Kai's solo board shows 0 3 1 2.
  - On heal, Kai's card shows "AMBER TAKES IT / 1 FOR YOU" (the solo round's result) over the party's 2 3 1 6.
  - 1.5 s later the same card shows 3 3 4 8, as the party's round ends behind it.
  - No message explains the jump: nothing like "back with Sam and Oki" or "scores from the party".
  - The other boards also never say Kai is back. His label simply reappears.
- **Screenshot:** `06-mixed-card.png`

### 6. Nit: a solo round is cut off mid-play with no card
- **Screen:** `tangle_play`
- **Concern:** feedback
- **Repro:** `over 6` (the fixture's own timing)
- **What it shows:** after the heal, Kai's solo round goes on. The bottom score row turns into the party's numbers
  mid-round. Then the round just stops and the party's countdown appears. This is probably the intended "solo round
  dropped", and it is readable enough.
- **Screenshot:** `07-solo-round-cut.png`

Also noted, not part of this change: on the score row, Sam's "SAM" label and the cyan trail's start overlap at the
bottom of the arena (`02-ghost-round.png`, Sam's column). This has been seen before; it is a nit.

## Qualitative assessment (Rena)

- **Goal and what changed:** a short cut on the round card, the fixture's case, reads fine. Kai plays a bit alone, then
  is back with everyone, and the final page agrees. But nothing ever tells Kai he dropped out or came back. A cut
  during play or a longer cut gives contradictory screens (findings 1-3).
- **Decisions and feedback:** Rena's own steering stops counting for one round after the heal, with no sign of it
  (finding 3). Points from a stand-in bot land on her total.
- **Where she would stop:** at the frozen 20 s card in finding 2. She would tap Home, which is worse than waiting.
  Finding 1's "CYAN / PINK" would make the group argue about who won.
- **Recovery:** scores always end the same, and a rematch restores names and play together. Nothing is lost.

## Gesture and interruption matrix

| Case | Covered |
| --- | --- |
| Cut on the round card, 6 s (3p, 2p) | yes |
| Cut mid-round, 6 s | yes |
| Cut spanning a round boundary, 15 s | yes (two timings) |
| Cut on the Win page | yes |
| Patchy air throughout (chaos bursty:5), with and without a cut | yes (end state only) |
| Taps on the stalled card | yes (no effect) |
| Rematch after a cut | yes |
| Host (Sam) out of range | **gap** |
| Two boards out at once, or four players | **gap** |
| Home pressed while apart, process restart | **gap** |
| Tilt steering by a real hand (all play here was held straight) | **gap** |

## Automated suite

`make -C apps/porthole playtest`: 130 of 130 scenarios pass, with 0 UI FAIL and 0 UI WARN (including
`e2_tangle_together`). There is no Tangle FAIL or WARN to file. `report.md` was read; Toy Town's pixel-art notes are
report-only and out of scope.

## Verdict

**Needs a fix.** The core promise (the same scores and winner on every board) holds in every run. But a cut that
spans a round boundary leaves Kai's board frozen for 20 s on a stale card. It can also end the match with different
names on different boards. And a heal during the countdown has Kai play a round that does not count while a bot earns
his points. Findings 1-3 are for game-engineer. Retest them with `watch.py` and the same cases after the fix.

Emulator roleplay only. Not a real-player or physical-device test.

## Retest (2026-12-17, the fixes for findings 1-3 and 5)

This retest uses the same persona (Rena), and I stayed source-free. The sim was rebuilt with `make -C apps/porthole snap`:
`build/host/snap` sha256 is `38cb4d5a...8d84`. I ran each case one at a time, never two at once, with the same
`watch.py` and the same timings:

- `play 6 18` (a 6 s cut mid-round; Kai comes back during the countdown)
- `play 15 30` with `TAPS=1 AGAIN=1` (a 15 s cut; Kai comes back during the party's next countdown; the rematch)
- `early 15 40`
- `over 6 22`

I also ran `together.py --game tangle` with `--players 3 --apart`, `--players 2 --apart` and
`--chaos bursty:5 --players 3 --apart`. All three say "ok", meaning the scores match.

What I saw:

- **Finding 3 (ghost round): fixed.** When Kai's board comes back during the countdown, it shows "A BOT PLAYS YOU  BACK
  NEXT ROUND". Then it shows the same arena as Sam and Oki: Kai watches his bot play lime.
  - At the round's end, Kai's board shows "BACK NEXT ROUND / FIRST TO 10" and gives no "+N FOR YOU". The others show
    "LIME TAKES IT".
  - The next round is shared, with all three arenas the same.
  - Screenshot: `09-countdown-heal.png` (columns: Sam, Oki, Kai).
- **Finding 2 (frozen card): fixed.** In the 15 s case, Kai's board now joins the party's next round and watches it
  live (`10-long-cut-watch.png`), instead of sitting on a stale card for 20 s.
- **Finding 1 (Win page names): fixed.** All three boards list SAM, OKI, KAI and AMBER (4 / 2 / 8 / 10). After AGAIN,
  Kai's board says "WAITING FOR SAM", not "CYAN" (`11-win-names-fixed.png`).
- **Finding 5 (mixed card): fixed in the way that matters.** The card now says "BACK NEXT ROUND / FIRST TO 10" instead
  of the dropped solo round's headline (`12-back-next-round-card.png`).
  - The score row under it still moves from 2 3 1 6 to 3 3 4 8 while the party's round ends. With that headline, the
    change reads as "the others' round finished".
- **"LEFT" notice:** after the boards come back, Sam's "KAI LEFT" and Kai's "OKI LEFT" are gone. Kai's notice becomes
  the bot line.
- **Findings 4 and 6:** unchanged, as intended.

Remaining nits (none block):

- **Hard to read:** the "A BOT PLAYS YOU  BACK NEXT ROUND" line is small, dim text that runs across the neon trails
  near the top of the arena.
- **Misleading marker:** Kai's "you" ring sits on the bot's head while it plays, which could suggest Kai is steering.
- **Countdown jumps:** Kai's board restarts its countdown at 3 when the others are at 1, then goes straight into the
  round (`09`, top row).
- **Long wait:** a bots-only round can run about 20 s, and Kai only watches it. That is long, but it is not a freeze.
- **Wrong promise at the end:** "BACK NEXT ROUND" shows on the match's last round, too, so the promised round never
  comes.
- **Missing rematch request:** Sam's board shows only "OKI WANTS AGAIN", although Kai tapped AGAIN as well.

**Retest verdict: acceptable.** No Major is left. Rena can tell what happened when Kai's board comes back and what the
score is, and every board ends with the same names, scores and winner. The nits above are polish for the owner to
take or defer.

## Resolutions (implementer)

- Findings 1, 2, 3 and 5: fixed as the retest describes. A code review afterwards changed two details, which
  `watch.py play 6 18`, `play 15 40` and `early 15 30` were replayed against:
  - A board that comes back waits instead of joining a count it would play itself. That count is already under way, so
    the board's trail could only start late. It still joins a count where the host gave its seat a bot, and watches.
  - Over a round the bot played, the round card is the party's ("ROUND TO YOU", the bot's points for this seat), not
    "BACK NEXT ROUND". That fixes the nit about "BACK NEXT ROUND" on the match's last round.
  - A board waiting on the card sends no trail until the next round, so its solo trail never reaches the party's arena.
- Finding 4 (which name the board that walked away blames) is kept. From inside, losing everyone looks the same as
  everyone leaving. The notice now clears as soon as the boards hear each other again.
- Finding 6 (the solo round stops) is by design: a board that gave way stops playing alone at once.
- Nits not taken: the dim note over the trails (the same style as the left notice) and the "you" ring on the bot's head.
  The same goes for the bots-only round's wait (the party's own round runs its course) and the host's AGAIN line
  naming one board.
