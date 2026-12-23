# Windup: a clockwork robot you program on the rim

Status: approved 2026-12-23. The level set and its checker are `levels.py` beside this file; the game is
`apps/porthole/games/windup/` and its brief there says how it is built.

## What it is

A puzzle for kids with no programming experience. A wind-up robot must reach a star on a 5x5 board. The kid lays
command tiles into slots around the rim of the round screen, presses WIND UP, and a clock hand sweeps the rim while
the robot does one command per tick. The program literally goes round. It teaches order of commands first, then
loops; later worlds add a condition and a reusable trick. Only taps: no tilt, no text to read to play.

## Screen (480x480, drawn at native resolution, not pixel art)

- **Rim:** 9 slots on a ring, clockwise from about 1 o'clock to 11 o'clock; the top is left free for the home sign.
  A level opens 2 to 9 slots; closed slots are drawn as plain brass rivets.
- **Middle:** the 5x5 board, robot, star, blocks.
- **Under the board:** the tile tray, then the WIND UP button. During a run the tray is replaced by nothing; the
  button moves up a little and reads STOP, so a double tap on WIND UP never stops the run.
- Every tap target at least 24x22 logical px (72x66 real), inside the circle.

## Rules

- Tiles: **forward** (one square the way the robot faces), **turn left**, **turn right**. From world 2: **loop**
  (shows x2, x3 or x4) and **loop end**.
- **Building:** tap a tray tile and it drops into the first empty slot. Tap a filled slot to take the tile out: its
  place stays open, no other tile moves, and the next tray tile drops into the first open place. A tap on
  an empty slot makes it the next one instead. WIND UP closes the open places. Tap a loop tile in its slot to cycle x2, x3, x4
  and round again; it never goes that way. For about 3 s after the tap a small violet cross stands by it, and a tap on that
  takes the loop out. There is no drag anywhere.
- **Loops:** a loop tile repeats every tile after it up to its loop end, or up to the end of the program when there
  is no loop end. A band on the rim covers every slot the loop will repeat as soon as the loop is laid, empty slots
  included, so it reads as a pocket to fill. Loops may nest (one level deep is all the levels need).
- **Running:** the hand moves to each tile in turn, the tile lights, the robot acts (about 900 ms per tile on every
  level: the hand, then the move, then a short rest, so each move can be matched to its tile; a small fast-forward
  mark comes up on the board's edge from a level's second run on, or late in a long first one; from then a tap on the
  board doubles the speed, and another sets it back). At the end of a loop's round the hand sweeps back along the rim
  to the loop's tile (about 300 ms, never a jump) with the band lit, and a large counter beside the board ticks: "2 OF
  4".
- **Winning:** the robot touching the star at any moment wins, even with tiles left.
- **Not winning is gentle:** walking into a block or the edge makes the robot bump, shake its head and stop; a
  program that ends away from the star makes it look around. Either way it rolls back to the start, the program
  stays on the rim, and the tile that was lit when it stopped keeps a soft glow so the kid sees where it went wrong
  (orange for a bump, pale when the program just ended). The dotted trail stays too, faded, until the program is
  changed or run again.
  No lives, no timer, no score lost, no words like FAIL.
- **Reward:** solving a level gives its star. Solving it with no more tiles than the level's par gives a gold key
  as well (the level map shows a star and a key per level). Par is the tile count in the table below. After
  a level is solved without its key, a small key marks the last slot a key allows.
- **Level map:** one page per world, 8 round badges on a ring. A level opens when the one before it is solved; a
  kid may replay any solved level. World 2 opens after 6 of world 1's 8 levels, so one hard level never blocks it;
  until then its page arrow is not there. A tap on the map's robot opens the level to play next.
  A tap on a locked level wiggles it, and the clock hand points at the level to solve first. A world with every level
  solved has a star either side of its name.
- **Ending:** after the last level, the robot with every star and key earned and "MORE SOON"; the arrow after the last
  world's map opens it again.
- **Half-built programs** stay on their level until the game closes; they are not saved.
- **Teaching:** level 1 uses the how-to card (TAP pose): "TAP AN ARROW" / "THEN WIND UP". The tray shows the loop end
  from level 13 on, the first that needs it. No other text is needed to play.
- **Teaching loops: watch, change, fill, build, go on.** Level 9 opens with its par program on the rim, and the kid
  only winds it up. Level 10 opens with its program on the rim but the loop on x2, two squares short; a ring pulses on
  that number until it is x4, the count the level needs. Level 11 opens with an empty loop x3 to fill. Level 12 is
  built from nothing. Level 13 opens with a loop and its end on the rim, so the band visibly stops there, and the kid
  goes on after it. The laid tiles are ordinary tiles, there until the level is first solved and only while the kid
  has no row of their own on it. Why: playtest feedback was that a loop tile was recognised, but not what it would
  repeat or how to build with it.
