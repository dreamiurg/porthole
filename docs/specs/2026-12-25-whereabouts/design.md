# Whereabouts: a find-the-place globe game

Approved by the maintainer on 2026-12-25. Sketches beside this file (`globe-f1.png` to `globe-f5.png`, drawn from the
shared country map) show the layout and the idea, not the final art or words.

## The game

The whole glass is a globe the kid turns with a finger. The game names a place, shows a flag or gives a clue, and the
kid finds it on the globe. Every place found leaves one true, memorable fact and a stamp in a passport. For kids of 6
to 11. A round is five questions, two to three minutes, never timed. English in the first release. No sound.

## Decisions that shape everything

1. **The globe fills the whole glass, always.** Questions, flags, clue cards and buttons sit on top of it and never
   make it smaller. During a question, overlays cover at most about a third of the glass, and never a country the kid
   has to tap.
2. **One globe for two games.** The globe is the one from The Wrong Island, as shared code. This game gives it its own
   colours: flat tints for land, chosen so that no two neighbours share a tint, a navy sea, white borders on lit places.
3. **The shared map's nameless land is never a place in this game**: no name, no flag, no question, no fact, no
   stamp, and no clue or fact mentions it (a clue about neighbours lists the others). It is drawn as plain forest with no border of its own. A tap there is treated exactly like a tap on the sea.
4. **Gentle.** A miss costs nothing and every question ends with the place found.

## Three ways to play

**Find it.** The game names a place. Drag turns the globe, a flick lets it coast, a tap picks.

**Whose flag?** Odd questions: a flag is shown and three countries are lit; the globe has turned so that all three are
in view; the kid taps the one the flag belongs to. Even questions: one country is lit and centred, three flags sit in a
band at the bottom; the kid taps its flag. A wrong pick dims, shows its own name ("That is Mongolia") and the kid
tries again. Works for a kid who does not read yet.

