# Battery: charge on the picker, details in Admin, drain in PostHog

Status: written 2026-11-28 while the user was away. The parts marked *(user)* are the user's decisions. The parts
marked *(Claude's call)* are open for review.

## Why

The board now has a battery connected permanently. A grown-up wants to see at a glance how much charge is left. They
also want to learn how fast the battery drains in sleep and in play, and to look at a charge and discharge graph later.

## What the board can know

From the Waveshare schematic and demo (`local/waveshare/`):

- **The only reading is the battery voltage.** `BAT_ADC` is GPIO4, behind a 200K/100K divider (1:3) on the `BAT` net.
  That net is the charger's (ETA6098) battery side and the connector J1, before the power switch SW1. The vendor demo
  reads `analogReadMilliVolts(4) * 3 / 0.992857`.
- **No charge-status line or USB-power line reaches the chip.** The charger's STAT pin drives only the CHG LED, and
  VBUS goes to no GPIO. There is no current sensor.
- So "charging" and "time left" can only be inferred from how the voltage moves:
  - plugging in lifts the voltage by about 0.1-0.2 V, then it climbs toward 4.2 V;
  - unplugging drops it;
  - while discharging it falls slowly.
- **A board with no battery** reads whatever the charger leaves on `BAT`. On USB that is likely close to 4.2 V, which
  looks like "full, charging". Not measured; such a board may show a battery it does not have.
- The ADC reads the voltage under load, which sits below the battery's open-circuit voltage. The percentage therefore
  reads a little low while the screen is lit. It is an estimate: the picker rounds it to 5 %, and Admin marks the
  time left with "~".

## Goals

- **Picker** *(user)*:
  - only a battery icon filled in proportion to the charge, and an approximate percentage;
  - a bolt while charging *(user)*;
  - nothing more.
- **Admin** *(user)*:
  - the precise reading (volts);
  - a better estimate (time left).
- **Drain data** *(user: PostHog)*:
  - samples sent with telemetry, so PostHog graphs charge over time;
  - drain in sleep and drain in use, separately.

Non-goals:

- no low-battery warnings, sounds or popups for kids;
- no shutdown at low charge (the charger and cell protection handle that);
- no history kept on the device (NVS has 8 spare entries; the SD card is unusable after the first sleep).

## Approaches considered

1. **Voltage only, inferred states** *(user picked A)*. Everything above comes from GPIO4. It costs nothing, but
   charging and time left are guesses.
2. **A fuel-gauge chip**. Accurate, but it needs new hardware. Out of scope.
3. **Coulomb counting from a load model** (backlight, radio and sleep currents measured once). More precise time left,
   but it needs calibration we don't have. Rejected for now: PostHog data can feed it later.

## Design

### `os/battery.h`: pure logic, host-tested *(Claude's call)*

- `battery::percent(mv)`: a typical Li-ion open-circuit curve (4.20 V = 100 %, 3.73 V = 20 %, 3.27 V = 0 %), linear
  between its points; `battery::percent(mv, full)` the same stretched to the board's resting full (Calibration, below).
- `battery::Gauge`: fed a smoothed reading every 10 s with the UTC time. It keeps one point a minute for the last hour
  in RAM. It answers `Reading { mv, pct, charging, minutesLeft }`.
- **Charging needs positive evidence.** The thresholds are named constants with a `shortcut:` note, to tune from the
  PostHog data:
  - It goes on after a jump of ≥ 60 mV between two samples under a minute apart (plug in), or a rise of ≥ 20 mV over
    10 minutes.
  - It goes off after a drop of ≥ 60 mV between such samples (unplug), or a fall of ≥ 10 mV over 10 minutes.
  - A reading 25 mV or more over the resting full counts as charging: the charger holds the cell there (Calibration,
    below).
  - Backlight steps change the load by tens of mV, not 60.
  - A gap longer than a minute (sleep) never counts as a jump.
- **Time left only after a steady fall.** It needs at least 20 minutes of minute points since charging last ended. The
  slope comes from a least-squares fit of percent over time, then `minutesLeft = pct / rate`. Otherwise it is unknown
  (-1), and the screen shows nothing rather than a wrong number. A gap over 10 minutes (a sleep, or the clock set) starts the points over, so
  time left is for a board in use. The first board night showed why: a fit across 13 h of sleep read about 500 h.
- **Settling.** For 3 minutes after a boot or a wake, samples only update the reading: the load settles and the
  voltage climbs back. A boot on 2026-11-28 read 4012 mV, then 4079 two minutes later, and showed a bolt with the
  charger idle.
- **Started on the charger.** The settle takes the charger's lifted voltage for the cell's. An unplug-sized drop after
  such a boot (2026-12-24: 96 % shown on a cell at 75) therefore takes the percent to the reading's own at once, not a
  point a minute. A heavy load can fall as far with no charger, so the percent may climb back as the load lets go.
  Only a boot that read 10 points over the percent kept from before, or on a computer's USB, is taken for one on the
  charger, and a higher percent is not kept (NVS) until the unplug: a second restart on the charger then reads the same.

### What the screen shows *(user: "the percent jumps too fast", 2026-11-28; the method is Claude's call)*

- **Steady percent.** The percent shown moves toward the voltage's one step a minute, and only the way the charge can
  go: up while charging, down otherwise. Plugging in lifts the voltage ~70 mV at once (75 % to 91 % on the board with
  the cell near 80 %), and load steps move it tens of mV; no real charge does either. Discharging, it aims at the
  highest point of the last 20 minutes since the charge ended, so a load sag (a game, the radio) is not locked in and
  the charger's lifted readings do not hold it up after an unplug. The first 3 minutes after a boot follow the voltage
  freely, and until a jump or a trend says which way the charge goes it moves both ways. Admin's volts stay the live
  reading; its time left is from the percent shown.
- **The charger's lift** *(user: "it tends to stay at 10%… I plug it into a charger, and immediately it jumps from 10%
  to 35%, and when I charge it, it never goes above 90%", 2026-12-06; the method is Claude's call)*. Charging, the
  percent aims at the voltage less the charger's lift: measured at each plug-in seen as a jump (107 mV on 2026-12-05 at
  ~10 %, ~70 mV on 2026-11-28 near 80 %), 100 mV when only a trend or a sleep saw it, kept within 40-200 mV. A
  computer's USB with no charge seen takes no lift off. The charger's stop after a taper reads 100 % once the cell has
  rested flat 15 minutes (a load step can stop a charge too).
