# Pets Club: the parrot at 50 words (playtest)

Independent, source-free play on the headless simulator by a simulated child. Not a study with real children, and not
run on a board.

**Play 1**, `snap` sha256 `e4c42c160300`. Mira, 8, reads English well and is learning Ukrainian. Seven taps on the parrot
at 47 words, one round of "Find it", then 34 taps and two seeds at 58 words. A critic saw twelve frames of the same path
without knowing the design.

- The made-up lines were called funny or okay, none flat, and did not wear out in 34 taps. Best: "My голова smells like
  your торт!", "Don't sit on the молоко!", "Yesterday I was a кіт!".
- The seed was understood without help: "This is the one I fed it for. If I feed it after a funny one, it says it again."
  The critic, from stills alone, doubted that a child would link the two.
- What 50 words are for was a guess ("a prize or a party") until the parrot grew. Left so: it is a surprise.

| Severity | Finding | What was done |
| --- | --- | --- |
| Minor | "Привіт, Biscuit!" came six times in 36, once twice in a row | Never twice in a row; once a visit when grown up |
| Minor | "Your parrot grew!" was gone in two seconds and covered a bubble | Four seconds, and no bubble under it |
| Minor | A late tap on a closed bubble opened the words list | The list waits 0.7 seconds |
| Minor | A double tap on the seed also pressed Dog | The second tap is ignored |
| Minor | Nothing shows that a bubble can be tapped | Not changed here |
| Minor, code review | The seed button stayed after leaving and coming back | It goes with its line |
| Nit | The seed on a bubble covers its corner | Kept: it covers no letter |

**Play 2, the final build**, `snap` sha256 `d502ba99fd10`. Noor, 7, reads slowly and taps twice. Twenty taps on the parrot
and four seeds at 58 words, side runs for late and double taps. Verdict: ready, no Blocker or Major.

- Funny again: "I am not a собака! I am a parrot!", "Yesterday I was a миша!". The old labels were the flat ones. He would
  stop after about 15 lines.
- A double tap on the parrot or the seed, and a late tap on a closed bubble, did nothing by mistake.

| Severity | Finding | What was done |
| --- | --- | --- |
| Minor | When the parrot talks, the seed button appears under the end of Dog, so a quick tap there gives a seed | Older than this change; not changed here |
| Minor | "Teach a trick first!" does not say where | Older; not changed here |
| Minor | "Your parrot grew!" covered a bubble | Only in the prepared save, where the room was already open |
| Nit | The seed looks like a 0 | Older picture; not changed here |
