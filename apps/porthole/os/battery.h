// The battery, from its voltage alone: GPIO4 is the only reading the board has (no charge-status line, no USB-power
// line, no current sensor; docs/superpowers/specs/2026-11-28-battery-design.md). Charging and time left are inferred
// from how the voltage moves, and stay off or unknown without clear evidence. Header-only; host/test_battery.cpp.
#pragma once
#include <stdint.h>

namespace battery {

struct Reading {
  uint16_t mv = 0;            // 0 = no reading
  uint8_t pct = 0;            // from the open-circuit curve: an estimate, a little low under load
  bool charging = false;
  int16_t minutesLeft = -1;   // -1 = unknown
  bool present() const { return mv >= 3000; }
};

// A typical Li-ion open-circuit curve, linear between its points; percentF unrounded (for slopes).
inline float percentF(uint16_t mv) {
  static const uint16_t MV[] = {3270, 3610, 3690, 3710, 3730, 3750, 3770, 3790, 3800, 3820, 3840,
                                3850, 3870, 3910, 3950, 3980, 4020, 4080, 4110, 4150, 4200};
  const int n = sizeof MV / sizeof MV[0];   // 0 %, then every 5 %
  if (mv <= MV[0]) return 0;
  if (mv >= MV[n - 1]) return 100;
  int i = 1;
  while (MV[i] < mv) i++;
  return (float)((i - 1) * 5) + 5.0f * (float)(mv - MV[i - 1]) / (float)(MV[i] - MV[i - 1]);
}
// The charge, with `full` (a resting cell the charger has just finished) as 100 %: the curve's percent stretched so
// full reads 100. This board's ETA6098 ends its charge with the cell near 4.15 V and it rests at ~4.10 V (2026-11-28,
// both boards), which the typical curve calls 88 %. Phones and fuel gauges call the charger's end 100 % too.
constexpr uint16_t FULL_DEFAULT_MV = 4100, FULL_MIN_MV = 4030, FULL_MAX_MV = 4200;
inline uint8_t percent(uint16_t mv, uint16_t full) {
  const float p = percentF(mv) * 100.0f / percentF(full);
  return (uint8_t)(p > 100 ? 100 : p);
}

// After a boot the load settles (the radio joining, the screen coming up) and the voltage climbs back tens of mV: on
// 2026-11-28 a boot read 4012 mV, then 4079 two minutes later, and showed a bolt with the charger idle. For SETTLE_S
// after the first sample the Gauge only takes the reading. A wake keeps what the Gauge knew (wake(), below).
constexpr uint32_t SETTLE_S = 180;

// Fed a smoothed reading every few seconds with UTC seconds (millis() drifts through light sleep; the RTC does not).
// shortcut: thresholds from the datasheets and the boards' battery events (2026-11-28 to 12-06); retune them from those.
// Rechecked 2026-12-11: a wake and the reading after it agree within ~5 mV (the 16-sample average's noise), the backlight
// 100 % vs dark or 30 % is ~60 mV, the charger's lift 70-107 mV; UNPLUG_MV (40) sits between noise and lift.
class Gauge {
 public:
  static constexpr int JUMP_MV = 60;          // a plug-in or unplug between two samples under GAP_S apart
  static constexpr uint32_t GAP_S = 60;       // longer is a sleep (the samples come every 10 s while awake): wake()
  static constexpr int RISE_MV = 20, FALL_MV = 10;   // over TREND_MIN minutes: a slow charge, or a discharge
  static constexpr int TREND_MIN = 10;
  // A cell this far over its resting full is the charger's: it held 4.13-4.15 V for 20 min on 2026-11-28 while the
  // current tapered and the voltage drifted down 1-2 mV a minute, which read as a discharge before.
  static constexpr int ABOVE_MV = 25;
  // Over any resting cell: a board's full cell read 4150 in the dark hours after its charge, 4185-4193 on its charger
  // (battery events, 2026-11-30 to 12-17), though its learned full was still the default.
  static constexpr int HELD_MV = 4165;
  static constexpr int LEFT_MIN = 20;         // minutes of steady fall before a time left
  static constexpr int POINTS = 60;           // one a minute: the last hour
  // The charger's current lifts the voltage over the cell's own: 107 mV on 2026-12-05 (3660 mV asleep, 3767 woken on
  // the charger 19 s later, at ~10 %), ~70 mV on 2026-11-28 near 80 %. Measured at each plug-in seen as a jump; LIFT_MV
  // when only a trend or a sleep saw it.
  static constexpr int LIFT_MV = 100, LIFT_MIN_MV = 40, LIFT_MAX_MV = 200;

