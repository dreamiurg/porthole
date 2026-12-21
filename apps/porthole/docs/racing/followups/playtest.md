# Rally follow-ups: rocket hit, button callouts, a tap on the card

Independent black-box playtest of the final emulator build (`build/host/snap`), two rounds.

**Persona.** Mira (invented), age 7, reads short words, has never played Rally, taps 5-10 px off target, taps
things that look like buttons, holds the board upright like a wheel.

**What changed.** A rival a rocket hits shakes, flashes cream and throws sparks for 0.8 s beside "Hit!". Boost's
and Rocket's first-use "Tap!" moved onto the shared callout (`howto::Callout`): a pulsing ring and "Tap to boost!" /
"Tap to fire!". A tap on the how-to card starts the race, as a turn does, while the board is held like a wheel.

## Round 1

| Severity | Finding | Resolution |
| --- | --- | --- |
| Major | The callout's bubble is a yellow pill like the card's start pill; tapping it did nothing | A press on the bubble or its ring is a press of its button |
| Minor | The bubble covers the lap chip and the place for up to 4 s | The shared callout's placement; sent to its owner |
| Minor | A thumb on the still-hidden Boost spot used up its callout before the button arrived | A press on a hidden button no longer uses it up |
| Minor | A hit on the lap line drew "Hit!" over "Lap 2" | "Hit!" moves under a lap banner |
| Pass | Tapping the "Turn to start" pill (also off-centre or long) starts the race | |
| Pass | The struck car is easy to tell even far ahead | |

## Round 2 (after the fixes)

Every item passed: a tap on the bubble and on the ring's edge boosts; an early thumb leaves the callout for the
pickup; "Lap 2" and "Hit!" no longer overlap; laid flat, a tap on the card waits, and held like a wheel again it
starts; a full first race (2nd, 1:33.3, one rocket hit) through Results and Race again, whose race starts with both
buttons and no callouts. Nits left: "Stock" on the Results header is a grown-up word; a tap in the 450 ms after the
card returns is the usual new-screen gate.

Not covered: pause and resume, leaving mid-race, the board itself.
