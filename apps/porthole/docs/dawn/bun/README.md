# Dawn · The runaway bun

Two players lead a runaway loaf through a fork, catch it in their thread,
steer it down a stream and free a fawn. The first Bakery bell lights the
village windows. See [the other five encounters](../trips/README.md).

| Carrying the honey | Choosing a route |
| --- | --- |
| ![Two possible exits](a_ready.png) | ![Only the right exit works](b_ready.png) |

## Scope and evidence

The independent first-play prompt was “Find Dawn and play together to earn the
first bell. What happened? Would you go on?” Pia, 7, reads short words and
taps the big pictures. Bo, 9, rushes ahead and oversteers. These are fictional
players simulated by one source-free reviewer controlling both boards.
The goal stayed the same for the replay. We added a request to check the
gates, clearing, river and return to the map on the revised build.

The reviewer first tried the sun icon in the launcher, backed out, found
Dawn and took a detour to a chest. The wrong gate and a late tilt were
recoverable. That first look used `8a50fc45`. The Bakery-only replay below
used `snap` SHA-256
`7b6dde931215cd6e03ac11275152dec9305b58f775fca158f0e7910954d24bc5`.
The [integrated run](../trips/replay.txt) revisits the Bakery on the six-quest build.

The [right path](right.txt) is the independent Tap plus Tilt replay. The
[left path](left.txt) is a separate two-touch run. Each began in the
launcher of a fresh pair connected over loopback. The logs record visible
inputs in order. A and B name the two simulators, P sends to both,
`t N` advances each by N ticks of 33 ms, and `s name` marks a capture.
Coordinates are on the 160 × 160 grid. Selected frames are native 480 × 480.

| Decision | Visible action and outcome |
| --- | --- |
| Find the thief without optional items | [Title](a_opening.png), [own hero](a_village.png), [loaf](a_close.png). Together at the counter starts the chase. |
| Pick a job | [Take honey](a_honey.png). One player steers the bun. The other picks a stump. Both see the same positions. |
| Right fork | The two pictures above show why the scout should speak. The [wrong gate](a_wrong.png) points back to the [right one](a_recover.png). |
| Left fork | [Two choices](left-a_post.png), [left clue](left-b_post.png), [mistake](left-a_missed.png), [clearing](left-a_woods.png). Neither fork needs another item. |
| Spread out | [Two ends](a_clearing.png). A very early tap leaves one end [short](a_spread.png). [Retry](a_net.png) works. The players can [cross sides](left-a_wrong.png). |
| Share the river | [Left bank](a_river.png) and [right bank](b_river.png) give different directions. [Same direction](a_wrong_bank.png) waits. Reversing the slope clears [one](a_clear1.png), [two](a_clear2.png), [three](a_clear3.png). The opposite route starts with the [other gap](left-a_pull.png) and [slope](left-a_gap.png). |
| Break the crust | A held touch through [the transition](a_pull.png) does not win. [One pull](left-a_solo.png) stays tied. Both ends reveal the [fawn](a_deer.png), [bell](a_home.png) and [lit windows](left-a_door.png). |
| Leave and return | Check the [map](a_map.png), [cancel](a_cancel.png) a short Back press, [hold to leave](a_exit.png), pair again and [check the guest map](b_resume_map.png). Both retained the bell. This was an in-process return. |

## Findings

Early reviews found that Back covered the loaf, the carrier could read
the scout's answer, and it was hard to tell who needed to move. The loaf
now hops into view below Back. The carrier sees both choices until trying
one. Each player gets a ring on their own arrow and a cue to wait.
The map hides an empty local count so the first reward stands out. A
separate continuity review checked 32 ordered frames, then rechecked the
revised sequence. No major finding remained.

The independent player found the waiting rocks and the fawn worth showing
to a friend. The bell was the first natural stop. The reviewer wanted to
see another animal. The paired browser run also reached one bell after a
wrong turn. I would keep the short prompts and three bends. The slope and
the delayed partner's visible contribution explain why the other player
matters. Repeating the same arrows at the next bell risks losing interest.

An immediate tap may need repeating during the shared 450 ms touch guard.
The passing bun can briefly overlap a runner, with the direction cue still
visible. Physical tilt, actual children's reactions, cold restart and a
hardware release were outside this pass. The encounter uses the existing
Bakery stamp. Pairs that already earned it can play again through the bell
picker. Either player can take the honey.
