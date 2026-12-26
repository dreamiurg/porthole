# Everything the board sends

This list is complete. Adding to it, or adding a field to anything on it, is a product decision for the maintainer.
Root `AGENTS.md`, rule 4.

## Over the internet

| What | To | When | Carries |
| --- | --- | --- | --- |
| Update check and download | GitHub releases | daily, and on Check now | nothing about the board's users |
| Island picture download | GitHub Releases over HTTPS | when Island opens or retries with missing or damaged art on a microSD card | pack ID and firmware version, no player or save data |
| Clock sync | NTP | when online | nothing |
| Time zone guess | ipapi.co | on a new network or on Detect | the public IP address |
| Radar's aircraft | adsb.fi | every 5 s, only while Radar is open | home rounded to about 1 km |
| Radar's routes | adsbdb.com | while Radar is open | callsigns of planes nearby |
| Setting home | OpenStreetMap Nominatim | once, when a grown-up taps OK | the typed address, which is not kept or logged |
| Usage stats | PostHog, or a backend set on the SD card or over serial | every few minutes while on | what was played, battery voltage and charge |

**Usage stats** are on by default with one switch for a grown-up (Settings > Device 1/3), and an Off is kept. They carry
a board id (a one-way hash of the chip's factory id, not the MAC) and a player id per profile, made from a salt that
stays on the board, the slot and the name. Never a name, and never what a kid typed, read or was told. Events:
`apps/porthole/docs/telemetry-events.md`. The ingest key in the firmware is public by design.

With personal usage stats, Dawn's host summarizes the pair's river trip in
`dawn_river_choice`, `dawn_river_stage` and `dawn_river_end`. These cover job and channel
choices, action counts by role, timing, checkpoints and outcomes. No partner ID,
touch coordinates or sensor readings are included.

A failed request logs its address without the query, because the query can hold where home is.

## Over the home network

While Spools is open on a board with a tag reader, the board serves its spool log over plain HTTP: what the spools'
tags say, nothing about anyone.

## Board to board

Games played together use ESP-NOW broadcasts on channel 1. They never reach the internet and are not encrypted, so any
radio in the room could read them.

| Game | On the air | Carries |
| --- | --- | --- |
| Rally | for a second on the first race's how-to card, and while its track cards, their menus or a race together are open | profile name, avatar, the race, the kid's hidden difficulty level per track |
| Tangle | in its lobby and a match together | profile name, avatar, the match |
| Tangle | on the how-to card, through the first match after it, and on the title once another board was heard | that a board is here, with no name |
| Dawn | from choosing Tap or Tilt until leaving the pair | the area, both animals' places, steering and bell choices, shared quest progress (stage, timers, bun position, carrier, gate, path, switches, river trip board, house place, water, jobs, wrong tries, boards done before and gold rims, the mine's pile, posts, places and wrong tries) and the pair's merged finds, with no name or avatar |

There is no switch for playing together: the radio is on only in these moments.
