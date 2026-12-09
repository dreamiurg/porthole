// A bad motion sensor, seeded and replayable (host/chaos.h's Rng and sweep): what a QMI8658 on a kid's board can hand
// Input::gx/gy/gz instead of the true gravity. Gaussian noise, a bias that drifts slowly, single-sample spikes,
// bumps that saturate the +-4 g range, a reading that freezes (a stuck I2C read: the firmware keeps the last good
// value), and stretches of a magnitude no hand holds (a fall, a throw, a glitch). Every draw comes from the seed.
// Test-only, host-only.
#pragma once
#include <stdint.h>
#include "host/chaos.h"
#include "ticks.h"
#include "tilt.h"

namespace chaos {

// One sensor's faults. Noise and drift are what every real board has; the rest are faults.
struct Imu {
  const char* name;
  int sigma;                  // mg of Gaussian noise a sample, each axis
  int drift;                  // the bias wanders up to this many mg from zero, each axis, about 1 mg a second
  int spike;                  // per mille of samples with one axis thrown 400..4000 mg off
  int bump, bumpMin, bumpMax; // per mille per second a bump starts, saturating for this many ms
  int freeze, frozeMin, frozeMax;   // per mille per second the reading freezes for this many ms
  int odd, oddMin, oddMax;    // per mille per second the magnitude goes implausible (x0.2..0.7 or x1.3..2.5) this long
};

// The rooms. `table` to `drift` are an ordinary board: nothing in them may move a game, keep a board awake or stop a
// calibration (calm()). The rest have faults, and the outcomes they can excuse are counted.
constexpr Imu IMUS[] = {
    // name    sigma drift spike bump min  max  freeze min  max   odd min  max
    {"clean",     0,   0,   0,    0,   0,   0,    0,    0,    0,   0,  0,   0},
    {"table",     2,   5,   0,    0,   0,   0,    0,    0,    0,   0,  0,   0},
    {"hand",      8,  10,   0,    0,   0,   0,    0,    0,    0,   0,  0,   0},
    {"drift",     4,  40,   0,    0,   0,   0,    0,    0,    0,   0,  0,   0},
    {"spiky",     4,  10,   5,    0,   0,   0,    0,    0,    0,   0,  0,   0},
    {"bumps",     4,  10,   0,   30,  40, 400,    0,    0,    0,   0,  0,   0},
    {"frozen",    4,  10,   0,    0,   0,   0,   30,  300, 4000,   0,  0,   0},
    {"odd",       4,  10,   0,    0,   0,   0,    0,    0,    0,  30, 50, 900},
    {"hostile",  12,  40,  20,   50,  40, 600,   40,  300, 6000,  50, 50, 1500},
};
inline bool calm(const Imu& f) { return !f.spike && !f.bump && !f.freeze && !f.odd; }
// Whether a counted outcome fails this room: always in a calm one, where nothing excuses it, and with --strict.
inline bool hard(const Imu& f) { return strict() || calm(f); }

// What the sensor did, and the outcomes a test counts rather than fails (see hard()). All uint64_t (the sweep adds
// a child's to the total word by word).
struct ImuStats {
  uint64_t samples = 0, spikes = 0, bumps = 0, freezes = 0, odds = 0;
  uint64_t pauses = 0, twitches = 0, awake = 0, dark = 0, calMisses = 0, skews = 0, misses = 0;
};
inline void report(const ImuStats& s) {
  auto u = [](uint64_t v) { return (unsigned long long)v; };
  printf("; %llu samples: %llu spikes, %llu bumps, %llu freezes, %llu odd stretches; outcomes: %llu race pauses, "
         "%llu twitches of a still hand, %llu still boards kept awake, %llu carried boards gone dark, %llu calibrations "
         "missed, %llu skewed, %llu levels missed\n", u(s.samples), u(s.spikes), u(s.bumps), u(s.freezes), u(s.odds),
         u(s.pauses), u(s.twitches), u(s.awake), u(s.dark), u(s.calMisses), u(s.skews), u(s.misses));
}

// Rounded Gaussian, sigma 1155 (four uniforms of +-1000): integer only, the same on every compiler.
inline int gauss(Rng& r, int sigma) {
  if (!sigma) return 0;
  int n = 0;
  for (int i = 0; i < 4; i++) n += (int)r.below(2001) - 1000;
  return (int)((int64_t)n * sigma / 1155);
}
inline int16_t sat(int v) { return (int16_t)(v > 4000 ? 4000 : v < -4000 ? -4000 : v); }   // the +-4 g full scale

// The sensor: read() takes the true gravity at the room's clock (ms, any steps) and gives what Input would get.
class Sensor {
 public:
  Sensor(const Imu& f, uint64_t seed, ImuStats& st) : f_(f), rng_(seed), st_(st) {}
  tilt::Grav read(tilt::Grav truth, uint32_t ms) {
    const uint32_t step = started_ ? ms - now_ : 0;
    now_ = ms; started_ = true;
    wander(step);
    schedule(step);
    st_.samples++;
    countLong();
    if (before(frozeUntil_)) return last_;
    int g[3] = {truth.x + bias_[0], truth.y + bias_[1], truth.z + bias_[2]};
    if (before(oddUntil_)) for (int& v : g) v = v * oddScale_ / 100;
    if (before(bumpUntil_)) for (int& v : g) v += (rng_.pct(50) ? 1 : -1) * (int)rng_.range(1500, 6000);
    for (int& v : g) v += gauss(rng_, f_.sigma);
    if (f_.spike && rng_.permille(f_.spike)) {
      g[rng_.below(3)] += (rng_.pct(50) ? 1 : -1) * (int)rng_.range(400, 4000);
      st_.spikes++;
    }
    last_ = {sat(g[0]), sat(g[1]), sat(g[2])};
    return last_;
  }
  // The reading a perfect chip would give with this bias: what a calibration is right to settle on.
  tilt::Grav biased(tilt::Grav t) const { return {t.x + bias_[0], t.y + bias_[1], t.z + bias_[2]}; }
  bool faulty() const { return before(frozeUntil_) || before(oddUntil_) || before(bumpUntil_); }
  // Faults so far that may rightly stop a race (implausible for Rally's GRIP_LOST_MS, 300 ms, which frames of up to
  // 50 ms see as two frames longer): a run of bumps and odd stretches, back to back, of 200 ms or more, or any freeze
  // (it can hold an implausible reading).
  uint32_t excuses() const { return longs_ + freezes_; }

