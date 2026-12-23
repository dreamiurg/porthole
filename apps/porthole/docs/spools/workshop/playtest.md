# Workshop launcher section: black-box playtest

## Persona and brief
"Rae", a grown-up maker in their 40s who is comfortable with electronics but has not programmed this project. Rae wired a PN532 NFC reader to their Porthole to scan filament spools. Rae's kids play games on the same board. Rae has an imprecise adult finger and skims text.
Dispatch brief (verbatim intent): add-ons now appear in their own "Workshop" section on the launcher, after all the games, on a page of their own. An add-on appears only when its hardware is detected, and Spools is the only add-on today. Check that Rae can find Spools without being told where it is, that the Workshop reads as separate, that pressing the tile names it, that a tap opens it, that home comes back sensibly, that the page arrows work both ways, that mis-taps and double taps behave, that a board without the reader has no Workshop and 16 games on 3 pages, and that a kid profile also sees the Workshop.
Brief improvement suggestion: name the expected tap rhythm in the brief. The launcher ignores taps for 450 ms after each page change, so a script that taps every 400 ms looks like dropped taps. Also ask for a real-board pass once a PN532 is connected.

## Build
- git HEAD 8dbd9f6205caa957d61114abf40ef1ae5b136851, uncommitted working tree (games/spools moved to addons/spools)
- `build/host/snap` mtime 2026-12-20 22:03, sha256 prefix 32dad8c685cc2127 (already built, not rebuilt by me)
- Emulator roleplay only. No physical device and no real users.

## Inputs
Scripts (raw sim grammar) are saved in `playtest/scripts/`:
- a.txt, b.txt: `reset`, `spool reader`, `profile Rae 18`, `wait 600`, then tap the next arrow (96,135) through every page.
- c.txt: reach page 4, `down 80 104` (snap of the press caption), `up` to open, then 3 s idle in Spools.
- d.txt: home from Spools (tap 80,17). Mis-taps on the title (80,72), the gap (80,84), just off the tile's left and right edges (57,104 / 103,104), the tile's inside corner (62,91), and the empty spot where a next arrow would be (100,135).
- e.txt: double taps 120 ms apart on next and prev, prev all the way back to page 1, prev's spot on page 1, taps 450 ms apart, top back arrow to the picker.
- f.txt: picker, then Rae again (lands on page 0); `profile Sam 8` on the reader board, Workshop, open and go home.
- g.txt, h.txt: `reset`, `profile Sam 8` / `profile Rae 18` with no `spool reader`, paging through all pages.
- i.txt: drag off the tile, a 1.5 s long press, `skip 3600`.
I read no source in shell/ or addons/ and did not open e9_workshop.txt. I used tools/playtest.py's `audit()` only to score the `ui` dumps.

## First-play evidence (as Rae)
- **Finding Spools:** Page 1 shows six game pictures and a right arrow. Rae skims, taps the arrow twice, and on page 3 sees four games with the arrow still there. One more tap shows "Workshop" with a spool-and-radio-waves tile. Rae finds it in three taps without help. A maker reads the spool picture at once. (ws_p1.png, sheet_pages.png)
- **Separate from games?** Yes. The page has its own title, "Workshop", in the launcher's brown text, and only that one tile sits in the lower row. The other pages are untitled grids of six. "Workshop" fits a maker. It does not say "add-ons", but nothing needs to. (ws_p4.png)
- **Press names it:** with a finger on the tile, a yellow "Spools" caption covers the header, the same as games. (ws_press.png)
- **Tap opens it:** the tap opens Spools ("Ready, no key", "No spools yet", hostname and IP). A 1.5 s long press opens it too. (ws_spools.png)
- **Home:** the house button returns to the Workshop page, not page 1. That is sensible. (ws_home_back.png, debug `home_page=3 workshop=1`)
- **Arrows:** prev goes back to page 3 and then to pages 2 and 1. On page 1 a tap where prev would be does nothing. A double tap turns exactly one page in both directions. (ws_back_p3.png)
- **Mis-taps:** taps on the title, on the gap above the tile, 1 px outside either side of the tile, and on the empty arrow spot do nothing. A tap just inside the tile corner opens it. A drag that starts on the tile and slides off opens nothing.
- **Leave and return:** the top back arrow goes to the picker. Picking Rae again starts on page 1. `skip 3600` on the Workshop page leaves it intact.
- **No reader:** the launcher has 3 pages (`home_pages=3`, 6/6/4 = 16 games), with no Workshop, no next arrow on page 3, and nothing on a tap there. (sheet_noreader_kid.png, top row)
- **Game pages unchanged with the reader:** for the same profile, pages 1 and 2 are pixel-identical with and without the reader. Page 3 differs only by the added next arrow. (sheet_p3_compare.png)
- **Kid on the reader board:** Sam (8) sees the Workshop and can open Spools. (ws_kid_workshop.png, ws_kid_spools.png)
- **Where Rae stops:** after opening Spools, the job is done. Rae would not hit friction before that.

