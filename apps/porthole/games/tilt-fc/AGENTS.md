# Tilt FC: agent brief

Top-down street football: tilt runs, a tap passes, shoots or slides. Save namespace `tiltfc`. What was decided and why:
`docs/tilt-fc/design.md`.

- **Tilt and tap, nothing else.** Tilting straight at the goal must never be enough to win.
- **One rule decides what a tap does, and the screen shows its answer** before the kid presses. Never add a second path.
- **The first match teaches and cannot be lost before it is understood.**
- **The top level is touchy**: a small change can make it easier than the one below. After any tuning, run `make test`,
  then `build/host/test_tiltfc --write-playtests` to refresh the recorded matches.
- **The balance is proven by bots, not kids.** Say so when reporting a change to it.
- **The font holds only the letters it draws.** Extend it before using a new one.
