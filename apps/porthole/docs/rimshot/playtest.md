# Rimshot: independent first-play playtests

Two independent `playtester` agents played the emulator build source-free, through visible inputs only (taps and
`tilt` gravity vectors in `snap` scripts, steering in 60-150 ms steps toward where the ball was seen). Emulator
roleplay: neither is a real player nor the board; tilt feel on a board is the board check in
`games/rimshot/AGENTS.md`.

Personas:

- An adult, 35, casual phone games, never seen the device; imprecise taps, sometimes holds the board crooked or
  over-tilts.
- A teen, 13, plays a lot, impatient, mashes taps, flicks hard, skips reading.

Round 1 played four games each (hand-held, upright as a wheel, a crooked or moving hold, hands off or tapping and
shaking), checked the launcher from an 8-year-old's profile (no Rimshot there) and a 400-gesture monkey run. Both said
"needs another pass".

| Finding | Severity | Resolution |
| --- | --- | --- |
| Resuming from pause moved the paddle at once to the pose changed during the pause; a life could go with no chance to react | Major | Resume goes through a fresh still hold; the same game goes on from the grip held then |
| A board held in the hands tipped 45 deg toward the player got the wheel's controls, silently | Major | A wheel needs 60 deg upright (`wheelMg` 866); the hold page names the grip it sees, WHEEL or IN HANDS, with a margin so it never flickers, and the game uses the grip it named |
| The last bricks of a wave dragged for up to a minute (in a bot sweep, one seed never ended) | Minor | With six or fewer left the paddle sends the ball toward the farthest brick; a host test holds the last three under 20 s on 40 seeds (about 6 s typical) |
| A centre tap paused instead of launching a waiting ball ("TAP OR WAIT" sits under the disc) | Minor | While a ball waits, any tap launches it; the centre pauses only in flight |
| The hold page showed for about 200 ms and its ring crossed its text | Minor | It stays at least a second; the ring sits below the card |
| The lives dots hid under the paddle at its resting place | Minor | They sit just outside the paddle's track |
| Subtitles too dim (about 3:1) | Minor | The dim colour is lighter |
| Home from pause did not count the run toward the best | Minor | It does |
| "TAP OR WAIT" showed on the game-over card | Nit | Only during play |

Round 2 (same personas, the fixed build) replayed each flow: every finding fixed, nothing new, both "ready". Kept as
they are: a ball can break several bricks among the rings on its own (the genre), no "game over" heading, no flash
when a life goes.