## ui-check (playtest.py audit rules applied to `ui` dumps)
- Workshop page (launcher, `workshop=1`): regions back 64,-4 32x32; header 21,30 91x24; sun 114,30 24x24; prev 52,124 24x22; Spools tile 60,89 40x30. Text "Workshop" at 50,68 60x8, color 17 on 19. **0 FAIL, 0 WARN.**
- Spools screen: home 68,6 24x22, six texts. **0 FAIL, 0 WARN.**
- I did not run the full `make playtest` suite: the brief said not to run make because another build was running.

## Findings
No Major findings.

**Minor**
- (none)

**Nit**
1. **Screen:** launcher, every page. **Issue:** a page tap within about 450 ms of the last page change is ignored. Tapping the arrow every 400 ms reached only page 3, not the Workshop. **Concern:** feedback. This is the documented touch gate on every launcher page, not new here. A brisk adult tapping three times to reach the Workshop may land one page short and need to tap again. **Repro:** c.txt first version: `tap 96 135` / `wait 400`, three times, ends with `home_page=2`. **Screenshot:** ws_p3.png (where it stops).
2. **Screen:** Workshop page. **Issue:** the single tile sits in the lower row under the title, and the prev arrow is off-centre, leaving the page sparse. This is consistent with the game pages' arrow placement. **Concern:** consistency, cosmetic only. **Screenshot:** ws_p4.png.

**Observation (not a defect, as asked):** a kid profile sees and can open Spools. The screen is jargon to a child ("Ready, no key", "key: USB spoolkey", an IP address) but has no touch control except home, so a child cannot change or lose anything there. The worst case is a curious kid opening a dull screen. One unchecked point: whether time in Spools counts toward the kid's screen time. Making the Workshop grown-up-only is a product choice, not a defect.

## Verdict
**Ready.** Every check in the brief passed, with no Blocker, Major or Minor findings, and ui-check is clean on the Workshop page and in Spools.
Limitations:
- Emulator only; no physical board or real PN532.
- I did not test Spools itself beyond opening it.
- The full `make playtest` suite was not run.

## Confirming pass after merging main

The branch was merged with a main that gave every game, and Spools, the one orange home sign. A second independent
player, black-box, on the final build (`snap` sha256 `2a45b8065ea2f7499bf1b5e29f8d762ce00ae517ac946b95601ab4940b885357`).
Scripts: `playtest/scripts/confirm_adult.txt`, `playtest/scripts/confirm_kid.txt`; pictures: `pr.png`.

- **Rae, reader fitted:** three arrow taps to the Workshop page, one Spools tile, the press caption, a tap opens it. The
  orange house reads as the way out and returns to the Workshop. A test tag goes "Reading..." then "Saved" with the
  spool shown. Mis-taps and a drag off the tile change nothing.
- **Sam, 8, no reader:** three game pages, no Workshop, no next arrow on page 3 and nothing on a tap there.
- **Minor, left as is:** with no key set, the spool ring cuts the tail of the "y" in "key: USB spoolkey"; it stays readable,
  and the Spools screen is not changed here.

Verdict: **ready**. Not checked: a physical board or a real reader.
