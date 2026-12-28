# Fifty: agent brief

Find the US states on a globe you can drag: a name, a shape or clues in, a licence plate and one true fact out; or drive
from state to state. Save namespace `fifty`. The approved design and what was settled while building:
`docs/specs/2026-12-25-fifty/design.md` at the repo root. The globe, how it turns under a finger and how it leads to a
place are shared: `os/api/earth.h` and `os/api/spin.h`. This game brings a finer map of the states and its colors.

- **No source, no fact.** `content/states.toml` is the ledger as well as the text. Read the page itself, take a number
  from it word for word, write the day. `python3 games/fifty/tools/states.py --due` lists the records to re-read.
- **A nickname is checked against reality** before it becomes a fact. No wars, no politics.
- **States are saved by position**: append only. They go from easy to hard inside a pack, which is the
  order they are met. After a change of order run `tools/map.py` first: it follows the ledger.
- **Who touches whom comes from the map**, never typed in. Meeting at a corner or across water is not touching.
- **Shapes marked `alike` are never offered against each other.** The groups were picked by eye.
- **A miss costs nothing**, and every question ends with the state found. On a road trip no tap is wrong.
- **The map is close and it pans**; what lies on it never makes it smaller. Alaska and Hawaii stay where they are.
  The map rests at the shore of the part it shows (`parts.h`); a round key each flies to those two and back.
- **The rules know pixels and state numbers, not the drawn globe**: the screen lists what is near a tap, `rules.cpp`
  judges. The play scale is set in `tools/map.py`, which also decides by it which states are small.
- **Two signs at most over the map**: green on top asks, yellow below hints. Never words on the middle.
- **Never Whereabouts' look**: road signs, licence plates and highway type (Overpass), six flat tints, no two neighbors
  alike.
