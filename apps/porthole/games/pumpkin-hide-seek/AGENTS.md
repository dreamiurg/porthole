# Pumpkin Hide & Seek: agent brief

One room, tilt and touch: collect three candies and leave while Grandma searches with a flashlight. The launcher calls
it "Spooky". Save namespace `pumpkin`, nothing saved, no sounds. What was decided and why:
`docs/pumpkin-hide-seek/design.md`.

- **The pumpkin is never harmed or baked.** Being caught ends in frosting, played for laughs.
- **Hiding lasts exactly as long as the finger that touched the sign stays down**, wherever it drifts. Kids press for
  seconds and slide a resting thumb.
- **Every round can be won**, proven by the rule tests. Keep it so when Grandma or the room changes.
- **Eight screens are compared pixel by pixel** in `make check`. After an intended change, run `make snap` and
  `python3 tools/pumpkin_goldens.py --update`, look at all eight, and commit them.
