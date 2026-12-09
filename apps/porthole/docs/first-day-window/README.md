# First-day play window: playtest record (2026-12-09)

Fix: a board set up after the play window closed (default 2:00-7:30 PM) sent its first kid to "Come back at 2 PM".
The window now waits on the board's first day unless a grown-up saved hours (`shell::firstDay`, `Shell::clockMoved`).

Persona: a grown-up setting up a brand-new board at 9 PM with their 7-year-old, imprecise taps, independent
`playtester` agent, black-box emulator (`snap`), visible taps only.

| Run | Seen |
| --- | --- |
| Fresh board, Dec 9 21:00 | Name, face, age, skip code: the launcher. Pets Club and Pumpkin open. A second kid the same evening plays. After a reboot both still play. |
| Same saves, Dec 10 21:00 | "Mia is taking a break. Come back at 2 PM", OK back to the picker. |
| Fresh board, grown-up saves hours first | The new kid gets "Come back at 2:15 PM" (the hours saved). Cancel in the hours editor saves nothing: the kid plays. |

Findings: the pass ends at local midnight (a kid on the launcher at 1 AM is sent to rest): by design, the brief's
"first setup day". Two nits outside this fix (a Pets Club intro tap that sometimes does nothing; a face tap 300 ms
after the name's OK is swallowed by the screen-change gate) are left for their owners.

Scenario: `tests/playtests/31_first_day_window.txt`. Left: first, day one; middle, day two; right, hours saved first.

![day one, day two, grown-up hours](pr.png)
