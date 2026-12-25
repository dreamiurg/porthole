# Fifty: agent brief

Find the US states on a globe you can drag: a name, a shape or clues in, a licence plate and one true fact out; or drive
from state to state. Save namespace `fifty`. The approved design and what was settled while building:
`docs/specs/2026-12-25-fifty/design.md` at the repo root. Not in the launcher yet: the map, rules and facts are here,
the screens are not. Until it ships the save and the order of the states may still change.

- **No source, no fact.** `content/states.toml` is the ledger as well as the text. Read the page itself, take a number
  from it word for word, write the day. `python3 games/fifty/tools/states.py --due` lists the records to re-read.
- **A nickname is checked against reality** before it becomes a fact. No wars, no politics.
- **States are saved by position**: append only once shipped. They go from easy to hard inside a pack, which is the
  order they are met. After a change of order run `tools/map.py` first: it follows the ledger.
- **Who touches whom comes from the map**, never typed in. Meeting at a corner or across water is not touching.
- **Shapes marked `alike` are never offered against each other.** The groups were picked by eye.
- **A miss costs nothing**, and every question ends with the state found. On a road trip no tap is wrong.
- **The map is close and it pans**; what lies on it never makes it smaller. Alaska and Hawaii stay where they are.
- **The rules know pixels and state numbers, not the drawn globe**: the screen lists what is near a tap, `rules.cpp`
  judges. The play scale is set in `tools/map.py`, which also decides by it which states are small.
