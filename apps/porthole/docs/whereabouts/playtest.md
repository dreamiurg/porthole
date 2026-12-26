# Whereabouts: reviews and plays

Each play was a first play by a fresh, source-free `playtester` acting a child on the simulator, through visible
controls only, in English. The personas are invented. None of this is a study with children or a test on a board.
Input traces are in `inputs/`; run one with `build/host/snap --script FILE` from an empty folder with a `build/host`.
A trace fits its own build only: questions and timing changed since.

| Play | Persona | Build | `snap` SHA-256 | Verdict |
| --- | --- | --- | --- | --- |
| 1 | Pim, 7, slow reader, imprecise fingers | first complete game | `9e7b8741b07f` | 5 majors |
| 2 | Oki, 9, fast, collects, likes to be right first time | after play 1's fixes | `d46ba1ed716b` | 4 majors |
| 3 | Tavi, 8, careful, does what the words say | after play 2's fixes and a cold review | `d56633fe568d` | 4 majors |
| 4 | Lumi, 6, gives up early, follows arrows more than words | new places first, idle hints | `85e106795c70` | 3 majors |
| 5 | Remy, 7, acts first and reads later | "Turn it the other way!", zoom only near the place | `307e05b2051e` | 4 majors |
| 6 | Bea, 7, slow reader, waits for the globe to stop | the pull arrow | `8e2a259da12b` | 2 majors |
| 7 | Milo, 8, quick and impatient, flicks before things stop | play 6's fixes | `2358da6eca1b` | 3 majors |
| 8 | Suri, 6, a beginning reader, leaves games halfway | play 7's fixes | `8a224259cd63` | 3 majors |
| 9 | Nilo, 7, looks at what moves, then reads | one arrow and the ring | `e2a595393bd6` | 1 major |

The brief to each: the size of the glass, how to write touches in a script, the persona, "There's a new game with a
globe. Go and see what you can do in it", then coverage: a full round of all four ways to play, the passport, leaving
halfway, a restart, the next day, clumsy fingers. No solution, no design, no source.

No play had a blocker: nothing crashed, trapped the player or lost a stamp.

## Before the first play

A `game-critic` read the pitch, another looked at the screens in order without being told the story. From them: the
arrow points at the place itself, the question stays beside the correction, the end of a trip names its stops, gold is
explained ("First try! Gold stamp!"), words are dark labels and only buttons are bright.

## Play 1

![A fact under its button, an arrow that misled, a badge over the place found](play-1.png)

| Major | Now |
| --- | --- |
| The last line of a long fact ran under Next | The card grows upward |
| A drag along the arrow turned the globe away and removed the arrow | Arrow and words follow the globe until the place is in view |
| A double tap answered with a country nobody tapped | A tap on a moving globe only stops it |
| Tapping the middle five times solves every question | By design: every question ends with the place found. Only a first tap gives gold |
| The trip's number covered the country just found | No number on the place just found |

Also changed: a tap on the question is no answer, touching countries get three colours, a stamp opens the globe at its
place, clues can be read again, a hint comes after 15 seconds without a touch, a swipe turns the globe less far.

## Play 2

![Words over the answer, words and arrow that disagree, a gold stamp shown white](play-2.png)

| Major | Now |
| --- | --- |
| "Try again!" covered the right answer and swallowed taps on it | Words that ask for nothing leave after 3.5 seconds or at a tap, and the three countries of a flag question keep clear of them |
| 20 questions covered 11 of 40 places, one of them in all four rounds | New places come before those of the round just finished. 2,000 simulated runs: 14 on average, 12 at least, none in all four rounds |
| The first hint's words and arrow could disagree | Both come from the same direction, north-east and the like included |
| Taps that were no guesses cost the gold | Taps on the dots and right after Next do not count. A first tap at sea does: that is the approved miss ladder |

Also changed: gold stays gold on every card, the menu ticks off today's trip, the first find counts as having learned
the game, "Find India" never starts with India in the middle.

A cold code review of the same build found two majors: the idle hint was never drawn, and the first drag after the
how-to card could be lost. Its second pass found two more: a finger held through a zoom left the globe at the wrong
zoom, and "You can see it now!" could not be tapped away. All four are fixed and have a test.

## Play 3

![Japan behind a button, words over India, a choice without a ring](play-3.png)

| Major | Now |
| --- | --- |
| "You can see it now!" while the place was behind a button | The hint goes on until the place is clear of question and words |
| A hint covered the place it pointed to | It moves up under the question when the place is down there |
| In a flag question the right country could lack a ring | All three wear one |
| All three could be turned out of sight, with no way back shown | They come back after 5 seconds |

