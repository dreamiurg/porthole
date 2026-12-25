// An analog stick's two voltages into -FULL..FULL with 0 at rest. No Arduino: apps/porthole/host/test_handheld.cpp tests it.
#pragma once
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include "../../../apps/porthole/firmware/handheld_protocol.h"

namespace handheld {
// One axis, in mV. Its centre is where it rests after power-on: SETTLE readings in a row that agree. A thumb already on
// the stick can fool that, so REST readings in a row that agree somewhere else (over 2 s; a thumb wobbles) move it. Its
// reach is learned as the stick moves. The same reach serves both ways, the smaller of the two, because the ESP32-C3's
// converter tops out near 2.5 V, so on a 3.3 V stick one side reads less than the other.
class Axis {
 public:
  static constexpr int SETTLE = 16, REST = 1000, AGREE_MV = 30;
  static constexpr int REST_LOW_MV = 800, REST_HIGH_MV = 2000;   // a stick held all the way over is not a centre
  static constexpr int REACH_MV = 750;                           // until both ends have been seen
  bool ready() const { return centre_ > 0; }
  float read(int mv) {   // -1..1, 0 until the centre is known
    settle(mv);
    if (!ready()) return 0;
    low_ = std::max(low_, centre_ - mv);
    high_ = std::max(high_, mv - centre_);
    return std::clamp((float)(mv - centre_) / (float)std::max(REACH_MV, std::min(low_, high_)), -1.0f, 1.0f);
  }

 private:
  void settle(int mv) {
    const bool rest = mv >= REST_LOW_MV && mv <= REST_HIGH_MV;
    if (!rest || (n_ && abs(mv - first_) > AGREE_MV)) n_ = sum_ = 0;
    if (!rest) return;
    if (!n_) first_ = mv;
    sum_ += mv; n_++;
    if (n_ != REST && (ready() || n_ != SETTLE)) return;
    const int at = sum_ / n_;
    if (abs(at - centre_) > AGREE_MV) { centre_ = at; low_ = high_ = 0; }
    n_ = sum_ = 0;
  }
  int n_ = 0, sum_ = 0, first_ = 0, centre_ = 0, low_ = 0, high_ = 0;
};

// Both axes with a round dead zone, so a slow diagonal is not pulled onto an axis, and a round edge.
constexpr float DEAD = 0.12f;
inline void shape(float x, float y, Sample& s) {
  const float m = sqrtf(x * x + y * y);
  const float k = m <= DEAD ? 0 : std::min(1.0f, (m - DEAD) / (1 - DEAD)) / m * FULL;
  s.x = (int8_t)lroundf(x * k); s.y = (int8_t)lroundf(y * k);
}
}  // namespace handheld
