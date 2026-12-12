// Rimshot is steered by tilting the board (a user decision of 2026-12-12): no finger on the glass moves the paddle.
// The read (filter, grip, axes, curve) is os/steer.h, shared by the tilt-steered games; the mapping and every number are here.
// Why these schemes and values: games/rimshot/AGENTS.md, "Tilt".
//
// Hand-held (a flat-ish neutral), POINT: the paddle slides to the low side of the rim, like a bead on a hoop. Tip the
// board toward where the ball is going and the paddle goes there; the more it is tipped, the faster (the curve), and it
// eases in on arrival, so it never overshoots. Level (inside the dead zone) it stays put. Both axes steer.
// In a wheel (an upright neutral), POSITION: the wheel's turn sets where the paddle is, GAIN times the turn, from the
// bottom of the rim at the neutral; a third of a turn each way reaches the top (the concept's "a third of a turn
// carries it all the way round"). Only roll steers; leaning the wheel back or forward does nothing.
// RATE (the turn or tip sets the paddle's speed round the rim) is kept for comparison: the host test plays all three
// with a modelled hand, and debugCmd "steer rate|point|position" switches for a board check.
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
  float tipNoise = 0.9f;     // degrees of tip that are tremor and sensor noise: a small tip's direction is less sure,
                             // so POINT holds within tipNoise / tip radians of where it is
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
  void setScheme(Scheme s) { scheme_ = s; }
  Scheme scheme() const { return scheme_ == BY_GRIP ? (grip_ == steer::WHEEL ? POSITION : POINT) : scheme_; }
  steer::Grip grip() const { return grip_; }
  float home() const { return PI_F / 2; }   // the bottom of the rim: where the paddle sits for a level wheel
  // A frame: the raw reading and its length; returns the paddle's new angle from where it is.
  float update(tilt::Grav raw, uint32_t dtMs, float pa, const Feel& f = FEEL) {
    filter_.add(raw, dtMs, f.smooth);
    if (!filter_.ready()) return pa;
    const tilt::Grav g = filter_.get();
    const float dt = dtMs / 1000.0f;
    switch (scheme()) {
      case POSITION: {
        const float want = home() + steer::roll(g, neutral_) * f.gain / steer::DEG;
        return approach(pa, want, {f.maxSpeed, f.ease, f.hold}, dt);
      }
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
  Scheme scheme_ = BY_GRIP;
};
}  // namespace rimshot
