# Lemon Lane playtest

This revision adds Lemon Lane on top of 5fc9c083. Independent agents played the host emulator in the role of a
beginning reader. No child or physical board took part. The art is compiled in. [Screens](pr.png) and
[design](design.md) show the controls and business rules.

## Setup and briefs

Fresh fictional profile, age 7, on the launcher. The driver replays the growing list of ordinary inputs through
`snap --script` in a fresh process and returns only the last 480 × 480 image. Tap coordinates use the 160-unit
input grid. Each script starts by clearing the simulator saves. From the app directory, use a disposable
working directory for every run. Inspect the numbered BMPs in the directory it prints.

```sh
make snap
app=$PWD
out=$(mktemp -d) && mkdir -p "$out/build/host" &&
  (cd "$out" && "$app/build/host/snap" --script "$app/docs/lemon-lane/inputs/bo4.txt") &&
  echo "$out/build/host"
```

Below are the dispatch briefs with local paths and tool plumbing omitted.

> Independent blind Porthole playtester. No source, instructions, prior context, debug or hidden state. You are Bo,
> 7, a beginning English reader who likes building, animals and collecting, skips long text and taps a little off
> centre. Find Lemon Lane, run your own shop and see what you might do for fun. Follow curiosity, report your first
> voluntary stopping point and reasons, then complete an activity naturally, replay, try a different strategy and
> find the launcher again. Test likely mistakes, recovery, reading, boredom, misses, hold, sliding away, Back,
> double taps and carrying a press. Watch a transition in progress. Use only the rendered frames. Setup is a fresh
> Bo profile on launcher. Touch coordinates are 0..159 (screenshot divided by three). The driver logs all inputs
> and shots. Do not read its code or other files. Report frame numbers for evidence, what you expected, what you
> tried, any blocker/major/minor findings and stop point. No edits or commits.

Second fresh player, same brief plus a separate probe for actions the first player could have missed.

> After your unassisted arc, try a different location after upgrading, a story, quick successive decoration
> changes (380 ms apart), and exiting and returning.

The first player returned to test revisions. This pass establishes recovery and clarity after practice.

> Play the final revised emulator as Bo again from scratch through ordinary touches. No source. Same brief,
> targeted retest. Watch closely as a drink fills and coins move, then get a shop and try a park sale with a
> table. Try buying fruit, compare two prices on the receipt without posting a sign, explain what a berry still
> costs. Verify quick decoration changes 380 ms apart. Exit and return. Check the changes in context and report
> detailed frame numbers, comprehension, any failures and verdict.

> Also visit the pier once with a shop to make sure the price screen there is clear.

The last copy change affected only a comparison. The same player resumed their own #3 touches through 036.

> Start with 'wait 1210' to see the next frame. Revisit the berry comparison and decide whether it distinguishes
> the alternative price clearly now, then back out to the launcher.

| Touch trace | Host executable SHA-256 | Scope |
| --- | --- | --- |
| [1](inputs/bo1.txt) | `2425995b6e6a23a117428bfd3a6fe6cc9e709d6b85e773930816ba2dcf1e34f5` | Original blind pass, 101 frames |
| [2](inputs/bo2.txt) | `2be07034449b8a76239d921e4a0174ecaa0df068a53dcf06c84c9ffc17261190` | Fresh blind pass, 81 frames |
| [3](inputs/bo3.txt) | `1e0e0fb2c9e7ffd640c2a40138ebc7be18c205460b9ac2e4399eacbc17c49980` | Table and ferry cues, 54 frames |
| [4](inputs/bo4.txt) | `d1597b441ae69e23862220409c55437cb0404a2ae30ac16da43a9306b86668b0` | Final comparison and exit, 037–042 |

The cue build replaced `44e4d8393ca666a809ee97516284d77ac5ffa46ed4dbc70ae731cef9f7f12f2b` after #3 frame
015, before reaching either new cue. Fresh-process replay on #4 matched all #3 images except the revised 040,
all #2 images except the moving coin at 015 and cues at 044 and 077, and all six #4 retest images. #1 preserves
the earlier failures. Its later route diverges as quick taps start working.

## What happened

- **First stop.** #1 stopped at 045, after buying a table, trying the park and making a sign. The next goal was
  hidden. Design added the Square prompt and a goal for owning both tools to the till. #2 chose to stop at
  [040](heart.png) with a heart on a new shop, then found the cat story and used its stamp at 053–057.
  #3 followed the hint to the fish stamp at 046–050. Short choices and something to keep made replay worthwhile.
