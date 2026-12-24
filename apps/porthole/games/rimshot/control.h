// Rimshot is steered by tilting the board (a user decision of 2026-12-12): no finger on the glass moves the paddle.
// The read (filter, grip, axes, curve) is os/api/steer.h, shared by the tilt-steered games; the mapping and every number are here.
// Why these schemes and values: games/rimshot/AGENTS.md, "Tilt".
//
// Both grips steer by position. Drop the right edge to move right, return to level for centre.
// POINT (tip toward a spot) and RATE remain available for comparison in the host tests and debugger.
#pragma once
#include <math.h>
#include <stdint.h>
#include "steer.h"
#include "tune.h"

namespace rimshot {
enum Scheme : uint8_t { BY_GRIP, POINT, POSITION, RATE };
struct Feel {
  steer::Smooth smooth{};    // the filter's: steer.h's starting values
  float dead = 3;            // degrees tipped (hand) or turned (wheel, rate only) that do nothing
  float full = 16;           // degrees at which the paddle reaches its top speed (hand)
  float expo = 0.35f;        // gentle near level, quick near full
  float maxSpeed = 13;       // rad/s round the rim at full tip: half a turn in a quarter second, as quick as the wheel
  float ease = 28;           // 1/s: the paddle closes this share of the gap a second as it arrives (no overshoot)
  float hold = 2;            // degrees round the rim the paddle ignores: tremor times the wheel's gain stays still
  float handHold = 3.5f;     // higher hand gain amplifies tremor on a shallow tilt
  float tipNoise = 0.9f;     // degrees of tip that are tremor and sensor noise: a small tip's direction is less sure,
                             // so POINT holds within tipNoise / tip radians of where it is
  float centre = 1.5f;       // neutral slack in degrees of physical tilt
  float follow = 13;         // position response per second, independent of the frame rate
  float startSpeed = 7;      // rad/s on the first two waves
  float handGain = 6;        // hand: a 32 degree tip reaches the top on an open circle
  float gain = 3;            // wheel: the paddle turns this many times as far as the wheel
  float wheelFull = 30;      // wheel, rate only: degrees for top speed
  int wheelMg = 866;         // a wheel is held at least 60 deg upright: a hand-held board tipped well toward the player
                             // (45 deg is common) still plays hand-held (a playtest finding)
};
inline constexpr Feel FEEL{};

class Steering {
 public:
  void calibrate(tilt::Grav neutral, const Feel& f = FEEL) { calibrate(neutral, steer::grip(neutral, f.wheelMg)); }
  void calibrate(tilt::Grav neutral, steer::Grip g) { neutral_ = neutral; grip_ = g; filter_.reset(); }   // the grip shown
  void setWave(uint8_t wave) { wave_ = wave; }
  void setScheme(Scheme s) { scheme_ = s; }
  Scheme scheme() const { return scheme_ == BY_GRIP ? POSITION : scheme_; }
  steer::Grip grip() const { return grip_; }
  float home() const { return HOME_ANGLE; }   // the bottom of the rim: where the paddle sits for a level wheel
  // A frame: the raw reading and its length; returns the paddle's new angle from where it is.
  float update(tilt::Grav raw, uint32_t dtMs, float pa, const Feel& f = FEEL) {
    filter_.add(raw, dtMs, f.smooth);
    if (!filter_.ready()) return pa;
    const tilt::Grav g = filter_.get();
    const float dt = dtMs / 1000.0f;
    switch (scheme()) {
      case POSITION: return position(g, pa, dt, f);
      case RATE: {
        const float turn = grip_ == steer::WHEEL ? steer::curve(steer::roll(g, neutral_), f.dead, f.wheelFull, f.expo)
                                                 : steer::curve(steer::hand(g, neutral_).x, f.dead, f.full, f.expo);
        return wrap(pa + turn * f.maxSpeed * dt);
      }
      default: {   // POINT
        const steer::Tip t = steer::hand(g, neutral_);
        const float m = sqrtf(t.x * t.x + t.y * t.y), pull = steer::curve(m, f.dead, f.full, f.expo);
        if (pull <= 0) return pa;
        return approach(pa, atan2f(t.y, t.x), {pull * f.maxSpeed, f.ease, fmaxf(f.hold, f.tipNoise / m * steer::DEG)}, dt);
      }
    }
  }

 private:
  float position(tilt::Grav g, float pa, float dt, const Feel& f) const {
    const bool wheel = grip_ == steer::WHEEL;
    const float turn = wheel ? steer::roll(g, neutral_) : steer::hand(g, neutral_).x;
    const float gain = wheel ? f.gain : f.handGain;
    const float target = -copysignf(fmaxf(0, fabsf(turn) - f.centre), turn) * gain / steer::DEG;
    // Move along the open arc, even when crossing the guard would be shorter. Keep the
    // two ends distinguishable when the paddle can cover the very top from either side.
    const float limit = travel(wave_);
    const float offset = wrap(pa - home());
    const float gap = std::clamp(target, -limit, limit) - offset;
    const float rate = wave_ <= 2 ? f.startSpeed : f.maxSpeed;
    const float step = fminf(rate * dt, fabsf(gap) * (1 - expf(-f.follow * dt)));
    return fabsf(gap) < (wheel ? f.hold : f.handHold) / steer::DEG ? pa : wrap(pa + copysignf(step, gap));
  }
  // Toward `want` the short way round, at most `speed` rad/s and at most `ease` of the gap a second; a gap under
  // `hold` degrees is left alone.
  struct Move { float speed, ease, hold; };
  static float approach(float pa, float want, Move m, float dt) {
    const float d = wrap(want - pa), most = fminf(m.speed, fabsf(d) * m.ease) * dt;
    if (fabsf(d) < m.hold / steer::DEG) return pa;
    return wrap(pa + (fabsf(d) <= most ? d : copysignf(most, d)));
  }
  steer::Filter filter_;
  tilt::Grav neutral_ = {0, 0, -1000};
  steer::Grip grip_ = steer::HAND;
  uint8_t wave_ = 1;
  Scheme scheme_ = BY_GRIP;
};
}  // namespace rimshot
