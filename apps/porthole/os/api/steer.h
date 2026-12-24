// Steering by tilt, shared by the games steered by tilting the board (Rimshot, Tangle): one filter for the
// accelerometer, the grip a round was calibrated in, the two axes a hand can steer with, and one response curve. What
// a steer then does (a paddle's place, a trail's turn) and every tunable stay in the game. Built on os/api/tilt.h; Rally's
// wheel (games/racing/controls.h) is the precedent for the roll math. Header-only; host/test_steer.cpp checks it.
#pragma once
#include <math.h>
#include <stdint.h>
#include <algorithm>
#include "tilt.h"

namespace steer {
constexpr float DEG = 180 / 3.14159265f;

inline bool plausible(tilt::Grav g) {   // about 1 g: not a jolt, a shake or a dead sensor
  const int64_t m = (int64_t)g.x * g.x + (int64_t)g.y * g.y + (int64_t)g.z * g.z;
  return m >= 800 * 800 && m <= 1200 * 1200;
}
// Held up like a wheel: a calibration a wheel game (Rally, Star Fighter, the how-to card's upright pose) accepts.
inline bool upright(tilt::Grav g) {
  return plausible(g) && g.y >= 400 && (int64_t)g.x * g.x + (int64_t)g.y * g.y >= 650 * 650;
}

// How much the filter smooths: a One Euro filter (Casiez, Roussel, Vogel 2012) per axis, its cutoff minHz while
// the board is still (tremor and noise gone) rising by beta Hz for each mg/s the reading moves (a quick turn comes
// through with little lag); dHz smooths the speed it reads.
struct Smooth { float minHz = 1.5f, beta = 0.006f, dHz = 5; };

// The accelerometer as a steer reads it: each axis the median of its last three readings, so one spike (and its
// return) never reaches the game, at the cost of one frame; then the Smooth. An implausible reading (a bump past
// 1.2 g, a frozen 0) is not fed at all: the filter holds its last value. The only filter the steered games use.
class Filter {
 public:
  void reset() { n_ = 0; set_ = false; }
  void add(tilt::Grav g, uint32_t dtMs, const Smooth& sm = {}) {
    if (!plausible(g)) return;
    last_[n_ % 3] = g; n_++;
    const tilt::Grav m = n_ < 3 ? g : median3(last_[0], last_[1], last_[2]);
    const float v[3] = {(float)m.x, (float)m.y, (float)m.z};
    if (!set_ || !dtMs) { for (int i = 0; i < 3; i++) { s_[i] = v[i]; d_[i] = 0; } set_ = true; return; }
    const float dt = dtMs / 1000.0f;
    float speed2 = 0;
    for (int i = 0; i < 3; i++) {
      d_[i] += ((v[i] - s_[i]) / dt - d_[i]) * alpha(sm.dHz, dt);
      speed2 += d_[i] * d_[i];
    }
    const float a = alpha(sm.minHz + sm.beta * sqrtf(speed2), dt);
    for (int i = 0; i < 3; i++) s_[i] += (v[i] - s_[i]) * a;
  }
  bool ready() const { return set_; }
  tilt::Grav get() const { return {(int)lroundf(s_[0]), (int)lroundf(s_[1]), (int)lroundf(s_[2])}; }

