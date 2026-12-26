# Book pictures: playtest of the picture polish

An independent playtester acted three invented children on the headless simulator. This is not a study with
children and not a test on a board.

**Verdict: needs another pass**, for one cover. "Дві мови Марічки" shows a different girl on its cover than inside.
Nothing was stuck, clipped or broken, and no picture was frightening. The seven requested books are ready to read;
the rest of the findings are Minor or smaller.

## Build and setup

- Simulator built from `claude/book-picture-polish`, supplied as a finished binary.
  SHA-256 `b9ff747df34e1185fa5aadb69873a3c744ea667e52de7ee848d7eae024e6f325`.
- Fixture: `reset`, then `profile NAME AGE`. Everything after that was visible taps and ordinary waiting: the Pets Club
  tile, the parcel, a random puppy name, a house, the book button, a shelf, the arrows, the green button. No `dbg`, no
  `app`, no clock jumps, no hidden state. No source, diff or earlier picture report was read before or during play.
- The three traces were replayed in a fresh folder, and ten checked frames came out identical.
- Waits of 9 to 18 seconds a page stand in for reading time. They are not a measured reading speed.

| Persona | Brief | Books |
| --- | --- | --- |
| Mila, 7 | New English reader, patient, taps carefully | "Frog in the Shed", "The Thunder Storm" |
| Taras, 7 | Reads Ukrainian slowly, loves dogs, pokes at pictures | "Де шапка?", "Старий Сірко", and "Дві мови Марічки" |
| Oki, 10 | Strong reader | "Sand Fairy" parts 1 and 2, "Four Musicians", "Black Beauty" |

Every requested book could be reached at the requested age. "Дві мови Марічки" was not asked for: the shelf had
re-sorted itself after the first book, so the same number of arrow taps landed on it, and it was read to the end.

The brief named the books and said that pictures and covers had changed, so this is not a blind first discovery of the
shelf. The pictures themselves were new to the player.

## What each picture showed

"Seen" was noted from the picture before weighing it against the page just read.

### Frog in the Shed (Mila)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover | A big smiling frog sitting in a brown sack in a dark doorway | Right story, friendly. It also shows what was in the bag, which is the question at the end |
| 1, after "Gus sniffs at the shed" | A slate-grey dog with its nose at a shed door, a girl with a ponytail in yellow behind it | Fits exactly |
| 2, after "The bag jumps!" | A tied sack in the air at the shed door, a girl with her arms up, a tiny pale dog at the edge | Fits, and is funny. The dog is a different size and grey, and the ponytail is gone |

Mila gave the wrong answer on purpose ("A mop"). Her choice turned red, "A frog" turned green, and the next screen said
"The End! It was: A frog". She still got the First Story sticker. Kind and clear.

### The Thunder Storm (Mila)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover | A golden dog peeping out from under a blue blanket | Right story and right dog. The bright yellow room does not say night or storm |
| 1, after the storm rolls in | A dark house with two lit windows, rain, lightning | Fits. The warm windows keep it from being scary |
| 2, after Lena hides | A worried girl with long black hair under a blue blanket, hugging a white bear, lightning outside | Fits very well |
| 3, after Lena crawls into Nora's lap | A big girl in green holding a small child with short dark hair, a yellow dog nosing in, a lamp | The mood fits. The child looks like a little boy until the yellow top is noticed |

No picture answers "Why did Nora hum a song?".

### Де шапка? (Taras)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover | A sad boy in a blue coat in the snow, no hat | Promises the right story |
| 1, after "Остап шукає свою шапку" | The boy in blue holding his head with both hands | Fits at once, even without the words |
| 2, after "Шапки немає в шафі" | The boy from behind, looking into a wardrobe | Fits |
| 3, after "Остап тихо сміється" | The boy giggling behind his hand | Fits |
| 4, after "Він бере татову шапку" | The boy with a big brown furry thing under his chin: a scarf, a beard or a loaf | Only the words say it is a hat |
| 5, after "А Пушинка спить далі" | The boy with a huge fur hat over his eyes, arms out, brown mittens like paws | The best joke in the book, but the page just read was about the cat |

