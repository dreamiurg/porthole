# Goldwake on round glass

Two independent players acted as children in the simulator, starting at the launcher with fresh profiles.
Both found a reason to set out again and a natural stop. No hardware or children were involved.

- Mina, 9, reads short instructions, knows touch games and retries twice. "Find Goldwake, make a voyage
  worth remembering, come home and see what you kept." The bottle drew her away from the port. Buoys
  led to Wreck. Reading the next turn got her to the chest. She stopped voluntarily at Sun Bay with 8 gold.
  Later she slid off Buy, double-tapped a cannon purchase, missed a duel shot, recovered and reopened after
  a restart. The gold and cannon survived. She recovered from a wrong chart choice and delivered the pie.
- Kit, 8, likes tinkering, reads common words and taps a little off centre. "Find Goldwake, try to improve
  your ship, see what happens and head home." The lighthouse and the gold dots made the delivery clear.
  Steering around reefs took practice. Kit stopped when the second sail visibly sped the ship into open
  water. On return, the cannon shortfall made sense. Kit found treasure, won a duel and bought Turtle.
  The meaning of hull points took more explaining than the sails.

## Decisions and retests

| Setup and action | What the player can see | Evidence |
| --- | --- | --- |
| Take the pie and tap Beacon on the chart | The ship waits. Hold to sail and steer around two reefs. | [Opening](pr.png), first two rows |
| Reach Beacon, spend the five gold | A second sail appears on leaving port. | [Checks](checks.png), top row |
| Take a jug and a trade job, leave the route at Falls | Both jobs remain, buoys lead to Fire Peak and a pearl. | Checks, middle row |
| Find the chest, buy Spark, shoot the small ship, guard and fire | A charged hit takes three blocks. Plum leaves the chart. | Checks, bottom row |
| Fire before gold, then hit twice | A splash costs nothing. The math card, when enabled, waits until the result. | [Scripted checks](../../tests/playtests/g2_goldwake.txt) |

The design review questioned whether a detour would strand a new sailor. Both players got back.
The sequence review caught the dots pointing into a reef and the wreck drawn on the wrong side of Sun Bay.
The dots now pause on reefs. The five clue pictures follow their compass directions. The closed chest once
remained after Open chest. On replay Mina saw eight coins, bought Turtle, blocked a shot and beat Plum.
She retested all five clue cards and returned with the treasure after the last picture change.
The code review caught a missing end-of-match signal, a tight Oak Dock label and how to resume a clue
after leaving an island. The lower offer is wider and the clue can mark an already discovered island.

A tap 420 ms after entering port at (86,131) did nothing. A second press worked. The 450 ms guard stays
because a tap carried into another screen could buy something. The caption grazes the edge of the dock art
in the upward clue. The direction, controls and text were readable on replay.

Simulator built on 4ec089a3 with the changes in this PR. First play used builds ed59f625f915 and 2fe06356d76e.
Final simulator SHA-256 `c307dc696223fa225dbd16e81e1987a09937f3fd45bfc843902794da139844be`.
The automated scenario passed 92 checks. The pixel audit flagged all 48 game frames for native text,
controls and effects over the 2x art. The scene and sprite drawings use the 240 px grid.
The players did not try every captain and trade route. Frame rate, finger occlusion and touch feel need a board.
