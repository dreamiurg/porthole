# Times Cards: agent brief

Times tables as flash cards, one spaced-repetition deck per kid: say the answer, turn the card, pick one of four. Save
namespace `timescards`. What was decided and why: `docs/times-cards/design.md`; the research:
`docs/design/adaptive-practice.md`.

- **A slow right answer is right, and time is never shown**, except in the fast round a kid chooses.
- **Nothing is lost.** A missed card comes back sooner, an overdue one is simply due.
- **The warm-up card between other games repeats until right and cannot be skipped**. It is there so everyone practises.

## The grown-ups' page

Hold the "Times Cards" title for two seconds. Its rows: right answers of all tries on cards already met, the usual time,
the line under which a middling fact counts as fast, and how many facts are being learned (it can pass six: one right
three times this sitting makes room for another). The step on top runs from -2
(easing off) to +2 (ready for the next table).

## Save

Packed into bits, because four kids' decks did not fit. A new field must mean something sensible at zero. The older
unpacked version has the lower number on purpose. The save fixtures in `host/fixtures/` are real ones: never regenerate
them, or the test stops proving that old boards still load. A deck from newer firmware is never overwritten.
