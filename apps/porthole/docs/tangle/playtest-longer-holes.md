# Tangle playtest: longer breaks in the trails

An agent acting a child on a simulator. This is not a study with children, nor a test on a board.

- **Persona:** Oki (invented), 9, reads English fluently, plays phone games, patience for a few short rounds, average
  finger precision. Holds the board flat and tilts it with both hands.
- **Build:** commit b66f0ba, simulator (executable sha256 starts `0157fef2`).
- **Brief:** open the launcher, find Tangle, play alone and stay in as long as you can. Then reach at least five solo
  rounds, and when a break in a trail is in reach, go through it on purpose without spending the hop. Also leave and
  come back, and make one mis-tap or long hold.
- **Setup:** a fresh device with one profile made by the simulator's `profile` command. Tangle was reached by hand
  through the launcher. No debug commands or hidden state.
- **How it was steered:** frames were looked at every 0.5 to 2.5 s of game time and each route was picked by eye. A
  script read the player's white ring off the picture and leaned toward the picked points, working from a picture
  about 0.3 s old, with a lean of at most 280 mg (about 16 degrees). It read no game state. The game stood still while
  the route was picked, so Oki had more thinking time than a real child has.

## Rounds

Times are game time, to about 0.2 s. "Tried" means the route was aimed at that break.

| Round | Alive | How it ended | Breaks tried | Passed |
| --- | --- | --- | --- | --- |
| 1 (first play) | 5.2 s | Hit Lime's trail, before knowing how to turn away | 0 | 0 |
| 2 (first play) | 16.4 s | The closing wall, just after a hop to escape Pink's trail; second place | 4 | 1 (Amber) |
| 3 | 18.7 s | The closing wall, second place | 3 | 2 (Pink, Lime) |
| 4 | 7.8 s | The wall, turning too late after the break | 1 | 1 (Amber) |
| 5 | 17.0 s | Hopped from Pink's trail and landed on it again, second place | 2 | 2 (Pink, twice) |
| **Total** | | | **10** | **6** |

The four not passed: one was cut off by another player before Oki arrived, two were overshot because the turn came
late, and one became a head-on meeting with the player still drawing it. No pass used the hop. The hop was used three
times, each time to escape a crash. Oki never won a round. A sixth round was left on purpose, unfinished.

## The questions

**Is a break a fair thing to aim for?** Yes. From about two seconds away it can be seen, chosen and lined up. Misses
were clearly Oki's: too fast, turned too late. In round 3 the pass was clean
([picture](playtest-longer-holes/01-round3-pink-break-passed.png)).

**Does it look right?** Yes. Both ends are rounded, every player's trail has them, and each is about one and a half
times as wide as the player's ring. While a break is being made the head runs on as a lone dot, which explains it. No
screen says a break can be used; Oki had been told. Whether a child finds out alone was not tested.

**So big that trails stop mattering?** No. Four of ten tries failed, trails ended rounds 1 and 5, and every hop was
forced by a trail or a head.

**Does a round feel too short?** Rounds 2, 3 and 5 did not: 16 to 19 s, with several choices. Rounds 1 and 4 were short
by Oki's own mistake. The next round starts about 4 s after one ends, so a short round costs little.

**Would Oki play another?** Yes. After round 5 the score was 7, 7, 8, 8 in a race to 10. The best moments were slipping
through Pink's break in round 3 and the hop that left Amber crashed. The likely stopping point is the end of the race,
or leaving and finding the score gone.

**What Oki understood.** Lean and your line bends that way; do not touch any line or the edge; tap to hop; last one in
gets the most points. This came from playing more than from the pictures.

## Findings

No blockers and no majors.

**Minor 1. "WALL IN 5" is drawn across the playing area, over breaks and the player.** In rounds 2 and 5 it appeared
on top of the break Oki was going through, at the moment of passing
([picture](playtest-longer-holes/03-round5-wall-text-over-break.png)). It is dim and trails stay visible, but a child
has to pick the trail's end out of letters. "TAP TO HOP" sits in the same place.
Inputs: rounds 2 and 5 of the trace, about 10 to 11 s into each.

**Minor 2. The player's line can visibly touch the end of a trail and live.** In rounds 2 and 5 the cyan line overlapped
the tip and nothing happened ([picture](playtest-longer-holes/02-round5-tip-overlap-wall-text.png)). It is in the
child's favour and felt lucky, but "touching a line puts you out" is then not quite what is seen.
Inputs: rounds 2 and 5 of the trace, at the passed breaks.

**Minor 3. Leaving in the middle loses the score.** Oki left at 7, 7, 8, 8 and came back to 0, 0, 0, 0 with no word
about it. Inputs: hold the house 1.2 s in a round, then tap Tangle in the launcher.

**Nit 1. The start picture shows a wheel being turned ("TURN TO TURN", "TURN TO START").** A child holding the board
flat has to work out that leaning is what steers. Oki tapped the green "TURN TO START" button instead, and that worked.

**Nit 2. A hop is short.** In round 5 it went along the trail being escaped and landed on it. Fair in slow motion,
surprising at speed. Inputs: round 5 of the trace, the last tap before the round ends.

## Mistakes and ways back

- A 0.9 s hold just beside the house, during the result banner, did nothing. Good.
- A short tap on the house shows "HOLD TO LEAVE" and does not leave. Holding it fills a ring and returns to the
  launcher, on the page with Tangle.
- "TAP TO SKIP" after going out hurried the rest of the round.
- No clipped text on the screens seen, and the house was visible on every one.

## Not covered

- A real board: true tilt feel, motion, sound, glare and frame rate.
- Holding the board upright, TOGETHER, the end of a race to 10, and winning a round.
- Starting by leaning instead of tapping the button.
- Finding out about breaks with no hint, since the brief named them. The automated suite was not run.

The brief could be better if a second player were not told about breaks, to learn whether a child notices them.

## Trace

[trace.txt](playtest-longer-holes/trace.txt) holds every input, for `snap --fresh --serve`. Replayed once in a fresh
process, it gave the same last frame and all 579 frames saved while steering.

## Verdict

**Ready.** The longer breaks are fair, readable and worth aiming for, and trails still decide rounds. The minor
findings are worth a look but do not stop this change.