  void sample(uint32_t utc, uint16_t mv) {
    utc -= skew_;
    if (!last_) coldStart(utc);
    else if (utc < lastUtc_) wake(utc, mv, 0);   // the clock set back (or the RTC's word after a sleep): gap unknown
    else if (utc - lastUtc_ >= GAP_S) wake(utc, mv, utc - lastUtc_);
    if (utc < settleUntil_) { settle(utc, mv); return; }
    // The first reading past the settle: a seed far over it was wrong (the cell barely moves while off, and a boot's sag
    // is ~10 points), so it goes at once, not a step a minute. 2026-12-17: seeded 99 on a cell at 9 %.
    if (floor_ && !charge() && pct(mv) + SEED_OFF < shown_) shown_ = pct(mv);
    floor_ = 0;
    if (quietUntil_) {
      if (utc < quietUntil_) { keep(utc, mv); return; }
      quietOver(utc, mv);
    } else {
      jump(utc, mv);
    }
    keep(utc, mv);
    show(utc);
    if (n_ && utc - at_[newest()] < 60) return;   // one point a minute
    point(utc, mv);
    trend(utc);
    rest(utc);
  }

  // The percent shown before the board went off (the firmware keeps it in NVS). The cell barely moves while off, but a
  // boot's load sags the voltage for minutes: a board showing 85 % read 75 % right after its power switch on 2026-11-29.
  // Until the first settle ends the shown percent is at least this; a charge while off reads higher and wins. Then the
  // shown percent moves to the voltage's as after any settle, a step a minute.
  void seed(uint8_t pct) { shown_ = floor_ = pct > 100 ? 100 : pct; }
  static constexpr int SEED_OFF = 20;
  // A boot reading this many points over the percent before it: a charger's lift, or a charge while off. A board only
  // sagging near empty (2 % to 0 in one reading, 2026-12-24) never reads so.
  static constexpr int LIFTED = 10;
  // The percent shown is over the one kept and may be a charger's (any, until the settle ends): the next
  // boot would take it for the cell's.
  bool lifted(uint8_t kept) const { return (fromBoot_ || lastUtc_ < settleUntil_) && shown_ > kept; }

  // The clock put right while the board runs (wifi's time, serial T), by `by` seconds: not a sleep, so every time the
  // Gauge keeps moves with it. A power-on with no RTC starts on a guessed clock, and its correction minutes later read
  // as a sleep with a rise across it: a plug-in, which held a wrong seed of 99 (2026-12-17). A wake's RTC time is not
  // this: that gap passed.
  void clockMoved(int32_t by) { skew_ += (uint32_t)by; }

  // The resting full, learned or the default (Calibration::full).
  void full(uint16_t mv) { base_ = full_ = mv >= FULL_MIN_MV && mv <= FULL_MAX_MV ? mv : FULL_DEFAULT_MV; }
  uint16_t full() const { return full_; }
  // A new resting full, once, already in use: the charger ended a charge (the stop step after a taper, not a jump) and
  // the cell then stayed within FLAT_MV for FLAT_MIN, or the board woke from hours asleep resting over the one before
  // (finished(), restsAt()). 0 otherwise. For the caller to keep (NVS).
  uint16_t learned() { const uint16_t v = learned_; learned_ = 0; return v; }
  uint16_t lift() const { return lift_; }   // the charger's lift in use

  // Power known for sure: a computer on the board's own USB port (board::usbHost()). The voltage can only guess at a
  // wall adapter, and a full cell on a computer's USB does not move at all (flat at 4.09 V on 2026-11-28).
  void powered(bool on) { powered_ = on; }

