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
constexpr uint16_t FULL_DEFAULT_MV = 4100, FULL_MIN_MV = 4050, FULL_MAX_MV = 4200;
inline uint8_t percent(uint16_t mv, uint16_t full) {
  const float p = percentF(mv) * 100.0f / percentF(full);
  return (uint8_t)(p > 100 ? 100 : p);
}

// After a boot or a wake the load settles (the radio joining, the screen coming up) and the voltage climbs back tens
// of mV: on 2026-11-28 a boot read 4012 mV, then 4079 two minutes later, and showed a bolt with the charger idle.
// For SETTLE_S after the first sample or a gap, the Gauge only takes the reading.
constexpr uint32_t SETTLE_S = 180;

// Fed a smoothed reading every few seconds with UTC seconds (millis() drifts through light sleep; the RTC does not).
// shortcut: thresholds guessed from the datasheets and one plug-in seen on the board; tune them from PostHog's battery events.
class Gauge {
 public:
  static constexpr int JUMP_MV = 60;          // a plug-in or unplug between two samples under GAP_S apart
  static constexpr uint32_t GAP_S = 60;       // longer (a sleep) is never a jump
  static constexpr int RISE_MV = 20, FALL_MV = 10;   // over TREND_MIN minutes: a slow charge, or a discharge
  static constexpr int TREND_MIN = 10;
  // A cell this far over its resting full is the charger's: it held 4.13-4.15 V for 20 min on 2026-11-28 while the
  // current tapered and the voltage drifted down 1-2 mV a minute, which read as a discharge before.
  static constexpr int ABOVE_MV = 25;
  static constexpr int LEFT_MIN = 20;         // minutes of steady fall before a time left
  static constexpr int POINTS = 60;           // one a minute: the last hour

  // A gap this long (a sleep, or the clock set) starts the points over: time left is for a board in use, and a fit
  // across hours of sleep reads hundreds of hours. A clock set back would mix two clocks.
  static constexpr uint32_t RESET_S = 600;
  void sample(uint32_t utc, uint16_t mv) {
    if (!last_ || utc < lastUtc_ || utc - lastUtc_ > RESET_S) {   // the cable may have come or gone meanwhile: ask again
      n_ = head_ = 0; since_ = 0; start_ = utc; charging_ = decided_ = false; restFrom_ = 0;
    }
    if (utc - start_ < SETTLE_S) { last_ = mv; lastUtc_ = utc; shown_ = pct(mv) > floor_ ? pct(mv) : floor_; shownAt_ = utc; return; }
    floor_ = 0;
    if (last_ && utc >= lastUtc_ && utc - lastUtc_ < GAP_S) {
      if (mv >= last_ + JUMP_MV) setCharging(true, utc);
      else if (mv + JUMP_MV <= last_) setCharging(false, utc);
    }
    last_ = mv; lastUtc_ = utc;
    show(utc);
    if (n_ && utc - at_[newest()] < 60) return;   // one point a minute
    at_[(head_ + n_) % POINTS] = utc; mv_[(head_ + n_) % POINTS] = mv;
    if (n_ < POINTS) n_++; else head_ = (head_ + 1) % POINTS;
    trend(utc);
    rest(utc);
  }

  // The percent shown before the board went off (the firmware keeps it in NVS). The cell barely moves while off, but a
  // boot's load sags the voltage for minutes: a board showing 85 % read 75 % right after its power switch on 2026-11-29.
  // Until the first settle ends the shown percent is at least this; a charge while off reads higher and wins. Then the
  // shown percent moves to the voltage's as after any settle, a step a minute.
  void seed(uint8_t pct) { shown_ = floor_ = pct > 100 ? 100 : pct; }

  // The resting full, learned or the default (Calibration::full).
  void full(uint16_t mv) { full_ = mv >= FULL_MIN_MV && mv <= FULL_MAX_MV ? mv : FULL_DEFAULT_MV; }
  uint16_t full() const { return full_; }
  // A new resting full, once, already in use: the charger ended a charge (the stop step after a taper, not a jump) and
  // the cell then stayed within FLAT_MV for FLAT_MIN. 0 otherwise. For the caller to keep (NVS).
  uint16_t learned() { const uint16_t v = learned_; learned_ = 0; return v; }

  // Power known for sure: a computer on the board's own USB port (board::usbHost()). The voltage can only guess at a
  // wall adapter, and a full cell on a computer's USB does not move at all (flat at 4.09 V on 2026-11-28).
  void powered(bool on) { powered_ = on; }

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
  bool charge() const { return charging_ || powered_; }
  // The percent shown moves toward the voltage's, one step a minute, and only the way the charge can go: up while
  // charging, down otherwise. The voltage itself jumps with the load and the cable (plugging in lifts it ~70 mV:
  // 75 % to 91 % on the board of 2026-11-28 with the cell near 80 %), which no real charge does. Discharging, the target
  // is the highest point of the last REST_MIN: a load sag (a game, the radio) pulls the voltage down for a while and
  // lets go, so only a fall that outlasts it counts. Until a jump or a trend has said which way the charge goes (after a
  // boot or a wake), it moves both ways, so a reading taken during the settle does not stick.
  static constexpr uint32_t STEP_S = 60;
  static constexpr int REST_MIN = 20;
  void show(uint32_t utc) {
    if (utc - shownAt_ < STEP_S) return;
    shownAt_ = utc;
    uint16_t top = last_;
    for (int k = 0; k < n_; k++) {
      const int i = (head_ + k) % POINTS;
      if (utc - at_[i] <= (uint32_t)REST_MIN * 60 && mv_[i] > top) top = mv_[i];
    }
    const uint8_t target = pct(charge() ? last_ : top);
    if (target > shown_ && (charge() || !decided_)) shown_++;
    else if (target < shown_ && !charge()) shown_--;
  }
  void setCharging(bool on, uint32_t utc) { if (on != charging_) { charging_ = on; since_ = utc; } decided_ = true; }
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
  // ends the charge (a brightness step while charging may too; the next rise brings the bolt back).
  static constexpr int STOP_MV = 30;
  void trend(uint32_t utc) {
    const bool above = last_ >= full_ + ABOVE_MV;   // the charger's: no slow fall ends it, only its stop step
    const int then = pointAgo(utc, TREND_MIN), mid = pointAgo(utc, TREND_MIN / 2);
    const int d1 = then < 0 ? 0 : (int)mv_[mid] - (int)mv_[then], d2 = then < 0 ? 0 : (int)last_ - (int)mv_[mid];
    const bool was = charging_;
    if (d1 >= RISE_MV / 2 && d2 >= RISE_MV / 2) setCharging(true, utc);
    else if ((!above && d1 <= -FALL_MV / 2 && d2 <= -FALL_MV / 2) || d1 + d2 <= -STOP_MV) setCharging(false, utc);
    else if (above && (!decided_ || charging_)) setCharging(true, utc);
    if (was && !charging_) stopped(utc, then);
  }
  // The charger finishing: a stop after a taper (no rise in the TREND_MIN before the window). One after a rise is an
  // unplug mid-charge, and a resting cell then is not full.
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
    if (m && hi - lo <= FLAT_MV && mean >= FULL_MIN_MV && mean <= FULL_MAX_MV) full_ = learned_ = mean;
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
  uint32_t shownAt_ = 0;
  uint32_t lastUtc_ = 0, since_ = 0, start_ = 0, restFrom_ = 0;
  uint16_t full_ = FULL_DEFAULT_MV, learned_ = 0;
  bool charging_ = false, decided_ = false, powered_ = false;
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
