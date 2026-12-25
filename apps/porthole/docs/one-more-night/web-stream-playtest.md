# Playing in a browser while the pictures arrive: playtest

An independent tester played as Pip, eight, a fluent but impatient reader who
got a link to the browser player. The goal was to find The Wrong Island in the
launcher and play for as long as it held Pip. The tester saw only the screen
and tapped or dragged; no source, logs or debug commands. This was an agent
acting a child on a simulated phone (390 px wide, 4 Mbit/s, 150 ms) and
desktop (1280 x 800, 20 Mbit/s, 40 ms), not a child or a board.

**First pass.** Pip finished the Portugal chapter and began Iceland. Almost
every picture was complete at the first look and no tap was lost. A reload,
and a visit to another game, came back to the same page. The offline part did
not count: the test browser had not really gone offline.

**Second pass**, on `0db63e40` with a fresh profile and a working switch.

| Tried | Seen |
| --- | --- |
| A tap every quarter second through ten screens | Each came once and in order |
| Offline in the middle of the story | Five more screens and the tile puzzle worked, then the loading card |
| The house on that card, still offline | The launcher; another game opened |
| Back online | The solved puzzle came by itself within 3 s |
| First opening while offline, then online | The card, then the title within 3 s |

**Findings**

- Fixed: the card said "Loading pictures" for as long as the line was gone.
  After ten seconds it now says "No internet yet". Checked in a browser, not
  replayed by the tester.
- Left: on a slow line a page that is still arriving shows dark bands for a
  second or two. Its text and buttons come first.
- Left: with no line, a tap aimed at a button near the top can hit the card's
  house instead. The story keeps its place.

**The whole story.** The recorded routes, [Portugal](native-direct.txt) and
[Iceland](captain-native.txt), were replayed in a browser through the end of
each chapter at 2, 4 and 20 Mbit/s. All 329 checked screens matched the native
run, apart from the state printed after leaving the game. At 2 Mbit/s, tapping
with no time to read, the longest wait for a whole page was 4.4 s.

Not covered: a real phone, sound, and a line that keeps dropping.
