// Laid face down: the board's own way to sleep (a user decision of 2026-12-21). Lying screen-down, still and untouched
// for HOLD_MS asks for the same sleep as the top strip's hold (shell/sysmenu.cpp); Settings > Device 3/3 turns it off.
// Face down is gravity out of the back of the glass: +z (os/api/input.h's frame; face up is (0, 0, -1000)), as in tilt.h.
// Still is stricter than the activity tracker's 200 mg: every reading within AGREE_MG of the first, so a board held
// overhead by a kid lying on their back (Marble Kick's grip, games/marble-kick/AGENTS.md), whose hands wobble more than
// that over two seconds, does not count. One reading off (a sensor spike) is forgiven; two in a row start it over.
// Header-only; host/test_facedown.cpp checks it.
#pragma once
#include <stdint.h>
#include "input.h"

class FaceDown {
 public:
  static constexpr int DOWN_MG = 900, AGREE_MG = 40;
  static constexpr uint32_t HOLD_MS = 2000;
  // True once, on the frame the board has lain face down and still for HOLD_MS; then not again until it is moved,
  // touched or reset() (a wake).
  bool step(const Input& in, uint32_t ms) {
    const int16_t g[3] = {in.gx, in.gy, in.gz};
    if (in.down) { reset(); return false; }
    if (!lying_) { if (in.gz >= DOWN_MG) start(g, ms); return false; }
    if (in.gz < DOWN_MG || !near(g, ref_)) {
      if (!off_) { off_ = true; return false; }   // one spike: forgiven
      reset();
      if (in.gz >= DOWN_MG) start(g, ms);         // laid down again, somewhere new
      return false;
    }
    off_ = false;
    if (fired_ || ms - since_ < HOLD_MS) return false;
    fired_ = true;
    return true;
  }
  void reset() { lying_ = off_ = fired_ = false; }

 private:
  void start(const int16_t g[3], uint32_t ms) {
    for (int i = 0; i < 3; i++) ref_[i] = g[i];
    since_ = ms; lying_ = true; off_ = fired_ = false;
  }
  static bool near(const int16_t a[3], const int16_t b[3]) {
    const int64_t dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return dx * dx + dy * dy + dz * dz <= AGREE_MG * AGREE_MG;
  }
  int16_t ref_[3] = {};
  uint32_t since_ = 0;
  bool lying_ = false, off_ = false, fired_ = false;
};