The coat holds the boy together through the book. His hair goes from smooth and dark to curly and reddish and back.
No picture shows the cat or the basket, so the answer is safe. Tapping and holding the picture did nothing, which
is harmless.

### Старий Сірко (Taras)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover | A brown dog with a pale muzzle asleep on a red mat | Right story, gentle |
| 1, after Taras asks "Ти мене більше не любиш?" | A cross fair-haired boy, a red ball in the air, an old dog with a grey muzzle flat on a rug | Fits very well. The dog looks old and tired, not ill |
| 2, after the new game with the blanket | The dog pushing its nose into a green blanket, the boy watching | Fits. The dog is redder and its muzzle white, so it looks younger |

The boy matches in both pictures. No picture answers the question.

### Дві мови Марічки (Taras, extra)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover | A girl with dark brown skin and loose flying hair, dancing in a yellow field | Not the girl in the book |
| 1, after Марічка asks her mother not to speak Ukrainian at school | A sad pale girl with black braids on a sofa, her mother touching her shoulder | Fits the page very well |
| 2, after the boy asks to learn more | The same girl with braids and blue and yellow ribbons, laughing with a red-haired boy | Fits, and matches picture 1 |

### Sand Fairy, parts 1 and 2 (Oki)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover, shared by all parts | A small brown creature with bat ears, feelers and a pink-tipped tail, on sand | Right story, odd and appealing |
| Part 1, first, after "puffed itself up" | The same creature blown up like a balloon, much bigger than a girl in blue with a braid | Fits. Big, but comic and not a threat |
| Part 1, second, after they sat outside all afternoon | The girl in blue and a boy in a white shirt from behind, sitting by a fence | Fits. Seeing only their backs avoids having to show "beautiful" faces |
| Part 2, first, after they filled their pockets | A boy in a white shirt beside a heap of gold in a sandy pit | Right scene, one page late: they have just left for town |
| Part 2, second, after the coins vanish | A policeman with a white moustache at a desk, holding up something brown and striped, the girl in blue facing him | The place is clear. The empty bag looks like a basket or a roast bird |

The girl keeps her blue dress and dark braids through both parts. The text gives the creature eyes on stalks; the
pictures give it eyes in its face and two feelers. Oki would notice that and carry on. "Next part" led straight on.

### Four Musicians (Oki)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover | A donkey with a brown animal, a yellow one and something red stacked on its back | Right story. The top two are a tangle at this size |
| 1, after the rooster joins | A donkey, a brown dog, a small yellow animal with a pointed nose, a rooster on a fence | Fits. The cat looks like a second dog or a fox |
| 2, after they eat everything | All four at a table with food, a big dark shape filling the window | A cosy joke. The shape looks like a bell or someone in a cloak, just after robbers ran off |

Neither picture answers the question.

### Black Beauty (Oki)

| Picture | Seen | Fit |
| --- | --- | --- |
| Cover | A black horse trotting through a yellow field | Right story, very attractive |
| 1, after the oak falls | The black horse with a saddle, a long trunk across the road, autumn woods | Fits. No sign of the cart, John or the gale |
| 2, after John tries to lead him on | The horse standing still, a small man pulling the reins on a wooden bridge over water | Fits the moment well |

The bridge looks whole, so the picture does not give away why the horse stopped. The sky is pale cream where the text
says "nearly dark and pouring rain", and the rain is hard to see.

## Findings

### Blocker

None.

### Major

1. **"Дві мови Марічки": the cover girl is not the girl inside.** Skin colour and hair both change between the
   [cover](playtest-picture-polish/marichka-cover.png) and the [first picture](playtest-picture-polish/marichka-page.png).
   Taras would ask who the girl on the cover was, in a story about being the odd one out. Inputs: `taras.txt`, frames
   `t40`, `t45`, `t51`.

### Minor

