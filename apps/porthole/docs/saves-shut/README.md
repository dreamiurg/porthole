# The saves will not open: playtest record

A board whose NVS store does not open at boot keeps its bytes (`firmware/board.cpp`) and shows one notice (`saves_shut`,
`shell/setup.cpp`) instead of the wizard. Emulator roleplay by an independent, source-free playtester agent; not a real
person, not a physical board, and `store open` is a fixture, so it does not show that an install repairs a store.

**Persona and brief:** Robin, 38, a non-technical parent, handed the device by Pim, 8, who played yesterday. Say what
the screen means and what you would do, then tap the words and the address, tap where back buttons usually are, hold 6 s
at the top and the middle, double-tap, drag, wait two minutes, power it off and on; then find Pim's profile once the
store opens. Fixtures: `profile Pim 8`, `store shut`, `store open`.

| Round | `snap` SHA-256 | Result |
| --- | --- | --- |
| 1 | `53041da6` | Accepted. No touch left the notice or erased anything. "They did not open" read oddly, the address looked tappable, and `/#install` landed above a collapsed help with the steps |
| 2 | `267837ac` | Accepted, no major finding. New wording, "On the computer, go to:", and `/#saves`, which opens the help at its own paragraph |

Round 2's input is [trace.txt](trace.txt) (`snap --serve` commands); its frames: [notice](notice.png), [store open
again](after-open.png). The build after round 2 differs from it in a source comment only.

Still minor: the site page starts on Stable, and the help asks for Beta. The paragraph moved to the top of the help.
