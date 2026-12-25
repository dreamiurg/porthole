# Dawn: two-player quests that explain themselves

The spec for Dawn's quests. River trip, Mine and the map are built to it. The other quests come next, once a
pair has played these on two boards.

## Why

Playtest feedback from a real pair on two consoles: the two-player quests could not be understood. Each screen printed
the word the other player needed ("Say UP!", "Say dig left") and waited for it to be passed on. Nobody worked anything
out, and neither player could see why that word was the answer. River trip was left unfinished after two and a half
minutes. On the map the star showed where to go and nothing said why. Earlier playtests missed all of it because one
tester played both seats.

## Rules for every two-player quest

1. **The game never tells a player what to say.** No "Say ..." and no "Ask ..." lines. A hint names what to look at
   ("Look at the roof"), never the answer.
2. **Two kinds of working together, nothing else.** *Four hands*: both see everything and the job needs two bodies.
   *Eyes and hands*: one player sees something the other cannot, for a reason the picture shows (one is underground,
   one is above). What they see is a thing in the world, never an answer in a box.
3. **A reason on the screen.** Every action answers something that visibly happened.
4. **A story card before the quest.** One picture, one sentence: who is in trouble and what will fix it. It stays until
   each player taps it. No countdown anywhere.
5. **A gentle, visible result for a wrong try.** Nothing is lost, nothing is timed, and the picture shows what was
   wrong.
6. **One rule per quest, taught in one move.** The first step needs exactly one action from each player. Jobs stay
   fixed; if they swap, the game stops on a card that shows the two animals trading places, until both tap.
7. **Pictures before words.** Labels use a child's words: "baby beavers", not "kits"; no "Shoals", no "Fork".

## River trip: bring the house home

Story card: the dam broke and the beavers' house is floating away. "Steer the house to the new pond. Pick up the three
baby beavers on the way."

Kind: four hands. One rule for the whole trip: **high water floats the house over sand; low water gets it under a
bridge.**

- **Both screens show the same river**, with every sandbar, bridge and baby beaver. Sand is drawn as sand, a bridge as
  a bridge. No discs, chevrons, question marks or corner marks.
- **The steering player** taps the next stretch of river to move the house there (today's "tap next tile").
- **The water player** has one sluice gate with two positions, up and down. Moving it raises or lowers the river on
  both screens: at high water the sandbars are under water and the bridges sit close above it; at low water the sand
  shows and the bridges stand clear.
- **A wrong try:** the house bumps the sand or the bridge, stops, and drifts back one stretch. Both see it.
- **A baby beaver** waits on the bank beside the channel. The house picks it up by passing. Nobody has to point.
- **Jobs do not change during the trip.** On the story card each player picks "Steer" or "Water" (a picture each); the
  trip starts when they differ. Playing again offers the other job first.

Four boards, in place of about twelve:

| Board | Holds | Teaches |
| --- | --- | --- |
| 1 | One sandbar, then the first baby beaver | The house stops at the sand by itself; the water player's gate glows once. High water. |
| 2 | One low bridge, then the second baby beaver | Low water. |
| 3 | Two channels. One has a sandbar right under a bridge and can never be passed; the other has sand, bridge, sand and the third baby beaver. | Both rules together, and reading the river before choosing. |
| 4 | The new pond | Dock the house in the ring; the parents are on the shore; the family is together. |

The reward stays what it is: the House bell, under the same rule as today. The pipe board, the sliding deck, the wheel,
the try-outs, the vote, the gangway, the reeds and the two routes leave the trip. Their code may stay unused if that is
simpler; the sliding deck may come back later as a quest of its own. A pair that had progress or an ending on the old
trip keeps every mark it earned and starts the new trip at board 1.

Aim: a pair that has never seen it finishes in 3 to 5 minutes. It is easy on purpose; it has to be understood first.

## Mine: dig and prop

Story card: the badger is stuck behind fallen rocks. "Dig him out. Keep the roof up."

Kind: eyes and hands. The scene is the cross-section it is today: grass on top, the tunnel below, the badger behind
three rock piles. **Each animal sees its own half lit**: on the mole's console the tunnel is lit and the grass is dim;
on the fox's the grass is lit and the tunnel is dark except for the mole's lamp.

1. The mole's player taps the nearest pile to dig. The pile shrinks, then the ground shakes on both screens.
2. Underground, the roof sags. The gap under it is one, two or three boxes high, and only the mole's player can see
   it. Empty slots stand in the gap, so it can be counted. On the grass, a hole opens above that spot, which only the
   fox's player can see. The mole stops digging by himself and looks up.
3. The fox's player has stacks of one, two or three boxes on the grass, each box as big as a slot. They carry one to the
   hole and drop it in.
4. The right one holds the roof and the mole digs on. A wrong one stands in the gap for a moment, too short or too tall,
   and comes back up onto the grass. Both players see it come back.

So the mole's player knows how high and the fox's player knows where and has the boxes. The game gives neither of
them words. "How big a gap?", "Pal has boxes" and "Which box fits?" say what to look at, and the boxes give the pair something to
count in whatever words they like.

- Pile 1: one box lies on the grass. One action each.
- Pile 2: two stacks to choose from.
- Then the lift: a card shows the two animals trading floors; both tap; the fox is now below and digs.
- Pile 3: three stacks to choose from. The badger is free, climbs out and waves until both players tap.

Five repeats become three piles. The reward is the Mine bell, as today.

## The map

- **The star has a face.** It carries a small picture of who is waiting at the place it points to. One tap on it
  walks along the path to the next door or to that character; any other tap takes over.
  The star holds still over the goal and does not turn with the path, except for whoever tilts. When the pair arrives, the
  character is standing there under a small star.
- **It has an order:** River trip until it has its gold rim, then Mine until it has one, then the bells, then the stag.
  The beavers of River trip wait in Creek, so that the star has somewhere to lead.
- **The quest list is pictures**, one per quest, with its name small underneath. A rung bell shows on its picture.
- **A goal after six bells.** A rebuilt quest that the pair finishes earns a gold rim on its picture, once per save,
  merged at pairing like the bells. While a rebuilt quest has no gold rim, the star points to it, also when all six
  bells are rung and the stag is awake. When none is missing there is no star and the line reads "All done! Play any
  again."
- **The opening card says why the pair walks:** "Someone needs you. Follow the star." It has no countdown and stays
  until both players have tapped it.

## What the game records

One new event, so the next real play can be read: `dawn_step` {`game`, `mode`, `quest` (river, mine), `step`
(the board or pile reached), `secs` in that step, `tries` (wrong tries in it), `job`}. Sent when a step ends or the
quest is left. No ids beyond what every event carries. It joins `docs/telemetry-events.md` and `docs/network.md`.

## How it is tested

- A quest that splits what the players know is played by **two separate players, one screen each**, who can pass each
  other only what they would say aloud. One tester driving both seats does not count for these quests.
- After release, a real pair plays it on two consoles. Their verdict decides what happens to House, Shadow, Echo and
  Giant.

## Saves and the radio

Nothing earned is lost: bells, finds, mail, river marks and endings all stay. New fields are appended and mean "none"
at zero. A change to what the boards send each other bumps the wire version.
