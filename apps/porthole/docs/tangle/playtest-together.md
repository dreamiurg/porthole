# Tangle together: independent playtest

Emulator roleplay, not a study with real people and not on physical boards. Build: the host sim at `1d0ff32`
(2026-12-16). Source-free: the game's code and docs were not read before or during the play.

## Persona and brief

Grown-ups Quillon (38), Brisa (33), Teodor (44) and Marisol (41): casual players who have played solo Tangle a
little, at one table, a board each. Brief: can each tell which colour is theirs; does the lobby make sense (who is in,
when it starts, BACK); is the start fair and in sync; is the wait after OUT too long; what happens when someone leaves
(host or not); is TOGETHER easy to reach near the bezel; is it fun.

## Setup

Two to four `snap --serve --fresh` sims, each in its own directory, stepped in lock-step by a small driver (built on `tools/together.py`; its per-board inputs are
in `scripts/`). Race together was switched on and each board got a grown-up profile. All input was through the
screens we saw: taps on TOGETHER, BACK, AGAIN and the house, a tilt held before the round and changed during it, and
taps to hop. The evidence images are in `playtest-together/`.

## What we played

2, 3 and 4 players, to the Win page; different holds (flat, tipped, upright like a wheel); hops; Teodor pressing BACK
in the lobby and joining again; the host's sim killed mid-round and mid-Over; a guest's sim killed mid-round; a guest
holding the house to leave mid-round; AGAIN after a win; humans going straight and out early, watching bots.

## What worked

- Your colour: during the count a white ring and an arrow mark your head, and the ring stays on it in play. The Win
  page says YOU on your row (`02`, `03`).
- Lobby: LOOKING FOR BOARDS, then the names, WAITING FOR THEM, STARTS IN N. Someone who pressed BACK greys out
  (`04`).
- In sync: every board changed screen within one 200 ms sample of the others; all four starts were the same.
- Steering responded on every hold, upright included. Hops read clearly (a dashed trail).
- Losing the host mid-round or mid-Over did not stop the match. The others played on, and the empty seat became a
  bot (`05`).
- The wait after OUT: rounds lasted 3-12 s, so at most about 9 s watching bots. Matches lasted 35 s to 2 min. That
  pace is fine.
- TOGETHER (40..120 x 122..146) sits inside the glass, with its corners about 77 px from the center (radius 80), and
  is easy to hit. The house shows HOLD TO LEAVE, so a brush does not quit.

## Findings

**Minor**
1. **Names and colours never meet.** The lobby lists names, all in lime; play, Over and Win name only colours
   ("LIME TAKES IT", "CYAN WINS"). Each of us knew our own colour but not who "amber" was. Show each name in its
   colour in the lobby, or put names on Win. Input: any 3-4 player match. `01`, `03`.
2. **Nothing says when someone leaves or drops.** A dropped player's trail freezes for about 2 s, and their seat turns
   into a bot next round without a word. A frozen trail can outlast live players and score. When Brisa's sim was
   killed, pink still got 2 points that round. Input: `scripts/s12.txt` (Brisa killed mid-round). `06` (second tile).
3. **AGAIN is solo.** It takes only you to a fresh lobby ("LOOKING FOR BOARDS"). The others stay on Win with no hint,
   and anyone who does not tap AGAIN is left out. Input: `scripts/s11.txt`. `06` (tiles 3-4).

**Nit**
4. After rejoining, Teodor saw STARTS IN 4 while the others' count held at 2. All started together anyway. Input:
   `scripts/s8.txt`. `04` (tiles 3-4).
5. The Over banner says "N FOR YOU" only when you scored. With 0 there is no line about you. `03` (tiles 1-2).
6. Trails draw over the score row and the TAP TO HOP / OUT text, so OUT is sometimes hard to read. `02` (last tile).
7. Tilting during the count is taken as neutral, so a player who tips early drives straight. The text (HOLD IT LIKE
   YOU PLAY, THEN KEEP STILL) does say so.

## Automated

`make playtest`: 129 of 129 scenarios pass, 0 UI FAIL and 0 UI WARN (`e1_tangle_play`, `e2_tangle_together`
included). `tools/together.py --game tangle --players 4`: ok.

## Gaps

No real radio, no bad air (`--chaos`), no physical boards or motion sensor, no sound. Not tested: a board rebooting
and coming back mid-match. One harness quirk: in serve mode, a raw finger-down held through one long `tick` did not
fire hold-to-leave, while the same hold broken up by other commands did. Not attributed to the game.

## Verdict

Ready for grown-ups to play together. The round loop is quick, fair and in sync, and it survives the host leaving.
It would be more sociable with names tied to colours, a notice when someone leaves, and a shared AGAIN.

## Resolutions

- Review fixes made after this pass (no player-visible change): a board that leaves the game from the lobby now says
  goodbye before its radio stops (`Party::open(false)` sends at once; the others used to count it in for 3 s), a new
  host never scores a round twice, and the lobby's one-second look counts from when the radio listens. The four-sim
  tour (`tools/together.py --game tangle --players 4`) and `make check` pass after them.
- 1 (names and colours never meet), 2 (nothing says a player left) and 3 (AGAIN is solo): kept as follow-ups. Each is
  a wording or flow change to the approved design, so they go to the design owner first.