- **Sleeps keep the percent** (2026-12-06). Until then a sleep over 10 minutes started the gauge over and took the
  wake reading as the charge, which made the three things the user saw: a board plugged in while asleep woke at 9 % and
  read 33 % at once (and 30 % again on the unplug, minutes later); one charged overnight woke at 4047 mV, 93 % of the
  default full, and the full never moved, because a board charged asleep never sees the charger's stop step; and every
  wake took the rested reading again, so a low battery climbed back after each game. Now a wake compares its reading
  with the sleep's, both dark with the radio idle (no wake without a charger ever read more than 3 mV over its sleep in
  the boards' events, 2026-11-28 to 12-05):
  - 30 mV or more over it, not charging: plugged in meanwhile, the lift measured if the sleep was under 2 minutes.
    After a longer sleep the cable may be out again: if the first 10 minutes awake show no 10 mV rise, the bolt goes.
  - Charging and 40 mV or more under it: unplugged meanwhile; the cell's own percent, no more than it could have gained.
  - Charging (before the sleep, or just found), long enough to have filled (72 s a percent at the ETA6098's 1 A on
    2000 mAh, plus 30 minutes of taper) and within 60 mV of the learned full: 100 %, as a phone reads after a night on
    the charger. A full cell left asleep on it sags tens of mV before the wake (4047 mV after 10 h on 2026-12-01), so
    this reading is the full until the next charge starts; it is learned for good (NVS) only when over the learned one,
    never lower by one reading (4030 to 4200 mV; 4050 before). Over the full by 25 mV or more, the charger still holds it: 99 %.
    What counts as over a full learned with the screen lit is under Calibration; such a full stays as learned.
    Unless the board was charging before the sleep and slept 4 hours past the fill time, waking under 4165 mV (or
    30 mV down): then the charge is over, 100 % and no bolt. A cell that rests high needs this: one full cell reads
    4150 mV in the dark. A shorter sleep proves nothing, since a taper lasts up to ~2 h and can read flat, or fall 30 mV.
  - After such a sleep with no 10 mV rise, charging or not, a reading of 4125 to 4165 mV in the dark may be where the
    cell rests, or a charger topping it up. The next such wake must agree within 12 mV for it to be learned as the
    full; an ordinary one between them starts over. With the bolt on before the sleep it must also have fallen 30 mV: a
    top-up reads as the taper did.
  - A swapped battery moves the full back the same way: two such sleeps in a row, begun with the bolt on, that end at 4040
    to 4112 mV, 25 mV or more under the full, and agree within 12 mV, put it down to that reading, 4100 at the lowest (a
    cell left on the charger floats under its rest). With the bolt off before the sleep a lower reading is only use. A
    cell that rests high but floats tens of mV on its charger can lose its full this way; two wakes near its rest teach
    it again.
  - Charging otherwise: up toward the voltage less the lift, no faster than the charger could fill it.
  - Not charging: the lower of the percent before and the resting reading's; the resting reading starts the 20 minutes.
  - For 2 minutes the screen lights up and the radio rejoins: no jumps and no points. A reading 30 mV over the wake's
    at the end is a plug-in in those 2 minutes.
