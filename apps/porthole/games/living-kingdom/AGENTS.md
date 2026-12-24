# Kingdom: agent brief

A story role-playing game for a strong reader: choices with consequences that come days later. Save namespace `kingdom`.
What was decided and why: `docs/living-kingdom/design.md`; the story: `docs/design/living-kingdom.md`.

- **Story lives in `content/` and is compiled by `tools/content.py`.** Never put a story condition or reward in a screen,
  and never edit the output.
- **Every id and every choice's place is on kids' boards**, locked in `content/ids.json`. Append only. Retired prose
  keeps its journal line, so old choices can still be read.
- **A decision applies whole or not at all, and never twice**, restart included.
- **A decision is saved at once; a page turn is not**, to spare the flash.
- **It reopens on the exact page**, because screen time often ends in the middle of a scene.
- **Pictures come from the approved originals or are generated in their style**, with a record of the source. Never draw
  them in code.

## Save

Stored packed, and written only after it reads back exactly. The unpacked record is still what the game holds, so its
fields never move either.
