---
name: feature
description: Add or change a game's mechanic, screen, reward, progression or save. Use to specify player behavior, test rules and migrations, and measure device budgets for a port or asset-heavy change.
---

Read the shared `apps/porthole/AGENTS.md` and the game's own brief first.
Use [game-review](../game-review/SKILL.md) to challenge the design and
review one playable sequence before repeating it across more levels.

## Define and test the change

1. State what the player can do, what visibly changes and what makes a
   return worthwhile. Describe entry, completion, Back, sleep and replay.
   Identify the screens that must agree, durable fields, stable IDs and any
   migration. Distinguish one-time rewards from repeatable ones.
2. Start with a failing test in the game's rules layer. Choose a failure
   likely to lose work or grant it twice. For persistent changes, load an
   old save and continue play. For time-based rules, cover midnight, time
   away and clock rollback separately. For replay, specify which state
   belongs to the live game and what survives interruption during replay.
3. Implement the smallest change consistent with the game's own style.
   Prefer extending an existing play loop over adding an isolated menu.
   If first-session behavior matters, plan [telemetry](../game-telemetry/SKILL.md)
   while deciding where the game knows whether an action succeeded.

## Device budget

For ports and large assets, test one demanding scene early, then measure the
whole build. Pair the [visual comparison](../art/SKILL.md) with these results.

- Run `make -C apps/porthole flash-report`. Compare firmware bytes and spare
  space in **one OTA slot** before and after packing. Keep the static DRAM
  limit. Account separately for peak live buffers, decoder scratch space,
  framebuffers and PSRAM. Measure first load, scene change and repeated entry
  on hardware when available. Mark estimates and untested hardware paths.
- If data lives on removable media, test a matching pack, an absent or
  damaged file and an incompatible version. A failure should preserve the
  save and offer a visible way out or retry. Check shared pins and release
  readers on exit and before sleep. Wake, request an uncached scene, then
  exit and reopen. A cached image can conceal a broken remount.
- For new saves, exercise the app contract, corrupt-save tests and
  `make -C apps/porthole run-test_nvs_budget` with all profiles accounted for.

## Acceptance

Run the game's host tests and the [playtest procedure](../playtest/SKILL.md).
Require independent final-build play, source-free first play for major changes
and new games, and no unresolved UI warnings or failures. Verify every
changed screen is reachable and has a way back. Keep the creative verdict,
build and asset identities, findings and retest evidence. Follow the root
`AGENTS.md` review order, including `/simplify`, `/code-review`, resolving
each finding and rerunning the applicable checks.
