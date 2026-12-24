---
name: playtest
description: This skill should be used before calling any gameplay or UI change done, and when asked to "playtest this", "would a kid understand it", "run the playtests", "why did the playtest fail or warn" or to add a playtest scenario. It covers sending an independent playtester, acting on what they find, and the automated suite.
---

# Playtest a change

Two different checks. An independent player finds out whether a kid can understand and enjoy it. The automated suite
finds broken layout and crashes. Neither replaces the other, and the player's comes first, because fixing it changes the
screens.

## 1. Independent play

Follow `apps/porthole/docs/playtesting.md`; it holds the brief and what counts as passing.

1. Send the `playtester` agent, not yourself. Whoever built it already knows where to tap.
2. Give it a persona (invented name, age, reading, patience, how precise their fingers are), an ordinary goal, and how
   to start the build. **Never the solution, a winning tap or a design doc.** For a new game or a large change use a
   fresh agent that has seen nothing.
3. Fix the game, not the brief. Rewording a hint does not cure a dull mechanic. Improve the brief when it missed a
   behaviour, never to make a pass easier.
4. Play again on the final build until no Blocker or Major is left. Keep the brief, build, findings, screenshots and
   inputs in `apps/porthole/docs/<game>/`.

If nobody independent can play it, the change is not done. Say so. Settings for grown-ups are played by an adult
persona.

## 2. The automated suite

```bash
make -C apps/porthole playtest                      # everything; report in build/playtest/report.md
python3 apps/porthole/tools/playtest.py 05_read     # scenarios whose file name contains this
```

Read the report to the end, contact sheets included. A FAIL and a WARN both fail the run: a target a little too small is
still too small for a child. The limits are in `audit()` in `tools/playtest.py`.

A new flow gets its own scenario in `apps/porthole/tests/playtests/`, so it keeps being checked. Copy a similar file;
the syntax is in `playtesting.md`. For one quick look, use the `tour` skill.

`make test` alone proves nothing about a screen: most of those tests never draw a frame.