- **A computer's USB is known power** (2026-11-28): the user plugged the board into the computer and saw no bolt, the
  cell flat at 4.09 V. `board::usbHost()` (the chip's own USB port answering a host) is certain, so it shows the bolt
  and counts as charging for the percent; a wall adapter still has only the voltage's guess. The `battery` event
  carries `usb`.
- **The charger finishing.** It drops the cell once (4.2 V to ~4.1 V), then the voltage drifts mV an hour: a fall of
  30 mV over the 10 minutes ends the charge, which no charging cell does.
- **Trends in both halves.** A slow rise or fall counts only if it shows in both halves of the 10 minutes: a load step
  (the screen dimming for good) moves the voltage once and stays, which read as a slow charge before.
- **The meter (2026-11-28):** on the new board a multimeter at the battery read 4.05-4.06 V while Admin showed
  4.05-4.06 V: the ADC and the vendor's formula are right there, and its "80 %" was the cell's real charge.

### Calibration *(user: "build an algorithm that calibrates itself"; the method is Claude's call, 2026-11-28)*

- **Why.** Boards on USB all night read 4.07-4.10 V ("80-88 %") with the charger's light off. It is not the ADC: a
  multimeter at the cell agreed with the board to 10 mV. It is the charger: a full charge seen on the new board
  (2026-11-28, `local/logs/charge-20261128.log`) climbed to 4.153 V, held 4.13-4.15 V for 20 minutes while the current
  tapered and the voltage drifted down 1-2 mV a minute, then stopped (the CHG light off) with a 30 mV step, and the cell
  rested at 4.095-4.100 V. It never reaches 4.20 V. The ETA6098's datasheet gives 4.20 V (4.16-4.24) for its constant
  voltage; the ~50 mV missing at the cell is the path between them (protection board, connector, wires) or a low unit,
  not confirmed (the schematic was not read).
- **What 100 % is.** The resting voltage the charger leaves, as phones and fuel gauges do: `battery::percent(mv, full)`
  stretches the typical curve so `full` reads 100 (mid-range barely moves: 3.84 V is 50 % on the curve, 56 % with a
  4.10 V full). Until a board learns its own, `FULL_DEFAULT_MV` = 4100, so a board that slept on the charger wakes to
  100 % with nothing learned. Bounded to 4.05-4.20 V.
- **Learned** (`Gauge::learned`): the charger finishing is a stop (a fall of 30 mV in 10 minutes, not a 60 mV jump)
  after a taper (no rise in the 10 minutes before). The mean of the next 15 minutes, if within 12 mV, is the full. A
  stop after a rise is an unplug mid-charge, and the cell resting then is not full. Stored in the spare byte of NVS
  `"sys"/"batcal"` as mV over 4000 (`Calibration::full`, 0 = not learned); a change of 5 mV or less is not written.
- **Charging while over the full.** A reading 25 mV or more over the full is the charger's (a resting cell cannot sit
  over its own full): the bolt stays through the taper's drift, which the slow-fall rule read as a discharge (the bolt
  went off 8 minutes early on 2026-11-28). This replaced the fixed 4.17 V float rule, a voltage this board never
  reaches. While charging the percent stops at 99; it goes to 100 when the charger finishes (its voltage reads high
  under charge). A full learned with the screen lit is ~40 mV under the same cell in the dark, so a dark or idle-dimmed
  reading must also be 25 mV over 4100: a full cell off the charger kept the bolt through hours of sleep before.
  Once "no charger" was decided, ten minutes with every point at 4165 mV or more bring the bolt back: a taper has no
  rise to show it. Lower would not do: one board's full cell rests at 4150 mV in the dark, held at 4185-4193 mV on its
  charger (battery events, 2026-11-30 to 12-17). A charger that holds lower keeps the bolt off until its next charge.
  Until the full of a cell that rests high is learned (two long sleeps that qualify, above), its bolt can come on in the dark or outlast an
  unplug. One that rests at 4165 mV or over is never learned this way.
- **The scale** (`Calibration::scale`, `mv = raw * scale / 10000`, +-3 %) now comes only from a meter: serial `B<mV>`
  with the cell's voltage measured now. `B0` drops the meter's scale and the learned full. An older build learned a
  scale from a 4.20 V plateau the charger never reaches; a scale not from a meter resets to 10000 on boot.
- **Limit.** The learner needs the board awake through the charger's stop and the 15 minutes after it. A board asleep
  on the charger keeps the default, within a few mV on most boards; two wakes after hours of rest can teach a higher one.