 private:
  static float alpha(float hz, float dt) { const float tau = 1 / (2 * 3.14159265f * hz); return dt / (dt + tau); }
  static int mid(int a, int b, int c) { return std::max(std::min(a, b), std::min(std::max(a, b), c)); }
  static tilt::Grav median3(tilt::Grav a, tilt::Grav b, tilt::Grav c) { return {mid(a.x, b.x, c.x), mid(a.y, b.y, c.y), mid(a.z, b.z, c.z)}; }
  tilt::Grav last_[3] = {};
  uint32_t n_ = 0;
  float s_[3] = {0, 0, -1000}, d_[3] = {0, 0, 0};
  bool set_ = false;
};

// How the board was held when the round was calibrated. Wheel: upright (in a steering wheel or held up like one),
// screen-plane gravity of `wheelMg` or more (650 by default, as Rally's upright(); a game may ask for more upright);
// it steers by turning about the screen's normal (roll). Hand: anything flatter; it steers by tipping the board on both
// axes (roll and pitch).
enum Grip : uint8_t { HAND, WHEEL };
inline Grip grip(tilt::Grav neutral, int wheelMg = 650) {
  return (int64_t)neutral.x * neutral.x + (int64_t)neutral.y * neutral.y >= (int64_t)wheelMg * wheelMg ? WHEEL : HAND;
}

// Degrees the board has turned in the screen's plane since the neutral, + clockwise as the player sees the glass
// (the right edge drops). The wheel's axis. 0 for a reading with no screen-plane gravity to compare.
inline float roll(tilt::Grav g, tilt::Grav neutral) {
  const float cross = (float)g.x * neutral.y - (float)g.y * neutral.x, dot = (float)g.x * neutral.x + (float)g.y * neutral.y;
  if (fabsf(cross) < 1 && fabsf(dot) < 1) return 0;
  return atan2f(cross, dot) * DEG;
}

// Hand-held: how far the board is tipped from the neutral, in degrees on each axis (+x the right edge down, +y the
// bottom edge down, as tilt::from), from any grip.
struct Tip { float x, y; };
inline Tip hand(tilt::Grav g, tilt::Grav neutral) {
  const tilt::Vec v = tilt::from(g, neutral);
  const float n = sqrtf((float)g.x * g.x + (float)g.y * g.y + (float)g.z * g.z);
  if (n < 1) return {0, 0};
  return {asinf(std::clamp(v.x / n, -1.0f, 1.0f)) * DEG, asinf(std::clamp(v.y / n, -1.0f, 1.0f)) * DEG};
}

// Starting values for curve(), for a game to document its own against: a 2 degree dead zone (tremor and sensor
// noise stay under it once filtered), full at 25 degrees (a comfortable wrist, half of what a wrist gives each way),
// and expo 0.4 (fine near centre, quick near full).
constexpr float DEAD_DEG = 2, FULL_DEG = 25, EXPO = 0.4f;

// A response curve: 0 inside the dead zone, then up to 1 at `full` degrees and held there, signed like the input.
// expo 0 is a straight line; toward 1 it is flatter near the dead zone (fine control) and steeper near full.
inline float curve(float deg, float dead, float full, float expo) {
  const float a = (fabsf(deg) - dead) / (full - dead);
  if (a <= 0) return 0;
  const float t = a >= 1 ? 1 : a;
  return copysignf((1 - expo) * t + expo * t * t * t, deg);
}

// A game's whole tilt feel in one place, so it can be tuned live (Tangle's Lab) and shared by the games steered by tilt:
// the curve's dead zone, full tilt and expo (degrees), and the Smooth's cutoff while still and how fast it opens.
struct Feel {
  float dead = DEAD_DEG, full = FULL_DEG, expo = EXPO, minHz = 1.5f, beta = 0.006f;
  Smooth smooth() const { return {minHz, beta}; }
};
inline float curve(float deg, const Feel& f) { return curve(deg, f.dead, f.full, f.expo); }

// The neutral, calibrated at the start of a round: the board held still (every reading in tilt::Steady's window agrees)
// for HOLD_MS. progress() is 0..1 for a "hold still" ring; a move starts it over; reset() re-arms it for the next round.
class Neutral {
 public:
  static constexpr uint32_t HOLD_MS = 300;
  void reset() { steady_ = {}; heldMs_ = 0; lastMs_ = 0; started_ = false; }
  void add(tilt::Grav g, uint32_t ms) {
    const uint32_t dt = started_ ? ms - lastMs_ : 0;
    lastMs_ = ms; started_ = true;
    steady_.add(g.x, g.y, g.z, ms);
    tilt::Grav n;
    heldMs_ = steady_.get(ms, &n) ? std::min(HOLD_MS, heldMs_ + dt) : 0;
  }
  float progress() const { return (float)heldMs_ / HOLD_MS; }
  bool get(tilt::Grav* neutral) const { return heldMs_ >= HOLD_MS && steady_.get(lastMs_, neutral); }

 private:
  tilt::Steady steady_;
  uint32_t heldMs_ = 0, lastMs_ = 0;
  bool started_ = false;
};
}  // namespace steer
