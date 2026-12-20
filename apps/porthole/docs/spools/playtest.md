# Spools: black-box playtest (grown-up persona)

Emulator roleplay by an independent playtester agent, not a real user and not a physical board or reader.
Source-free first play: no Spools source, `os/spools.*`, `host/spool_tags.h` or playtest scripts were read; only
`addons/spools/export.md` and the `host/sim.cpp` header. No solution was given or consulted.

## Persona

"Dana", 35, a maker with a Bambu Lab printer, at ease with curl and serial, impatient. A PN532 reader is under the
Porthole; the goal is to scan a shelf of spools fast and get the list onto a laptop.

## Brief (verbatim)

> Independent black-box playtest (required gate, apps/porthole/docs/playtesting.md) of a NEW grown-up tool on the Porthole round-screen board: the "Spools" app. Source-free first play: do not read apps/porthole/addons/spools/*, os/spools.*, host/spool_tags.h or the playtest scripts before you finish your first pass. You may read apps/porthole/addons/spools/export.md (the user-facing doc a maker would read) and the host/sim.cpp header comment for how to drive the sim.
>
> Persona: a grown-up maker (35, owns a Bambu Lab printer, comfortable with curl and serial, not patient). They added a PN532 NFC reader under their Porthole and want to scan a shelf of filament spools quickly and get the list onto their laptop. They will: scan fast one after another, put a spool's second tag on, put a tag on crooked/lift it too soon, try a non-Bambu card and an NFC sticker, scan before setting the key, then set it, look for where to fetch the list from the laptop, and go back home.
>
> Setup: Build is already done. First copy the sim so a concurrent build can't swap it: `mkdir -p $TMPDIR/pt && cp apps/porthole/build/host/snap $TMPDIR/pt/snap`. Run it from apps/porthole as `$TMPDIR/pt/snap --fresh --script FILE` (or --serve). Scripts are sim commands (see host/sim.cpp header: tap X Y, wait MS, snap NAME (writes build/host/NAME.bmp — use unique names prefixed pt_), screen, debug, profile NAME AGE, reset). Fixture (disclose it): `reset`, then `spool reader` (this board has a reader; it reboots — do it before `profile`), then `profile Max 18` to have a grown-up profile at the launcher. The physical actions are simulated with: `spool tag N` (hold tag N on the reader: 0 orange PLA, 1 black PETG, 2 two-colour silk PLA, 3 and 4 the two tags of one white ABS spool, 5 a blank bank-style card, 6 an NFC sticker), `spool lift` (take it away), `spool key` (what the grown-up's serial `spoolkey <hex>` does), `spool json` / `spool csv` (what the laptop gets), `spool lan serving|joining|nowifi|off` (the home network's answer). Do NOT use `app`, `dbg` or hidden-state queries to choose actions; find Spools on the launcher (it pages with arrows; a finger on a tile shows its name) and enter it by tapping. Look at the snapped frames (Read the .bmp or convert to png with python PIL if available) at native size.
>
> Assess: can the maker tell what happened after each tag (reading, saved, no key, not a Bambu tag, hold still), is the last spool recognisable (colour ring, material, weight, date), is the count clear, is it obvious where/how to get the list to the laptop, does the LAN address/no-wifi line make sense, the way home, round-screen clipping, contrast, text legibility, imprecise taps near the home button. Also check that the JSON and CSV parse (python json/csv) and match what was scanned (one entry per spool, the two ABS tags one entry).
>
> Report back (and write the report to apps/porthole/docs/spools/playtest.md, with persona, this brief verbatim, fixture, the scripts you ran, findings prioritized with repro, and a qualitative assessment; save 4-6 key frames as PNG under apps/porthole/docs/spools/playtest/ if PIL is available, else list the bmp names). Do not edit any code. Keep the report under 150 lines; no personal details of anyone.

## Build and fixture

Commit `ca63f7f`; `build/host/snap` copied to `$TMPDIR/pt/snap`, sha256 `52e2fb8e…8b53b90`. Every script starts
`reset`, `spool reader`, `profile Max 18`, `wait 600`, then the visible route: `tap 96 134` (next-page arrow) twice,
a finger on the orange spool tile (`down 102 105`: caption "Spools"), `tap 102 105`. `spool key|tag|lift|lan|json|csv`
stand in for the physical actions; `screen`/`ui` only to record what happened, never to choose. Default sim clock.

## Scripts run (all with `--fresh` unless noted)

| Script | Sequence after entering | Shows |
| --- | --- | --- |
| a-c | launcher pages 1-3, hold tile, enter | Found on page 3 in 3 taps; caption "Spools" |
| d | no key: tag 0 1.5 s, lift; tag 5 (bank card); tag 6 (sticker); json/csv | "Logged, no key"; bank card logged too |
| e | tag 0, tag 5, `spool key`, then 0,1,2,3,4,5,6 at 1.2 s each; json/csv | Saved x5, second ABS tag, not-Bambu x2 |
| f | key; tag 1 lifted at 250 ms; tag 2 lifted at 350 ms; 2 then 0 without lift; 1 jiggled | "Hold still", nothing logged on a short touch |
| g | `lan joining/nowifi/off/serving`; taps at (80,32) (66,17) (93,10) (60,40); quick tap (80,16) | Bottom line per state; home |
| h, i | scan 2, home, re-enter; `reboot` (no `--fresh`), re-enter, json | Log and last card kept |
| j | no key: tag 3 (ABS tag A); key; tag 4 (ABS tag B); json | One spool, two rows |
| k | key; `skip 90`, `skip 300`, tag 1 | Still lit in the sim; tag read fine |

## What the maker saw (first play)

- Finding it: page 3, an orange spool with NFC waves; the caption confirms. Fine.
- Entry: "Ready, no key", empty ring, "Nothing yet", "No spools yet", yellow `porthole-1a2b.local`, gray IP. Calm and
  legible. "no key" does not say what key or where to set it; Dana knows only because export.md says `spoolkey`.
- Each tag: "Reading..." (yellow) about 200-600 ms, then "Saved" (green), "Logged, no key" (orange), "Not a Bambu
  tag" (red) or, lifted early, "Hold still" (red), which stays about 1.5 s. Every outcome is distinguishable by word
  and colour. After a lift the heading returns to "Touch a spool" / "Ready, no key".
- Last spool: colour ring (two-colour silk is a two-band ring, nice), type ("PLA Silk+"), "1000 g  1.75 mm",
  "made 2024-11". Recognisable at a glance, except black PETG (below).
- Count: big "N spools" line; it went up per new spool and stayed for the second ABS tag.
- Laptop: the address is always at the bottom; `curl http://porthole-1a2b.local/` lists both files (per export.md).
  The screen names no path; acceptable for this persona. "Joining Wi-Fi..." and "No Wi-Fi: USB only" read clearly.
- Home: a 24x22 yellow house top center, back to the launcher on the same page. Taps 2+ px outside it do nothing.
- Exports: JSON parses (`count` = rows), CSV parses (17 columns every row), ok rows match what was scanned, ABS's two
  tags make one row (tray_uid), a rescanned key_missing tag becomes ok. Log survives leaving and a reboot.

## Findings (prioritized)

**Major 1: rows logged before the key never go away, so the list and the on-screen count are wrong.**
- Screen: spools. Concern: recovery / consistency (the export is the deliverable).
- Issue: (a) a non-Bambu card scanned before the key is logged as `key_missing` and stays after the key is set, even
  when rescanned and reported "Not a Bambu tag"; (b) a spool whose tag A was scanned before the key and tag B after
  shows as two rows (`key_missing` uid A, `ok` tray). Count reads "5 spools" for 4 spools in (a), "2 spools" for 1 in (b).
  export.md says "Scan it again after spoolkey", which only works for the same tag. The only fix is serial `spools clear`.
- Repro: script j (`spool tag 3`, wait 1500, lift, `spool key`, `spool tag 4`, wait 1500, `spool json`); script e for (a).
- Screenshot: `docs/spools/playtest/09_abs_two_entries_count2.png`, `03_bank_card_logged_no_key.png`.
- Suggest: on a key being set, or on a tag resolving, drop `key_missing` rows whose uid then reads as ok (either tag
  of the spool) or not-Bambu; or do not count/log key_missing at all and only show the warning.

**Minor 2: "Not a Bambu tag" (and "Logged, no key") keep the previous spool's card beside it.**
- Concern: comprehension. The sticker shows "Not a Bambu tag" over "Tag 5A3C9199 needs the key", or over the white ABS
  card: it reads as if the ABS spool were rejected. After `spool key` the stale "needs the key" card also stays.
- Repro: script e: tag 4 then tag 5/6; script d: tag 5 then tag 6. Screenshot: `04_sticker_not_bambu_stale_card.png`.
- Suggest: clear or dim the card on a rejection; clear "needs the key" cards once a key is set.

**Minor 3: black filament ring is almost invisible.** PETG `101820` on the background `182021` is 1.08:1; only the
thin outline shows, it looks like "no colour". Concern: contrast. Repro: script e, tag 1. Screenshot:
`05_petg_dark_ring.png`. Suggest: a lighter rim or a light backing disc for dark colours.

**Minor 4: the key is unexplained on screen.** "Ready, no key" / "needs the key" give no hint it is a serial
`spoolkey`. A maker without export.md is stuck. Concern: comprehension. Repro: enter the app. Screenshot:
`02_ready_no_key.png`. Suggest: a short gray line, e.g. "Set key over USB: spoolkey".

**Nit 5: the second tag of a spool says "Saved" exactly like a new spool.** Only the unchanged count tells it was the
same spool. Something like "Already logged" or "Updated" would reassure a fast scanner. Repro: script e, tag 3 then 4.

**Nit 6: "Hold still" shows after the tag was lifted.** Means "lifted too soon"; "Hold it longer" or "Try again, hold
still" would fit. Repro: script f. Screenshot: `07_hold_still.png`.

**Nit 7: a tag swapped for another without lifting drops the first unread** (2 then 0 within 300 ms logged only 0).
Expected for a reader; the screen shows only what was saved, so no false claim. Repro: script f.

**Nit 8 (report only):** the pixel audit has no `LOOKS` entry for Spools (`e7_spools/*`: "no entry for 'Spools'").

No clipping, overlap or bad glyphs. Contrast on `182021`: white 13.9, yellow 10.1, green 8.1, gray 4.8:1.

## Qualitative assessment

Dana understands each outcome within a second, the shelf goes fast (about 1.2 s a spool), the address is where the
eye lands, and the way home is obvious. Dana would stop happily after one pass, unless she had scanned before setting
the key: then the laptop list has junk rows and a wrong count, and she would have to discover `spools clear` and rescan
everything. That is the one thing that would make her distrust the tool.

## Automated suite

`PLAYTEST_SNAP=$TMPDIR/pt/snap python3 tools/playtest.py` (all scenarios, the copied sim, `build/host/snap-asan` for
monkeys) at `ca63f7f`: 136 of 136 pass, 0 UI FAIL, 0 UI WARN; `e7_spools` 15 checks, `e8_spools_noreader` 1 check.
Report read in full; only the report-only pixel-audit note above concerns Spools. `make playtest` itself was not run, so
the shared binaries were not rebuilt under a concurrent build (as the brief asked).

## Coverage matrix and gaps

Covered: entry from the launcher, every tag outcome, fast sequence, early lift, swap, second tag, key before/after,
four LAN states, home (taps on and around it), leave/re-enter, reboot, JSON/CSV parse. Gaps: real curl over HTTP
(only `spool json|csv`), serial `spools clear`, a 129th spool (log full), a dark screen (`skip 390` left the sim lit
at 100 %: not verified whether Spools keeps the screen lit or the sim does not dim), monkey/random taps in Spools,
physical PN532 timing. No game fix iterations yet.

Iteration 1 verdict: needs another pass (Major 1).

## Iteration 2 (commit 31502cf, sim sha256 `21daf05f…f9756a15`)

Replayed black-box, same fixture and route, one script: no key (screen), ABS tag A (3), blank card (5), json; `spool
key`, json; ABS tag B (4), tag A again (3), blank card (5), PETG (1), sticker (6) after a saved spool, silk (2) lifted at
250 ms, home (`tap 80 17`), json/csv. Frames `docs/spools/playtest/i2_*.png`.

| Finding | Result |
| --- | --- |
| 1 Major | Fixed. Before the key: 2 `key_missing` rows. Key set: the list empties ("No spools yet", json count 0). After: ABS tags A and B = one row, blank card "Not a Bambu tag", not logged. Final export 2 rows (ABS, PETG) = 2 real spools; JSON count = rows, CSV 17 columns a row. |
| 2 | Fixed. Rejected tag after a saved spool: empty ring, "Nothing saved"; count unchanged (`i2_05`). |
| 3 | Improved. The PETG ring now has a light gray outline and reads as a ring; the fill is still near-black (`i2_04`). Accepted. |
| 4 | Fixed. "key: USB spoolkey" under the status while no key (`i2_01`); gone once the key is set. |
| 5 | Fixed. Repeat tag says "Saved again" (`i2_03`). |
| 6 | Fixed. "Lifted too soon" + "Nothing saved" (`i2_06`). |
| Home | Back to the launcher on page 3. |

New, both Nit:
- The hint's "y" descender nearly touches the ring's top outline (1-2 physical px; zoom of `i2_01`). Crowded, not
  overlapping in the `ui` dump (hint box y 49-58 logical). A few px more room would help.
- Setting the key silently empties a list that had rows (`i2_02`). Matches the documented fix and the maker rescans
  anyway, but a one-line "Rescan N tags" would say why the count went to zero.

Automated: `e7_spools`, `e8_spools_noreader` on the new sim pass, 0 UI FAIL / 0 WARN (whole suite not re-run).
Gaps as in iteration 1.
**Verdict: ready.** No Blocker or Major remains; the two Nits and the dark PETG fill are cosmetic and do not mislead.