- **Not fixed:** on the left (CH343) port after the charger stops, the board cannot see the cable, and the voltage's
  settling after the stop reads as a slow discharge: Admin can show "~4 h left" on the cable.
- **Not fixed:** a taper that falls 3 mV a minute in its last minutes, or about 2 with the readings' noise, reads as the
  charger's stop step (30 mV in 10 minutes), so the bolt can go about 10 minutes early.
- **Seen in PostHog**: the `battery` event carries `raw`, `scale` and `full`.
- Approaches considered: learning the ADC scale from a 4.20 V plateau (built first, removed: the premise is false on
  this board and it would have read 55 mV high); a fixed offset (rejected: divider errors scale with the voltage); the
  highest reading ever seen as full (rejected: the charger holds the cell 40 mV over its rest).

### Firmware *(Claude's call)*

- `board::batteryMv()`: 16 reads of GPIO4 averaged, times 3 / 0.992857 (the vendor's calibration).
- `main.cpp`:
  - samples every 10 s into the gauge;
  - hands the reading to the shell through `shell::System::battery()`, as the clock and telemetry status go;
  - sends the telemetry below;
  - adds `battery_mv= battery_pct= charging= left_min=` to `S` and to the `sleep` / `woke` serial lines.

### Picker *(Claude's call on layout; no title, and a tap on the battery sleeps: user, 2026-11-28)*

- **No title.** The user dropped "Who's playing?": the battery sits alone in the top strip (44,5 72x22).
- **Sleep.** A short tap on that strip sleeps the board; a 5 s hold there still opens Admin; a press held past the
  long-press mark and let go does nothing. No button is drawn (a moon button under the rows was tried first; the user
  found it too big). The firmware makes the board idle at once: dark, then light sleep once the radio is idle, even
  on a computer's USB (the idle sleep still skips that: the serial harness). A kid who taps it loses nothing.
- **Double taps** (playtest-sleep.md): the waking touch and any touch within 450 ms after it, or after the sleep tap,
  are swallowed (`WakeGate`, os/input.h), so a double tap on black glass does not open the row under it.
- The version stays under the rows.
- **Placement.** It sits centered at the top, at y 12-20:
  - a 12x7 battery outline with a nub, filled in proportion to the charge;
  - then the percentage rounded to 5 ("80%", 8x8 font);
  - then a 5x8 bolt while charging.
- **Fill color:** green above 20 %, orange at 20 % or less.
- Shell palette only, no sound.
- It lies inside the top strip: tap to sleep, hold 5 s for Admin.
- No reading (sim without one, or under 3.0 V): no icon.

### Admin *(Claude's call on placement)*

- Admin 2/2 ("Device settings") is the device page. The battery line replaces its subtitle at y 46, one line:
  - "Battery 78%, 3.92 V, ~5 h left";
  - "Battery charging, 4.18 V";
  - or "Battery 78%, 3.92 V" while time left is unknown.
- Info is full: eight rows would collide with its buttons.

### Telemetry *(user: PostHog; event shape is Claude's call)*

One event, `battery` {mv, pct, charging, backlight, at, slept_s}:

| `at` | When | Extra |
| --- | --- | --- |
| `awake` | every 5 min while the screen is lit (dimmed included) | `backlight` (0-100) |
| `sleep` | right before light sleep, backlight 0, radio idle | |
| `wake` | right after the wake, same load as `sleep` | `slept_s` (RTC seconds) |

- **Graphs.**
  - Drain in sleep is `sleep` to the next `wake`, over `slept_s`.
  - Drain in use is the `awake` series, which also lines up with `game_heartbeat`.
  - Charge over time is all of them.
- **Delivery.** The queue lives in RAM and survives light sleep. Wifi is off in sleep, so a `sleep` event goes out after
  the wake.
- **Level.** Personal level only: it is not in the anonymous list. Nothing about the kid goes with it.
- **Docs.** `docs/telemetry-events.md` and root rule 4 say so.

### Sim and tests

- The sim's `System` returns a canned reading: 3990 mV, discharging, 4 minutes left per percent; none in the web
  player. The script commands `sys battery MV`, `sys charging MV` and `sys nobattery` set it for screenshots.
- Host test `host/test_battery.cpp` covers:
  - the percent curve's ends and monotonicity;
  - plug in, unplug and slow-charge detection;
  - no flip on backlight-size steps or across a sleep gap;
  - time left appearing only after 20 minutes of fall;
  - the sleeps of 2026-12-05 and 2026-12-01 (plugged in asleep, unplugged, charged overnight) and games between sleeps.

## Left to verify on the board

- What a full battery on USB reads, a no-battery board, and real discharge slopes. The morning ask is to unplug for an
  hour, then read PostHog.
- Sleep behavior itself is PR 142's open item.