Also changed: after the second miss only the place counts ("Look in the middle!"), a hint survives Zoom out, a finger
that rested over 4 seconds picks nothing.

## Play 4

| Major | Now |
| --- | --- |
| A drag along the arrow took the place further away, again and again | First "Turn it the other way!"; after play 5 the pull arrow below |
| "Look closer! Tap again." zoomed in on the wrong continent | It zooms only near the place |
| A hint in two lines covered its own arrow | Words and arrow keep apart |

Also changed: a tap beside the rings in a flag question says "Tap one with a ring!", a double tap is one try, the place
in the middle counts at the first tap.

## Play 5

![An arrow to the right, a push along it, the place further away](play-5.png)

This play counted every first drag after a hint: 18 brought the place nearer, 5 took it away. Split by direction, 4 of 5
drags along the arrow were wrong and 16 of 17 against it were right. The player had learned to do the opposite.

| Major | Now |
| --- | --- |
| An arrow toward a place out of view is read as "swipe this way" | A pull arrow from the edge inward, with a fingertip sliding along it: "It is to the east. Pull it in!" |
| Words and arrow changed or disagreed within one flick | They change only while the globe stands, and flicks are slower |
| "Look in the middle!" did not say the tap was wrong | "Not Greenland. Look in the middle!" |
| After the last clue "I know!" was the only way on | "Let's look!" |

## Play 6

![A pull that led past the place, the scolding after it, a zoom without the place](play-6.png)

First drags after a hint: 19 along the arrow, 18 of them nearer, none against it. "Turn it the other way!" came once in
free play, after a drag that had followed the arrow.

| Major | Now |
| --- | --- |
| A drag along the arrow led away from the place, and was told off | The arrow is the way from the middle of the view, not from the land tapped. Only a drag against it is told "Turn it the other way!" |
| The old arrow stayed under new words for a second | No arrow while the globe moves; both change once it stands |

Also changed: a crowded tap zooms only within 12 degrees of the place, so the zoomed view shows it; a place in plain view
is no longer "to the west"; "You can see it now!" waits until the globe stands.

## Play 7

![An arrow at a place in view, the place gone after a pull along it, a trip back at stop 1](play-7.png)

First drags after a hint: all 20 along the pull arrow brought the place nearer. One along the plain arrow, which points at
a place in view, did not.

| Major | Now |
| --- | --- |
| Pulling along the plain arrow loses the place, and was told off | The pull arrow follows, with its own words and no scolding. Play 8 ended the plain arrow |
| Old words stayed while quick flicks went past the place | "You can see it now!" comes at once in passing, words that no longer hold go, and the globe stops sooner |
| A trip left halfway started again at stop 1 | "On with the trip! Stop 4", after a restart too |

Also changed: a tap right on the place counts at once and never zooms.

## Play 8

![A plain arrow, the place lost after a drag along it, a place that cannot be seen](play-8.png)

First drags after a hint: 45 along the pull arrow, 44 of them nearer. Both along the plain arrow lost the place. Of the 21
taps right after "You can see it now!", 11 were wrong, 4 zoomed in and 6 found the place.

| Major | Now |
| --- | --- |
| The plain arrow means the opposite of the pull arrow, and its tip rests on wrong countries | One arrow with one meaning. A place near the middle gets a ring instead: "It is inside the ring!" |
| "You can see it now!" when the place is a crumb or under a button | The same ring and words, once the place is well inside |
| Mystery place is reading only | As designed: it is the way for a kid who reads. The other three need little reading |

A cold code review of the same build found two majors: reading a clue for long counted as idling, and a trip gone on with
at its fourth stop never asked its question. Both are fixed and have a test, as do its three minors.

## Play 9

![Words against their arrow, a place lost by a quick pull, a line cut by the glass](play-9.png)

All 29 first drags after a hint went along the arrow, 25 of them nearer; the other 4 were quick pulls that shot past a
place close by. Of the 13 taps after "It is inside the ring!", 6 found the place, 3 zoomed in beside it and 4 missed.

| Major | Now |
| --- | --- |
| Pulled past the far side of the world, the words said "Turn it the other way!" and the arrow agreed with the pull | The words follow the arrow. "Turn it the other way!" only when both say so |

