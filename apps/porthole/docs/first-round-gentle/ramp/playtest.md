# Tilt FC's first four matches: independent playtests

Source-free plays on the emulator by agents in the role of invented six-year-olds on their first day with the device:
short reading patience, late reactions, taps a little off. Not a study of a child, and nobody held a board. The players
of the first two rounds had been told by a background note that the matches after the first were being made easier and that some of
them had a new kick; they read no code. Inputs, one line a request: [`inputs/`](inputs/).

## Round 1: failed

"Pim", four matches in a row on a fresh profile (`snap` sha256 `0105c032259a8d53`): 1-1, 0-0, 0-3, 1-2. About 45 kicks in matches two to four
and one goal: a tap with nobody to pass to was punted at the exact middle of the goal, where the keeper stands. "Harder. I
kicked lots and none went in. Not fair." Match three: "No. I want the dog game."

The scripted kids in `host/test_tiltfc.cpp` had passed this build. Fixed: a punt now lands up to 20 px beside the middle, and
the keeper on the first rung reacts a little sooner to make up for it.

## Round 2: two fresh players

`snap` `22a3b3ec613d9605`, four matches each.

| Match | Nilo | "Next to the one before?" | Tamsin | "Next to the one before?" |
| --- | --- | --- | --- | --- |
| 1 (teaching) | 1-2 | | 1-2 | |
| 2 (rung 1) | 2-0 | "Better. They didn't get any. Fair." | 3-1 | "Easier. The tap works now." |
| 3 (rung 2) | 2-1 | "Harder. They got one. But fair, 'cause I won." | 1-1 | "Harder. Not fair, the goalie is too good." |
| 4 (Nilo level 0, Tamsin rung 2) | 1-3 | "Harder. Not fair. It put it in my own goal, and then it stopped." | 2-2 | "Same, then harder, then good." |
| Again? | "Not now. Maybe later." | | "Yes. No, I'm tired." | |

Both scored in every match. Taps with the ball that did nothing: 8 and 16 in match one, 0 to 3 a match after it.

- **Major, fixed:** in match one a tap with nobody to pass to still rolled the ball ahead, which reads as nothing. The
  teaching round now punts too (round 3).
- **Major, left for the next design:** Nilo's fourth match, at level 0, ended on two own goals while running back to defend.
  Own goals count from level 0 on.
- **Major, left for the next design:** the keeper catches most kicks (49 of Nilo's 54), and nothing tells a child what
  makes one go in. "You go from the side", Nilo found.
- Minor: TAP TO KICK after a lost first match reads oddly to a child who tapped all match; a match lost at three goals ends
  without saying why; near his own goal a tap may go to the keeper.

![A kick from midfield in Tamsin's second match goes in, and the cup at its end](pr.png)

## Round 3: the kick in the first match

"Ansel", two matches on the final build (`a76ce38720370721`), tapping in every situation he could find: 1-0, 3-0. "Yes,
again!" With no opponent in the way every tap kicked or passed, in the first match too: sideways, along the wall, in a
corner, in his own half.

- **Major, left for the next design:** with an opponent pressed against him on the goal side, the kick is blocked at his feet and looks
  like nothing (14 of 79 taps): "he didn't kick, when the red guy was squishing him". The ball does leave and hits the opponent.
- Minor: the keeper caught all 17 clear kicks of the first match after the opening goal.

## Gaps

Not tried: real hands on a board, sound, leaving in the middle of a match. The emulator waits while a player looks at a
frame, so a real six-year-old has less time to think. One run a player: the scripted kids, thirty seeds each, carry the
balance numbers (`games/tilt-fc/AGENTS.md`).
