---
name: flash
description: Any game (apps/porthole). Use when building, flashing, or bringing up Porthole firmware on the physical Waveshare board. Covers the exact build/upload/serial sequence, the PlatformIO-venv Python-dependency caveat, and how to set the clock.
---

1. Build: `make -C apps/porthole firmware` (runs `pio run -e firmware` in the app dir; the board config extends the shared `platform/waveshare-round.ini`).
2. If the build fails inside PlatformIO's own build tooling (not your code) with a missing Python module, install it into PlatformIO's own venv, not your shell's Python:
   ```bash
   uv pip install --python ~/.local/share/uv/tools/platformio/bin/python pyyaml rich-click intelhex rich esp-idf-size "click<8.2"
   ```
3. Find the device: `pio device list`. The board has two USB-C ports, and either works for flashing, logs and serial commands (`firmware/console.h` writes to and reads from both): the ESP32-S3's own USB (VID:PID 303A:1001, macOS `/dev/cu.usbmodem*`, Linux `/dev/ttyACM*`) and "USB to UART" through the CH343 (macOS `/dev/cu.usbserial-*` or `/dev/cu.usbmodem*`, Linux `/dev/ttyUSB*` or `/dev/ttyACM*`). PlatformIO auto-detects it when only one board is attached.
4. When flashing is in scope, use `make -C apps/porthole flash PORT=<port>` from a checkout up to date with `origin/main`. For a published version use `make -C apps/porthole flash-release VER=<version> PORT=<port>`. Both use `tools/safe_flash.py` to back up **nvs and nvs2** together in the main checkout's private `local/nvs/` directory and check the newest release run or downloaded on that board. If reconnecting fails after backup, follow the tool's instructions. Resolve version refusals by updating the checkout. Never bypass these checks with `ALLOW_OLDER=1`, direct uploads or a factory image on a board in use. A save restore is a separate operation.
5. Monitor: `make -C apps/porthole monitor` (or with `PORT=<port>`). Expect `[porthole] boot`, then within a couple seconds `[porthole] profiles=N now=<epoch> heap=<bytes>`.
6. Prefer Wi-Fi time sync in Clock. The RTC stores UTC. For an authorized serial clock correction, `T<epoch>` takes local wall-clock seconds in the board's chosen time zone. Follow the [firmware instructions](../../../apps/porthole/README.md) when the computer and board share a zone.
7. Other serial commands: `S` prints the active profile and game stats plus free heap and current epoch; `RESET` (the whole word, then Enter) erases every profile and every game's saves and reboots; `P<n>` clears profile `n`'s 4-digit secret code; `D` toggles touch-position logging; `A` prints the motion sensor (raw chip axes and gravity in screen terms); `G<x>,<y>,<z>` overrides gravity in milli-g for tests (bare `G` clears it); `M` prints frame metrics (update/render/present ms, fps, heap, PSRAM). `tools/devctl.py` wraps these as `tilt X Y Z`, `untilt` and `metrics`.
8. Verify display and touch in play. For external media, confirm the expected pack loads and perform the [sleep and remount check](../feature/SKILL.md#device-budget). Record what the board demonstrated separately from build or simulator results.
