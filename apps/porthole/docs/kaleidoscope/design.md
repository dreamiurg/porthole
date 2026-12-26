# Kaleidoscope: what it is and why

A toy to look at. Nothing to win, nothing to read. Approved design and the browser reference it must match in beauty:
`docs/specs/2026-12-23-kaleidoscope/` at the repo root.

- **Tilt is a current, not a pour.** Glass drifts through the picture and returns on the other side, so it never empties
  or piles up. A lean that is held settles down, so a board on a knee flows gently.
- **What is under the finger stays under it**, across the mirrors too. While a finger is down the tilt is ignored: with
  both at once the picture slid away from under the finger.
- **A still finger stops everything.** Kids wanted to keep a picture. A long still hold was a look, so it changes
  nothing when it lifts.
- **A tap gives new glass, a drag never does.** One press is one or the other.
- **Left alone it wanders slowly**, slow enough to look at.
- **The home sign fades** after a few seconds. It still works.
- **Nothing flashes.**

A board shows every set at 19.5 frames a second: a frame lasts three refreshes of the panel, 51 ms, and drawing must fit
in about 48 of them. The approved design asked for 20 and hoped for 30. The next step up is 29, out of reach, so 19.5 is
accepted. Lagoon has the least room: its five mirrors cannot reuse half the picture, and it takes 42 to 47 ms. If a set
is too slow, make the drawing cheaper first, then remove pieces of glass, before giving up smooth motion.
