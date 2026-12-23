---
name: playtest
description: Any game (apps/porthole). Use before calling gameplay/UI changes done. Requires an independent child-perspective emulator playtest and iterative game/brief refinement, then supplementary automated playtests and report inspection.
---

Run [game-review](../game-review/SKILL.md) alongside this workflow. Never
give the player its expected answers, solution frames or findings. For a
browser-only prototype use the game's documented entry point and tests.
The simulator commands below apply to games in the shared runtime.

Before the automated steps below, dispatch an independent `playtester` for the
**required black-box playthrough**, child-perspective brief, qualitative
assessment and iteration loop in `apps/porthole/docs/playtesting.md`. Every game's
gameplay/UI change needs actual final-build play through visible controls; new
games and major changes need a source-free first-play agent. Specify target age,
reading/experience and imprecise touch/tilt behavior; test curiosity, wrong
choices, recovery and boredom alongside completion/replay/exit. Iterate on game
mechanics, controls, player instructions and the playtester brief, then retest
until the documented acceptance is met. Preserve persona/brief revisions, build
hash, outcomes, findings, screenshots and inputs. The implementer's own run is
supplementary. If independent play is blocked, leave the gate incomplete.
Debug fixtures, state-aware bots, unobserved trace replays and green CI cannot substitute for
this pass. Keep hidden-state probes and the automated work below separate from
the black-box session. Documentation-only/non-player-visible changes are exempt.

## Follow-up probes after free play

- **Touch.** Check that moving a mouse alone reveals no touch affordances.
  Try the most inviting object, its edge and a nearby empty patch. Record what the player
  expected and what they tried after a miss. Does the cue identify a usable
  target? Can they recover once it fades? Try dragging off, releasing over
  a neighbor and tapping again during a transition. Watch for accidental
  advances, stale hints and a release that activates the next screen.
- **Loaded progress.** Leave after a meaningful change. Restart the simulator
  with the same profile and open the game through the launcher. Can the player
  infer the current goal? If replay exists, revisit an earlier step, back out
  midway and reload. Compare the active task, earned progress and rewards to
  the original checkpoint. Also try finishing the replay. Check that the
  intended return path still works and one-time rewards stay single.

## Supplementary simulator checks

1. `make -C apps/porthole playtest` builds `snap` and `snap-asan`, then runs `python3 apps/porthole/tools/playtest.py` against every scenario in `apps/porthole/tests/playtests/*.txt`. It writes `apps/porthole/build/playtest/report.md` and one contact-sheet PNG per scenario under `apps/porthole/build/playtest/`.
2. To iterate on one scenario instead of the whole suite: `python3 apps/porthole/tools/playtest.py 05_read` (matches file names in `apps/porthole/tests/playtests/` by substring; space-separate several substrings, e.g. `06 monkey`).
3. Read `apps/porthole/build/playtest/report.md` top to bottom, not just the summary line:
   - **Scenario table**: pass/fail, check count, and UI FAIL/WARN counts per scenario. The report's own header states the rule: a scenario fails on a failed directive, a crash, a sanitizer report, or any UI finding — **FAIL and WARN both fail a run (warnings are errors)**.
   - **UI findings table**: one row per (severity, rule, screen), with example findings and which scenario saw them. `<details>` blocks below hold the complete list when there are more than a few.
4. Know the rules the audit applies (from `apps/porthole/tools/playtest.py`'s `audit()` — check there if a threshold matters and this drifts):
   - **target size** — FAIL if the smaller dimension is under 18 logical px (6 mm); WARN below the 24 × 22 logical pixel minimum. The repo's real floor (apps/porthole/AGENTS.md hard constraint 1) is 24x22 — a WARN here is still a constraint violation, not optional polish.
   - **round edge** — FAIL if less than 85% of a region's area is inside the circle, or its center is more than 70 px from (80,80).
   - **overlap** — FAIL if two regions share more than 4x4 px (WARN instead if one fully nests inside the other, e.g. a badge on a button).
   - **spacing** — WARN if two regions are under 2 px apart without overlapping.
   - **clipped text** — FAIL if any corner of a text box is more than 79 px from (80,80).
   - **contrast** — FAIL under 2.5:1 (WCAG luminance ratio), WARN under 4:1. For an indexed game this comes from `textLog`'s palette indices; for an RGB565 game (Biscuit) the sim's `ui` dump prints `text x y w h rgb=RRGGBB bg=RRGGBB` instead, and `tools/playtest.py` computes contrast straight from those RGB values.
   - **dead screen** — WARN if a screen has no tappable region at all (screens where the whole glass is one button — splash, celebrate, intro, gift — are exempt).

   The contact sheet (`make_sheet()`) keeps the 160px round-trip only when the snapshot is an exact 3x nearest-neighbor replicate (an indexed game), and otherwise resamples straight from 480 to 320 so native RGB565 screenshots stay sharp.
5. For a quick ad hoc check of one screen outside the formal suite, write a short raw script instead (see the `tour` skill) and use its `ui` command — faster, but it prints raw hit-region/text-box numbers; it does not apply the FAIL/WARN rules above for you.
6. To add a new formal scenario, add a file under `apps/porthole/tests/playtests/` using the directive language (`expect`, `expect-screen`, `ui-check`, `sheet`, `follow-glow`, `solve-word`, `answer-book`, `wait-until <key>=<value> <max ms>` (40 ms waits up to the first frame whose `debug` shows it, so a check doesn't hang on exact timing), `repeat N ... end`, plus raw sim commands from the `tour` skill) — read an existing scenario file and `apps/porthole/tools/playtest.py`'s `play()` function first; directives are compiled into a raw sim script under the hood, they are not understood by `apps/porthole/host/sim.cpp` directly.
7. Route supplementary FAIL findings, monkey timeouts and sanitizer errors to the appropriate owner, and have the independent `playtester` retest any resulting player-visible changes. The independent pass above is mandatory even when the automated suite passes.
8. Never call a UI or gameplay-feel change done from `make -C apps/porthole test` alone — `apps/porthole/host/test_pet.cpp` never renders a frame, so it cannot catch a layout, contrast, or feedback problem.
