# Everything the board sends

This list is complete. Adding to it, or adding a field to anything on it, is a product decision for the maintainer.
Root `AGENTS.md`, rule 4.

## Over the internet

| What | To | When | Carries |
| --- | --- | --- | --- |
| Update check and download | GitHub releases | daily, and on Check now | nothing about the board's users |
| Clock sync | NTP | when online | nothing |
| Time zone guess | ipapi.co | on a new network or on Detect | the public IP address |
| Radar's aircraft | adsb.fi | every 5 s, only while Radar is open | home rounded to about 1 km |
| Radar's routes | adsbdb.com | while Radar is open | callsigns of planes nearby |
| Setting home | OpenStreetMap Nominatim | once, when a grown-up taps OK | the typed address, which is not kept |
| Usage stats | PostHog, or a backend named on the SD card | every few minutes while on | what was played, battery voltage and charge |

**Usage stats** are on by default with one switch for a grown-up (Settings > Device 1/3), and an Off is kept. They carry a
board id (a one-way hash of the chip's factory id, not the MAC) and a player id per profile, made from a salt that
stays on the board, the slot and the name. Never a name, and never what a kid typed, read or was told. Events:
`apps/porthole/docs/telemetry-events.md`. The ingest key in the firmware is public by design.

## Over the home network

While Spools is open on a board with a tag reader, the board serves its spool log over plain HTTP: what the spools'
tags say, nothing about anyone.

## Board to board

Games played together use ESP-NOW broadcasts on channel 1. They never reach the internet and are not encrypted, so any
radio in the room could read them.

| Game | On the air | Carries |
| --- | --- | --- |
| Rally | while its track cards, their menus or a race together are open | profile name, avatar, the race |
| Tangle | in its lobby and a match together | profile name, avatar, the match |
| Tangle | on the how-to card and through the first match after it | that a board is here, with no name |
| Dawn | from choosing Tap or Tilt until leaving the pair | the shared game state, with no name or avatar |

There is no switch for playing together: the radio is on only in these moments.