**Mystery place.** A clue card with NEXT CLUE and I KNOW!. Three clues, each easier: the fun fact turned into a
riddle, then the capital or a landmark, then where it sits. After I KNOW! (LET'S LOOK! on the third clue), the card
leaves and the kid finds the place on the globe as in Find it, without its name. Needing all three clues loses nothing.

## The miss ladder (Find it and Mystery place)

1. First miss: name what was tapped and say where the place is. There is one arrow and it means one thing, "drag like
   this". On the sea or the forest the first sentence is left out.
   - The place is more than about 25 degrees from the middle of the view, in sight or not: the arrow starts at the edge
     of the glass on the place's side and points in toward the middle, and a fingertip slides along it twice, then rests.
     "That is China. Pull it in from the east!" When that is not the way from the land tapped, no compass word:
     "That is Argentina. Pull it in this way!"
   - It is nearer than that: no arrow, but a soft ring round the middle part of the glass. "That is Chad. It is inside
     the ring!" The same comes when a pull has brought the place in.

   Arrow and words change together, once the globe stands. Playtest feedback: an arrow that pointed at the place was
   read as "swipe this way" and lost it, and its tip sat on wrong countries.
2. Second miss: the globe turns until the place is in the middle.
3. Third miss: the place glows. Any tap on it counts.

Then the fact card: flag, name, one fact, and the stamp. Found on the first tap: the stamp gets a gold rim. That is
the only difference between a first-try find and any other.

**More.** Playtest feedback: a fact made players want to know the next thing. So every fact card has a "More" button: beside Next in
a round, and in the passport beside the button to the other fact. It opens one page about that same fact on the whole glass, 30 to 45 words,
with no scrolling, for a kid who reads with ease. Back returns to the same card. Nothing asks for it and nothing is
earned by it, so a round without it is as short as before.

## Small fingers, small countries

- **The kid goes close whenever they like.** A round key with a magnifier stands on the right rim of every question
  asked of the whole globe. It flies in to four times around the middle of the glass, and back out. It costs nothing: a
  place found after it is still found on the first tap. Playtest feedback from a board: places the size of France or
  smaller are found, but hard to aim at. A flag question on the map has no key: its three countries stay in view.
- **A tap right on the asked place always counts**, at once, however crowded the spot and whatever the size of the
  place. A zoom is for telling neighbours apart, never for confirming a right answer.
- **Crowded places zoom, near the answer.** Otherwise, if three or more named places lie within 26 px of a tap, and the
  tap is within 12 degrees of the asked place, the tap is not judged: the globe zooms four times around it and the kid
  picks there, as often as it happens in one question. The words name what was tapped: "That is Austria. Look
  closer!" The key goes back out. 12 degrees keeps the place on the glass after the zoom.
  Further off, the tap is an ordinary miss (playtest feedback).
  A zoom tells the kid that they are close, which is fine: the game is meant to help.
- **Near is good enough.** Otherwise the tap counts for the asked place when any of its land is within 20 px of the
  tap (12 px when zoomed, or when the tap is inside another country: playtest feedback). The kid has to know
  where Austria is, not hit it exactly.
- Pins for very small countries and islands come with later packs, not the first release.

Pixel numbers are on the 480 px glass and are starting values: tune them in playtests and say what you changed.

## Passport, trip, coming back

- **Passport.** A stamp for every country found, with its flag and its facts to read again. The first page shows how
  many are found and a bar per continent. One passport per profile.
- **Trip of the day.** Five stops that mix the three ways to play and draw one dotted line across the globe. Picked
  from the date, so two boards get the same trip. When the board does not know the date it is a "Surprise trip" with
  its own random pick. No streaks: a missed day loses nothing.
- **Places come back.** A place that needed the glow or all three clues returns within the next two rounds. A round
  holds at most two places the kid has never met, unless that would mean asking again a place from the round just
  finished that is not due: then new places fill the round instead (playtest feedback).
- **Packs.** Pack 2 opens when 11 of pack 1's 16 places are found.

## First release content: 32 countries that a finger can hit

The first release asks only for places that are reasonably easy to tap; smaller ones come later, after play on a real
board. All 40 written places were measured on the simulated glass at real size, with the place in the middle, no zoom and
a finger that lands about 2 mm off: how often does the first tap find the place? Places under about one in four are held
back. Iceland and Portugal stay: a tap in the sea beside them counts, so they score 60 to 71%.

Pack 1 (16): United States of America, Canada, Mexico, Brazil, Argentina, France, Spain, Ukraine, Egypt,
South Africa, India, China, Japan, Australia, New Zealand, Iceland.

Pack 2 (16): Kenya, Portugal, Norway, Turkey, Sweden, Peru, Chile, Colombia, Morocco, Nigeria, Madagascar, Sudan,
Saudi Arabia, Mongolia, Indonesia, Thailand.

Held back, written and checked, in `content/later.toml` and not in the game: Austria, Nepal, Greece, South Korea, Poland,
Italy, United Kingdom, Germany. They are never asked, never offered as a wrong answer and not counted in the passport.

Each country has its flag, two facts and three clues.

## Facts: true and memorable

1. **Every fact has a source on file**: a ledger in the repo with the claim, the source and the date checked. The
   source is read itself, not its title. A number is taken from it word for word. No source, no fact.
2. **It can be checked.** "The best croissants" is an opinion. "Where the croissant's ancestor was first baked" has an
   answer.
3. **A seven-year-old can picture it**: a number, a shape, an animal, a food.
4. **Records carry a date.** "Biggest", "deepest" and "only" go stale; the ledger marks them for a yearly re-check.
   Prefer "one of the deepest" to a record that newer lists dispute.
5. **People write them**, never the model on the board. Nothing about wars or politics, nothing that sums up a people
   in one line.

A page behind a fact follows the same rules, and every sentence in it is on the page named beside it.

A fact or clue is twelve words or fewer on the card where it can be, one idea.

Candidate facts, found by search and not yet read in full: the kipferl from Vienna became the croissant (Austria);
Sudan has more pyramids than Egypt; Nepal's flag is the only one that is not a rectangle; Brazil is named after
brazilwood; Japan recounted its islands in 2023 and found 14,125; France has the most time zones, 12. "Iceland has no
mosquitoes" went stale in October 2025: do not use it.

## How we will know it works

From the usage stats the firmware already sends, as totals only: most rounds that start are finished; six to eight
questions in ten are found on the first or second tap; kids open it again on another day.

## Settled while building

- **The map gets the middle of the glass** (playtest feedback). The question stands right under the home sign, and at the
  bottom one thing at a time: a hint or the round's dots. It keeps 12 px to the edge of the glass, corners
  included, so a narrow hint sits lower than a wide one. Buttons have the console's outline, light line and ledge;
  words are flat.
- **A first passport has nothing to repeat**, so its first round is five new places. The limit of two holds once
  enough other places have been met. New places come from the six easiest not met yet.
- **The trip of the day stays in pack 1**, the only pack every passport has open, so two boards always match. It goes
  eastward round the globe, so its line never doubles back. It may hold more than two new places: it is the same for all.
- **Flags that are easy to mix up are never offered together**: Australia and New Zealand, Poland and Indonesia,
  Norway and Iceland, Italy and Mexico.
- **Three lit countries stand at least 12 degrees apart**, all within 60 degrees of the middle of the glass. In pack 1
  New Zealand has no such neighbours, so its flag question always asks for the flag, never for the place.
- **A trip of the day left halfway goes on where it stopped**, all that day (playtest feedback).
- **A round starts with the places that come back**, so a kid who leaves halfway has met them.
  A hard trip on top of hard rounds can owe more places than two rounds hold: the rest come in the round after.
- **A mystery's fact card tells the riddle's own fact**, so the riddle ends in its answer. Any other find takes turns.
- **Once the place is in the middle, a tap on it or close beside it counts at once**, however crowded it is there.
- **After the first miss the arrow is followed or not, at no cost**: a drag against it that takes the place further off
  is told "Turn it the other way!", and after 15 seconds without a touch the globe goes to the place by itself.
- **Words never keep a place from being tapped.** Those that ask for nothing leave after 3.5 seconds or at a tap; the
  others move, or let the tap through (playtest feedback).
- **A flag question's countries come back** 5 seconds after they were turned out of sight. A finger that rests longer
  than 4 seconds picks nothing.
- **Gold is for a first tap at any time**: a later find that takes more taps never takes it away.
