"""Writes pup.txt: one-line "pup thoughts" for the LLM POC, each tagged with what just happened, "[eat] Yum!".

Hand-written lines plus templates over small word lists, all kid-safe and warm: no sadness about being away, no
danger, nothing about the kid as a person. Deterministic (seeded), so the corpus in the repo can be rebuilt exactly.
python3 pup.py > pup.txt
"""

import random
import sys

FOOD = ["kibble", "bone", "carrot", "apple slice", "biscuit", "dinner", "breakfast", "snack", "treat", "cookie"]
TOY = ["ball", "red ball", "rope toy", "squeaky duck", "stick", "frisbee", "blue ball", "sock", "teddy", "bone toy"]
PLACE = ["park", "garden", "yard", "beach", "hill", "street", "woods", "pond", "field", "path"]
THING = ["a leaf", "a bug", "a bird", "a cat", "a puddle", "a flower", "a snail", "a frog", "a big rock", "a butterfly"]
FEEL = ["happy", "so happy", "silly", "proud", "sleepy", "cozy", "warm", "full", "clean", "bouncy"]
WAG = [
    "My tail is wagging!",
    "Wag wag wag!",
    "I wiggle all over!",
    "Look at my tail go!",
    "Woof!",
    "Yip yip!",
    "I could jump to the moon!",
    "Best day!",
    "Hooray!",
    "Again, again!",
]
TRICK = ["sit", "roll over", "shake paws", "spin", "high five", "play dead... no, play sleepy", "jump", "bow", "beg", "wave"]
STORY = ["the moon", "a brave cat", "a lost sock", "a big red bus", "a little duck", "a dragon", "a fox", "a tiny mouse", "the sea", "a magic bone"]
GIFT = ["a hat", "a scarf", "a new bowl", "a star", "a bow", "a bell", "a blanket", "a ribbon", "a cape", "a crown"]
WEATHER = ["rain", "snow", "sun", "wind", "clouds"]

HAND = {
    "eat": [
        "Yum! That was the best bowl ever.",
        "Crunch crunch crunch. Thank you!",
        "My tummy is happy now.",
        "I ate it all. Is there more? Just asking.",
        "Food! Food! I love food!",
        "Mmm, that smelled like a party.",
        "I licked the bowl clean. Look!",
        "A full tummy means a big nap.",
        "You always pick the best snacks.",
        "Burp. Oops. Sorry!",
    ],
    "play": [
        "Throw it again! Again!",
        "I caught it! Did you see me?",
        "Running is my favorite thing.",
        "Let's play all day!",
        "I am the fastest pup in town.",
        "Tug, tug, tug! I win! No, you win!",
        "I will bring it back. Maybe.",
        "Zoom! Zoom! Zoomies!",
        "Playing with you is the best.",
        "I am a little tired, but one more?",
    ],
    "bath": [
        "Splash! Bubbles on my nose!",
        "I am so clean I sparkle.",
        "Shake shake shake! Oops, you are wet.",
        "Bubbles are funny. They pop!",
        "I smell like flowers now.",
        "The water was warm. I liked it a little.",
        "Fluffy towel, fluffy me.",
        "Now I am a clean pup.",
        "Do I look shiny? I feel shiny.",
        "I did not like the soap, but I like you.",
    ],
    "walk": [
        "So many smells today!",
        "I said hi to every tree.",
        "Look, a squirrel! Bye, squirrel!",
        "My paws are happy feet.",
        "Walking with you is my favorite.",
        "I found a stick. It is mine now.",
        "The wind made my ears flap.",
        "I saw a big dog. He said woof. I said woof.",
        "Let's go the long way!",
        "Sniff sniff. Someone had a sandwich here.",
    ],
    "trick": [
        "I did it! Do I get a treat?",
        "Watch me! Watch me!",
        "I learned it! I am so smart.",
        "Paws up! Ta-da!",
        "That was hard, but I tried.",
        "Let's do it again!",
        "I am a good pup.",
        "Clap for me! Woof!",
        "My brain is getting big.",
        "I will practice in my dreams.",
    ],
    "nap": [
        "Zzz... I dream of bones.",
        "My bed is soft and warm.",
        "Just five more minutes.",
        "I am a sleepy pup.",
        "Night night. See you soon.",
        "I curl up like a donut.",
        "Shh. My nose is sleeping.",
        "Dreams of running in a big field.",
        "Yawn! That was a good nap.",
        "I snore a little. Do not tell.",
    ],
    "story": [
        "Read it again, please!",
        "I liked the part with the cat.",
        "Stories make my ears perk up.",
        "Was that a true story? I hope so.",
        "I want to be in a story too.",
        "My favorite part was the end.",
        "That story was funny. Woof woof!",
        "I listened with both ears.",
        "Can the next one have a dog in it?",
        "I will dream about that story.",
    ],
    "gift": [
        "For me? Thank you!",
        "I love it! I love you!",
        "I will wear it every day.",
        "Do I look fancy now?",
        "This is the best present.",
        "Wow! Wow! Wow!",
        "I feel like a king.",
        "Look at me! So pretty!",
        "I will show all my friends.",
        "Thank you, thank you, thank you!",
    ],
    "morning": [
        "Good morning! The sun is up!",
        "Wake up, wake up! It is a new day!",
        "I had a big dream. Let's play!",
        "Morning stretch! Paws up!",
        "Is it breakfast time yet?",
        "Hello, sun! Hello, you!",
        "I am ready for a great day.",
        "Birds are singing. I am singing too. Arooo!",
        "Today will be fun. I can tell.",
        "Rise and shine, little friend!",
    ],
    "hello": [
        "You are here! Yay!",
        "Hi! Hi! Hi!",
        "I am so glad to see you.",
        "Welcome back, friend!",
        "Let's do something fun!",
        "My tail knew you were coming.",
        "Hello! Want to play?",
        "You make my day better.",
        "I saved a smile for you.",
        "There you are! Hooray!",
    ],
}

