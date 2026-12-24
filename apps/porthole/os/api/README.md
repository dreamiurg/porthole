# What a game may use

Everything a game or an add-on takes from the device is in this folder: the contract with the shell (`app.h`), drawing,
input and motion, time, save helpers, the how-to card, skills and stars, and the services (`telemetry.h`, `party.h`,
`lan.h`, `air.h`, `lines.h`, `spools.h`, `trace.h`). The rest of `os/` is the runtime's own: the shell, the firmware and
the sim use it, a game never does. `python3 tools/boundary.py` shows what each game includes.

`os/<name>.h` is a one-line forward to `os/api/<name>.h`, so the include paths from before the split still work. New
code outside the games may use either; a new public header goes here, with no forward.

## Version

`version.h` holds the one number for the folder, `PT_API`.

- Adding is minor and leaves it alone: a new header, function or constant, a new entry at the end of a table, a new
  virtual with a default at the end of a class.
- Removing or reordering anything, or changing a signature, a struct's layout or what a call means, adds one to
  `PT_API`, and needs a design note in `docs/specs/` that says why and how the games move over.