 private:
  Imu f_;
  Rng rng_;
  ImuStats& st_;
  uint32_t now_ = 0, bumpUntil_ = 0, frozeUntil_ = 0, oddUntil_ = 0, drifted_ = 0, longs_ = 0, freezes_ = 0, runFrom_ = 0;
  int bias_[3] = {0, 0, 0}, oddScale_ = 100;
  bool started_ = false, counted_ = false;
  tilt::Grav last_ = {0, 0, -1000};

  bool before(uint32_t until) const { return os::before(now_, until); }
  void countLong() {   // one excuse per run of implausible faults once it has lasted 200 ms
    if (!before(bumpUntil_) && !before(oddUntil_)) { runFrom_ = now_; counted_ = false; return; }
    if (!counted_ && now_ - runFrom_ >= 200) { longs_++; counted_ = true; }
  }
  void wander(uint32_t step) {   // a random walk, a step of +-1 mg per axis every second, kept within +-drift
    if (!f_.drift) return;
    for (drifted_ += step; drifted_ >= 1000; drifted_ -= 1000)
      for (int& b : bias_) {
        b += rng_.pct(50) ? 1 : -1;
        if (b > f_.drift) b = f_.drift;
        if (b < -f_.drift) b = -f_.drift;
      }
  }
  bool starts(int perMilleSec, uint32_t step) { return perMilleSec && rng_.below(1000000) < (uint32_t)perMilleSec * step; }
  void schedule(uint32_t step) {   // faults start at random, per mille per second, one of each kind at a time
    if (!step) return;
    if (!before(bumpUntil_) && !before(oddUntil_) && starts(f_.bump, step)) {
      const uint32_t len = rng_.range((uint32_t)f_.bumpMin, (uint32_t)f_.bumpMax);
      bumpUntil_ = now_ + len;
      st_.bumps++;
    }
    if (!before(oddUntil_) && !before(bumpUntil_) && starts(f_.odd, step)) {
      const uint32_t len = rng_.range((uint32_t)f_.oddMin, (uint32_t)f_.oddMax);
      oddUntil_ = now_ + len;
      oddScale_ = rng_.pct(50) ? (int)rng_.range(20, 70) : (int)rng_.range(130, 250);
      st_.odds++;
    }
    if (!before(frozeUntil_) && starts(f_.freeze, step)) {
      frozeUntil_ = now_ + rng_.range((uint32_t)f_.frozeMin, (uint32_t)f_.frozeMax);
      freezes_++;
      st_.freezes++;
    }
  }
};

}  // namespace chaos
