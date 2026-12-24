# Windup: a clockwork robot you program on the rim

Status: approved 2026-12-23; revision 2, the same day: the repeats come after what they repeat, nothing is laid for the
kid, and STEP runs one command at a time; then world 3 with the jump tile; 2026-12-24: the robot stays where it is while
the program grows ahead of it, and RESET. The level set and its checker are `levels.py` beside this file; the game is
`apps/porthole/games/windup/` and its brief there says how it is built.

## What it is

A puzzle for kids with no programming experience. A wind-up robot must reach a star on a 5x5 board. The kid lays
command tiles into slots around the rim of the round screen, presses WIND UP, and a clock hand sweeps the rim while
the robot does one command per tick. The program literally goes round. It teaches order of commands first, then
repeats; later worlds add a condition and a reusable trick. Only taps: no tilt, no text to read to play.

## Screen (480x480, drawn at native resolution, not pixel art)

- **Rim:** 9 slots on a ring, clockwise from about 1 o'clock to 11 o'clock; the top is left free for the home sign.
  A level opens 2 to 9 slots; closed slots are drawn as plain brass rivets.
- **Middle:** the 5x5 board, robot, star, blocks.
- **Under the board:** the tile tray, then two buttons: WIND UP and, smaller, STEP. A third,
  RESET, stands beside the board near the first slot, only while the robot is away from the start. During a run the tray is replaced by
  nothing and one button, a little higher up, reads STOP, so a double tap on WIND UP never stops the run.
- Every tap target at least 24x22 logical px (72x66 real), inside the circle.

## Rules

- Tiles: **forward** (one square the way the robot faces), **turn left**, **turn right**. From world 2 two
  repeats, each x2, x3 or x4: **again** (a small curl back) and, from level 13, **all again** (an arrow round to the start).
  From level 17 a **jump**: two squares forward in one command, over whatever is between, a block or floor. It must land on
  floor inside the board; otherwise it is a bump like any other.
- **Building:** tap a tray tile and it drops into the first empty slot. Tap a filled slot to take the tile out: its
  place stays open, no other tile moves, and the next tray tile drops into the first open place, under way the first one ahead of the
  hand, so that it never sends the robot home. A tap on an empty slot makes it the next one instead. WIND UP closes the open places. Tap a repeat tile in its slot to cycle x2, x3, x4
  and round again; it never goes that way. For about 3 s after the tap a small cross in its own colour stands by it, and a
  tap on that takes it out. There is no drag anywhere.
- **Repeats come after the action:** "again" does the one tile just before it again, "all again" everything laid before
  it; the number is how many times in all. So `F 4x` is four steps, and `F R F L 3X` a staircase of three. An "again"
  after another repeat repeats what that one did. A repeat with nothing before it does nothing and is drawn grey: never
  an error. A band on the rim covers the tiles a repeat repeats and the repeat itself. Why: "do that again" is a thing a
  child says, after doing it; a loop that opens before its body asks them to plan a body that is not there yet, and
  playtest feedback was that players could not say what it would repeat, laid out for them or not.
- **A jump** is one tile, one step and one time round for a repeat. The robot leaves the ground: it grows and rises, its
  shadow stays below, and its trail is an arc of dots over what it cleared, so it never reads as a fast walk. When it cannot
  land it goes up, meets what is there and comes back. Its tile stands at the board's left side, the others keep their places.
- **WIND UP** runs all that is left of the program, on from where the robot stands: after STEP, STOP or tiles laid at the end.
  At the start, after a bump or once the program is over it runs from the start. The hand moves to each tile in turn, the tile lights, the
  robot acts (about 900 ms per tile on every level: the hand, then the move, then a short rest, so each move can be
  matched to its tile; a small fast-forward mark comes up on the board's edge from a level's second run on, or late in a
  long first one; from then a tap on the board doubles the speed, and another sets it back). At a repeat the hand sweeps
  back along the rim to the first tile it repeats, the band lit, never a jump, and a large counter beside the board
  ticks: "2 OF 4".
- **STEP** does the next single command and stops there; the next STEP does the one after. Inside a repeat each time
  round is stepped too, and the counter says which. A tile that bumped bumps again. With no tile left the robot stays,
  looks around, and the tray lights up to ask for one (on a full rim, RESET does). With RESET these are all there is, as in a debugger: no step back and no jump
  to a tile. STOP leaves the robot on the square it was going to, and STEP goes on from there.
- **Winning:** the robot touching the star at any moment wins, even with tiles left.
- **Not winning is gentle:** walking into a block or the edge makes the robot bump, shake its head and stop; a
  program that ends away from the star makes it look around. Either way it stays where it stopped, the hand on the tile it
  stopped at (a ring round it: orange for a bump, pale when the program just ended) and the dotted trail behind it, so
  nobody has to remember where a long program went wrong, and the tiles can be changed at once. Until STEP has been tried,
  it glows on and off once the program is mended after a miss. The next WIND UP starts from the start, unless there is a new tile to go on with.
  No lives, no timer, no score lost, no words like FAIL.
- **Changing the program under way:** a tile laid, taken out or counted *ahead* of the hand leaves the robot, the hand and
  the trail where they are, and the run goes on into the new tiles. So a kid can lay four, step through them, and work out
  the fifth from where the robot stands. A repeat laid right after the hand's tile has its first time round done; the
  counter shows it. A tile that bumped has done nothing yet, so taking it out or changing it leaves the robot
  too, the hand on the tile before it. So does a new count on the repeat the hand is on, unless it is lower than the times already done:
  STEP does the times that are left.
  A change to a tile the robot has done puts it back at the start. That takes in all that a repeat has already gone
  over. The rule: the robot goes home only when asked, or when a tile it
  has already done changes. So it is always where the program on the rim would have brought it.
