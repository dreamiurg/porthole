# Tangle: YOU by your trail, a bright OUT

Playtest feedback (docs/every-game-every-profile/README.md): a young player could not tell which trail was theirs and
missed the dim OUT. Now "YOU" sits beside your head, in your trail's colour, through the count and the round's first
1.5 s (above the head in the lower half, below in the upper, off the hints, the score row and the home sign), and the
hint once you are out ("OUT   TAP TO SKIP", together "OUT") is drawn bright. No rule, speed or scoring changes.

![count, play, out](pr.png)

## Independent child playtest (emulator roleplay)

- Build: 07c3508. Persona: "Tovik", 6, reads a few short words, first time with Tangle, holds the board flat, tilts a
  lot and late, taps imprecisely. Source not read. 9 rounds over two matches to the win screen, plus taps after OUT at
  imprecise spots (on the text, the arena, off the glass, near the home sign).
- Which trail is mine: pass. "YOU" sits under his start ring with the arrow, clear of the digit, the hints, the score
  row and the other starts; its cyan matches his score dot and his YOU row on the win page. Shown about 1.8 s in all.
  Turning downward, his own trail runs through the label for a moment; it stays readable.
- OUT: pass. Bright "OUT   TAP TO SKIP" is noticed; a tap anywhere skips. Bot trails crossing it leave it readable.
- Left as is: a tap on the home sign while out says "HOLD TO LEAVE" (by design: the sign needs a hold) instead of
  skipping. Out of scope here (kept for a later difficulty decision): short rounds and low scores for young players,
  a start heading for the rim.
- `make playtest`: 131 of 131 scenarios pass; the three Tangle scenarios 0 FAIL, 0 WARN.
