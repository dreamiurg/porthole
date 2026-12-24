---
name: feature
description: This skill should be used when adding or changing anything a player can do or see in a Porthole game or in the launcher - a mechanic, screen, button, reward, unlock rule, setting or saved field - including requests like "add a new mode", "make the button do X", "add a new game", "add a hat to the shop" or "save the kid's choice". It covers settling the behaviour first, testing the rule before the screen, and what proves it works.
---

# Build a feature

Most bugs here come from two places: a screen that keeps its old state when it is opened again, and a reward or save
that goes wrong when the clock jumps or the power goes. Settle both before writing code.

## 1. State the contract

Write down, in a few lines:

- What the kid does, and why they would come back to it. Prefer making an existing loop richer over adding a separate
  activity to a menu; a lonely menu item is opened once.
- Entry, play, finish, replay, going back, and falling asleep in the middle.
- What pays once and what pays every time. Answer for a double tap, a restart, midnight and a clock set back.
- What is saved, and whether any order or id becomes permanent.

Read the app's `AGENTS.md`, the game's own, and its `docs/<game>/design.md`. A choice there usually has a playtest
behind it. If the feature needs to undo one, say so instead of changing it quietly.

For its pictures use `art`, for its words `content`. If the mechanic or the numbers are still open, use `game-design`
first.

## 2. Test the rule, then build the screen

1. Write a failing test for the rule, without drawing. Cover the outcome and the ways progress could be lost or paid
   twice. For a saved field, load a real older save (`apps/porthole/docs/platform/saves.md`).
2. Write the smallest change in the style around it. No heap allocation while a frame is drawn: a slow frame shows.
3. Trace every way into and out of the screen. Leave nothing from the last visit visible.

## 3. Prove it

| Changed | Proof |
| --- | --- |
| Any rule | `make check` |
| Anything visible | look at it with the `tour` skill, then `make ci` |
| Radio, saves, clock, sleep, touch or tilt | the matching target in `apps/porthole/docs/platform/testing.md` |
| Something new for kids to find | an entry with the `kid-news` skill |
| Play or UI | the `playtest` skill |

Update a brief or design doc only when a decision or a reason changed. Record the reason, not the code. Then use `ship`.
