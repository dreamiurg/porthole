"""Writes the scoring test sets: corpus/score_{ordinary,silly,scrambled}.txt, 40 sentences each, same words and
lengths. Ordinary: a subject doing what it does ("The dog eats a bone."). Silly but well-formed: a thing doing what
only an animal or person does, or a mismatched object ("The bone eats a hat."). Scrambled: an ordinary sentence's
words shuffled ("Bone the a eats dog."). Seeded, so the files rebuild exactly.
"""

import random

AGENTS = ["the dog", "the cat", "the girl", "the boy", "mom", "dad", "the puppy", "the bird", "the baby", "the farmer"]
THINGS = ["a bone", "a hat", "a ball", "a book", "a cake", "a cup", "a shoe", "a box", "a sock", "a kite"]
DOES = {  # verb: what it is done to, in ordinary life
    "eats": ["a cake", "an apple", "a cookie", "some soup", "a bone"],
    "kicks": ["a ball", "a box", "a can"],
    "reads": ["a book", "a letter", "a story"],
    "drinks": ["some milk", "some water", "some juice"],
    "wears": ["a hat", "a coat", "a sock", "a shoe"],
    "finds": ["a bone", "a key", "a shell", "a coin"],
    "holds": ["a cup", "a flower", "a kite", "a toy"],
    "hugs": ["the dog", "the cat", "a teddy", "the baby"],
}
ANIMATE_ONLY = {"eats", "reads", "drinks", "wears", "hugs", "kicks"}
READERS = {"the girl", "the boy", "mom", "dad", "the farmer"}


def cap(s):
    return s[0].upper() + s[1:]


def ordinary(rng):
    v = rng.choice(list(DOES))
    who = [a for a in AGENTS if v != "reads" or a in READERS]
    adv = rng.choice(["", "", " today", " at home", " in the park"])
    return f"{cap(rng.choice(who))} {v} {rng.choice(DOES[v])}{adv}."


def silly(rng):
    v = rng.choice(sorted(ANIMATE_ONLY))
    adv = rng.choice(["", "", " today", " at home", " in the park"])
    if rng.random() < 0.5:  # a thing does it
        return f"{cap(rng.choice(THINGS).replace('a ', 'the ', 1))} {v} {rng.choice(DOES[v])}{adv}."
    wrong = [t for t in THINGS + ["a cloud", "a chair", "a tree", "a car"] if t not in DOES[v]]
    return f"{cap(rng.choice(AGENTS))} {v} {rng.choice(wrong)}{adv}."  # a mismatched object


def scrambled(rng):
    words = ordinary(rng).rstrip(".").lower().split()
    while True:
        s = words[:]
        rng.shuffle(s)
        if s != words and s[:2] != words[:2]:
            return cap(" ".join(s)) + "."


if __name__ == "__main__":
    for name, fn in [("ordinary", ordinary), ("silly", silly), ("scrambled", scrambled)]:
        rng = random.Random(name)
        seen: list[str] = []
        while len(seen) < 40:
            s = fn(rng)
            if s not in seen:
                seen.append(s)
        with open(f"corpus/score_{name}.txt", "w") as f:
            f.write("\n".join(seen) + "\n")