  // The backlight changed level (the firmware's dimWhenIdle). Its load moves the reading at once, and as much as a
  // plug-in: ~60 mV between 100 % and 30 % (battery events, 2026-11-28 to 12-06), which read as a jump to a bolt. The
  // reading across it needs twice the jump the way the step goes (dimmer reads higher), and no TREND window starts
  // before it.
  void load(uint32_t utc, uint8_t level) {
    utc -= skew_;
    if (level == level_) return;
    if (!level_) darkMv_ = last_;
    unsure_ = unsure_ || charging_;   // its step can hide an unplug's drop (lit after a wake: the quiet's too)
    loadAt_ = utc; brighter_ = level > level_; level_ = level; stepPending_ = true;
  }

  Reading now() const {
    Reading r;
    if (!last_) return r;
    r.mv = last_; r.charging = charge();
    r.pct = charging_ && shown_ > 99 ? 99 : shown_;   // 100 once the charger is done: its voltage reads high under charge
    if (!charge()) r.minutesLeft = left();
    return r;
  }

 private:
  int newest() const { return (head_ + n_ - 1) % POINTS; }
  // The full can be learned under the glass's load (4065 mV lit is 4100 dark), so a reading in the dark or idle-dimmed
  // is over it only when it is over the usual one too: a full cell off the charger kept the bolt for hours of sleep.
  static constexpr uint8_t PICKED = 40;   // the softest brightness a player picks: the full was learned at its like
  bool overFull(uint16_t mv) const {
    return mv >= (level_ < PICKED && base_ < FULL_DEFAULT_MV ? FULL_DEFAULT_MV : base_) + ABOVE_MV;
  }
  bool charge() const { return charging_ || powered_; }
  void settle(uint32_t utc, uint16_t mv) {
    const uint16_t lit = level_ < 100 ? mv - JUMP_MV : mv;   // dimmed or dark reads higher, with no charger
    fromBoot_ = fromBoot_ || powered_ || pct(lit) > floor_ + LIFTED;
    shown_ = higher(pct(mv), floor_); shownAt_ = utc; keep(utc, mv);
  }
  void keep(uint32_t utc, uint16_t mv) { last_ = mv; lastUtc_ = utc; stepPending_ = false; }
  void point(uint32_t utc, uint16_t mv) {
    at_[(head_ + n_) % POINTS] = utc; mv_[(head_ + n_) % POINTS] = mv;
    if (n_ < POINTS) n_++; else head_ = (head_ + 1) % POINTS;
  }
  // A plug-in or an unplug between two readings. Across a backlight step (load()) a jump its way takes twice JUMP_MV:
  // the step and the charger together. An unplug drops the charger's lift, which can be under JUMP_MV (66 mV up and 59
  // down in the sleep sweep), so it takes 3/4 of the lift measured at the plug-in.
  void jump(uint32_t utc, uint16_t mv) {
    const bool stepped = stepPending_;   // a step since the last reading, whatever the clock says
    const int unplug = lift_ * 3 / 4 < JUMP_MV ? lift_ * 3 / 4 : JUMP_MV;
    const int up = JUMP_MV * (stepped && !brighter_ ? 2 : 1), down = stepped && brighter_ ? 2 * JUMP_MV : unplug;
    if (mv >= last_ + up) { plug(utc, stepped ? LIFT_MV : mv - last_); fromBoot_ = false; }
    else if (mv + down <= last_) { setCharging(false, utc); cableOut(utc, mv); }
  }
  void quietOver(uint32_t utc, uint16_t mv) {
    quietUntil_ = 0;
    if (!charging_ && mv >= wakeMv_ + PLUG_MV) plug(utc, LIFT_MV);   // plugged in while it lit up
    else if (mv + JUMP_MV + UNPLUG_MV <= wakeMv_) cableOut(utc, mv);   // the cable out while it lit up: glass and lift
  }
  // The points start over: time left is for a board in use, and a fit across hours of sleep reads hundreds of hours.
  void restart(uint32_t utc) { n_ = head_ = 0; since_ = shownAt_ = utc; restFrom_ = loadAt_ = 0; stepPending_ = false; }
  void coldStart(uint32_t utc) {
    restart(utc); settleUntil_ = utc + SETTLE_S; charging_ = decided_ = false; darkMv_ = 0;
    fromBoot_ = false;
  }
  // A sleep, read at the same load each side (dark, radio idle): the wake reading is the cell's own unless a charger is
  // on it. Before 2026-12-06 a sleep over 10 min started the Gauge over and took the wake reading as the charge, so a
  // board plugged in while asleep woke at 9 % and showed 33 % at once, and one charged overnight woke at 93 % of the
  // default full and never read more. Now the percent goes on from where it was: up only by what a charge could add,
  // down only to what the resting cell says.
  static constexpr int PLUG_MV = 30, UNPLUG_MV = 40;   // the wake over or under the sleep reading
  static constexpr uint32_t QUIET_S = 120;   // lighting up and the radio rejoining: no jumps, no points
  static constexpr uint32_t SHOW_S = 300;   // a charge's time after the quiet to show a rise (stale())
  // A full cell that only slept: still 100 %, its wake reading the full until the next charge (as finished()). Left on
  // a charger that has stopped, it floats down to where the charger tops it up again, and a fresh charge settles: on
  // 2026-12-20 a board charged by 06:06 (4086 mV, 4104 five minutes later) woke on the charger 11 h later at 4000 mV and
  // read 90 %. Off the charger a night costs ~40 mV (2026-12-01). Measured from the resting full, so sleeps in a row
  // never walk it lower than this.
  static constexpr int FLOAT_MV = 120;
  void floated(uint16_t mv) {
    if (shown_ == 100 && mv < full_ && mv + FLOAT_MV >= base_) full_ = mv;
  }
  void wake(uint32_t utc, uint16_t mv, uint32_t gap) {
    if (charging_ && pulledLit()) setCharging(false, utc);
    const int dv = (int)mv - (int)last_;
    const bool slept = rested(gap, dv, mv), done = charging_ && slept;   // done: a charge from before the sleep, not found at the wake
    if (slept) restsAt(dv, mv);
    risen(utc, dv);
    restart(utc);
    onlyRose_ = false; settleUntil_ = 0; quietUntil_ = utc + QUIET_S; wakeMv_ = mv;
    if (!charging_ && dv >= PLUG_MV) {   // a short sleep measures the lift; after a long one the cable may be out again
      const bool measured = gap && gap < 2 * GAP_S;
      plug(utc, measured ? dv : LIFT_MV);
      unsure_ = !measured;
    }
    const uint8_t gain = lower(100, gap / FILL_S_PER_PCT);   // the most a charge could have added
    if (charging_ && pulled(gap, dv, mv)) {   // the cell's own now, though no more than it could gain
      setCharging(false, utc);
      shown_ = lower(pct(mv), (uint32_t)shown_ + gain);
    } else if (charging_ && filled(gap, dv, mv)) {
      finished(utc, mv, done);
      onlyRose_ = mv + NEAR_MV < base_;
    } else if (charging_) {
      shown_ = higher(shown_, lower(target(mv), (uint32_t)shown_ + gain));
    } else {   // the resting reading starts the points, so a game's sag after the wake counts only past REST_MIN
      floated(mv);
      shown_ = lower(shown_, pct(mv)); decided_ = true; point(utc, mv);
    }
  }
  // The sleep reading under the last one before the glass lit, both dark: the cable came out while it was lit, maybe
  // in the quiet after a wake, which compares no jumps. Before 2026-12-11 the bolt stayed on through sleeps.
  // Dark only: a clock put right while lit is a wake() too, and the glass's load alone is ~60 mV.
  bool pulledLit() const { return !level_ && darkMv_ && last_ + UNPLUG_MV <= darkMv_; }
  // Unplugged while asleep, or charging unconfirmed (unsure_) and no rise across a sleep a charge lifts tens of mV
  // (unless it finished: filled(), below). Two TREND_MIN asleep give a charge time for a rise over the two readings' noise
  // (10 mV, sleep sweep); in less, a slow one on the flat of the curve gains no more than that.
  bool pulled(uint32_t gap, int dv, uint16_t mv) const {
    const int least = gap >= 2u * TREND_MIN * 60 ? RISE_MV : RISE_MV / 2;
    const bool flat = unsure_ && !level_ && gap >= (uint32_t)TREND_MIN * 60 && dv < least && !overFull(mv);
    return dv <= -UNPLUG_MV || (flat && !filled(gap, dv, mv));
  }
  // Long enough on the charger to have finished, and resting near the full: the ETA6098's 1 A fills the 2000 mAh cell
  // at ~1 % in 72 s, then its taper. A rise across the sleep says a charger was there, and once FLOAT_S
  // past the charge the full cell may have floated further down (~100 mV in 11 h): FLOAT_MV then.
  static constexpr uint32_t FILL_S_PER_PCT = 72, TAPER_S = 1800;
  static constexpr uint32_t FLOAT_S = 4 * 3600;
  static constexpr int NEAR_MV = 60;
  uint32_t fillTime() const { return (100u - shown_) * FILL_S_PER_PCT + TAPER_S; }
  bool filled(uint32_t gap, int dv, uint16_t mv) const {
    const bool floated = dv >= PLUG_MV && gap >= fillTime() + FLOAT_S;
    return gap >= fillTime() && mv + (floated ? FLOAT_MV : NEAR_MV) >= base_;
  }
  // A charge taken as done under NEAR_MV (onlyRose_), and then the charger's lift dropped: it was still charging,
  // plugged in late in the sleep, so the percent is the resting cell's.
  // shortcut: a part charge unplugged before the wake reads the same and shows 100 %; only a charge-status line tells.
  // The same drop after a boot says the settle took the charger's lifted voltage for the cell's (2026-12-24: 96 % shown
  // on a cell at 75), so that percent goes too. A game's load can fall as far with no charger: the percent stays free to
  // climb back (climb_), to the readings since the drop.
  void cableOut(uint32_t utc, uint16_t mv) {
    const bool boot = fromBoot_ && !powered_;
    if (!onlyRose_ && !boot) return;
    if (onlyRose_) full_ = base_;
    if (boot) { climb_ = true; restart(utc); }   // the points so far are the charger's
    onlyRose_ = fromBoot_ = false; shown_ = lower(shown_, pct(mv));
  }
  // The charge done in a sleep: 100 %, like a phone that charged overnight. A board charged asleep never sees the
  // charger's stop step, and a full cell left on the charger with the board asleep sags tens of mV before the wake
  // (4047 mV on 2026-12-01 after 10 h, against a resting full of ~4100 seen at a stop): so this reading is the full
  // until the next charge starts, and is kept (NVS) only when it is over the one learned before (lower only by restsAt()). Still over
  // the full: the charger holds it.
  void finished(uint32_t utc, uint16_t mv, bool stopped) {
    fromBoot_ = false;
    if (overFull(mv) && !stopped) { shown_ = higher(shown_, 99); return; }
    setCharging(false, utc); shown_ = 100;
    if (mv >= base_ + ABOVE_MV) full_ = base_;   // learned lit (overFull()): it stays the full for the lit readings
    else if (mv > base_ && mv <= FULL_MAX_MV) base_ = full_ = learned_ = mv;
    else if (mv < base_) full_ = mv;
  }
  void risen(uint32_t utc, int dv) {
    if (dv >= RISE_MV / 2) riseAt_ = utc;   // risen across the sleep, read dark both sides
    const uint32_t room = utc + QUIET_S + SHOW_S - TREND_MIN * 60;
    if (riseAt_ < room) riseAt_ = room;
  }
  // Asleep for hours past a taper (~2 h at 1 A; a fall or a flat reading over less is a taper's too): the charge is over.
  bool rested(uint32_t gap, int dv, uint16_t mv) const {
    return gap >= fillTime() + FLOAT_S && (mv < HELD_MV || dv <= -STOP_MV);
  }
  // A dark wake after hours of rest, over the usual full: a cell that rests high, or a charger topping one up. So it is
  // learned only when the next such wake agrees; one at the usual full between them clears it. With the bolt on before
  // the sleep it must also have fallen: a top-up reads as the taper did, and at the same voltage every time.
  // The way back, for a battery swapped or a full learned wrong: two long sleeps begun with the bolt on that end near the
  // default, well under the full. Down to the default at most: a full cell floats tens of mV under its rest on the charger (FLOAT_MV).
  void restsAt(int dv, uint16_t mv) {
    if (level_) return;
    const bool over = overFull(mv);
    const bool under = charging_ && mv + ABOVE_MV <= base_ && base_ > FULL_DEFAULT_MV && mv + NEAR_MV >= FULL_DEFAULT_MV &&
                       mv <= FULL_DEFAULT_MV + FLAT_MV;
    if (!over && !under) { rest_ = 0; return; }
    if (over && !restsOver(dv, mv)) return;
    if (rest_ && mv <= rest_ + FLAT_MV && rest_ <= mv + FLAT_MV) base_ = full_ = learned_ = mv > FULL_DEFAULT_MV ? mv : FULL_DEFAULT_MV;
    rest_ = mv;
  }
  bool restsOver(int dv, uint16_t mv) const { return mv < HELD_MV && dv < RISE_MV / 2 && (!charging_ || dv <= -STOP_MV); }
  void plug(uint32_t utc, int lift) {
    setCharging(true, utc); full_ = base_; riseAt_ = utc; onlyRose_ = false;
    lift_ = (uint16_t)(lift < LIFT_MIN_MV ? LIFT_MIN_MV : lift > LIFT_MAX_MV ? LIFT_MAX_MV : lift);
  }
  // Charging from a long sleep's rise but not since seen rising: the cable came out before the wake. Once TREND_MIN
  // of points are in (a charging cell gains tens of mV in them), the bolt goes and the percent follows the voltage.
  void unplugged(uint32_t utc, int rise, bool above) {
    unsure_ = rise < RISE_MV && !above;   // only a rise a charge makes confirms it, not a noise's 10-15 mV
    if (noRise(rise, above)) { setCharging(false, utc); decided_ = false; }
  }
  static bool noRise(int rise, bool above) { return rise < RISE_MV / 2 && !above; }   // no charger, as far as it shows
  static uint8_t lower(uint32_t a, uint32_t b) { return (uint8_t)(a < b ? a : b); }
  static uint8_t higher(uint8_t a, uint8_t b) { return a > b ? a : b; }
  // The percent shown moves toward the target one step a minute, and only the way the charge can go: up while
  // charging, down otherwise. Charging, the target is the voltage less the charger's lift. Discharging, it is the highest
  // point of the last REST_MIN since the charge ended: a load sag (a game, the radio) pulls the voltage down for a while
  // and lets go, so only a fall that outlasts it counts. Until a jump, a trend or a wake has said which way the charge
  // goes (after a boot), it moves both ways, so a reading taken during the settle does not stick.
  static constexpr uint32_t STEP_S = 60;
  static constexpr int REST_MIN = 20;
  uint8_t target(uint16_t mv) const { return pct(mv > lift_ ? (uint16_t)(mv - lift_) : 0); }
  void show(uint32_t utc) {
    if (utc - shownAt_ < STEP_S) return;
    shownAt_ = utc;
    uint16_t top = last_;
    for (int k = 0; k < n_; k++) {
      const int i = (head_ + k) % POINTS;
      if (at_[i] >= since_ && utc - at_[i] <= (uint32_t)REST_MIN * 60 && mv_[i] > top) top = mv_[i];
    }
    const uint8_t want = charging_ ? target(last_) : pct(charge() ? last_ : top);   // a computer's USB: no lift
    if (want > shown_ && (charge() || !decided_ || climb_)) shown_++;
    else if (want < shown_ && !charge()) shown_--;
  }
  void setCharging(bool on, uint32_t utc) {
    if (on != charging_) { charging_ = on; since_ = utc; if (on) { lift_ = LIFT_MV; riseAt_ = utc; } }
    decided_ = true; climb_ = false; unsure_ = unsure_ && on;
  }
  // The newest point at least `mins` old, or -1.
  int pointAgo(uint32_t utc, int mins) const {
    int then = -1;
    for (int k = 0; k < n_; k++) {
      int i = (head_ + k) % POINTS;
      if (utc - at_[i] < (uint32_t)mins * 60) break;
      then = i;
    }
    return then;
  }
  // A charge or a discharge moves the voltage in both halves of TREND_MIN; a load step (the backlight dimming, a game
  // ending) moves it once and stays, so it counts in one half only and is not a trend. A charging cell never falls
  // STOP_MV, though: the charger finishing drops it once (4.2 V to ~4.1 V) and then it drifts mV an hour, so that step
  // ends the charge. A window across a brightness step (load()) decides nothing.
  static constexpr int STOP_MV = 30;
  void trend(uint32_t utc) {
    const bool above = overFull(last_);   // the charger's: no slow fall ends it, only its stop step
    int then = pointAgo(utc, TREND_MIN);
    if (then >= 0 && at_[then] <= loadAt_) then = -1;   // a backlight step in the window: one half only, not a trend
    const int mid = pointAgo(utc, TREND_MIN / 2);
    const int d1 = then < 0 ? 0 : (int)mv_[mid] - (int)mv_[then], d2 = then < 0 ? 0 : (int)last_ - (int)mv_[mid];
    const bool was = charging_;
    if (charging_ && stale(utc, above)) setCharging(false, utc);
    else if (unsure_ && then >= 0) unplugged(utc, d1 + d2, above);
    else decide(utc, d1, d2, above);
    if (was && !charging_ && then >= 0) stopped(utc, then);
  }
  // A charge's own clock, which steps and sleeps do not reset: kept awake in the dark, a board's backlight steps and
  // short sleeps can leave no TREND_MIN window to decide in. A rise of RISE_MV / 2 since the last step (or the wake),
  // in the last TREND_MIN, or the charger's voltage over the full, resets it; TREND_MIN without one and the bolt goes.
  bool stale(uint32_t utc, bool above) {
    int from = -1;
    for (int k = n_ - 1; k >= 0; k--) {   // the oldest point of the last TREND_MIN since the step
      const int i = (head_ + k) % POINTS;
      if (at_[i] <= loadAt_ || utc - at_[i] > (uint32_t)TREND_MIN * 60) break;
      from = i;
    }
    if (above || (from >= 0 && (int)last_ - (int)mv_[from] >= RISE_MV / 2)) riseAt_ = utc;
    return utc - riseAt_ >= (uint32_t)TREND_MIN * 60;
  }
  void decide(uint32_t utc, int d1, int d2, bool above) {
    if (d1 >= RISE_MV / 2 && d2 >= RISE_MV / 2) setCharging(true, utc);
    else if (!above && d1 <= -FALL_MV / 2 && d2 <= -FALL_MV / 2) { setCharging(false, utc); fromBoot_ = false; }
    else if (d1 + d2 <= -STOP_MV) setCharging(false, utc);   // or a game's load on the charger: fromBoot_ stays
    else if (above && (!decided_ || charging_ || held(utc))) setCharging(true, utc);
  }
  // Every point of TREND_MIN over any resting cell, with no backlight step in it: a charger, whatever was decided before.
  bool held(uint32_t utc) const {
    const int then = pointAgo(utc, TREND_MIN);
    if (restFrom_ || then < 0 || at_[then] <= loadAt_) return false;   // restFrom_: its stop just seen, this may be the full
    uint16_t low = last_;
    for (int k = 0; k < n_; k++) {
      const int i = (head_ + k) % POINTS;
      if (at_[i] >= at_[then] && mv_[i] < low) low = mv_[i];
    }
    return low >= HELD_MV;
  }
  // The charger finishing: a stop after a taper (no rise in the TREND_MIN before the window). One after a rise is an
  // unplug mid-charge, and a resting cell then is not full. A load step can stop a charge too, so 100 % waits for rest().
  void stopped(uint32_t utc, int then) {
    const int before = pointAgo(utc, 2 * TREND_MIN);
    if (before >= 0 && (int)mv_[then] - (int)mv_[before] <= RISE_MV / 4) restFrom_ = utc;
  }
  static constexpr int FLAT_MIN = 15, FLAT_MV = 12;
  void rest(uint32_t utc) {
    if (!restFrom_) return;
    if (charging_) { restFrom_ = 0; return; }
    if (utc - restFrom_ < (uint32_t)FLAT_MIN * 60) return;
    uint32_t sum = 0; int m = 0; uint16_t lo = 0xFFFF, hi = 0;
    for (int k = 0; k < n_; k++) {
      const int i = (head_ + k) % POINTS;
      if (at_[i] < restFrom_) continue;
      sum += mv_[i]; m++; lo = mv_[i] < lo ? mv_[i] : lo; hi = mv_[i] > hi ? mv_[i] : hi;
    }
    restFrom_ = 0;
    const uint16_t mean = m ? (uint16_t)(sum / m) : 0;
    if (m && hi - lo <= FLAT_MV && mean >= FULL_MIN_MV && mean <= FULL_MAX_MV) {
      base_ = full_ = learned_ = mean; shown_ = 100; onlyRose_ = fromBoot_ = false;
    }
  }
  uint8_t pct(uint16_t mv) const { return percent(mv, full_); }
  // Minutes to 0 % from a least-squares fit of percent over time, on the points since charging last ended.
  int16_t left() const {
    float sx = 0, sy = 0, sxx = 0, sxy = 0; int m = 0; uint32_t first = 0;   // float: the S3 has no double FPU
    for (int k = 0; k < n_; k++) {
      int i = (head_ + k) % POINTS;
      if (since_ && at_[i] < since_) continue;
      if (!m) first = at_[i];
      float x = (at_[i] - first) / 60.0f, y = pct(mv_[i]);
      sx += x; sy += y; sxx += x * x; sxy += x * y; m++;
    }
    if (m < 2 || (lastUtc_ - first) < (uint32_t)LEFT_MIN * 60) return -1;
    float rate = -(m * sxy - sx * sy) / (m * sxx - sx * sx);   // percent a minute, falling
    if (rate <= 0) return -1;
    float mins = shown_ / rate;   // from the percent on screen, so Admin's "80%, ~5 h left" agree
    return (int16_t)(mins > 30000 ? 30000 : mins < 1 ? 1 : mins);
  }

