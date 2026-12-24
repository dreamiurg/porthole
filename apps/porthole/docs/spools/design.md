# Spools: what it is and why

A workshop tool: touch each spool on the shelf to the reader and take the list to a computer. The screen says only what
the last tag did, because the list is for the computer. Export formats: `addons/spools/export.md`.

- **An add-on, not a game.** It appears only on a board whose reader answered at boot, so nobody else ever sees it.
- **The reader** is a PN532 module set to I2C, on the header the other sensors share (address 0x24). It is asked a little
  each frame and never makes a frame wait.
- **The key salt is not in the repository.** Bambu Lab tags are read with keys derived from it. The owner sets it over
  serial. Without it a spool is still logged by its tag id, and scanning again once the salt is set fills it in.
- **A spool has two tags.** Both carry the same tray id, so scanning either updates one entry.
- **When the log is full the spool scanned longest ago makes room**, and the screen says so.
- **The log is stored in chunks** so one scan rewrites a small part of flash, and a damaged chunk costs only its own
  spools. `RESET` clears the log and keeps the salt.
