# Tangle: agent brief

Up to four light trails on a round arena, steered by tilt; touch a line or the wall and you are out. Save namespace
`tangle`, nothing saved, no sound. What was decided and why: `docs/tangle/design.md`; the steering measurements:
`docs/tangle/steering.md`.

- **Flat neon lines on black**, with no pixel grid and no sprites: the exception named in `docs/pixel-art.md`.
- **Words lie under the trails and are dimmer than any of them**, so a hint never hides the line that kills you.
- **A hand held still never turns the trail.** The chaos tests hold this on a noisy sensor.
- **LAB is on every title.** Tilt can only be judged on a board, by whoever is holding it. It changes solo rounds only.
- **Rules run in fixed steps from a seed**, so a round can be replayed and tested.

## Together

Each board judges only its own trail, because with lost frames no two boards agree about a near miss. The host also runs
the bots and the score. Rounds together ignore the Lab, or the boards would play by different rules. A change to the wire
format bumps its version. Test with `make chaos` and `tools/together.py OUT --game tangle --players N`.
