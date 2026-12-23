# Race again and Tracks after a first race

A first-race tester tapped a little low on "Race again" and got the track cards: "Tracks" started 2 logical px under it.
The two buttons now sit 8 logical px (2.6 mm) apart, and a tap between them does nothing.

![Results after a first race with four players, and the race that Race again starts](pr.png)

**Independent pass** (emulator roleplay, source-free): Oki, an invented 6-year-old who has never played Rally, reads
short words slowly and often taps low, sideways or twice. One race steered by hand, the others skipped to the finish.

Accepted. The middle, edges, slow presses and double taps on Race again all start the same track again; taps in the gap
and 3 px to either side do nothing; Tracks opens the cards; the home sign and the second race's Replay / Tracks work.

Left as they are, all minor:

- A tap in the gap gives no feedback; the kid taps again.
- The buttons have no pressed look (older).
- A slow second tap on the edge of Tracks (half a second or more later) lands on Times or Car on the cards.

Checks: `lowTapOnRaceAgain` in `host/test_racing.cpp`; the UI audit of this page in `tests/playtests/a0_racing_flow.txt`.
