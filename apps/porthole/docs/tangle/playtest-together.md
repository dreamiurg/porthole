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
