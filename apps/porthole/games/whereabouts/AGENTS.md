# Whereabouts: agent brief

Find-the-place on a globe: name, flag or clues in, a stamp and one true fact out. Save namespace `whereabouts`. The
approved design and what was settled while building: `docs/specs/2026-12-25-whereabouts/design.md` at the repo root.
The globe itself is `os/api/earth.h`, shared with The Wrong Island: this game brings only its colors and how it turns.

- **No source, no fact.** `content/places.toml` is the ledger as well as the text. Read the page itself, take a number
  from it word for word, write the day. A `more` page keeps
  to its fact and follows the same rule. `python3 games/whereabouts/tools/content.py --due` lists the records to re-read.
- **Big enough for a finger.** `content/later.toml` holds checked places that a first tap would mostly miss. They are not in
  the game until play on a board shows how small is too small.
- **Aiming is the kid's to make easy**: the magnifier key goes close at no cost. It is the one control for zoom.
- **Places are saved by position**: append only. They go from easy to hard inside a pack, which is the order they are met.
- **The shared map's nameless land stays nameless**: never a question, a flag, a name, or a mention in a clue or a fact.
  A tap there is a tap on the sea.
- **A miss costs nothing**, and every question ends with the place found.
- **The globe always fills the glass**; what lies on it never makes it smaller.
- **Never The Wrong Island's look**: flat tints, no two neighbours alike (`TINT`), its own type and stamps.
- **The rules know pixels and place numbers, not the globe**: the screen lists what is near a tap, `rules.cpp` judges.
