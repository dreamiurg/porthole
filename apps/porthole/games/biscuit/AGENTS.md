# Biscuit: agent brief

A warm, doglike companion for reading and discovering, in full colour. Save namespace `biscuit`, no sounds. What was
decided and why: `docs/biscuit/design.md`. Use the `content` skill to write for it and `art` for pictures.

- **A companion, not a menu of mini-games.** No guilt, streaks or expiring friendship.
- **Every fact has a source for that exact claim.** Kids repeat what they read.
- **Names are tokens**, `{name}` and `{pet}`, and only in fields the game fills in. Never write a real child's name.
- **Stories, discoveries, adventures and stickers are saved by position.** Append only.
- **The same boxes draw a screen and check that text fits it** (`layout.h`). Re-tune there and nowhere else, or the
  check measures a screen that does not exist.
- **Draw only while rendering.** Drawing from the update step lands on the picture already on the glass.
- **Keep everything in the `biscuit` namespace.** Pets Club owns the plain names, and a clash links silently.

## Save

Fields left from features that moved to Pets Club stay so older saves line up. The size of the longest save ever written
stays too: the migration reads into a buffer that big.
