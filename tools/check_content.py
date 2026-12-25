#!/usr/bin/env python3
"""No mention of Russia in what players read: places, people, facts or trivia (AGENTS.md rule 9).

  python3 tools/check_content.py PATH...

It knows the common words in English and Ukrainian, and reads text, not pictures: a flag, a map or a less known name
is for the author and the reviewer to catch.
"""

import re
import sys
from pathlib import Path

LATIN = (
    r"russia\w*|moscow|kremlin|siberia\w*|soviet\w*|ussr|st\.? petersburg|saint petersburg|leningrad|vladivostok|kamchatka|volga|"
    r"lake baikal|cosmonaut\w*|gagarin|tereshkova|sputnik|soyuz|laika|matryoshka\w*|babushka\w*|balalaika\w*|baba yaga|"
    r"tsars?|czars?|bolshoi|tchaikovsky|tolstoy|pushkin|dostoe?vsky|mendeleev|putin|stalin"
)
# "Росі" alone is Ukrainian for "dew", so the country is matched by its longer forms.
CYRILLIC = (
    r"росі(?:я|ї|ю|єю|йськ\w*|ян\w*)|москв\w*|московськ\w*|кремл\w*|сибір\w*|радянськ\w*|срср|петербур\w*|ленінград\w*|"
    r"владивосто\w*|камчат\w*|волг[аиуо]\w*|байкал\w*|космонавт\w*|гагарін\w*|терешков\w*|матрьошк\w*|балалай\w*|"
    r"баб\w* яг\w*|чайковськ\w*|толст(?:ой|ого|ому)|пушкін\w*|достоєвськ\w*|менделєєв\w*|путін\w*|сталін\w*"
)
MENTION = re.compile(rf"\b(?:{LATIN}|{CYRILLIC})\b", re.I)
ESCAPE = re.compile(r"\\[nrt]")  # in source, the n of \n runs into the word after it


def mentions(line):
    return MENTION.finditer(ESCAPE.sub(" ", line))


def self_test():
    for text in ("The Russian bear", "in Moscow.", "Yuri Gagarin", "Росія", "до Росії", "російська казка", "Санкт-Петербург", "на Байкалі", r"Tap\nMoscow"):
        assert any(mentions(text)), text
    for text in ("dew: роса, на росі", "волога, товстий", "Prussian blue", "a crush", "борщ, borscht", "space station", "Petersburg, Indiana"):
        assert not any(mentions(text)), text


def main(paths):
    self_test()
    found = []
    for path in paths:
        for n, line in enumerate(Path(path).read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
            found += [f"{path}:{n}: {hit.group()}" for hit in mentions(line)]
    if found:
        print("\n".join(found))
        print("Leave it out: AGENTS.md rule 9.")
    return bool(found)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
