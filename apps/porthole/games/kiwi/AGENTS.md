# Kiwi: agent brief

Finish my sentence. The kid builds the start of a line from word tiles, a "who" and then a "doing" word ("The dog
likes"), and Kiwi, a parrot on a branch, thinks and finishes it with a short silly line ("to swim at the beach.").
The ending is written on the board by a tiny language model (the engine in `os/lines.h`), trained only on this game's own
corpus and masked to its own word list. Namespace (store) `kiwi` (nothing saved yet), game id 16, placed after Pets
Club. On every profile's launcher; a grown-up can switch it off in Settings > Games. No sound. English only.

Look: its own palette (`render.cpp`): a morning sky in bands, a leafy branch, treetops along the bottom, Kiwi an 18x24
pixel parrot on the 160 grid (3x), and native anti-aliased text in Andika Bold, the books' reading font (`os/uk_fonts.h`, 24 and 36 px;
Sniglet, the first font, read as smeared on the board) on solid panels only: the cream speech bubble and the tiles.

## Player contract

- Who (`kiwi_who`): "Who is it?" in the bubble and three who tiles a page (coral), an arrow for the next three. A tap
  picks one and goes on. Kiwi tapped here or on Doing hops (`HOP_MS`), so the most tempting thing on screen answers.
- Doing (`kiwi_doing`): the start so far in the bubble, three doing tiles (purple) and the arrow.
- Ready (`kiwi_ready`): the start in the bubble and one big green "Go, Kiwi!". Tapping Kiwi goes too.
- Think (`kiwi_think`): Kiwi bobs its head, the bubble shows the start and dots. At least `THINK_MS` (700 ms).
- Say (`kiwi_say`): the whole line types out a word every `WORD_MS` (280 ms), Kiwi's beak moving; the kid's start
  stays in ink and Kiwi's half is in Kiwi's green, so it is clear who wrote what. Then: tap the bubble
  to type it again, Kiwi or Again for a new ending of the same start (a new seed), New for a new start.
- The circular arrow (top right) starts over from Who on any page; the house leaves: the shell's orange sign at 12
  o'clock (`ui::sign565`, a tap), the one way home on every page; Kiwi stands on the branch left of it. Leaving
  mid-thought cancels the line.

## What Kiwi may say

- The corpus is `tools/corpus.py` (writes `model/corpus.txt`, `model/words.txt` and `generated/words.h`; `--check` in
  lint): hand-written templates per doing word, filled from short slot lists, every ending at most 8 words. No outside
  text. A change to it is reviewed for kid safety before it lands, and the model is trained again from it.
- A line is shown only when it is whole and usable (`line.h`): every word on `WORDS`, 1 to 8 words, ends with "." or
  "!", and after "eats" the first word is a food (`FOODS`). Otherwise the next seed, up to `MAX_TRIES` (3), then the
  stock line "Squawk! Let me think...", which also comes if no line is made within `GIVE_UP_MS` (8 s; no memory for the
  engine, say). The kid never sees a line that was thrown away: the line is checked whole
  before it types out.
- Again on one start avoids its last three topics (`Recent`, `topicOf` in `line.h`: a line's first word that is not a
  little word, "pizza" in "pizza and cookies."): a line on one is asked again with the next seed, up to
  `REPEAT_TRIES` (4) more, then said anyway. The safety rule above is unchanged; a repeat is never thrown away for the
  stock line. With 9 Agains on every start, a recent topic came back in 51 of 576 lines on plain seeds, 3 in the game.
- The tiles (`tiles.h`) are the corpus's starts: a new tile needs corpus lines for it and a new model.

## Stars and telemetry

- The day's fifth line (per kid, `STAR_LINES`) pays one play star through `skills::earnForPlay`. The count is in RAM,
  so a reboot can pay a second one on a day; shortcut: kept in RAM, a save would add an NVS entry per kid.
- `line_made` {game, who, doing, seed, chars, tries, ms} once a line, never its text (`docs/telemetry-events.md`).

## Tests

`host/test_kiwi.cpp`: the start and the usable rule; every start over 20 seeds (at least 95 % usable, 60 % distinct,
and how many copy a corpus line whole; `build/host/test_kiwi --lines` prints them); the pages tapped through, the star, repeats on Again (`variety`),
leaving mid-thought.
