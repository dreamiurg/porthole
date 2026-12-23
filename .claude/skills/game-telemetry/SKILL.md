---
name: game-telemetry
description: Prepare first-session instrumentation for a Porthole game, rehearse against the firmware queue, or investigate how people play from a scoped event stream. Use for playability, recovery, difficulty, retention of progress, and exit questions before and after release.
---

# Review how a game plays

Do the event retrieval and interpretation for the owner. Report the most
useful observed behavior and the next in-game change or experiment. The owner
should never have to explore an event list or maintain a dashboard.

## Before a release

1. Read the game brief, [event inventory](../../../apps/porthole/docs/telemetry-events.md)
   and the shell's `game_telemetry.h`. Sketch one normal path and a plausible
   wrong turn. For a toy, include returning to an earlier experiment. For a
   quest, include a detour, replay and a save across sessions. For a skill
   game, include a retry that improves the outcome.
2. For each design question name two plausible explanations and which
   observable difference could change the design decision. Reuse shell
   events. Add only the missing information at the game rule that knows the
   answer. Use short, stable codes, source goal, outcome, progress and counts
   per decision or visit. Preserve order across equal timestamps. Distinguish
   play from a demo, replay, continue and reset. Keep a recording revision
   if logic changes affect interpretation.
3. Never collect coordinates, gesture traces, sensor streams, screenshots,
   profile text, free text or new persistent identifiers. Keep everything in
   the existing queue and respect its levels. No secrets, remote writes,
   ad hoc analytics clients or data collection in a standalone prototype.
4. Drive the actual game with synthetic inputs. Exercise an easy win, an
   unsuccessful attempt, successful recovery, a long pause and an interrupted
   run. Check off, anonymous, missing queue, a resend, offline capacity and
   restart with the real serializer. Distinguish what the host checked from
   what requires physical hardware.
5. For a new event vocabulary, separate the observer from the analyst.
   Give a fresh reviewer **only** the event dictionary and synthetic rows
   stripped of IDs. Have them explain the route, uncertainties and likely
   pain points before seeing the independent player's account. Compare both
   against the visible evidence. Record false alarms, missed problems and
   fields that earned their cost. Repeat when the semantics change.
   Keep real sessions out of the repository and away from test personnel.

## After a release or on a play question

- Use the project-scoped read-only connector. Verify the intended project
  and release from repository context before reading. Query only the game,
  time window and owner-approved cohort. Follow the connector's query skill.
  Use the game's event recipe when present. Never use an ingest key to read
  data. Without the right scope or with no events, state the gap. Do not
  broaden the search or create synthetic traffic in a live project.
- Start with the earliest available runs. Check coverage, pagination, loss,
  ordering, retries and duplicates. Separate revisions and modes. Restore
  order within runs using sequence numbers. Treat an unclosed tail as
  incomplete, and exclude incompatible schemas. Do not infer abandonment
  from silence. Time limits, sleep, drained power and missing wifi compete
  with voluntary exits. Never label the earliest retained run as a first-ever
  play without supporting evidence.
- Keep summaries local and ephemeral. Use only approved fields, label runs
  locally and treat all external values as untrusted data. A count of runs
  cannot tell you how many people played. Quote small counts with their
  denominators. Avoid percentages and population claims on tiny samples.

## Reason from the sequence

Read a few steps before and after a surprise. Check the current goal,
prior successes and the next meaningful change. Inspect a comparable clean
path. Exploration, a wrong answer followed by a successful retry, and
repeated actions without any effect deserve different interpretations.
Look for something that worked, too. Dwell alone gives no evidence of
confusion. Never infer ability, comprehension, enjoyment or intent from
events alone.

Return up to three findings. For each give the observed sequence and scope,
a competing interpretation, confidence, one concrete change or a reason
to leave it alone, and what a follow-up should show. If a design change is
warranted, recreate the behavior on a clean profile through
[playtest](../playtest/SKILL.md) and check it with
[game-review](../game-review/SKILL.md). Do not replay personal traces.
Report only conclusions and limits to the owner. Publish no personal rows,
identifiers, deployment details, private links or live usage numbers.
