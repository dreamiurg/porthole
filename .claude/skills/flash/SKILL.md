---
name: flash
description: This skill should be used when working with a physical Porthole board - "flash the board", "put this build on the device", "the board does not boot", "read the serial log", "set the clock", "restore the saves", "firmware build fails" - and when changing or bringing up code in apps/porthole/firmware.
---

# Flash and check a board

A board in use holds children's saves, and they exist nowhere else. Every rule here protects them.

## Never

- **Never flash around `make flash`** with `pio run -t upload` or esptool. It copies the saves first and refuses a build
  older than what the board has run, which could not read newer saves.
- **Never set `ALLOW_OLDER=1`.** If it refuses, update the branch from `origin/main`.
- **Never write a `factory.bin` to a board in use.** It is the whole flash, saves included.
- **Never send `RESET` over serial** without the owner asking. It erases every profile.

## Flash

1. `make -C apps/porthole firmware`. If PlatformIO itself misses a Python module, install it into its own environment:
   ```bash
   uv pip install --python ~/.local/share/uv/tools/platformio/bin/python pyyaml rich-click intelhex rich esp-idf-size "click<8.2"
   ```
2. `make -C apps/porthole flash`, with `PORT=<port>` if several boards are attached (`pio device list`). Either USB-C
   port works.
3. If it says the board stopped answering, unplug it, plug it in and run the same command. The copy is already safe.
4. `make -C apps/porthole monitor`. Expect `[porthole] boot`, then a line with the number of profiles.
5. After bench work, `make -C apps/porthole flash-release` puts a release back. A "dev" build never updates itself, so a
   board left on one stays there.

## Clock

Set it if the log says the clock was not running. It takes local seconds, so plain `date +%s` is hours off:

```bash
printf 'T%s\n' "$(python3 -c 'import time; print(int(time.time()) + time.localtime().tm_gmtoff)')" > <port>
```

A board that ran the old standalone Biscuit firmware always needs this, even if its clock runs: that firmware kept UTC.

## Restore

- A published release: `make -C apps/porthole flash-release VER=x.y.z`. It makes the same copy, and refuses a release older
  than what the board has run, for the same reason.
- A copy of the saves, from `local/nvs/<mac>/` in the main checkout. The two stores go to different places, and a mix-up
  overwrites the start of the firmware: an `nvs-*.bin` at `0x9000`, an `nvs2-*.bin` at `0xFF8000`. This is the only
  use of esptool:
  ```bash
  pio pkg exec -p tool-esptoolpy -- esptool.py -p <port> write_flash <address> <copy>
  ```

## Report

Say what was seen and what was assumed. A clean build and log do not show that the picture or the touch works; someone
has to look. Serial `S` prints state, `M` frame times, `A` the motion sensor; `firmware/main.cpp` has the rest.

Before changing `firmware/`, read `apps/porthole/docs/platform/firmware.md` and `docs/hardware.md`. `platform/` is
shared by every app, so a change there needs all of them built.
