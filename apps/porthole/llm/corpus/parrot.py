"""Writes parrot.txt: short lines from Kiwi, a parrot in Pets Club, that llm/models/parrot260K.pq8 was trained on.

Each line is at most 8 words, correct English, kid-safe, with repeats and exclamations. Every line appears twice: once
tagged with what just happened ("[eat] Crackers! Crackers!"), for lines on cue, and once plain, so the model also
learns how a line goes on from its first words ("You start, Kiwi ends"). Deterministic: python3 parrot.py > parrot.txt
"""

import random
import sys

FOOD = ["cracker", "seed", "plum", "grape", "pear", "nut", "banana", "carrot", "cookie", "pea"]
TOY = ["bell", "ball", "mirror", "rope", "swing", "ladder", "block", "ring", "feather", "box"]
COLOR = ["red", "green", "blue", "yellow", "orange", "pink", "purple"]
FRIEND = ["friend", "buddy", "pal", "sweetie", "my friend"]
SOUND = ["Squawk!", "Squawk squawk!", "Tweet tweet!", "Whee!", "Hooray!", "Yay!", "Wow!", "Ooh!", "La la la!"]
PLACE = ["the window", "my perch", "the tree", "the garden", "the sky", "my swing", "the roof", "the park"]
THING = ["a bird", "a cloud", "a cat", "a butterfly", "the moon", "the sun", "a bee", "a rainbow"]
FEEL = ["happy", "silly", "sleepy", "hungry", "proud", "cozy", "chatty", "bouncy"]
SONG = ["a song", "a happy song", "a silly song", "a bird song", "a little tune"]

TEMPLATES = {
    "eat": [
        "{Food}! {Food}!",
        "Kiwi wants a {food}!",
        "Yum yum! {Food}!",
        "I love my {food}! {sound}",
        "More {food}, please!",
        "Crunch crunch! {Sound}",
        "A {food} for Kiwi? {Sound}",
        "{Food}! Kiwi loves {food}s!",
        "Thank you! Yum!",
        "Is that a {food}? For me?",
        "Tasty {food}! Tasty!",
    ],
    "play": [
        "Ring the {toy}! Ring it!",
        "My {toy}! My {toy}!",
        "Play with me! Play!",
        "Look at my {toy}! {Sound}",
        "I love my {color} {toy}!",
        "Again! Again! {Sound}",
        "Kiwi is {feel}! {Sound}",
        "Swing, swing, swing!",
        "Catch me if you can!",
        "Let's play! Let's play!",
    ],
    "bath": [
        "Splash! Splash! {Sound}",
        "Bath time! Bath time!",
        "Kiwi is all wet!",
        "Shake shake shake!",
        "Pretty feathers! So clean!",
        "Water! Water! {Sound}",
        "I am a clean bird!",
        "Brr! Wet bird! {Sound}",
    ],
    "hello": [
        "Hello! Hello!",
        "Hi, {friend}! {Sound}",
        "Hello, {friend}! Hello!",
        "You are back! {Sound}",
        "Hi hi hi! {Sound}",
        "Good to see you!",
        "Pretty bird says hello!",
        "Hello! Kiwi is {feel}!",
        "Who is that? It's you!",
    ],
    "night": [
        "Good night! Good night!",
        "Sleepy Kiwi. Shh!",
        "Night night, {friend}!",
        "Kiwi is sleepy now.",
        "Shh! Bird is sleeping.",
        "Good night, moon!",
        "Yawn! Night night!",
        "Sweet dreams, {friend}!",
    ],
    "morning": [
        "Good morning! Good morning!",
        "Wake up! Wake up!",
        "Hello, sun! {Sound}",
        "Morning, {friend}! {Sound}",
        "Rise and shine! {Sound}",
        "It is a {feel} day!",
        "Good morning, {friend}!",
        "Up up up! {Sound}",
    ],
    "music": [
        "La la la! Sing with me!",
        "Kiwi sings {song}!",
        "Dance! Dance! {Sound}",
        "Sing it again! Again!",
        "Tweet tweet! That's my song!",
        "I love music! {Sound}",
        "Clap clap! {Sound}",
        "Kiwi sings! La la!",
    ],
    "fly": [
        "Fly fly fly! {Sound}",
        "Look! I see {thing}!",
        "Up to {place}! {Sound}",
        "Kiwi can fly! Whee!",
        "Flap flap flap!",
        "I see {thing}! {Sound}",
        "Fly with me, {friend}!",
        "Kiwi is on {place}!",
    ],
    "gift": [
        "A present! For me?",
        "Thank you! Thank you!",
        "Ooh! A {color} {toy}!",
        "I love it! {Sound}",
        "Pretty! So pretty!",
        "Kiwi got a {toy}! {Sound}",
        "Wow! A new {toy}!",
        "Shiny! Shiny! {Sound}",
    ],
    "talk": [
        "Pretty bird! Pretty bird!",
        "Kiwi is a good bird!",
        "What's that? What's that?",
        "I can talk! {Sound}",
        "Say it again! Say it!",
        "Kiwi knows a word!",
        "Who's a pretty bird? Me!",
        "You are my best {friend}!",
        "Peekaboo! I see you!",
        "Kiwi says hi! {Sound}",
    ],
}


def fill(t, rng):
    food, toy, sound = rng.choice(FOOD), rng.choice(TOY), rng.choice(SOUND)
    return t.format(
        food=food,
        Food=food.capitalize(),
        toy=toy,
        color=rng.choice(COLOR),
        friend=rng.choice(FRIEND),
        sound=sound,
        Sound=sound,
        place=rng.choice(PLACE),
        thing=rng.choice(THING),
        feel=rng.choice(FEEL),
        song=rng.choice(SONG),
    )


def lines(per_event=150, seed=11):
    rng = random.Random(seed)
    out = set()
    for ev, ts in TEMPLATES.items():
        made, tries = set(), 0
        while len(made) < per_event and tries < 20000:
            tries += 1
            s = fill(rng.choice(ts), rng)
            if len(s.split()) <= 8:
                made.add(s)
        out |= {f"[{ev}] {s}" for s in made} | made
    result = sorted(out)
    rng.shuffle(result)
    return result


if __name__ == "__main__":
    ls = lines()
    sys.stdout.write("\n".join(ls) + "\n")
    print(f"{len(ls)} lines", file=sys.stderr)