- **Sound:** none on taps. One short chime on a level solved, obeying the device sound switch.

## Worlds

1. **Steps** (8 levels): forward and turns. Par is the shortest program.
2. **Again** (8 levels): loops. Each level opens fewer slots than its shortest loop-free program needs, so the
   loop is the only way; the checker proves it.
3. Later, not in the first build: **If** (a "?" tile: if a block is ahead, turn), **Tricks** (a star tile holding a
   three-tile program of the kid's own), **Fix it** (a finished program with one wrong tile).

### Levels in the first build (map rows top to bottom; `^ > v <` robot and heading, `*` star, `#` block)

| # | World | Name | Slots | Par | Map | A par program |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 1 | First steps | 3 | 2 | `..... / ..*.. / ..... / ..^.. / .....` | `F F` |
| 2 | 1 | Long walk | 4 | 4 | `..*.. / ..... / ..... / ..... / ..^..` | `F F F F` |
| 3 | 1 | Turn right | 4 | 2 | `..... / ..... / ..^*. / ..... / .....` | `R F` |
| 4 | 1 | Corner | 6 | 5 | `..... / ..... / ..*.. / ..... / ^....` | `F F R F F` |
| 5 | 1 | Other way | 6 | 5 | `..... / .*... / ..... / ...<. / .....` | `F F R F F` |
| 6 | 1 | Round the box | 8 | 7 | `..... / ..*.. / ..#.. / ..^.. / .....` | `L F R F F R F` |
| 7 | 1 | Two walls | 9 | 8 | `..*.. / ##... / ..... / ...## / ....^` | `L F F R F F F F` |
| 8 | 1 | The long way | 9 | 9 | `*.... / ..... / #.... / ..... / ^....` | `F R F L F F F L F` |
| 9 | 2 | Again, again (laid: `4(F`) | 2 | 2 | `..*.. / ..... / ..... / ..... / ..^..` | `4(F` |
| 10 | 2 | Turn, then loop (laid: `R 2(F`) | 3 | 3 | `..... / ..... / ^...* / ..... / .....` | `R 4(F` |
| 11 | 2 | Stairs (laid: `3(`) | 5 | 5 | `...*. / ..... / ..... / ^.... / .....` | `3(F R F L` |
| 12 | 2 | Big stairs | 6 | 5 | `....* / ..... / ..... / ..... / ^....` | `4(F R F L` |
| 13 | 2 | Loop, then walk (laid: `4(F )`) | 6 | 6 | `....* / .#### / .#### / .#### / ^####` | `4(F ) R 4(F` |
| 14 | 2 | Tall stairs | 6 | 6 | `..*.. / ..... / ..... / ..... / ^....` | `2(F F R F L` |
| 15 | 2 | Down the stairs | 6 | 5 | `>.... / ..... / ..... / ..... / ....*` | `4(F R F L` |
| 16 | 2 | Round the block | 5 | 5 | `..... / .###. / .###. / .###. / ^###*` | `3(4(F ) R` |

`python3 levels.py` checks: every par program reaches the star; world 1 par is the shortest possible; every
world 2 level cannot be solved without a loop in the slots it opens.

## Look (rule 7: its own)

A clockwork toy on a workbench: brass ring, cream paper board with soft squares, a red tin robot with two round
eyes and a key on its back that turns while it runs, a gold star. Tiles are enamel buttons: teal forward, amber
turns, violet loop. Flat fills with one soft shadow, rounded shapes, no outlines borrowed from any other game.
The launcher tile: the red robot's face inside a brass ring.

## Save

Per profile: solved bits and gold-key bits for 48 levels (room for six worlds), the last level opened, a version
and a crc. Append-only layout from the first release. The save store is tight on the main partition, so it goes
where newer games keep theirs (the side store), and the build confirms the room before choosing.

## Telemetry (no names, the usual ids)

`windup_level`: level number, result (solved / bumped / ended short / left), tiles used, par, runs so far on this
level, seconds on the level. Documented in `docs/telemetry-events.md`.

## How we will know it works

- Before release: an independent source-free playtest with a 6-year-old and an 8-year-old persona. Pass: the
  younger solves levels 1 to 4 without help and can say what the hand on the rim is doing; the older reaches the
  first loop level and solves it; neither describes a bump as losing; both say yes to "one more?".
- After release, from aggregate play events only: how many first sessions solve level 3, the level where most kids
  stop, and the median runs a level takes (above 6 is too hard, below 1.2 is filler).
- Not provable off the board: tap comfort of 9 rim slots under a real small finger.