Also changed: a quick pull stops once the place is in the ring; a zoom names what was tapped ("That is Iran. Look
closer!"), since a tap on the right place never zooms; a long name no longer runs off the glass.

The same player then checked the fixes on a second build (`826ece331af0`): the four findings were gone or better, and one
more turned up. Copying the arrow with quick pulls, a place that lies diagonally rolled past beside the ring, left and
right again and again. A pull along the arrow now stops where the place comes closest. In a test of 60 rounds, three
quick pulls at most bring the place into the ring.

On a third build the same player copied the arrow with quick pulls in 20 questions: each reached the ring in 1 to 4
pulls, mostly 2. Nothing was worse, and nothing above minor was left.

A code review then found that a tap on the right place was ignored where the hint's words covered it. On the final build
(`b5a3bd5a0555`) the player tapped five right places through the words, and all five counted; three wrong ones under
words cost nothing. Whose flag?, a trip and the passport after a restart worked. No blocker, major or new minor.

## Too small for a finger

Up to here every build held 40 places. The maintainer asked for only those that are easy to tap. Measured on the
simulated glass (the place in the middle, no zoom, a finger about 2 mm off), the first tap finds:

| First tap finds it | Places |
| --- | --- |
| 90% or more | Australia, Brazil, the United States, China, Canada, Mexico, India, Mongolia, Argentina, New Zealand |
| 60 to 89% | Indonesia, Chile, South Africa, Peru, Norway, Saudi Arabia, Madagascar, Portugal, Sudan, Japan |
| 40 to 59% | Iceland, Egypt, Colombia, Nigeria, Turkey |
| 25 to 39% | Ukraine, Kenya, Spain, France, Thailand, Morocco, Sweden |
| under 25%, held back | Germany, the United Kingdom, Italy, Poland, South Korea, Greece, Nepal, Austria |

Most first taps that fail zoom in, at no cost. The 2 mm are a guess, to be checked with real fingers. The game now holds
32 places in two packs of 16, and a passport page holds 8.

A fresh player, 8, then played that build (`3ddefb647f4a`) with every tap 2 mm off in a random direction: four rounds of
Find it, each other way once and the whole passport. Of 28 first taps on a country they meant, 24 were taken, 4 zoomed
in (Spain twice, Norway, Iceland) and none was counted as wrong; the tap after each zoom was taken. No blocker, no major.

## The map gets the middle of the glass

Playtest feedback asked for more map, a small gap between the lowest button and the edge, and buttons like the console's
own. A first try moved every hint down 40 px and failed its check: long hints grew upward and covered the place asked.
Now hints are shorter, two lines at most for nearly every name, and one thing stands at the bottom at a time.

A fresh player, 8, taps about 2 mm off, played a build (`887c267733e6`): two rounds of Find it, each other way once, the passport and a
restart. All words were whole, nothing ran off the edge, and every stamp was there after the restart.

| Found by | Finding | Now |
| --- | --- | --- |
| Play, major | A tap well inside China, 17 px from India, was praised as India | Inside another country the place asked must lie within 12 px. Off a coast it stays 20 px. First taps find as many places as before |
| Review, major | Zoom out did nothing while an arrow led | It answers the finger that came down on it |
| Review, major | The new, wider "Whose flag?" card covered one of the three countries in a third of the questions | A smaller card, and the globe turns so that all three stand clear of it |
| Review, minor | A slow press on a hint zoomed out when the hint left | A hint stays while a finger is down |
| Play, minor | Looking back on a trip, a stop's name came before its place | The name comes when the globe has arrived |

The same player checked the fixes on a second build (`8a640f9566aa`): 13 questions with all three rings whole and clear
of the card, taps well inside China named as China, Zoom out and a slow press on a hint as they should be. No blocker, no
major, nothing worse. After it only two small things changed: turning the globe after a trip no longer brings back a
stop's name, and "the United Kingdom" has its "the".

## Going close on purpose

Playtest feedback from a board: countries the size of France or smaller are hard to hit on the whole globe. A magnifier
key on the rim now flies in and out. In the close view, aimed at the widest part of a place, a simulated finger exactly
4 mm off in every direction finds 29 of the 32 places at least nine times in ten. The other three are thin:

| Place | 4 mm off, any direction | Scattered about 2 mm |
| --- | --- | --- |
| New Zealand | 84% | 92% |
| Chile | 78% | 94% |
| Portugal | 57% | 89% |

A miss there costs nothing and brings a hint. The three still need a check with real fingers.

Two fresh players, 8 and 7, then played it with every tap off by a random 2 mm or so. Both were asked for France, Spain,
Ukraine and Sweden and found each in one or two taps on the globe. Both pressed the magnifier without being told what
it was: one to reach Ukraine, one out of curiosity. Both guessed right from the picture. Mostly they tapped beside a
small country instead, since that zooms in there by itself. No blocker. The one major is older than the key: in Mystery
place, "See the clue" covers the top of the map. Fixed next.

## The clue key in Mystery place

"See the clue" lay across the top of the map, over Canada or Scandinavia, and a tap meant for them opened the clue. It is
now a round key at the left rim, across from the magnifier. With the whole globe on the glass and the place in the
middle, none of the 32 places has land under it. Close up, a country bigger than the glass keeps a sliver there, under 5%.

A fresh player of 9, with every tap about 2 mm off, played ten riddles and found all ten. The key was never hit by
accident. Halfway through one riddle the player forgot it, guessed that "Clue" would bring it back, and it did.
A tap that just missed a key counted as a guess. Now it does nothing within 15 px of a round key, unless the place asked
for is right there. A tap up to 15 px below the back arrow left the round. Now, inside a round, leaving takes a hold of
0.6 s, as in the other games where a tap is a move, and a tap says "Hold to leave". Two fresh players, 6 and 7, who
wanted out in the middle of a question got out in at most three presses in Find it, Whose flag? and Mystery place:
presses at that age are often long, and the ring that starts to fill showed the rest. A child who only ever taps quickly
and does not read stays in. A player of 9 who tapped just under the arrow kept every round. In a first version the words
took the place of the hint after a miss for good, and a tap while the found place lights up still left. Fact and clue
cards still left on a tap, and every player tripped on that, so they take the hold too. At the foot of the glass "Hold
to leave" was far from the finger and looked like a button: a player of 6 in a sister game held the words themselves.
Now it stands right under the arrow, in the place of the question, for 2 s or until a finger comes down elsewhere.

A slow second press on "Next" could answer the flag question behind it. Now a page takes no answer in its first 0.7 s. A
first version guarded only the place where "Next" had been and started its wait again with each tap: a player of 7, who
presses everything twice, could tap the right flag for seconds and get nothing.

The same player played the second version: ten double presses on "Next", 510 to 650 ms apart, over two rounds, and none
picked a flag or a place. Just beside the straight sides of a key nothing happened, or the place asked for there counted.

Left for later: a key takes a tap in the corners of its square, just outside its round edge; dragging along the arrow is
slow close up, and nothing says that the minus key helps.

## A page behind every fact

Playtest feedback: a fact made players want to know the next thing. A fresh player, 9, who reads with ease, opened the page
behind all five facts of a round, and said in their own words what each was about without looking at the card again.
Then the same player raced through a round as a child who opens nothing extra: More was never pressed by mistake.

| Found by | Finding | Now |
| --- | --- | --- |
| Review, major | "1," ended a line and "400 years" began the next: a wrong number to a child | A line never breaks inside a number |
| Review, major | No test noticed the wrong page opening | Tests compare the page with the card it came from |
| Play, minor | Two hurried taps on "Fact 2" cancelled each other | The second is ignored |
| Both, minor | Sentences that needed the card to make sense, or could be read two ways | Reworded |

A slow second press on the page's arrow landed on the card's own arrow and left the round. A first version guarded only
the card that comes back. A player of 8, who presses everything twice, then opened More and shut it unread, and left the
round with a third press. Now a card or page that a press brought up takes no other press for 0.7 s, and on its arrow
each hurried press starts that wait again. The same player's next go found that presses in the first 0.45 s, which every
game drops, did not start it again, so a third press still left. Now they do.

Left for later: two hurried presses on the arrow of the card itself leave the game, not only the round. Making every arrow
wait was tried and dropped: a player who steps back at a steady pace got stuck.

## Left as it is

- Once the place asked is in the middle, a tap in a small country beside it, within 12 px, still counts as right.
- "Tap to start" on the how-to card is flat. The card is shared by all games.
- The dots are away while a hint stands in their place.

- In a crowded ring, such as Europe, the first tap is a guess. "Look in the middle!" put every miss right.
- The ring's line can cross a big country. Small ones were always whole.
- With 16 places found, a round still brings at most two new ones, so places met before keep coming back.
- The magnifier or the clue key can lie over the place asked until it is near the middle. A small turn frees it.
- Empty passport pages do not say what will fill them, and nothing there explains gold and white stamps.
- A surprise trip, on a board that does not know the date, starts again when left halfway.
- The menu has words and no pictures. The stamps at the end of a round cannot be tapped.
- Some facts use hard words (coastline, canal). They are the words of the sources.
- A drag on the how-to card only closes it. Clues suit a child who reads.
- After the first drag, waiting brings no hint beyond "Drag to turn the globe".

## Not tested

Real fingers and tilt, brightness, frame rate, a full passport played by hand, most of the 40 places in play. A check on
a board follows in its own issue.