- **Minor, art and information.** #1 041–045 saw the [same pair twice](before.png). A table close-up fixed this.
  #2 at 043–051 still had to guess two budgets, then used Back and served all four. Pricing now shows the
  second pair's budgets in advance. #3 024–028 saw [readers at a real table](park.png). 033–037 predicted
  the ferry pair's budgets correctly. The press and both upgrades worked in #1 069–090.
- **Minor, controls.** #1 024–025 and 094–098 missed rapid edits. Engineering kept the fresh-press guard for page
  changes and stopped rearming it for each preview. Four successive changes with `wait 380` worked in #2 068–072. #3 004–006
  canceled a preview and 051–052 saved two tint changes. A press too soon after navigation still needs a retry
  (#2 012–014, 058–059 and #3 014–016). Keep this protection against accidental purchases and skipped results.
  A slide, hold, double tap and press carried into the till caused no extra charge or navigation (#2 025–030).
- **Minor, rendering.** Review found alternating buffers could briefly move a coin backwards. A regression test
  failed on frames at 420 and 437 ms. Both buffers now use the same animation step. #3 009–013 saw liquid
  and rising coins for buyers only.
- **Minor, reading.** #3 038–040 understood the prepaid berry but could confuse two prices. Writing added
  the explicit question. In #4 039–042 the player explained three cups earning six versus [four earning
  five](why.png), returned with 13 coins and left for the launcher. Table, fruit and coins survived reentry
  in #3 041–045. #2 073–075 also kept the counter decoration.

## Gestures and interruptions

| Starting point | Action | Expected and observed | Evidence |
| --- | --- | --- | --- |
| Ready to pour | Hold then slide away | Cancel without charging | #2 025–026 |
| Ready to pour | Double tap | One sale, stay at till | #2 027 |
| Mid-pour | Hold through result | No accidental Done | #2 028–030 |
| Second pair | Back and try a lower price | Can still serve four | #2 047–051 |
| Sign preview | Off-centre edits, Back | Discard draft | #3 004–006 |
| Decorated shop | Home and reopen | Keep sign and wallet | #2 073–075 |
| Stocked shop | Leave and resume | Keep table, cash and stock | #3 041–045 |
| Mid-sale | Forced rest and profile switch | No duplicate profit | Automated `test_lemon_ui` only |
| Saved shop | Process restart or power cut | Untested in independent play | Automated save and chaos checks only |

The final checks renamed the art tool to avoid a Python module collision and simplified crowd drawing to
skip the sale calculation during price selection. The rebuilt host binary in [the manifest](frames.json) reproduced all BMPs from the
#2–4 final-build replays and the three tours byte for byte.

## Independent creative checks

The initial critic challenged whether pouring could be replaced by Next. We preserved visible budgets and the
chance to reconsider. The first sequence showed full cups before pouring and a goal attached to a hypothetical
sale. Empty cups now fill, coins move, and the goal refers to actual cash. A later critique found an ambiguous
missing-page ending. The ending now shows recovery of the page.

A separate images-only critic passed the [ordered sequence](frames.json). Reproduce the three supplementary
tours using [z](inputs/z.txt), [y](inputs/y.txt) and [w](inputs/w.txt). These start inside the game. They
are separate from the blind sessions. Frames 005–008 show the pour, 016–018 resolve the page, 019–026 carry
the tent to the counter, 027–031 show the visible table budgets and result, 032–035 distinguish actual and
alternative profit, and 036–040 show a separate sold-out ferry run. The last follow-up passed the revised
question in 035.

## Assessment

Ready for beta. At seven, counting budgets, seeing who gets a cup, reconsidering a price and keeping a sign give
an understandable loop even when the player skips receipt text. Back and the fresh-press guard make exploration
forgiving. Both new players chose a stopping point after building. The outdoor crowd art repeats across
locations and story poses stay still. We kept it for this release because budgets, stops, choices and stamps
remain visible. The six-sale cycle and eight endings may become familiar. Long-term interest, physical touch
feel and reading by children remain open questions.

The UI checks cover 19 screens. The advisory pixel report flags all 19 for native-resolution overlays on doubled
illustrations. The foreground includes letters, controls, coins and cups. The art check repacks the 128-color
scenes. An offline shell rehearsal captured the open, price, pour, price retry, receipt, comparison and home exit.
Quick screens can be absent. Those events cannot distinguish curiosity from confusion. No new telemetry or
live delivery was needed.
