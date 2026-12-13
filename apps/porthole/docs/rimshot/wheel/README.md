# Rimshot independent wheel playthrough

Pip (invented), 13, fluent, impatient, novice. This is emulator roleplay with inspected 480×480 frame sequences. It cannot measure physical motion, touch feel, audio or real children's reactions.

## Dispatch as received

> You are the independent black-box playtester of Rimshot. Work in /workspace/porthole/apps/porthole. Read only docs/playtesting.md and .claude/agents/playtester.md at repo root for procedure, no game code, no existing evidence or walkthroughs. Follow the documented child first-play and gesture/recovery matrix. Simulate Pip, 13, fluent reader, impatient, casual phone game novice with clumsy taps, modest tilt over/under-correction. Goal: find Rimshot, play and see how far you can get. Play a FULL natural run from the launcher to game over using the upright steering wheel, explore alternate choices, replay and exit. Also try a hand-held grip. Judge comprehension, control, fun, pacing, difficulty and stopping points. Consciously inspect frames in sequence. Document any issues promptly. Fixture: reset then profile Pip 13. Use /workspace/porthole/apps/porthole/build/host/snap --fresh --script filename (cwd with build/host for snap NAME BMPs, e.g. /tmp/pip). Commands tap X Y, down X Y, move X Y, up, wait MS, tilt X Y Z gravity mg (upright 0 1000 0, flat 0 0 -1000, positive x right edge down), snap NAME. Inspect native 480x480 images (logical coords 160). Ordinary inputs only, no app/debug/hidden state, bots, or skips. Source /workspace/porthole-environment/activate.sh for Python PIL. Save concise report with this exact brief, revision 913a3ae + working diff, executable hash, screenshots (PNG) and trace under docs/rimshot/wheel/. Report to me as soon as you identify any significant issue. Do not change other files or commit. Limit evidence to key native frames with readable filenames and trace. No need to send progress updates to user.

> Current build is the first pass. Keep your independent impressions and all commands. I’m tuning hand-held tremor after a measured test. I’ll notify you when ready for full final replay. Please keep a copy of the original executable as needed.

> Final executable ready at build/host/snap, SHA256 6e166fdd8f3c4edf176a49f6348d848d952c6a15dea1d3265f7ed72672f6f5f4. Please complete a natural run from the launcher with inspected frames on this one, check all recovery/gesture probes, and check the reported visual issues and steadiness for a slight hand tilt. Include brief revision in report.

## First play and revisions

Both builds were 913a3ae plus the working diff. Initial snap SHA256 `a5f7ee0e6977219e90bf59b8fdc63cd0d282a248a5b153e839b73fad73f34b2f`. [Discovery](discovery.txt) starts with a mistaken guess at the radar icon. Home recovered, arrows led to the multicolored ring on page three. The moving white arc, ball and two short lines suggested a paddle, Play to start, aim for the center. The first early launch tap seemed ignored so I tapped again. Bright chips, gaps and rising score confirmed hits. I cleared the first wave with all lives and reached 600 on wave two before switching builds for a new run.

* **Minor, resolved.** The ball merged into 80 while crossing the score ([ball](initial-score.png) in discovery). On the final build the black outline stays distinct against 20 ([overlap](overlap.png), trace line 47).
* **Nit, resolved.** A few pixels protruded below [clear](initial-clear.png) and the old border above [pause](initial-pause.png) after tapping the card (discovery snaps last and wave2). The same action now shows [clean clear](clear.png) and [pause](pauseclear.png) at lines 103–112.

## Final run and assessment

The final hash is in the revised dispatch above. Run `snap --fresh --script /absolute/path/to/trace.txt` in a scratch directory containing build/host, then `snap --script /absolute/path/to/restart.txt` there. A new process replay matched all 125 saved frames pixel for pixel. [Trace](trace.txt) and [restart](restart.txt) contain ordinary input and snapshots after the initial profile fixture.

I launched left this time. Returning toward neutral caught the first rebound. The broad paddle was forgiving, yet my late switch across the bottom lost a life at 130. Waiting about three seconds served again, retaining progress. The last block took several crossings, a slower stretch with little to do until the back wall helped. Wave one gave +200. On wave two a harder left turn reached the side. The [×8 chain](combo.png) made waiting for the ball to escape exciting, though I couldn't predict every bounce. Turning right too late cost another life at 890. Two more hits then a miss on the left ended it at [910 on wave two](result.png). The shrinking protected arc and extra ring made that harder without needing another explanation. Three tiny bottom marks made sense after the first miss. No clipping or dead ends in the controls I used.

**Voluntary stop.** New best was a natural break. Close enough to 1,000 to try Again, I'd put it down after losing the first replay ball at 10. Further interruptions below were deliberate coverage.

| Probe | Observed result |
| --- | --- |
| Scenery, boundary, canceled hold, double tap (15–30) | Ball area and x112 ignored. Drag from x106 off Play canceled. x104 started once despite second tap. |
| Clear animation, long press and resume (110–127) | Tapping to hurry paused instead. Holding Play 860 ms highlighted it, release showed [wheel](wheel.png) calibration then wave two with 340 and two lives. |
| Offset Again and grip switch (214–239) | [In hands](handangle.png) followed the new grip. +20/−21 mg stayed centered, +102 moved [right](handright.png), −164 [left](handleft.png), −20 nearly centered. |
| Carried touch (240–244, 270–276) | Held through automatic serve without pausing. Held through calibration over Home, released on ready without leaving or firing. |
| Pause, leave, reopen (256–276) | Tap on ready served. In play it paused. Home reached launcher, reopening showed [best 910](returned.png). Play started fresh. Use pause to keep a rally. |
| Separate process (277–282 and restart) | Pip survived. The rally and [session best](record.png) did not. Confirmed again leaving via Home after results with a 5.4 s wait. Coordinator confirmed session-only scoring is intentional. |

**Ready for the tested experience.** No outstanding major or blocking finding. Session-only scoring limits comparisons after restart. The revised request usefully distinguished tiny grip changes from deliberate turns. Keep that probe in future briefs. Later waves, hardware, abrupt power loss and automated scenarios are outside this independent pass. The coordinator handles automated checks and review separately.