- **RESET** puts the robot and the hand back at the start and clears the trail; the program stays.
- **Reward:** solving a level gives its star. Solving it with no more tiles than the level's par gives a gold key
  as well (the level map shows a star and a key per level). Par is the tile count in the table below, the
  shortest program there is; a key is never taken back when a par changes. After a level is solved without its key, a small key marks the last slot a key allows.
- **Level map:** one page per world, 8 round badges on a ring. A level opens when the one before it is solved; a
  kid may replay any solved level. A world opens after 6 of the 8 levels before it, so one hard level never blocks it;
  until then its page arrow is not there. A tap on the map's robot opens the level to play next.
  A tap on a locked level wiggles it, and the clock hand points at the level to solve first. A world with every level
  solved has a star either side of its name.
- **Ending:** after the last level, the robot with every star and key earned and "MORE SOON"; the arrow after the last
  world's map opens it again.
- **Half-built programs** stay on their level until the game closes; they are not saved.
- **Teaching:** level 1 uses the how-to card (TAP pose): "TAP AN ARROW" / "THEN WIND UP". No other text is needed to
  play. No level opens with tiles laid. Each repeat is met alone: levels 9 to 12 have only "again" in the tray, and "all
  again" joins it on level 13. The jump joins on level 17, where nothing else gets past the fence.
- **Sound:** none on taps. One short chime on a level solved, obeying the device sound switch.

## Worlds

1. **Steps** (8 levels): forward and turns. Par is the shortest program.
2. **Again** (8 levels): repeats. Each level opens fewer slots than its shortest program with no repeat needs, so a
   repeat is the only way; the checker proves it.
3. **Jumps** (8 levels): the jump tile, then with turns and repeats. All but level 24 cannot be solved without a jump at
   any length; 24 can, but not in its slots with plain tiles.
4. Later: **If** (a "?" tile: if a block is ahead, turn), **Tricks** (a star tile holding a
   three-tile program of the kid's own), **Fix it** (a finished program with one wrong tile).

### Levels (map rows top to bottom; `^ > v <` robot and heading, `*` star, `#` block)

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
| 9 | 2 | Again, again | 2 | 2 | `..*.. / ..... / ..... / ..... / ..^..` | `F 4x` |
| 10 | 2 | Turn, then again | 3 | 3 | `..... / ..... / ^...* / ..... / .....` | `R F 4x` |
| 11 | 2 | Two counts | 5 | 5 | `..... / ..... / ...*. / ..... / ^....` | `F 2x R F 3x` |
| 12 | 2 | Up and over | 5 | 5 | `....* / .#### / .#### / .#### / ^####` | `F 4x R F 4x` |
| 13 | 2 | Stairs | 5 | 5 | `...*. / #.... / ..... / ^.... / .....` | `F R F L 3X` |
| 14 | 2 | Big stairs | 5 | 5 | `....* / #.... / ..... / ..... / ^....` | `F R F L 4X` |
| 15 | 2 | Tall stairs | 6 | 6 | `..*.. / #.... / ..... / ..... / ^#...` | `F 2x R F L 2X` |
| 16 | 2 | Round the block | 4 | 4 | `..... / .###. / .###. / .###. / ^###*` | `F 4x R 3X` |
| 17 | 3 | Hop | 3 | 3 | `..*.. / ..... / ##### / ..... / ..^..` | `F J F` |
| 18 | 3 | Two fences | 2 | 2 | `..*.. / ##### / ..... / ##### / ..^..` | `J 2x` |
| 19 | 3 | Hop and turn | 6 | 5 | `....* / ..... / ##### / ..... / ^....` | `F J F R 2X` |
| 20 | 3 | Island | 5 | 3 | `..... / .###. / .#*#. / .###. / ^....` | `J R J` |
| 21 | 3 | Hurdles | 6 | 6 | `*#.#. / .#.#. / .#### / .#.#. / .#.#^` | `L J 2x R F 4x` |
| 22 | 3 | The pocket | 7 | 5 | `##*#. / ##.#. / ##.#. / .###. / ^....` | `R J L J 2x` |
| 23 | 3 | Fence run | 6 | 6 | `....* / ####. / #.#.. / .#### / ^....` | `R F 4x L J 2x` |
| 24 | 3 | Hop the stairs | 5 | 5 | `#..#* / ..#.. / .#... / #.... / ^....` | `J R J L 2X` |

In the programs `4x` is "again" x4 and `3X` is "all again" x3.

`python3 levels.py` checks: every par program reaches the star; world 1 par is the shortest possible; every
world 2 level cannot be solved without a repeat in the slots it opens; levels 17 to 23 cannot be solved without a jump. The host test also runs every program that fits levels 13 to 16: none wins without
"all again"; and on every level no program is shorter than par.

## Look (rule 7: its own)

A clockwork toy on a workbench: brass ring, cream paper board with soft squares, a red tin robot with two round
eyes and a key on its back that turns while it runs, a gold star. Tiles are enamel buttons: teal forward, amber
turns, blue jump, violet again, berry all again. Flat fills with one soft shadow, rounded shapes, no outlines borrowed from any other game.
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
  first level with a repeat and solves it; neither describes a bump as losing; both say yes to "one more?".
- After release, from aggregate play events only: how many first sessions solve level 3, the level where most kids
  stop, and the median runs a level takes (above 6 is too hard, below 1.2 is filler).
- Not provable off the board: tap comfort of 9 rim slots under a real small finger.
