# Checking for updates on a test build

An independent adult tester used the host simulator built on `6718eb9a` with the update changes
in this revision. The SHA-256 of `build/host/snap` was
`29a3da018b4b37368388f3a1f1a8bcb6922b36f9e1b3ae364c28e5ba37cf6eec`.

> As a grown-up, try to learn what version runs and whether updates work, check, and return, judge legibility. Only visible inputs.

The tester knew the five-second hold to enter Settings. Both scripts start from a
fictional profile and set the installed version to `test-0.49.23`. Run each with
`snap --script` in an empty working directory containing `build/host/`. Fresh
processes reproduced all 14 captured frames byte for byte.

- [Check and return](trace.txt). The full version fit beside Running. The tester could
  distinguish [unchecked](02-updates.png), [checking](03-check.png) and
  [up to date](04-current.png), then return through both back arrows.
  The simulator's `sys current` reply echoes the installed label in Newest.
  A release channel supplies a numeric version.
- [Cancelled hold and recovery](retry-trace.txt). The follow-up asked for an early
  release and a second attempt. Releasing [kept Settings closed](retry-04-released.png).
  After waking the screen, a full hold and an off-center tap [opened Updates](retry-06-updates.png).

The visible state changes and a single check button made the result clear.
The reviewer found no clipping or dead ends. No UI fix was needed.
This pass covers the menu. It simulates the network response and exercises no flash writes.