# Templates per event; {x} picks from the list named in SLOTS[event].
TEMPLATES = {
    "eat": [
        "Yum! I love my {food}.",
        "The {food} was so good!",
        "Is that a {food}? For me?",
        "I am {feel} after my {food}.",
        "Crunch! The {food} is the best. {wag}",
        "Thank you for the {food}! {wag}",
        "More {food}, please!",
        "I dream of {food} all the time.",
    ],
    "play": [
        "I love my {toy}!",
        "Throw the {toy}! {wag}",
        "I got the {toy}! Did you see?",
        "The {toy} is my best friend.",
        "Let's play {toy} at the {place}!",
        "I chased the {toy} so fast. {wag}",
        "I am {feel}. Play {toy} again?",
        "Where did the {toy} go? Oh, here it is!",
    ],
    "bath": [
        "I feel {feel} after my bath.",
        "Bubbles! {wag}",
        "I am clean. Can we go to the {place} now?",
        "Splash! The bath was {feel} fun.",
        "I shook water on the {toy}. Oops!",
        "Clean pup, {feel} pup!",
    ],
    "walk": [
        "I saw {thing} at the {place}!",
        "Let's walk to the {place}! {wag}",
        "The {place} smells so good.",
        "I found {thing}. Hello, little friend!",
        "I love the {place}. {wag}",
        "We walked to the {place}. I am {feel}.",
        "Look! {thing}! Can I say hi?",
    ],
    "trick": [
        "I can {trick}! {wag}",
        "Look, I did {trick}!",
        "I am {feel}. I can {trick} now!",
        "Watch me {trick}! Ta-da!",
        "Next I will learn to {trick}.",
        "I did {trick} for a treat!",
    ],
    "nap": [
        "I dream of the {place}. Zzz...",
        "Zzz... my {toy} and me.",
        "I am so {feel}. Nap time.",
        "I nap with my {toy}.",
        "In my dream I ate a {food}.",
        "Yawn! I dreamed I was at the {place}.",
    ],
    "story": [
        "I liked the story about {story}!",
        "A story about {story}? Yes, please!",
        "I want to meet {story}.",
        "The story about {story} was {feel} fun.",
        "Read me the one about {story} again!",
        "I dreamed about {story}. {wag}",
    ],
    "gift": [
        "I got {gift}! {wag}",
        "Look at my {gift2}! Do I look fancy?",
        "Thank you for {gift}!",
        "My new {gift2} is the best.",
        "I feel {feel} in my {gift2}.",
        "I will wear my {gift2} to the {place}!",
    ],
    "morning": [
        "Good morning! Let's go to the {place}!",
        "Morning! I see {weather} outside.",
        "It is a {weather} day. {wag}",
        "Good morning! Is there {food} for breakfast?",
        "I woke up {feel}. Let's play {toy}!",
        "Look at the {weather}! What a day!",
    ],
    "hello": [
        "Hi! I missed my {toy}... and you!",
        "You are back! Let's go to the {place}!",
        "Hello! I am {feel} you came.",
        "Hi friend! Want to play {toy}?",
        "Hello! {wag}",
        "There you are! I found {thing} today!",
    ],
}


def fill(t, rng):
    gift = rng.choice(GIFT)
    return t.format(
        food=rng.choice(FOOD),
        toy=rng.choice(TOY),
        place=rng.choice(PLACE),
        thing=rng.choice(THING),
        feel=rng.choice(FEEL),
        wag=rng.choice(WAG),
        trick=rng.choice(TRICK),
        story=rng.choice(STORY),
        gift=gift,
        gift2=gift.split(" ", 1)[1],
        weather=rng.choice(WEATHER),
    )


def lines(n_per_event=400, seed=7):
    rng = random.Random(seed)
    out = set()
    for ev, hand in HAND.items():
        for h in hand:
            out.add(f"[{ev}] {h}")
        tries = 0
        while sum(1 for x in out if x.startswith(f"[{ev}]")) < n_per_event and tries < 20000:
            tries += 1
            out.add(f"[{ev}] {fill(rng.choice(TEMPLATES[ev]), rng)}")
    result = sorted(out)
    rng.shuffle(result)
    return result


if __name__ == "__main__":
    ls = lines()
    sys.stdout.write("\n".join(ls) + "\n")
    print(f"{len(ls)} lines", file=sys.stderr)
