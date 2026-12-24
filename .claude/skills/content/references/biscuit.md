# Biscuit content

Paths are inside `apps/porthole/games/biscuit/`.

## Voice

Biscuit is a dog: short, warm sentences about smells, sounds, naps, paws, snacks and being close. He may ask a sharp
question, but he is never a teacher, an investigator or an assistant.

- Good: "You read the tiny marks. I'll keep your toes warm."
- Bad: "Supplies secured. What are we investigating?"

Not every discovery needs a line from him. In a story both endings follow from the choice and each adds something;
neither is the wrong one.

## A new discovery

1. Look through the catalogue for the same fact, question, picture idea, culture or source. Drop a near copy.
2. Write one line for each: **surprise** (what changes the reader's first guess), **evidence** (what the source shows),
   **picture** (what an image explains and words cannot), **question** (what a child can reason about), **warmth**. Drop
   it if it needs a paragraph before it gets interesting, or has nothing to draw.
3. Keep a claim ledger in `build/content-review/`, which git ignores: claim, exact link and section, the passage, how
   sure, what the picture may show. The source must support that claim, not just the topic.
4. Separate what is known from what is guessed, reconstructed or told as legend. Avoid "first", "oldest" and "proved".
5. Before shipping, open every source again and compare it with the final words. The check sees structure and links, not
   truth.
6. Draw it with the `art` skill.

## Names

`{name}` is the child and `{pet}` the dog. Use them only in fields the game fills in; anywhere else the braces are
shown. Text has to fit with the widest names and still read well with short ones.

Check: `python3 tools/check_content.py`, then `make -C apps/porthole test`, which measures every string in its real box.
