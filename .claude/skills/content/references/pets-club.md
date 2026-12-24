# Pets Club content

Paths are inside `apps/porthole/games/pets-club/`.

## Books

- English books are levels 2 to 10, Ukrainian 1 to 5. The top English levels retell classics: harder words and a question
  that asks for inference, not more text.
- English goes in `content_books_en.h`, Ukrainian in `content_books_uk.h`.
- A first draft usually fits at about 130 characters a page, 16 a title, 55 a question, 18 an answer.
- English is plain ASCII: straight quotes, hyphens, no accents.
- A long classic can be a chapter book: chapters in a row, same title, each a normal length with its own question.
- Ukrainian: read every line aloud for natural speech; a translation that only parses is not done. Level 1 avoids я ю є ї and
  the apostrophe. Dialogue uses " - " and straight quotes, and the apostrophe is ʼ (U+02BC).

Checks: `python3 tools/check_content.py`, `python3 tools/check_books_uk.py`.

## Covers and pictures

Every new title needs a cover, and every book needs pictures inside, each on a page after the text it shows. They come from
the image generator so the shelf looks like one hand made it. The recipe is at the top of `tools/covers.py` and
`tools/pictures.py`. One clear scene, no letters in it, judged at its real small size. Describe a character in the same
words for every picture of a book, or it changes from page to page.

## Words, puzzles and short reads

- Spelling words are capitals, three to nine letters, each used once.
- An extension file must have exactly the name `content.h` looks for, or it is left out with no warning.
- Short reads have five levels, defined at the top of `content_reads.h`. The first two are checked word by word against the
  letter patterns a child has met. Write within them; widening the list to fit a word defeats it.
- The right answer cannot be guessed without reading. From level 3 a question puts two sentences together. The explanation
  quotes the line that holds the answer.

Check: `python3 tools/check_learn.py`. Ukrainian words: `tools/uk_words.py` writes them.