- Follow-up, the same day: 1, 2 and 3 done. Names stand beside colours on the Win rows, the Over card and (three
  letters) under the score row, with the colour word for a name the stroke font cannot draw; a board gone makes the
  others say "<NAME> LEFT  A BOT PLAYS" for 3 s; AGAIN keeps the party: a guest's waits ("WAITING FOR <HOST>", the
  others see "<NAME> WANTS AGAIN") and the host's starts the next match for all. Not yet replayed by an independent
  playtester.
- 4 to 7: kept as they are (4 and 7 are harmless; 5 and 6 were already so in the solo game).

## Retest (polish)

Emulator roleplay again, same invented grown-ups, one sim each (2-4 `snap --serve --fresh`), plus one profile named
in Cyrillic ("Зоря"). Build: `7c194c1` (clean tree, 2026-12-16). During the pass, uncommitted review edits to
Tangle's code appeared; the drop-and-AGAIN flow (`s31`) was replayed on that working tree too (see 3 below). Not
source-free: the code diff of those edits was read to name the build. Inputs: `scripts/s30.txt` to `s35.txt`, same
format as before (`rawdown`/`rawup` hold a finger with no other command between). Images: `07` to `10`.

What we played: 4 boards to Win with Зоря; 4 boards with Marisol holding the house mid-round, Teodor's board killed
on Over and mid-round, AGAIN guest first then host; 3 boards with Teodor leaving on Win, Brisa's AGAIN, then the host
Quillon going Home instead; 3 boards with the host's AGAIN first, then Teodor tapping the house on an Over card.

### The three findings

1. **Names and colours: fixed.** Each score has a 3-letter tag under it (QUI, BRI, TEO, MAR), the Over card names the
   round's taker in their colour ("BRISA TAKES IT"), and the Win page names everyone, YOU on your own row
   (`07`). Зоря's name cannot be drawn, so it is AMBER everywhere (no tag, "AMBER TAKES IT", an AMBER row); on
   Зоря's own board it is YOU. Consistent, but the others never learn that amber is Зоря.
2. **Someone left: fixed.** "TEODOR LEFT  A BOT PLAYS" shows on every other board within 0.5 s of a hold on the
   house, mid-round, on Over (above the card) and on Win (under AGAIN) (`08`). A dropped board shows it after about
   3 s, when its frozen trail is put out; the frozen trail no longer scores.
3. **AGAIN keeps the party: fixed.** A guest's AGAIN goes pressed with "WAITING FOR QUILLON"; the others see "BRISA
   WANTS AGAIN"; the host's AGAIN starts the count on every board still in, guests who never tapped included
   (`09`). On the edited tree, a seat whose board left becomes its colour on Win ("LIME WINS", LIME row) once the
   note is gone.

### New findings

**Minor**
1. **The left note hides "WANTS AGAIN".** Both use the one line under AGAIN. Teodor left on Win, Brisa tapped AGAIN
   0.4 s later: Quillon still read "TEODOR LEFT  A BOT PLAYS" and not that Brisa was waiting, for up to 3 s.
   `scripts/s34.txt`, `09` (tile 1).
2. **A host who leaves sends a waiting guest into a match alone.** Brisa had tapped AGAIN; Quillon (host) went Home;
   Brisa's board started a match at once with three bots, "QUILLON LEFT  A BOT PLAYS" over the count. She asked for
   a rematch with friends and got a solo game with no chance to say no. Better: she becomes host and waits on Win.
   `scripts/s34.txt`, `10`.

**Nit**
3. The tags are small (6 logical px) and grey, with only the dot in the player's colour; readable for grown-ups
   at arm's length. The far-left tag's corner (41,147) is 77.5 px from the center, past the arena's ring line, so
   QUI sits on the ring and trails cross it (`07` tile 1, `08`). Inside the glass.
4. The left note is grey over the arena and trails cross it ("A BOT PLAYS" under the amber trail, `08`).
5. A non-Latin name has no tag in play at all, so in a four-board match one score has none. A colour word or "?" there
   would at least match the Over card.
6. On Win, a seat that left takes the bot's colour but keeps the points its player scored ("LIME 10").
7. The host's AGAIN pulls in guests who had not tapped it, with no line saying who started it.

Harness note: in serve mode, any `do` command while a finger is held breaks the hold, and a finger held on after the
house has left lands on the launcher. Not attributed to the game.

### Automated

`make playtest` on the working tree: 129 of 129 scenarios pass, 0 UI FAIL, 0 UI WARN.

### Verdict

Ready. All three earlier findings are fixed and each player can tell who is who on play, Over and Win. Minor 1 and 2
are worth a follow-up. Not tested: physical boards, real radio, `--chaos` air, a board rebooting back into a match.

### Resolutions (polish)

- The Win page's line now puts "<NAME> WANTS AGAIN" before a left note, so a board that leaves never hides that
  someone wants a rematch.
- A seat a bot now plays shows its colour, not the name of the player who left (a review finding, fixed before this
  retest's last replay; `hostLeavesOnWin` checks it).
- Kept by design: a guest who tapped AGAIN and then sees the host leave starts the next match with bots (it asked to
  play again); the far-left tag on the ring line and trails over the grey notes (the hints lie under the trails on
  purpose); a non-Latin name has no tag in play and its colour word elsewhere (the stroke font has no such letters);
  a seat's points stay with the seat when a bot takes it over.
