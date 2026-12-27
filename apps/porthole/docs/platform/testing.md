# Beyond `make check`: the deeper test targets

Each is described in the header it names. Every failure prints a line that replays it.

| Target | Use it after changing | Notes |
| --- | --- | --- |
| `make ci` | anything a player sees | sanitizers, coverage, playtests; the PR runs it, by hand it reproduces a failure |
| `make playtest` | a screen, input or flow | report in `build/playtest/report.md`; any FAIL or WARN fails |
| `make same [BASE=REV]` | code meant to change nothing | every frame, event and saved byte must match; CI runs it |
| `make chaos` | radio, saves, clock, sleep, touch, tilt | seeded faults: `host/chaos*.h`, `host/power.h`, `host/touch_noise.h` |
| `make fuzz` | a parser of bytes from air, flash, SD or network | `host/fuzz.h`; a fixed crash joins `host/fuzz/<target>/` |
| `make playtest-touch` | touch handling | every scenario through a noisy touch panel |
| `make webemu` | to play by hand | browser at `http://127.0.0.1:8765` |
| `make web` | the `--serve` protocol | porthole.games drives released builds with it: keep old commands working |

`make chaos` takes a seed window per kind (`SEEDS`, `POWER_SEEDS`, `TIME_SEEDS`, `IMU_SEEDS`, `TOUCH_SEEDS`,
`MARBLE_SEEDS`). `SEEDS` covers the games played together (Rally, Tangle, Dawn), their party and sleep. The Chaos
workflow sweeps new seeds when enough code has changed; start it by hand after a change in the
table's `make chaos` row. `CHAOS_TRACE=1` on a replay shows the end state. The sweeps run side by side, and each
prints how long it took: one that doubles is a finding, not a reason for a longer limit.

- Two boards together: `python3 tools/together.py OUT --game racing|tangle --players N [--chaos ROOM]`.
- A way out that takes a hold is a `ui::Hold`, stepped only on the screens where a hold leaves. The touch sweep learns
  from it which signs to hold; there is no list to add a new game to.
- A new saving game gets a line in `base()` of `host/test_saves.cpp`; a new network frame gets a fuzz target.
- Host builds use `-ffp-contract=off` so seeded replays give the same numbers on every compiler.
- `make check` skips Biscuit's art check when `node` is missing. CI does not.
