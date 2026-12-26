"""What holds for any game's ledger of facts: each has a source and the day it was read, and fits a card."""

import datetime
import re

WORDS = 12  # what a card holds at a glance


def source_problems(p):
    for entry in (p, *p["fact"]):
        if not isinstance(entry.get("checked"), datetime.date):
            yield "a source with no day it was read"
    for url in [p.get("about")] + [f.get("source") for f in p["fact"]] + [c["source"] for c in p["clue"] if "source" in c]:
        if not str(url).startswith("https://"):
            yield f"not a source: {url}"


def text_problems(text, least=1, most=WORDS):
    if not least <= len(text.split()) <= most:
        yield f"not {least} to {most} words: {text}"
    if not text.isascii() or not re.fullmatch(r"[A-Z].*[.!]", text):
        yield f"plain letters and whole sentences only: {text}"
