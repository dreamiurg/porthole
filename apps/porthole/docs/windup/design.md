# Windup: what it is and why

A first program for kids who have never written one. Approved design and the level set:
`docs/specs/2026-12-23-windup/` at the repo root. Change rules and levels there first.

## The idea

The program lies round the rim and a clock hand goes round it, so a program that repeats literally goes round. There is
nothing to read and nothing to tilt. World 1 is order, world 2 is repeating, world 3 is jumping.

## Building

- **Taking a tile out leaves its place empty.** When the row closed up under the finger, kids lost the wrong tile and
  gave up retyping the rest.
- **A repeat comes after what it repeats**, and a coloured band shows what it covers.
- **Tapping a repeat changes its number and never removes it.** Kids tapped once too often and lost the tile. A small
  cross removes it, not in red, because red read as "wrong".
- **No example programs and no card for repeats.** Watching a finished program did not teach how to build one.

## Running

- **Run it all, or one step at a time**, as in a debugger. Stepping back and jumping about were left out on purpose.
- **The robot stays while the program grows ahead of it.** Kids lay a few tiles, step through them, then work out the next
  one from where the robot stands. Every change used to send it back to the start, which read as a mistake. Now only a
  change to a tile it has already done does, and a tile that bumped has done nothing yet. RESET is the way back at will;
  STEP never is.
- **Slow enough to match each tile to its move.** Twice this pace was too fast even for adults. A tap makes it faster on
  a second run.
- **After a miss the robot stays where it stopped, with the tile marked.** With a long program nobody remembered which
  tile went wrong once the robot was back at the start.
- **A bump shakes its head.** No lives, no timer, no word for failing.
- **A jump must not look like a fast walk**: the robot rises and its shadow stays on the ground.

## Levels

- **A star for solving it, a key for a short program.** A key is never taken back.
- **A level that teaches repeating cannot be solved without it.** Early versions could, and kids walked the long way
  round. The test tries every program that fits.
- **A world opens before the last one is finished**, so one hard level does not stop a kid.
