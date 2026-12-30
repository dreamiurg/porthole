# The board layer: decisions and traps

`firmware/` is the only code that includes Arduino headers. `board.h` is the hardware contract: read it and grep for
callers before changing a function in it. Pins, panel and power: `docs/hardware.md` at the repo root.

## Display

- A flash write stops the panel's scan-out of PSRAM. Every update therefore switches to a small screen held in
  internal RAM first; `update_gate.h` is the handshake that lets no write begin before that. Keep both.
- The RGB panel driver is a pinned copy in `firmware/vendor/rgb` with local patches (see its README). A frame buffer is
  reused only after its last rows are copied out; VSYNC does not prove that.
- The panel scans two 10-row buffers in internal RAM, and each must be refilled in 342 us or the picture below it jumps
  for a refresh. The DMA engine does that copy (`panel_feed.h`): the CPU is too slow at it while both cores draw. The
  engine reads PSRAM behind the cache, so a frame is written back before it is presented.
- Serial `M` counts it: `short` is refreshes that jumped, `late` is refills that missed their turn. Both stay at 0 while
  a game draws, a save or the usage log erasing flash included: the refill interrupt runs while flash is busy, so
  nothing it calls or reads may be in flash or PSRAM. `tools/isr_ram.py` checks that after each firmware build.
- An indexed frame rewrites only the rows that changed. Anything else drawn into the buffer must reset that record.

## Memory

- Static internal RAM is capped (`custom_dram_static_max`); a build over it fails and lists the largest symbols.
  Long-lived objects go to PSRAM with `psram::make`.
- PSRAM is about 14 times slower for random access. A game may borrow internal RAM for one hot buffer (`mem_take`
  through `AppEnter::svc`). It is lent only while a wireless update keeps its share, recalled in the dark, and given
  back in `leave()`.
- The firmware builds at `-Os`; drawing files switch themselves to `-O2` with a board-only pragma.

## Radio

`net.cpp` owns the radio, and a job in its own file (`radar.cpp`, `spools_export.cpp`, `lookups.cpp`) gets what it needs
from `net_job.h`. It reads an answer through `Https::body()`: on a TLS connection the client's own `readBytes()` ends
early (`body.h`), and `getString()` waits without limit for a server that goes silent.

Never reset the chip under a radio job: it hung in the reset, for the seconds the RTC watchdog takes, when Restart now
met a telemetry upload. `RestartGate` (`update_gate.h`) waits for the job to end and lets no other start.

One job at a time: update check, clock sync, telemetry, wifi scan, home lookup, Radar, games together, the Spools
server. A long job holds the radio while its game is open and must let go when the game closes **and** when the screen
goes dark, or the nightly update never runs. Games together use ESP-NOW broadcasts on channel 1; the receiver decides
who a frame is for and checks every field.

## Updates

- Once a local day, in the dark, the board reads its channel's newest version and streams it into the spare slot. It
  starts on the next power-on. A "dev" build checks but never downloads.
- A new image marks itself valid only after its first frame and a check of free RAM, and before the shell opens any
  save, so a rollback never meets a save it cannot read.
- `partitions.csv` cannot change for boards in use: `nvs` stays at 0x9000, each app slot is 7.9 MB, and the coredump
  partition holds telemetry's log below and `nvs2` above.

- During a USB install the chip runs esptool's flasher, not this firmware. The picture then comes from `install_screen/`:
  a program that the website loads into RAM beside the flasher. It starts the panel with a circular DMA list and returns.
  `build.sh` there makes the committed `install_screen.bin`, which the website pins by checksum. Its addresses hold only
  for the flasher in the esptool-js version that the website pins: check them again when that version changes.

## Sleep and USB

- Light sleep stops the chip's own USB but leaves the port listed on the computer, silent. So the board never sleeps
  while a computer is there, even when asked (top strip, face down): it stays dark, and sleeps once the cable is out.
- The chip's own answer to "is a computer there" drops out for moments with the cable in, so a no counts only after 5 s
  (`os/usb_host.h`). Ask that, not `board::usbHost()`.
- The CH343 port can't be seen, so a serial byte there counts as a computer for 10 minutes, or for as long as
  serial `E<minutes>` asks (`devctl.py awake`). A restart ends that. A charger is not a computer.
- Three things end a sleep: a finger, a computer on the USB line, and a line typed on UART0. Only the finger lights
  the glass. Anything else goes back to sleep.

## The handheld controller

- A stick and two buttons on the I2C socket (`accessories/handheld` at the repo root; `handheld.h` here). The stick is
  added to gravity as a virtual tilt before anything else sees the frame, so every tilt game plays with it and no game
  knows. The buttons stop at serial `pad`: handing them to games would change `os/api/`.
- It is added to the real tilt, not put in its place: replacing would jump each time the stick left or reached the middle.
- It shares two wires with touch and can be pulled off mid-byte. So its reads wait 5 ms at most, a failed one clocks the
  bus free, three in a row drop it, and a missing one costs a probe every 3 s. While something shorts the bus, touch
  is dead whatever we do; it must come back once the short is gone.
- It sleeps by itself when the bus goes quiet, and any traffic wakes it. So nothing may start polling I2C while the
  board sleeps, or the controller drains the battery.
- After a game opens the stick waits until it has been at rest once (`handheld::Rest`): a held one would become the
  game's neutral.

## Battery and clock

- There is only a voltage to read, no charge signal. Charging is inferred (`os/battery.h`), so a change there needs
  `host/test_battery.cpp` and the sleep sweep in `make chaos`. Design:
  `docs/superpowers/specs/2026-11-28-battery-design.md` at the repo root.
- The RTC and running clock are UTC; games see local seconds. Zones come from a bundled catalog and our own rule
  evaluation, never the C library's, which differs between board and host.

## Host tests cannot see

The touch controller's own filtering, I2C timing, real sleep current, frame rate and the radio jobs themselves. Say so
instead of claiming them. What Radar and the two lookups make of the answers they get is tested: `radar_planes.h`,
`lookup_answers.h`.
