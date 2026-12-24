# Pets Club: agent brief

A pixel dog that grows over real days, learns tricks and reads in English and Ukrainian. The first game shipped. What
was decided and why: `docs/pets-club/design.md`. Use the `content` skill to write for it and `art` to draw for it.

- **The dog never dies, leaves or resets.** Needs stop at a floor, and time away counts only up to a cap. A floor may
  move; it may not go. Only the kid's own long hold sends an old dog to the farm.
- **Nothing here erases a save.** With no pup there is nothing to write, so nothing is written over the old one.
- **Books and the parrot's words are found by position.** Append only, or a kid's "read" marks move to other books.
- **A content extension file must have exactly the name `content.h` looks for.** A typo leaves the content out with no
  warning.
- **Sprites, covers and word lists are generated.** Edit the tool or its input.
- **Ukrainian lessons and books have their own full-colour screens**, set in Andika, a font made for learning to read.

## Save

The namespace is `crago`, a historical name, and renaming it would lose every dog. Every older size stays frozen and
loads. The store is nearly full, so new kinds of records go beside the dog's, as the parrot's does.
