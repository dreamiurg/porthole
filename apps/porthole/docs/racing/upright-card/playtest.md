# Rally upright how-to card: black-box playtest

Build: host `build/host/snap`, md5 `47dad6b27d83387a1bdd2c482b707c8b` (2026-12-21). Emulator roleplay only, not a real child, not a physical board. Source not read.

## Persona and brief

"Mila", invented, 7. Reads short words, has never played Rally, and puts the board down flat on a table or her lap before she picks it up.
Brief: the first Rally screen should fill its ring only while the board is held upright like a wheel. Held flat it says "Hold it up" and nothing fills. Upright and still, the ring fills, two lines show, and a turn (or a tap on the lines while upright) starts the race. Check for dead ends, surprise starts and confusing states.

## Inputs (raw scripts `build/host/up1.txt` .. `up10.txt`)

Fresh profile, `tilt 0 0 -1000`, launcher page 2, Rally. Then:
1. Flat for 6 s, then taps on the lines (80,100), (80,120), the middle (80,80) and the edges (30,80), (130,80).
2. Upright for 0.7 s, flat partway through, upright again, until the ring is full.
3. Ring full, then flat: wait 10 s, tap the pill (80,132), tip the flat board both ways.
4. Ring full and upright: tap the pill; and separately a wheel turn `tilt 342 940 0`.
5. A crooked upright hold `tilt 120 980 150`, and a wobbly upright hold (about 100 mg steps every 300 ms).
6. The 12 o'clock sign, tapped flat (on the HOLD card) and on the SHOW card.

## What happened

- Flat: "Hold it like this" / "Hold it up", ring empty after 6 s. Taps did nothing. (`up_flat_6s`, `up_flat_taps`)
- Upright: the ring is half full by 0.7 s and the text says "Keep still". (`up_rise_07`)
- Flat partway: the ring stays where it was and the text goes back to "Hold it up". Upright again, it carries on from there and does not restart. (`up_drop_mid`, `up_full`)
- Full: "Turn to steer." / "It drives itself." and a yellow "Turn to start" pill. A tap while upright starts the countdown, and so does a wheel turn. (`up_show_tap`, `up_turn`)
- Crooked hold: it fills and the SHOW card appears (`up_crook_3s`). Wobble: the ring pauses at 30 % on "Keep still" and does not restart. (`up_wobble`)
- Sign: it is an arrow and goes back to the track cards, flat or upright. From there a house sign goes to the launcher. (`up_home_flat`)

## Findings

**Major: SHOW card held flat looks live, but nothing works.**
- Screen: race_calibrate (SHOW, card=1).
- Repro: `up2.txt`, `up9.txt`, `up10.txt`. Fill the ring, lay the board flat, tap the "Turn to start" pill, or tip the board, or wait 10 s.
- What happens: the screen stays identical, byte for byte (`up_show_flat` = `up_show_flat_tap` = `up_show_flat_10s`). There is no "Hold it up" and no reaction to the tap.
- Why it matters: Mila puts the board down as soon as she has read it. Then she taps the big yellow pill, or spins the flat board on her lap to "turn", and nothing happens. She would think it is broken. There is no surprise start, which is good.
- Suggest: in SHOW, while flat, show "Hold it up" again (the pill or the hint line), or give the tapped pill some feedback.

**Nit: the first screen's arrow goes to track cards Mila never saw.** Not wrong (an arrow means back one screen), but leaving takes two taps. (`up_home_flat`)

## Judgment

"Hold it up" works well for a reader of short words. It sits under a picture of hands on a wheel, and the ring answers within half a second of lifting the board. The pause-not-restart behaviour is forgiving. No dead end: the arrow always leaves.

Gaps:
- Not run: `make playtest` (`ui-check`, target sizes).
- Not tested: a process restart or resume.

Verdict on the first build: needs another pass, for the Major finding.

## Retest (build md5 `56c0c054573f8f4d103776e907ec1b33`, script `build/host/re1.txt`)

The fix: once the ring is full, laying the board flat changes the pill's text to "Hold it up". I replayed the lap scenario: fill the ring upright, lay the board flat, wait 5 s, tap the pill, spin the board while flat, then lift it and turn.

- Flat: the pill reads "Hold it up" (`re_flat`). The tap and the flat spin start nothing, and the pill already says what to do.
- Upright again: the pill goes back to "Turn to start" (`re_reup`). A wheel turn starts the countdown (`re_turn`).
- Fit: the `ui` text box is 38x10 logical at y=127, dark 101421 on yellow FFD339. It is well inside the pill and the circle.

The Major is resolved. Verdict: ready for this flow. Gaps: `make playtest` not run; restart/resume not tested.
