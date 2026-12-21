# Spooky's loss screen: CAUGHT!, not a pie (2026-12-21)

Playtest feedback on beta 0.48.11: the loss screen showed a pie with the pumpkin's own face baked into it ("YOU LOST",
"PIE TIME!"), which reads as the hero being cooked, against root rule 4 (failure is gentle, nothing dies). The catch,
the frosting pour, the timings and TRY AGAIN are unchanged. Now: "CAUGHT!" over the pumpkin itself, alive and whole,
frosted with a cherry on top and sitting on a cake plate (`art/cake.png`, 112x47 box so the plate clears the caption),
captioned "SO SWEET!", "SPRINKLES!", "FROSTED!" or "ALL DRESSED UP!".

![before and after](pr.png)

## Independent playtest

- Persona: Pim, 6, reads short common words slowly, little game experience, impatient, imprecise presses (0.5-2 s,
  a few px off), board flat on a table. Source-free: the tester saw only the emulator's screen.
- Build: this branch's `snap`. Three rounds lost by staying in the open; TRY AGAIN pressed off-centre for 0.9 s and 1.5 s.
- Asked "what happened to the pumpkin?": "Grandma found him! He got ice cream on his head. He's silly, he's sticking
  his tongue out." Caught and decorated; nothing about being eaten, cooked or dead. Accepted.
- TRY AGAIN: tapped unprompted both times (the only big button, "again" is a known word); each started a new round.
- Layout: nothing cut by the round edge; all text readable.
- Resolved: the cherry has no red in the game's palette, so it reads small and brown and "CHERRY ON TOP!" lost its
  joke; game design swapped that caption for "ALL DRESSED UP!".
- Kept by game design: the cake plate (the one cue toward "dessert"; revisit if real kids ask whether Grandma eats
  him) and the orange frosting pour.
