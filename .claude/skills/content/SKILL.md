---
name: content
description: This skill should be used when writing or changing words kids read in a Porthole game - books, stories, facts and discoveries, comprehension questions, spelling words and clues, puzzles, Ukrainian words and sentences - and when asked to "add a book", "write a new story", "check this fact" or when a content check fails.
---

# Write content

Text is drawn on a small round screen in a real font, so the checks measure pixels, not characters. A string that looks short
can still fail.

## Always

- **Append.** What a kid has read is saved by position. A new entry in the middle moves their marks to other books. Fix an
  existing entry only when asked to.
- **Zero problems from the check**, not fewer than before.
- **Read what is already there first**, for length and voice.
- **A question joins at least two pages.** Repeating one page tests memory for wording. Vary which answer is right. A wrong
  answer is what a careless reader would pick.
- **Public-domain sources only** for retellings, in both the US and the EU. Name the source in a comment.
- **Never a real child's name**, in text, fixtures or examples.
- **A picture never gives away the question**, and shows only what the pages before it say.

## Then

1. Read the reference for the game: `references/pets-club.md` (books, words, puzzles, short reads, Ukrainian) or
   `references/biscuit.md` (stories, discoveries, facts, the dog's voice). Kiwi's sentences: `apps/porthole/llm/README.md`.
   Kingdom's chapters: its brief.
2. Write to the level asked for.
3. Run the game's check, then `make -C apps/porthole test`. A build that fails right after a text change usually means a
   curly quote or an unescaped `"`.
4. Report the judgement a check cannot make: question quality, spread of right answers, sources, and who read the
   Ukrainian aloud.
