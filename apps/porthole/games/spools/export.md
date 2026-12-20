# Spools: the export

The Spools app keeps a log of the spools it has scanned (up to 128) and hands it to a computer in two formats, the
same over the home network and over USB.

## Getting it

**Over the home network.** Open Spools on the board. While the app is open and the screen is lit, the board joins the
wifi saved in Settings and the bottom of the screen shows its address, for example
`porthole-1a2b.local 192.168.1.23`. From a computer on the same network:

```sh
curl http://porthole-1a2b.local/spools.json
curl http://porthole-1a2b.local/spools.csv
```

`/` links both. Plain HTTP on port 80, no login: anyone on the network can read the list while the app is open. The
board stops serving when the app closes or the screen goes dark. "No Wi-Fi: USB only" means no saved network joined;
open the app again to retry. Nothing leaves the home network.

**Over USB.** Any time, with the app open or not, at 115200 baud on either USB port:

| Command | Does |
| --- | --- |
| `spools json` | Prints the log as JSON. |
| `spools csv` | Prints the log as CSV. |
| `spools clear` | Empties the log (the key stays). |
| `spoolkey <32 hex digits>` | Sets the 16-byte salt the tags' keys are derived from. Never printed back. Not shipped with the firmware: bring your own. |

## JSON

```json
{"format":"porthole-spools","version":1,"count":2,"spools":[
{"seq":1,"scanned":"2026-09-21T16:00:00","state":"ok","uid":"23E45DA8","tray_uid":"3333...3333","material":"PLA",
 "type":"PLA Silk+","material_id":"GFA06","variant_id":"A06-D1","colors":["E4BD68FF","C0C0C8FF"],"weight_g":1000,
 "diameter_mm":1.75,"nozzle_min_c":200,"nozzle_max_c":230,"bed_c":55,"made":"2024-11-20T08:41"},
{"seq":2,"scanned":"2026-09-21T16:00:08","state":"key_missing","uid":"5A3C910E"}
]}
```

| Field | Meaning |
| --- | --- |
| `format`, `version` | Always `porthole-spools` and `1`; a new field keeps the version, a changed one bumps it. |
| `count` | How many spools follow. |
| `seq` | Order of the last scan, oldest first. A rescan gives a spool a new, higher number. |
| `scanned` | When it was last scanned, the board's local time, `YYYY-MM-DDTHH:MM:SS`, no zone. |
| `state` | `ok`, or `key_missing`: a Bambu-looking tag scanned before the key was set; only `uid` is known. Scan it again after `spoolkey`. |
| `uid` | The tag's UID, hex. Each spool has two tags; `tray_uid` is what identifies the spool. |
| `tray_uid` | The spool's id, 32 hex digits, the same on both of its tags. |
| `material`, `type` | The filament type (`PLA`) and its detailed name (`PLA Silk+`). |
| `material_id`, `variant_id` | Bambu's material code (`GFA06`) and colour variant (`A06-D1`). |
| `colors` | One or two colours, `RRGGBBAA` hex. |
| `weight_g`, `diameter_mm` | Filament weight when new, in grams; diameter in mm. |
| `nozzle_min_c`, `nozzle_max_c`, `bed_c` | Recommended temperatures, Celsius. |
| `made` | Production date and time from the tag, `YYYY-MM-DDTHH:MM`. |

Text from a tag keeps printable ASCII only; anything else (and `"`, `,`, `\`) becomes `?`.

## CSV

A header row, then one row a spool in the same order, the same fields; `colors` is split into `color` and `color2`,
and a `key_missing` row leaves the tag's fields empty.

```
seq,scanned,state,uid,tray_uid,material,type,material_id,variant_id,color,color2,weight_g,diameter_mm,nozzle_min_c,nozzle_max_c,bed_c,made
1,2026-09-21T16:00:00,ok,23E45DA8,3333...3333,PLA,PLA Silk+,GFA06,A06-D1,E4BD68FF,C0C0C8FF,1000,1.75,200,230,55,2024-11-20T08:41
2,2026-09-21T16:00:08,key_missing,5A3C910E,,,,,,,,,,,,,
```
