---
name: tour
description: Any game (apps/porthole). Use when you need screenshot evidence of a screen or flow, or a quick ad hoc UI audit outside the formal playtest suite. Covers writing a raw snapshot script, running it, building a contact sheet, and reviewing it.
---

1. Write a plain-text script, one command per line. This is the *raw* grammar `apps/porthole/host/sim.cpp` understands directly (see its own header comment, which is the authoritative list if this drifts):
   `tap X Y | hold X Y | down X Y | move X Y | up | wait MS | skip SEC | snap NAME | reset | profile NAME AGE [PIN] | app NAME | newgame KID PET | debug | dbg CMD [ARG] | ui | screen | echo WORD | watch MS | monkey N SEED | reboot | sys WHAT [ARG]` (`sys`: the stub wireless updates and wifi setup, e.g. `sys scan`, `sys joinfail`; see `apps/porthole/AGENTS.md`, `sysmenu.cpp`).
   A line starting with `#` is a comment. Coordinates are logical px, 0-159, inside the circle of radius 80 around (80,80).
   - This is a different, lower-level language than the `expect`/`expect-screen`/`ui-check`/`follow-glow`/`solve-word`/`answer-book`/`wait-until`/`repeat...end` directives used by `apps/porthole/tests/playtests/*.txt` and `make -C apps/porthole playtest` — those are compiled down into this raw grammar by `apps/porthole/tools/playtest.py`, not read by `sim.cpp` itself. Use this raw grammar for a one-off ad hoc script; use the directive language (see the `playtest` skill) for a scenario that should join the formal suite.
2. Use a dedicated simulator working directory for each route. A fresh `build/host/` isolates saves and screenshots. `reset` and `--fresh` delete simulator saves. For a return visit, leave through ordinary controls and reuse the directory with `reboot` or a fresh process. Select the existing profile. A `profile NAME AGE` or `app NAME` shortcut is for a staged tour only.
3. Run from the repository root. Replace `route.txt` with your script. If the game needs external assets, point the simulator at their absolute paths or copy them into the expected location inside the new directory.
   ```sh
   make -C apps/porthole snap
   sim="$PWD/apps/porthole/build/host/snap"
   route="$PWD/route.txt"
   run=$(mktemp -d)
   mkdir -p "$run/build/host"
   (cd "$run" && "$sim" --script "$route")
   ```
   Every `snap NAME` writes `$run/build/host/NAME.bmp`. Name frames in chronological order.
4. Add a `ui` line right after reaching a screen you care about. It dumps that exact frame's hit regions and text boxes (logical px) to stdout — for an indexed game (Pets Club today) each text box prints its drawn and background color index; for an RGB565 game (Biscuit) the same line prints `rgb=RRGGBB bg=RRGGBB` instead. Use this instead of eyeballing the `.bmp` for tap-target sizes or text clipping. `screen` alone just prints the current screen name; `debug` dumps the full stat line from `Game::debugPrint()`.
5. For a contact sheet, name the exact captures from this run. For example, with `snap entry` and `snap outcome` in the script, run the following from the root.
   ```sh
   python3 tools/gallery.py --cols 2 "$run/sheet.png" "$run/build/host/entry.bmp" "$run/build/host/outcome.bmp"
   ```
6. Inspect the native frames as well as the sheet. Check clipping, overlaps and feedback. For a [blind review](../game-review/SKILL.md#prepare-one-blind-sequence), share only numbered captures. Keep the script, labels and debug output with the coordinator.
