# Pets Club: what it is and why

A pixel dog that grows up over real days beside the kid. It teaches reading, words and sums in English and Ukrainian,
and the dog is the reason to come back. Learning rules: `docs/design/learning-principles.md` and
`docs/design/adaptive-practice.md`. Pixel craft: `docs/pixel-art.md`.

## The dog

- **It never dies, runs away or starts over.** There used to be a hidden long press that erased the pup. A young player
  found it with two ordinary holds, so it is gone, and only deleting the profile clears a dog.
- **The first pup is chosen too**, on the shelter's own page, which opens on the pup tapped in the parcel, or else the
  Golden one. Where one page's button covers the last one's, it takes presses there only after a second: children tap twice.
- **A breed is only a look.** Stats, tricks and growth are the same, so there is no wrong choice.
- **It moves in drawn frames**, each with its own hold, because a sliding still picture did not read as alive.

## The farm and the shelter

An old dog can retire to a farm so a kid can raise another, and only when the kid says yes.

- **Yes is a two-second hold that shows what will happen**: the dog gets up and walks to a barn. A random masher got
  there in three taps before, and a firm small finger within an ordinary hold.
- **Every other button near it works on release, however long it was held.** A kid whose long press failed on No must
  not learn to press longer on Yes.
- **It can be undone until a new pup is adopted**, because a habit of holding still gets through.
- **The move is saved at once**, so a restart in the next second keeps it.
- **The empty room is calm**: nothing decays or asks. Shop and stickers wait for the next pup.
- **The wall keeps the last four dogs**, and each can be visited.

## Learning

- **A right answer is a star, and stars buy things that stay.** Hats and collars belong to the kid, not to one dog.
- **Buying is a short hold**, for the same reason as the farm. Too few stars says how many more, kindly.
- **A miss comes back on a later day**, with how to solve it.
- **Ukrainian is taught as a second language, and colours say how it went.** A sentence of feedback in either language
  was one more thing to read. A miss does not show the answer; the kid tries again, and only the first try counts.
- **The parrot speaks only words its kid can learn.** It names the thing that was tapped, then shows the English. A word
  is learned after being right on three different days. It has no needs and is never disappointed.
- **At 50 learned words the parrot makes up silly lines**, English sentences with the kid's own Ukrainian words in them.
  Only nouns go in, as they stand in the list, because other words would need endings. Chance picks them: lines picked by
  a small language model were no funnier in a blind comparison. A seed keeps a line, so the kid decides what comes back.

## Books

- **The shelf puts the right book first and keeps every other one on it.** A chapter book shows its next chapter once
  the last is read, beside the parts already read. Levels move with the questions at the end.
- **The end of a part offers the next one.** Kids who wanted to know what happens next could not find it on a long
  shelf. A sticker earned by the part still shows before the next one opens.
- **A page turns only after there was time to read it**, at a pace learned from the kid. Kids paged through to the
  star. A page already seen never waits again.
- **A picture is its own page, after the text it shows.**  It never answers the
  book's question.
- **A kid tapping on through the last page must not answer the question by accident.** So the question ignores the first
  moment, and no answer sits where the arrow was.
- **The first Ukrainian books leave out the letters я ю є ї and the apostrophe.**
- **Upper English books retell public-domain classics.** They are harder by words and questions, not by length, because
  the screen limits length.

## The save

Pets Club shipped before profiles existed, so its save still holds a name, an age and a code. The profile owns those
now. They stay because fields are never removed. The parrot's record is stored apart, since the dog's had almost no room
left.
