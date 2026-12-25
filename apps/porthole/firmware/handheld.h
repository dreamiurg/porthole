// The handheld controller (accessories/handheld at the repo root): a stick and two buttons on the puck's I2C socket.
// The stick reaches games as tilt, added to the board's own, so every tilt game plays with it unchanged. The buttons go
// no further than serial "pad". No Arduino here: host/test_handheld.cpp runs it against a simulated controller.
#pragma once
#include <math.h>
#include <stdint.h>
#include "handheld_protocol.h"
#include "tilt.h"
#include "ticks.h"

namespace handheld {
enum Bus : uint8_t { OK, NOBODY, STUCK };   // answered; no answer; the transfer failed or timed out

// Finds the controller and reads it once a frame. It shares its wires with the touch screen and hangs on a magnetic
// connector, so it may vanish at any moment: LOST failed reads in a row and it is gone, the stick centred, and the bus
// is left alone but for one probe every PROBE_MS. `Wires` has Bus probe(), Bus read(uint8_t*) and void recover().
class Link {
 public:
  static constexpr uint32_t PROBE_MS = 3000;
  static constexpr int LOST = 3;
  template <class Wires> void step(Wires& w, uint32_t ms) {
    if (!here_) {
      if (os::before(ms, next_)) return;
      next_ = ms + PROBE_MS;
      const Bus b = w.probe();
      if (b == STUCK) w.recover();
      if (b != OK) return;
      here_ = true; missed_ = 0;
    }
    uint8_t f[FRAME] = {};
    const Bus b = w.read(f);
    if (b == OK && unpack(f, now_)) { missed_ = 0; reads_++; return; }
    misses_++;
    if (b != OK) w.recover();   // it may have left mid-byte, holding a line down
    if (++missed_ < LOST) return;   // one bad read is not a lost controller: the stick holds
    here_ = false; now_ = Sample{}; next_ = ms + PROBE_MS;
  }
  bool here() const { return here_; }
  const Sample& now() const { return now_; }
  uint32_t reads() const { return reads_; }
  uint32_t misses() const { return misses_; }

 private:
  Sample now_;
  uint32_t next_ = 0, reads_ = 0, misses_ = 0;
  int missed_ = 0;
  bool here_ = false;
};

// Games take their middle from gravity as they open, and the stick is part of it by then: one held through the opening
// would become the middle. So after `game` changes (null: none is up) the stick counts only once it has been at rest.
class Rest {
 public:
  Sample pass(Sample s, const void* game) {
    if (game != game_) { game_ = game; wait_ = true; }
    if (!s.x && !s.y) wait_ = false;
    if (wait_) s.x = s.y = 0;
    return s;
  }

 private:
  const void* game_ = nullptr;
  bool wait_ = true;
};

// The stick all the way over, in degrees of tilt: past full lock in Rally (20) and Tangle (22), far past Tilt FC's dead
// zone (5), and not so far that pushing it up lays a leaned-back board flat, which stops a race. Rimshot's paddle goes
// where the tilt is, so there the stick alone reaches only part of the rim and the board must be tipped too.
constexpr float FULL_DEG = 25;

// Gravity as if the board were also tipped the way the stick points: tilt::from(result, g) is the stick's tilt. Added
// to the real tilt, not instead of it: nothing jumps as the stick leaves or returns to the middle, and leaning into a
// turn still helps. At rest g comes back untouched.
inline tilt::Grav tipped(tilt::Grav g, const Sample& s) {
  const float push = sqrtf((float)s.x * s.x + (float)s.y * s.y);
  const float mag = sqrtf((float)g.x * g.x + (float)g.y * g.y + (float)g.z * g.z);
  if (push < 1 || mag < 1) return g;
  const float a = fminf(push / FULL, 1) * FULL_DEG * 3.14159265f / 180, k = sinf(a) / push;
  const float fx = s.x * k, fy = s.y * k, fz = -cosf(a);   // the tilt as it reads lying flat
  const float ax = g.x / mag, ay = g.y / mag, az = g.z / mag;
  const auto mg = [mag](float v) { return (int)lroundf(v * mag); };
  if (az > 0.9999f) return {mg(fx), mg(-fy), mg(-fz)};   // face down: half a turn about x, as tilt::from
  // tilt::from's rotation (g to face up) the other way round.
  const float vx = -ay, vy = ax, r = 1 / (1 - az);
  const float cx = vy * fz, cy = -vx * fz, cz = vx * fy - vy * fx;
  return {mg(fx - cx + vy * cz * r), mg(fy - cy - vx * cz * r), mg(fz - cz + (vx * cy - vy * cx) * r)};
}
}  // namespace handheld