  uint32_t at_[POINTS] = {0};
  uint16_t mv_[POINTS] = {0};
  int head_ = 0, n_ = 0;
  uint16_t last_ = 0;
  uint8_t shown_ = 0, floor_ = 0;
  uint32_t shownAt_ = 0, skew_ = 0;   // skew_: the clock's corrections since boot (clockMoved), taken off every utc
  uint32_t lastUtc_ = 0, since_ = 0, loadAt_ = 0, riseAt_ = 0, restFrom_ = 0, settleUntil_ = 0, quietUntil_ = 0;
  uint16_t full_ = FULL_DEFAULT_MV, base_ = FULL_DEFAULT_MV;   // the full in use, and the learned one (NVS) under it
  uint16_t learned_ = 0, wakeMv_ = 0, darkMv_ = 0, rest_ = 0, lift_ = LIFT_MV;   // darkMv_: the last reading before it lit
  uint8_t level_ = 0;   // the backlight, as load() last had it
  bool brighter_ = false, stepPending_ = false;   // stepPending_: load() since the last reading
  bool charging_ = false, decided_ = false, powered_ = false, unsure_ = false, onlyRose_ = false;
  bool fromBoot_ = false;   // the shown percent is a boot's reading that looked LIFTED: no plug-in jump or fall since
  bool climb_ = false;      // cableOut() took the percent down: it may climb back
};

// The board's own scale for the voltage, and its resting full. The divider's resistors are +-1% (up to 2% on the ratio,
// ~80 mV at 4 V) and the ADC's eFuse curve adds its own error; a meter sets the scale (serial B<mV>), nothing guesses
// it. Persisted in NVS "sys"/"batcal" (4 bytes, append only). scale is in 1/10000: 10000 = the vendor's formula as is.
struct Calibration {
  uint16_t scale = 10000;
  uint8_t manual = 0;   // the scale came from a meter; 0: the vendor's formula
  uint8_t full = 0;     // the learned resting full, minus 4000 mV (Gauge::learned); 0 = not learned. Was a spare byte
  uint16_t fullMv() const { return full ? (uint16_t)(4000 + full) : 0; }
};
constexpr uint16_t SCALE_MIN = 9700, SCALE_MAX = 10300;   // +-3 %: past that the reading is broken, not off
inline uint16_t calibrated(uint16_t raw, uint16_t scale) { return (uint16_t)((uint32_t)raw * scale / 10000); }

}  // namespace battery
