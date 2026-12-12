# Settings > Device pages: grown-up playtest, round 4 (source-free)

- Build: commit `c1ed91f`, `build/host/snap` sha256 prefix `b8752fa29e447d4e`.
- Persona: "Priya", 38, a parent setting up a new board. Not technical, a bit impatient, taps
  slightly off center (offsets of 2-6 logical px). This is the adult-persona exception: emulator
  roleplay, not a test with a real parent or a physical device.
- Brief: (1) fresh board, "My kids", pick a limit, code 1357, add one kid; (2) picker gear, code,
  Device, page 2/3, change the code, remove it; (3) page 3/3, Demo on, hold the top strip ~5 s to
  leave, Demo off, Race together on and off; (4) wrong taps between buttons and near the arrows.
- Inputs: raw `tap`/`down`/`up`/`wait` only, chosen from the frames. `ui` was used only to measure
  regions after acting. No source read. Exact scripts: `traces/`.

## Outcomes

All four goals were reached. Each page has the orange back arrow. Remove code and Set up again
ask for confirmation, with Cancel as the green default. Taps in gaps or just outside an arrow do nothing.

## Findings

- **Minor: Settings and the done screen drop the first tap.** Settings appears about 0.35 s after
  the 4th code digit but ignores taps until about 0.9 s. A quick tap on Device does nothing and gives
  no feedback. The setup done screen ("Add a kid") does the same for about 0.3 s. (This seems to be the
  deliberate 450 ms gate that every screen change has. It still costs an adult a tap.)
- **Nit: the page arrows are 20x18 px.** That is allowed on grown-up screens (18 px floor), but a tap 3 px outside "<" does nothing (01, 02).
- **Minor: Device 2/3 leaves a hole after Remove code.** "Set grown-up code" and "Set up again"
  have an empty row between them (03).
- **Minor: the Demo toast runs edge to edge.** "Hold the top 5 s to leave" spans x 4-157 and touches
  the round edge (05).
- **Nit: the wording is unclear for a parent.** "For a table of strangers" and "(test)" are on 3/3.
  The toast says "hold the top", but the page says "hold the battery".
- **Nit: "on" has two colors.** Demo on is yellow, but Race together on and Usage stats on are blue.

## Disclosure

After all play and these findings were written, the harness put `apps/porthole/AGENTS.md`
into my context. Because of it I made two changes: the arrow size is now a Nit, since grown-up
screens may use 18 px targets, and the first-tap drop is marked as the deliberate gate. No play step was changed.
`make playtest` was not run in this pass.
