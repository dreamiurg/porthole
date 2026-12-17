# Settings > Players: the player's page

A grown-up opens Settings > Players, taps a player and changes the profile without the kid's own code: name, face,
age, PIN (set, change, remove) and delete. Each edit reuses the screen New uses, writes that one field, reads it back
("Could not save" otherwise, nothing changed) and never touches saves, stars or usage. Where kids play and no
grown-up code is set, Delete is gray ("First set a code: Device 2/3"), as the picker lets nobody delete then.

Tests: `editPlayerPage`, `editPlayerNoCode` in `host/test_shell.cpp`; playtest `tests/playtests/26_player_page.txt`.

![The player's page, the faces with theirs ringed, after edits, Remove PIN, Delete locked without a code, the list after a delete](pr.png)

## Independent playtest (grown-up)

- Persona: an invented parent in their late 30s, not technical, reading glasses, imprecise taps and double taps,
  fixing a misspelled name, a disliked face, a wrong age, a forgotten PIN and a duplicate profile. Black box, no source.
- Build: the emulator of this branch (`build/host/snap`), three profiles, once with no grown-up code and once with one.
- Verdict: acceptable. Every task done; edits survive a reboot; a short tap or an early release never deletes;
  double taps land on Cancel or nothing.

| Finding | Resolution |
| --- | --- |
| Face screen does not mark the player's current face | Fixed: ringed in orange in edit mode |
| Age screen does not mark the current age | Fixed: ringed in orange in edit mode |
| The gray Delete's message does not say where to set a code | Fixed: "First set a code: Device 2/3" |
| Settings is hard to find (the gear's 5 s hold shows no progress) | Left: the gear predates this change |
| A tap within ~1 s of a new screen is dropped | Left: the shell's FreshGate, by design |
| "Delete Ava?" has no back arrow ("No, keep!" is the way back) | Left: the picker's delete screen, unchanged |
| With no grown-up code, a held gear lets anyone change a PIN | Accepted: Settings is open then anyway; delete is the only step locked |
