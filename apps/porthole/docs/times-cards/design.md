# Times Cards: what it is and why

Times tables a few minutes a day. The learning research and the choice of mechanics are in
`docs/design/adaptive-practice.md`. This page is what the game decided on top.

## A card

- **Say it out loud, then turn the card.** Answering from memory is what teaches; four choices shown at once would
  train recognition.
- **The game grades, not the kid.** Self-grading by a young child is a guess about what the grown-up wants.
- **Wrong choices are real mistakes**, mostly neighbouring facts, so picking by elimination does not work.
- **"Fast" means fast for this kid.** The line is their own usual time, allowing for harder facts. A fixed limit would
  tell a slow, correct kid they are failing.
- **Time is measured and never shown**, except in the fast round, which the kid chooses. That round exists because
  some facts stay correct but slow for weeks, still being worked out instead of known.
- **No card has a 1 in it.** 1 × 7, 7 × 1, 7 ÷ 1 and 7 ÷ 7 came up far too often and teach nothing. They
  count as known, so the lowest table is 2. Their places in the save stay, because a deck is never re-laid.

## What comes next

- **A slow right answer is right.** It never comes back as "One more try". Two in a row end the easy spell after a
  miss, and three to the same fact in one sitting make room for a new one. Before this, a kid who took their time saw
  the same six facts for as long as they played.
- **A missed card comes back in a few cards, then the next half-day.** Half-days, because kids play twice a day and a
  whole day was too long for a new fact.
- **Known takes right answers on separate days**, two if fast, three if slow. Cramming in one sitting does not count.
  When only fast answers counted, a careful kid stayed on 2× for weeks. Speed belongs to the fast round.
- **Facts equally due come in no order.** In table order a kid only adds two to the last answer.
- **Within a round it gets easier after a miss and harder after a streak**, aiming at about 85 % right.
- **A kid who is clearly ahead is tested on the next table's hardest facts** and can skip it. The skipped facts come
  back soon, so a lucky guess is found out.
- **Division opens as each multiplication becomes known**, taught as the same fact family.
- **A round is eight cards.** Ten felt long. A kid just starting on 2× has no known facts to fill it with, so the few
  new ones come round a second time.
- **The level never goes down.** A forgotten fact is learned again quietly.

## Rewards and the warm-up

A round pays for its right answers, the hard ones most and repeats the same day less; a miss never takes a star
back (`os/api/skills.h`). The warm-up between other games is one card, repeated
until right. New facts come in it as often as in a round, counted from one warm-up to the next, and a card comes back
only after five others. Dealt as a round of its own, each warm-up began from nothing: it asked the same least known
fact every time, and brought a new one only after a run of fast answers, so a kid who met the cards only here stayed
on their first table. It appears only after the finger has rested, because kids are still tapping when a round ends.

## The save

It was packed into bits because four kids' decks did not fit the board. A deck from newer firmware is
never overwritten: the kid plays on unsaved until the board is updated again.
