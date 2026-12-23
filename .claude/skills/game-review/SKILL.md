---
name: game-review
description: Run creative review for a game pitch, prototype, mechanic, story, artwork or playable update. Coordinate independent design critique, visual and narrative continuity, blind play, corrections and proof on the current build. Applies to all game genres, including toys and browser prototypes.
---

# Creative review for games

Run the applicable stages as work progresses. Use the game's brief and audience
when available. A pitch ends at design review. An art correction can start at
the affected sequence. Internal refactors have no creative gate.

## 1. Challenge the idea before committing to assets

Write one sentence each about the audience, the pleasure of playing, the first
meaningful action, what changes because of it, and a good place to stop.
Separate required choices from assumptions. Give a fresh `game-critic` the pitch
or rough storyboard and the audience alone. Ask for an independent design read:

> Describe what you would actually do, why it matters and what you would try
> again. Which choice could be replaced by a Next button without changing the
> experience? Where would you give up? Identify one risky assumption and the
> smallest playable experiment that could disprove it. Name what to preserve.

Compare the read with the intended experience. Resolve differences in the
prototype. For a toy, check freedom to experiment and visible cause and effect.
For a skill game, check mastery, fair failure and recovery. For a puzzle, give
the player evidence before requiring an inference. Respect the requested
approval point. A critic's recommendation cannot grant approval.

## 2. Review the first playable sequence early

Take one path from entry to a meaningful outcome before making more content.
Give a **new** critic the audience and visible sequence using
[game-continuity](../game-continuity/SKILL.md). Keep the expected answers,
source, findings and author commentary with the coordinator. Use a separate
context from the design critic. If named agents are unavailable, dispatch a
fresh agent without inherited turns using the same brief.

Maintain a small coverage table in the playtest record. Each row identifies a
decision or transition, its prerequisite, what the player sees and does, the
result they should notice, and the actual evidence. Include a plausible
mistake, recovery and any genuinely different branch. At each rejoin ask if
a required fact, item or skill was available on **every** incoming path. Check
the shortest path, including skipped optional content. For generated worlds
keep a reproducible seed and try a contrasting layout or boundary case.
For ongoing play cover one loop, a change of strategy and a return visit.

For each tested route, collect chronological, native-size, player-visible
frames, including the moment before and after important actions. Keep the
input trace separately. Capture the real crop with controls and text. If a
picture is briefly unobscured, include that beat and its duration too. Check
transient effects in motion. Still images alone cannot show pacing or control
response. Use the game's actual entry point and build artifact. Examples include
the host simulator and a self-contained browser build. Include asset versions
separately when the executable loads loose files.

### Prepare one blind sequence

Start with a clean simulated profile. Keep the same save for a return visit.
From the repository root with Python 3.11+, set `build` to the executable
or packed HTML used in play. For external data use `--asset "$pack"` on
both commands, repeated in load order for multiple files. Omit it for a
self-contained build. Pick a new directory per route and revision.

```sh
tool=.claude/skills/game-review/scripts/frames.py
run=output/reviews/pass-01
python3 "$tool" pack "$run" --build "$build" --asset "$pack" -- output/entry.png output/action.png output/result.png
python3 "$tool" check "$run" --build "$build" --asset "$pack"
```

Share only `$run/frames/` with the critic. The adjoining manifest maps numbered
frames to source basenames and hashes. Use clean captures without sensitive
metadata or debug overlays. The tool preserves bytes. Recheck against the
current build before signing off. A mismatch requires fresh evidence. Matching
hashes establish file identity and order only. Verify the game loaded the
listed files during capture. A missing pack can leave a usable menu and
produce plausible screenshots without ever exercising the revised content.

## 3. Play independently and close the loop

Use the [playtest skill](../playtest/SKILL.md) and
[playtesting procedure](../../../apps/porthole/docs/playtesting.md) for the
independent final run. Keep the player blind to the routes, planned solution
and critic's findings. For a major change use a fresh player. A reviewer who
has seen the frames cannot stand in for that player. Let them choose first,
then cover any unvisited branch in a separate pass. Preserve unsuccessful
attempts and the first voluntary stopping point.

For each finding record severity, affected route and frame or input, observed
evidence, player consequence, owner, resolution and retest evidence. Distinguish
a contradiction from an aesthetic preference. Route pacing and rules to
design, staging and crops to art, motivations and clues to writing, and
controls and state to engineering. Fix established problems within scope.
If the review missed a repeatable class of failure, improve the shared brief
without inserting a particular game's answer.

- **Blocked** when required evidence, independent review or a retest is missing.
- **Revise** when the core idea fails in play, a route depends on missing
  information, required art or feedback is hidden, or another Blocker or Major
  remains. Rebuild, capture the changed sequence with its neighbors, replay
  affected branches and repeat the applicable independent checks.
- **Ready** when current evidence supports the intended experience, required
  play and recovery passed, and every lesser finding has a resolution or a
  documented impact and reason to defer. Record what was preserved, residual
  risks and the exact scope tested. Require new eyes for first-time claims.

Keep the record with the game's existing playtest evidence. Code checks and
code review remain separate. Do not add network calls, credentials or model
jobs to build CI for this workflow.

Before release, use [game-telemetry](../game-telemetry/SKILL.md) to check
which uncertainties play events can resolve. Bring any observed issues back
through a clean playtest and review the relevant screens.
