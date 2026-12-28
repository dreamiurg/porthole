# Fifty: find the states on a globe you can drag

Approved by the maintainer on 2026-12-25. Working title and save namespace: `fifty`. Sketches: `states-f1.png` to
`states-f5.png` beside this file (drawn from real map data; they show the idea and the layout, not the final art).

## The idea

The glass shows the United States on the same turning globe as Whereabouts, but close: about a third of the lower 48
states is on the glass at a time, and the kid drags the map around with a finger. The game names a state on a road
sign, shows a shape, gives a clue or sends the kid on a road trip, and the kid answers by tapping states. Every state
found leaves one true fact and a licence plate on a plate wall.

A round is five questions and takes two to three minutes. Nothing is timed and a miss costs nothing. For kids of 6 to
11; the shape game works before a kid reads well.

## Decisions

1. Its own game in the launcher, on the shared globe that Whereabouts uses. Not a second map inside Whereabouts.
2. State shapes, not state flags. Many state flags look alike at stamp size; shapes are what kids remember, and they
   are cut from the map, so they need no extra art.
3. The map is close and it pans (the maintainer's change to the proposal, so that small states are easier to touch).
4. Its own look: road signs. A green sign asks, a yellow sign hints. It shares no palette with Whereabouts or
   The Wrong Island.
5. Everything in Whereabouts' design about the nameless land on the shared map, about facts and about a miss applies.

## Four ways to play

- **Find it.** A green road sign names a state and the kid taps it. A miss walks the Whereabouts ladder: a yellow
  sign names what was tapped and shows which way to drag, then the map turns to the state, then the state glows.
  Every question ends with the state found and its fact shown.
- **Whose shape?** A shape is shown and three states on the glass light up; the kid taps the one it belongs to. Or one
  state is lit and the kid picks its shape out of three. The three lit states always fit in one view. Look-alikes
  (Colorado and Wyoming, and any other pair the build's by-eye check finds) are never offered against each other.
- **Mystery state.** A clue, with two more behind it that get easier, then the kid finds the state. A kid who needs
  all three still finds it and still gets the fact.
- **Road trip.** A sign gives a start and a goal, such as Washington to Texas. A small car sits in the start state and
  the kid drives it by tapping a state that touches the one the car is in. Only neighbours light up, so there is no
  wrong tap, only longer and shorter ways. The map follows the car, and while the goal is off the glass a small sign on
  the rim points to it. On arrival the game says how many states were crossed and what the shortest way is, and shows
  the goal state's fact. Alaska and Hawaii touch no other state, so no trip goes there.

## The map

- **Play scale.** Twice as close as a view that fits the lower 48 (the sketches use 4.9 times the globe's normal size,
  centred near 39 N, 96 W to start). One pixel is about 5.5 km.
- **Dragging.** A finger drags the map around the globe, the same move as turning the globe in Whereabouts. Canada and
  Mexico are there, dim, and a tap on them gets a hint like any other miss.
- **The big picture.** Each round opens on the whole country for about a second and then glides in to the play scale.
- **Small states.** At the play scale 40 of the 50 states hold a circle of 35 px or more (a fingertip is about 55 px),
  and with the near-is-good-enough rule from Whereabouts they need no zoom. Measured from the sketch's map, widest
  circle inside each: Rhode Island 8 px, Delaware 9, Massachusetts 15, Connecticut 16, Maryland 16, New Jersey 17,
  Hawaii 18, Vermont 20, New Hampshire 23. Hawaii stands alone in the ocean, so a near tap counts. For the other eight,
  a tap among them brings the map about three times closer and the kid picks there; a button zooms back out.
- **Alaska and Hawaii are where they really are**, at their real size, not in boxes by Mexico. The kid drags there, or
  the game turns the map for them.
- **Washington, D.C.** is a star on the map, named when tapped. It is not a state and gets no plate. Territories can
  come later as their own pack.
- These numbers are starting values. The build measures how often a first tap finds each state, as Whereabouts did,
  and tunes them in playtests.

- **The map gets the glass; words go to the rim.** (The maintainer, 2026-12-25, after playing the globe in
  The Wrong Island.) The map is the most important thing on the screen. The ask sits as high as the home sign allows,
  a hint or help line sits as low as the round edge allows, and both are as small as they can be and still read.
  Nothing with words rests on the middle of the map. A help line that teaches a move ("drag to turn") goes away once
  the kid has made that move. One layout for these lines is shared by every globe screen in every game; a game brings
  its own colours and type, not its own positions. A button near the rim never touches it: it keeps a small, even gap from the edge of the glass, and
  its shape and finish follow the console's own button style, so the globe screens look like the rest of the console
  (the maintainer, 2026-12-25).

## Packs

The country opens in steps. A pack opens when about two thirds of the one before is found.

1. Ten states everyone has heard of: Alaska, Hawaii, California, Texas, Florida, Washington, New York, Michigan,
   Colorado, Arizona.
2. The West (7): Oregon, Nevada, Idaho, Montana, Wyoming, Utah, New Mexico.
3. The Midwest (11): Ohio, Indiana, Illinois, Wisconsin, Minnesota, Iowa, Missouri, North Dakota, South Dakota,
   Nebraska, Kansas.
4. The South (12): Virginia, West Virginia, North Carolina, South Carolina, Georgia, Kentucky, Tennessee, Alabama,
   Mississippi, Arkansas, Louisiana, Oklahoma.
5. The Northeast and the small ones (10): Maine, Pennsylvania, New Hampshire, Vermont, Massachusetts, Connecticut,
   New Jersey, Maryland, Delaware, Rhode Island.

All 50 are written and checked from the start, and all five packs are open in the first release. Decided
2026-12-25 from the build's first-tap measure (simulated glass at real size, a finger about 2 mm off): 42 states are
found by the first tap, West Virginia nine times in ten; for the eight small ones the first tap usually brings the
closer look and the next tap finds the state (found by the first tap: Vermont and New Hampshire about one in three,
New Jersey, Maryland and Massachusetts one in four or five, Connecticut, Delaware and Rhode Island almost never). A
closer look costs nothing, the gold frame included. Real fingers are for the board check.

## Facts

The Whereabouts rules apply unchanged: every fact has a source on file, it can be checked, a seven-year-old can
picture it, records carry a date, people write them, no wars and no politics. One more for states: **a nickname is
checked against reality before it becomes a fact** (Georgia is the Peach State, but California grows far more
peaches).

Each state has two facts and three clues that go from hard to easy. The candidate facts in the proposal were matched
to search results only; the build reads each source itself.

Neighbour facts come from the map: Tennessee and Missouri each touch eight states, Maine touches one.

## What keeps kids coming back

- **The plate wall.** Every state found puts its licence plate on the wall, with its fact to read again. A state found
  on the first tap gets a gold frame. The first page shows how many of the 50 are found and how the West, Midwest,
  South and Northeast are filling up.
- **Road trip of the day.** One trip picked from the date, the same on every board whatever a kid has open, so two
  kids can compare routes. Start and goal come from packs 1 to 4 without Alaska and Hawaii; the way may cross any
  state. A road trip needs no knowledge of where a state is, because only neighbours light up and a sign points to
  the goal, so it is also how a kid first meets states from packs that are not open yet. Missing a day loses nothing:
  no streaks.
- **States come back.** A state that needed the glow or all three clues returns sooner than one found at once. Each
  profile has its own wall and its own pace. The Whereabouts rule for new places a round applies.

## Rules the build must hold

- Which states touch is computed from the map and checked by a test against known counts. States that meet only at a
  corner (Arizona and Colorado, Utah and New Mexico) are not neighbours, and neither are states that meet only across
  water.
- States are saved by position: append-only after the first release. About 30 bytes a profile, in the second save
  store.
- No network use. Nothing about a kid leaves the board. Usage stats use only events and fields already listed in
  `docs/network.md`.

## How we will know it works

From the usage numbers already collected, as totals only:

- Most rounds and most road trips that start are finished.
- Six to eight questions in ten are found on the first or second tap.
- Kids open it again on another day, and plate walls keep growing in the second week.

## Build order

1. What needs no globe: the state map data and the tool that makes it, shapes and the neighbour table; the rules of a
   round, of Road trip and of the picker; the plate-wall save; facts and clues for all 50 states with their ledger.
2. The screens, once the shared globe from Whereabouts is on main. The globe needs two things it does not have yet: a
   second layer that tells states apart inside one country, and scales up to about 15 times its normal size. Nobody
   has measured its speed there.

## Settled while building step 1

- **Map data.** Census Bureau cartographic boundaries of 2025, 1:5,000,000, public domain. Kept as runs of cells, a
  thirtieth of a degree each (2 px at three times the play scale), Alaska a fifteenth: 31 KB. A shape for every state,
  96 px on its longer side: 10 KB.
- **Neighbours.** Two states touch when their outlines share a piece of border. New Jersey and Delaware do, for a few
  miles of land on the Delaware's east bank.
- **Look-alikes**, by eye: Colorado, Wyoming, both Dakotas, Kansas and Pennsylvania; Alabama and Mississippi; Vermont
  and New Hampshire; Virginia and Kentucky; Arkansas and Missouri.
- **Packs open** at 7, 5, 8 and 8 finds in the pack before.
- **Whose shape? on the map** needs two more open states around the asked one. Alaska, Hawaii and any state that has
  none yet (Florida and New York in the first pack) get the other way round: pick the shape out of three.
- **A wobbly tap** (up to 8 of the 160 units across the glass, as on every button) means the place the finger went down
  on, and the map stays where it was. A short pull that starts at the sea is no answer.
- **Small states.** A tap within 26 px of one of the eight looks closer first, unless it is right on the asked state or
  more than 5 degrees from it. On a road trip only lit states count, and a tap right on a small one is taken as meant.
- **Road trips** are 3 to 7 borders long on the shortest way and may cross states that are not open yet. Arriving puts
  the goal's plate on the wall without a gold frame, since the map lit the way.
- **The save** is 56 bytes a profile, with room for more places than fifty.

## Settled while building the screens

- **The lower lines.** The ask is one green sign under the home sign, a hint is one yellow sign near the bottom, and the
  two never stand on the middle of the map. A new hint leaves after 3.5 seconds unless it still leads somewhere.
- **A trip's sign** names the goal only ("DRIVE TO TEXAS"): with both names it does not fit the round glass in a size a
  child reads. The start is in the first hint, where the car stands. The sign on the rim is a star with a point.
- **Leaving** a round or a trip takes a hold of 0.6 seconds on the home sign, on the map and on cards. A tap says "Hold to
  leave" right under the sign, where the question stands, for 2 seconds or until the next touch. At the foot of the glass
  a player took those words for a button and held them. In Whereabouts a tap meant for the top of the map ended rounds,
  and players who had learned the hold on the map lost the round on a card. The menu, the page after a round and the
  plate wall take a tap.
- **After a miss** the map helps the way Whereabouts settled it in nine plays: one arrow, then a ring once the state is
  near the middle; the second miss brings the state to the middle; the third makes it glow. The words say which way the
  hand goes ("Pull the map left!"). With "It is east" beside an arrow to the left, a first player and a reader of the
  screens both saw a contradiction. A state in plain view already gets words only: "Look to the left!", also when a
  drag brought it there: with big swipes the arrow sent a player past it, back and past it again.
- **A tap well inside another state** is that state, never the one asked: a few pixels over the border still count.
- **The plate wall** is five pages of ten plates round the rim, in the order the states are met, with the counts in the
  middle. An empty place shows its two letters, and its name at a tap, so a collector knows what is still missing.
- **The fiftieth state** ends its round with "All fifty states!".
- **The first trip of a day** is the trip of the day. Later ones that day are surprises.
- **A trip's end** draws the kid's own way in white and, when it was longer, the shortest one in yellow.
- **The first-tap measure** is a test: `host/test_fifty_play.cpp` fails when a state falls under 85 in 100, the closer
  look counted.
- **The menu** has a picture on every way to play, for a child who does not read yet. "Shapes" is the short name of
  Whose shape? there.
- **The map stops at the shore.** Playtest feedback from a board: children dragged it far from the states and were lost,
  and Alaska and Hawaii took too many pulls. The middle of the map stays over the 48, Alaska or Hawaii, whichever it
  shows. Past the shore it slows within 2 degrees and rests; turned back, it follows the finger at once.
  The limit runs round the shores without bays: a pull straight across the Gulf of Mexico has to get there.
- **Two round keys** fly to Alaska and Hawaii, whose outlines they show; while there, the same key shows the 48 and flies
  back. Both are always up in Find it and Mystery state, so they give no answer away, and a tap on one is no answer. They
  stand at the left rim, north and south, as the two states lie. When the state asked is behind a key, the help after
  a miss makes that key glow where otherwise the arrow shows the way.
- **A touch at the start of a round**, while the whole country shows, is no answer; the map comes closer where it was. It
  used to go to the middle, and took away the very state a player had reached for.
- **Washington, D.C.** has its star while a found state is shown, not while one is asked: it was tapped as a hint.