1. **"The Thunder Storm": Lena changes hair.** [Long and black](playtest-picture-polish/storm-lena-blanket.png), then
   [short like a boy's](playtest-picture-polish/storm-lena-lap.png). The page before names her and the yellow top
   matches, so the story survives. This is the one to fix first. Frames `m45`, `m48`.
2. **"Frog in the Shed": Gus and Beth change.** Gus is [slate-grey and up to Beth's waist](playtest-picture-polish/frog-page-1.png),
   then [pale and tiny](playtest-picture-polish/frog-page-2.png); Beth loses her ponytail. Frames `m21`, `m24`.
3. **"Frog in the Shed": the cover answers the question.** It shows the frog in the bag, and the question is "What was
   in the bag?". The title already hints at it. Frames `m18`, `m27`.
4. **"Де шапка?": the hat in his hands does not look like a hat.** [Picture](playtest-picture-polish/hat-in-hands.png),
   frame `t25`.
5. **"Де шапка?": the last picture is late.** The [hat down to his nose](playtest-picture-polish/hat-on-last-page.png)
   belongs to "Вона велика, аж до носа!", but follows the page about the sleeping cat. Frames `t26` to `t28`.
6. **"Four Musicians": the dark shape in the window.** Meant, probably, as a tree;
   [it looks like someone standing outside](playtest-picture-polish/musicians-window.png). Frame `o80`.
7. **"Four Musicians": the cat on the road looks like a dog.** Frame `o75`. The rooster's red tail also turns dark green
   by the second picture.
8. **"Sand Fairy" part 2: the empty bag is hard to recognise.**
   [Picture](playtest-picture-polish/sand-fairy-police.png), frame `o41`.

### Nit

- "Старий Сірко": the grey muzzle turns white and the coat redder, so the old dog looks younger. Frames `t74`, `t92`.
- "Пес Сірко" has a grey dog on its cover and "Старий Сірко" a brown one. A child may take them for the same Сірко.
  Only the covers were compared.
- "Sand Fairy" part 2: the gold picture comes one page after they leave the pit. Frame `o35`.
- "Black Beauty": a saddle and no cart, and a light sky for a dark, wet evening. Frames `r15`, `r19`.

### Seen outside this change

- Leaving a book from its last picture, or being sent for a break in the middle of one, starts it again at page 1 with
  the page waits. Taras read most of two books twice. This is where he would have put it down. Frames `t31` to
  `t33`, `t77` to `t89`.
- The shelf re-sorts after each book, so a book is not where the child last saw it. Frames `t10`, `t38`.
- The four houses on "Pick your house!" have roofs drawn point down. Frame `m10`.

## Behaviour checks

| Check | Result |
| --- | --- |
| Wrong answer | "Frog in the Shed". Shown the right one, no loss, sticker kept |
| Back-turn over pictures | "Де шапка?": picture 5 back to picture 4 and forward again. Both drew the same, and the arrows stayed ready |
| Leave and return | "Де шапка?": back button on picture 5, shelf, reopen. Restarts at page 1, nothing broken |
| Break in the middle of a book | "Старий Сірко": rest screen, ten minutes waited out, reopened and finished |
| Tap and hold on a picture | Nothing happens, no accidental page turn |
| Clipping | None on any page or cover seen |

## The experience

- **Goal and controls.** The picture marks in the page row tell a child how far off the next picture is, and gave
  Mila a reason to turn the page.
- **Do the pictures help?** Mostly yes. Ostap holding his bare head, the flying sack and the horse refusing the bridge
  can be understood before the words. The hat in his hands and the police bag need the words.
- **Where they would stop.** Mila after her second book, content. Taras at the break, annoyed at starting over. Oki
  after "Four Musicians", at a natural end.
- **Retelling.** Each story could be retold from its pictures plus a few words. The gaps are the cat in "Де шапка?",
  who is never drawn, and Lena, who seems to be replaced by a boy.

## Verdict per book

| Book | Verdict |
| --- | --- |
| Frog in the Shed | Ready, with Minor findings 2 and 3 |
| The Thunder Storm | Ready, with Minor finding 1 |
| Де шапка? | Ready, with Minor findings 4 and 5 |
| Старий Сірко | Ready |
| Sand Fairy, parts 1 and 2 | Ready, with Minor finding 8 |
| Four Musicians | Ready, with Minor findings 6 and 7 |
| Black Beauty | Ready |
| Дві мови Марічки (extra) | Needs another pass: the cover |

## Not covered

- Other books, beyond seeing most covers go by on the shelf. "Sand Fairy" part 3 was opened but not read.
- A real board: colours, glare and picture size in the hand.
- Off-target taps, drags and double taps, since the reader's controls are not new.
- The brief could ask for a cover-to-page comparison of every changed book. The one Major finding came from a book
  opened by accident, so there may be others like it.

Traces: [mila.txt](playtest-picture-polish/mila.txt), [taras.txt](playtest-picture-polish/taras.txt),
[oki.txt](playtest-picture-polish/oki.txt). Each runs with `snap --script FILE`; frame names above are the `snap` lines.

## Final build

A fresh independent playtester acted three invented children on the headless simulator, without reading this report,
the source or the history until play was over. This is not a study with children and not a test on a board.

Simulator SHA-256: `5464bc1905ffc7cd78157da0fa40524b1424604f2c5ec550fe9b685bf512848a`.

**Verdict: needs another pass**, for one picture: the cat in "Де шапка?" is not in the hat. All other books read are
ready. Nothing was stuck or clipped, and no picture was frightening.

Fixture: `reset`, `profile NAME AGE`, then visible taps and ordinary waiting only (16 or 40 seconds a page, which is
not a measured reading speed). Pim, 7, is a new English reader. Nadia, 7, reads Ukrainian slowly and loves cats.
Oki, 10, is a strong reader. The brief named the books and said that the pictures had changed.

### What each picture showed

| Book, picture | Seen, then fit |
| --- | --- |
| Frog in the Shed, cover | A smiling fat frog in a sack in a dark doorway. Right story; also the answer to "What was in the bag?" |
| Frog, 1 | A grey dog with its nose at a shed, a girl with a ponytail in yellow. Fits exactly |
| Frog, 2 | A big tied sack in the air, the same girl jumping back, the grey dog at the edge. Fits, funny |
| The Thunder Storm, cover | A golden dog peeping from under a blue blanket. Right dog; the bright yellow room says day, not storm |
| Storm, 1 | A dark house with lit windows, rain, lightning. Fits, not scary |
| Storm, 2 | A worried black-haired girl in a mustard top under a blanket with a white bear. Fits |
| Storm, 3 | A big girl in green holding a small black-haired child in mustard, a golden dog, a lamp. Fits; Lena looks smaller and shorter-haired |
| Де шапка?, cover | A sad bare-headed boy in a blue coat in snow. Fits |
| Шапка, 1 | The boy in blue with both hands on his bare head. Fits without words |
| Шапка, 2 | The boy from behind at an open wardrobe. Fits |
| Шапка, 3 | A white cat asleep on a flat brown surface. The page says it sleeps in the hat: no hat, no basket |
| Шапка, 4 | The boy laughing behind his hand. Fits |
| Шапка, 5 | A huge fur hat down over his eyes, arms out. Fits, the best joke in the book |
| Дві мови Марічки, cover | A girl with black braids, blue and yellow bows, yellow top, waving. The girl from inside |
| Марічка, 1 | The same girl, sad on a sofa, her mother reaching out. Fits |
| Марічка, 2 | The same girl laughing with a red-haired boy. Fits |
| Футбол під дощем, cover | A girl with black braids in a blue kit kicking a ball in a puddle. Fits; the grey sky has no visible rain |
| Футбол, 1 | The girl in blue looking down, a rival in red cheering at the goal. Fits; almost no rain |
| Футбол, 2 | The girl lying in the grass laughing, mud on her shirt. Fits "nobody cried", though the page just said they lost |
| Four Musicians, cover | A donkey with a brown, an orange and a red animal on its back. Right story; the top is a tangle |
| Musicians, 1 | A donkey, a brown dog, an orange striped cat, a rooster on a fence. Fits, all four clear |
| Musicians, 2 | The four at a table with food, a moon in the window. Fits; the dog is hard to make out |
| Sand Fairy, cover | A small brown creature with bat ears and feelers on sand. Fits, odd and appealing |
| Sand Fairy part 1, 1 | The creature blown up like a balloon beside a small girl in blue. Fits, comic |
| Part 1, 2 | The girl in blue and a boy in white from behind, at a fence. Fits |
| Part 2, 1 | A boy in white beside a heap of gold in a sandy pit. Fits, one page after the gold is described |
| Part 2, 2 | A policeman at a desk with something pale and ribbed, the girl in blue facing him. Place clear, bag not |

### Findings

**Blocker:** none.

**Major**

1. **"Де шапка?", picture 3: the hat is missing from the page that finds it.** The page before says "Пушинка спить у
   шапці!". The [picture](playtest-picture-polish/final-hat-cat-before.png) shows the cat on what looks like a table. Nadia
   turns the page for exactly this and asks the title's question again: where is the hat? The next picture has Ostap
   laughing, and the joke is in the words only. Showing the hat under the cat would not mark the answer, which is
   "У кошику Пушинки". Steps: Ukrainian shelf, right arrow seven times, open, forward to the ninth page.

**Minor**

1. **"Frog in the Shed": the cover answers the question.** The title hints at it too, so little is lost.
2. **"Four Musicians", picture 2: the dog is a dark, hunched shape** with an unclear face, and dark shapes fill most of
   the window. [Picture](playtest-picture-polish/final-musicians-feast.png).
3. **"Sand Fairy" part 2, picture 2: the empty bag looks like a basket.**
   [Picture](playtest-picture-polish/final-sand-fairy-police.png).
4. **"The Thunder Storm": the cover is bright and sunny,** and Lena looks younger in
   [picture 3](playtest-picture-polish/final-storm-lena-lap.png) than in picture 2. Her hair colour and top match.
5. **"Футбол під дощем": the rain is almost invisible** in a book named after it.

The earlier Major is fixed: the [cover girl](playtest-picture-polish/final-marichka-cover.png) is now the girl inside,
and the [football cover](playtest-picture-polish/final-football-cover.png) shows her too. Also fixed: Gus and Beth
match, the unclear hat in Ostap's hands is gone, the big-hat picture follows its own page, and the cat on the road
looks like a cat.

Apart from the frog cover, no picture gives away a question's answer.

### Verdict per book

| Book | Verdict |
| --- | --- |
| Frog in the Shed | Ready |
| The Thunder Storm | Ready |
| Де шапка? | Needs another pass: picture 3 |
| Дві мови Марічки | Ready |
| Футбол під дощем | Ready |
| Four Musicians | Ready |
| Sand Fairy, parts 1 and 2 | Ready |

### The experience and the checks

- Pim would stop after two books, content. Nadia would leave "Де шапка?" amused by the big hat but puzzled by the cat.
  Oki would go on to part 3. "Two languages" is long for Nadia: ten pages of dense text and two pictures.
- Each story was read to its question and answered. A wrong answer in "Sand Fairy" part 1 showed the right one and
  still led on. In "Frog in the Shed", an over-long press on the arrow turned one page, a tap on the text did nothing,
  the back arrow returned to the same picture, and leaving and reopening started at page 1.
- At 40 seconds a page the break screen came in the middle of "Sand Fairy" part 2. It was replayed at 16 seconds a page.
- Not covered: pages of other books, "Sand Fairy" part 3, resuming after a break, a real board, the automated suite.

### Recheck

One picture changed in "Де шапка?", so Nadia read that book again on the rebuilt simulator, with visible taps only,
from the shelf through the question to the sticker. The player had read the book before, so this is not a first look.

Simulator SHA-256: `bc4c20ae7f9cf5b4beaf0db92473bde02ee1d5010a068f47502bea1719949343`.

| Picture | Seen, then fit |
| --- | --- |
| 1 | The boy in blue, hands on his bare head. Fits "Остап шукає свою шапку" |
| 2 | The boy from behind at a wardrobe. Fits "Шапки немає в шафі" |
| 3, [new](playtest-picture-polish/final-hat-cat.png) | A white cat asleep inside a brown bobble hat. Fits "Пушинка спить у шапці!" without the words |
| 4 | The boy laughing behind his hand. Now it is clear what he laughs at |
| 5 | A furry hat down over his eyes. Fits "Вона велика, аж до носа!", and is clearly a different hat |

No picture gives away the answer, "У кошику Пушинки": the basket is never drawn. The new picture shows the hat on a
flat surface, so the basket comes from the words only.

**Major 1 is fixed. Nit:** the hat is big enough to pass for a cat bed at first glance; the bobble settles it.

**Verdict: "Де шапка?" is ready**, and with it every book in this section. The Minor findings above stay open. The other
books were not replayed on this build.
