# The gentle first round: independent playtests

Two source-free first plays on the emulator, one per game, by agents that had not seen the code, the design or the
tests. They are role-play of a six-year-old, not a study of a child, and nothing here was held in real hands on a
board. A third player replayed
the first round of both games after the fixes below.

## Persona and brief

"Pim" (Tilt FC) and "Oki" (Star Fighter), both invented: six years old, first day with the device, reads short words
slowly, no tilt games before, about five seconds of patience for reading and ten for waiting. Tilts too far and then
not far enough, reacts 300 to 500 ms late, taps 5 to 10 px off, sometimes holds too long.

The brief gave the start command, the input and frame commands, the persona and the wish ("play the football game",
"play the spaceship game"), and nothing about rules, controls or what had changed. Each played a fresh profile from the
launcher, a second round, one round in demo mode, then mistake probes, and answered three questions after each round.
Inputs: [`inputs/`](inputs/) (`tfc`, `tfcdemo`, `sf`, `sfdemo`, then the replays), one line a request. First plays:
`snap` sha256 `1d637f21b77c4431`; replay: `1875257a4473b04a`; the end-screen fix, which touched Star Fighter only:
`b3067f683463eb62`.

## Tilt FC

| Round | Result | Did you win? | What do you do in this game? | Again? |
| --- | --- | --- | --- | --- |
| First (teaching) | won 1-0, scored 12 s after picking the game | "Yes! A cup. I'm green, I got 1." | "Tip it to run, tap to kick." | "Yes." Started alone |
| Second (ordinary) | lost 0-3, two of them own goals | "No. Red got 3." | "Get the ball. But it doesn't kick." | "Maybe one more." |
| Demo (teaching) | drew 1-1, scored in about 2 s of play | "Um, 1 and 1. No cup." | "Run and kick in the top goal." | "Maybe." |

The first round does what it is for: the child scored, named tip and tap, and started another match unprompted.

## Star Fighter

| Round | Result | Did you win? | What do you do in this game? | Again? |
| --- | --- | --- | --- | --- |
| First (teaching) | 9950, down in wave four | "No. It got shot down." | "Turn it and tap. Blow up the gray ships." | "Yes!" Started alone |
| Second (ordinary) | 11800, down in the trench | "No. I got to the gray road and died fast." | "Shoot ships, then the road shoots you." | "Maybe." |
| Demo (teaching) | 4550, down in wave two | "No." | "Tap the ships." | "Once more, maybe." |

Sitting still in wave one showed "LEAN!" and cost nothing; in wave two the same cost a life. The second run felt like
the same game.

![Tilt FC's first goal and its second match, Star Fighter's card and its forgiven hit](playtest.png)

## Findings

Fixed before the merge:

- Code review, not play, found that a first shot into the wall beside the goal could leave the ball lying where nobody
  could take it until the whistle. `teachingShots` in `host/test_tiltfc.cpp` now tries every spot and aim in coral's
  half, and the replay ran at the end line beside the goal twelve times without seeing it.
- **Major, Star Fighter:** a child still tapping to fire skipped the end screen before the score could be read (found by
  the replay, "Did I win? Dunno, it started again"). TRY AGAIN now stays unlit and takes no press for the first 1.5 s.
  Retested over three endings with nonstop taps: the result stayed up 1.5 to 2 s each time. Ready.

Left as they are: these belong to the ordinary rounds, which this change keeps exactly as they were. They matter to a
child, so they go to the next design.

- **Major, Tilt FC:** the second match is a big step up. The straight run from kickoff that scored in the first match
  is tackled at once.
- **Major, Tilt FC:** a tap while running up the side only rolls the ball ahead and the player catches it again, which
  reads as "it doesn't kick".
- **Major, Tilt FC:** own goals while chasing back (two of the three goals against) feel unearned. They cannot happen
  in the teaching round.
- **Major, Star Fighter:** a steady left-right sweep with constant tapping clears all four waves unhurt, then the
  trench takes three lives in about eight seconds and the next run starts from wave one.
- Minor, Tilt FC: the ring hops between the two players in a scramble; about 2 min 45 s is long for one goal, and
  interest dips after the first minute; a draw or a loss shows numbers only.
- Minor, Star Fighter: a child who parks to one side and only taps can stay in wave one for minutes, unhurt; one
  leftover fighter can hold up the next wave; "YOUR MISSION" is a lot to read and says BANK
  where the card says LEAN; the end screen does not say how far the run got; holding the glass fires once.
- Nits: home needs a hold in both games and does not say so; "WAVE CLEAR" covers the wave label.

## Replay

"Mio", another invented six-year-old: Tilt FC's first match ended 1-1 after about 2 min 45 s and the button started the
second; Star Fighter's first run lost no life in wave one ("LEAN!"), its first hit scored 200, it ended on 3600, and a
second run started. "Lean and shoot. Again!"

## Gestures and gaps

Tried: tapping beside the end screen's button (nothing happens), holding it (starts on release), sitting still,
turning the wrong way, leaving mid-round and coming back (the round starts over). Not tried: a double tap on Tilt FC's end
screen button, a win in Star Fighter, a restart of the device, sound, and real hands on a board.
