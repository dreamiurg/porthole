// Converts raw touch samples into edges/taps/long-presses. Shared by firmware and host sim.
#pragma once
#include <stdint.h>
#include "ticks.h"

// Audit registry: every hit test the game performs is recorded so a checker can measure tap
// targets (size, spacing, overlap, distance from the round edge) without knowing the screens.
struct UiAudit {
  struct Rect { int16_t x, y, w, h; };
#ifdef ESP_PLATFORM   // only the host audits: on the board the table would sit unused in static internal RAM
  static constexpr bool enabled = false;
  static void add(int, int, int, int) {}
  static void hold(uint32_t) {}
#else
  static constexpr int MAX = 96;
  static inline Rect regions[MAX]; static inline int count = 0; static inline bool enabled = false;
  static void add(int x, int y, int w, int h) {
    if (!enabled || count >= MAX) return;
    for (int i = 0; i < count; i++) if (regions[i].x == x && regions[i].y == y && regions[i].w == w && regions[i].h == h) return;
    regions[count++] = {(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h};
  }
  // How long a finger has been on a ui::Hold this frame, -1: on none. So the touch sweep knows a held way out by itself.
  static inline int heldMs = -1;
  static void hold(uint32_t ms) { if (enabled && (int)ms > heldMs) heldMs = (int)ms; }
  static void reset() { count = 0; heldMs = -1; }
#endif
};

struct Input {
  bool down = false;        // finger currently on screen
  bool pressed = false;     // went down this frame
  bool released = false;    // lifted this frame
  // A press lifted with little movement, however long it was held (fires on release): a 5-7 year old often presses
  // 1-3 s, and a button that ignores that teaches them buttons are broken.
  bool tap = false;
  bool longPress = false;   // fires once when held >= 600ms
  bool longTap = false;     // with tap: this press already fired longPress; a target with its own long press skips it
  int x = 0, y = 0;         // current (or last) logical position
  int downX = 0, downY = 0; // where the press started
  int px = 0, py = 0;       // previous frame position (for drags)
  uint32_t heldMs = 0;
  // Gravity from the motion sensor (where things fall), milli-g, in screen terms: +x toward the right edge, +y toward
  // the bottom edge, +z out of the glass toward the viewer. Held upright: (0, 1000, 0); lying face up: (0, 0, -1000).
  // The host fills it every frame (firmware: board::readAccel; sim: its `tilt` command); InputTracker leaves it alone.
  int16_t gx = 0, gy = 0, gz = -1000;
  bool hit(int rx, int ry, int rw, int rh) const { UiAudit::add(rx, ry, rw, rh); return x >= rx && y >= ry && x < rx + rw && y < ry + rh; }
  bool tapIn(int rx, int ry, int rw, int rh) const { bool h = hit(rx, ry, rw, rh); return tap && h; }
  bool tapInCircle(int cx, int cy, int r) const { UiAudit::add(cx - r, cy - r, 2 * r, 2 * r); int dx = x - cx, dy = y - cy; return tap && dx * dx + dy * dy <= r * r; }
};

// Activity for the idle rules (the shell's play time, the firmware's dimming): a touch, or the board moved. A tilt game
// is played hands-off, so touch alone would call it idle. Moved = gravity turned more than MOVE_MG away from where it
// was at the last activity: sensor noise at rest is 10-20 mg and a hand holding still wobbles a few tens, while 200 mg
// is about a 12 degree tilt or any shake. The reference only moves on activity, so a board on a table never counts,
// and neither does drift far below 200 mg; a slow tilt counts once it adds up.
class ActivityTracker {
 public:
  static constexpr int MOVE_MG = 200;
  // A move counts once two readings in a row are both over MOVE_MG from the reference and within MOVE_MG of each
  // other, or three in a row are over it (a shake, each reading far from the last): one sensor spike (and its return)
  // is not a move (chaos findings, 2026-12-09). A finger counts at once, and so does the first reading: a shell just
  // started (a boot) has someone there.
  void step(const Input& in, bool touching, uint32_t ms) {   // touching: the raw finger (the firmware swallows some)
    const int16_t g[3] = {in.gx, in.gy, in.gz};
    far_ = near(g, ref_) ? 0 : far_ < 3 ? far_ + 1 : 3;   // readings in a row over MOVE_MG from the reference
    const bool moved = far_ == 3 || (far_ == 2 && near(g, last_));
    for (int i = 0; i < 3; i++) last_[i] = g[i];
    if (!touching && !moved && started_) return;
    for (int i = 0; i < 3; i++) ref_[i] = g[i];
    far_ = 0; started_ = true; lastMs_ = ms;
  }
  uint32_t idleMs(uint32_t ms) const { return ms - lastMs_; }
  void idleFor(uint32_t ms, uint32_t idle) { lastMs_ = ms - idle; }   // as if nothing happened for idle ms (wraps fine)
 private:
  static bool near(const int16_t a[3], const int16_t b[3]) {
    // 64-bit: an axis can differ by up to 65535, and three squares of that overflow an int.
    const int64_t dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return dx * dx + dy * dy + dz * dz <= MOVE_MG * MOVE_MG;
  }
  int16_t ref_[3] = {0, 0, -1000}, last_[3] = {0, 0, -1000};
  uint8_t far_ = 0;
  bool started_ = false;
  uint32_t lastMs_ = 0;
};

// The touch that wakes a dark screen is not input, and neither is one that starts within QUIET_MS after it: a 6-year-old
// double-taps black glass, and the second tap would open whatever row was under it (playtest-sleep.md, 2026-11-28).
// quiet() starts the same window by hand (the sleep hold on the top strip: a tap right after it would wake the board at once).
// Each swallowed touch restarts the window when it lifts, so hammering stays ignored until a pause.
class WakeGate {
 public:
  static constexpr uint32_t QUIET_MS = 450;
  bool pass(bool down, bool dark, uint32_t ms) {   // the finger as the game should see it
    if (down && (dark || quieting(ms))) swallow_ = true;
    else if (!down && swallow_) { swallow_ = false; quiet(ms); }
    return down && !swallow_;
  }
  void quiet(uint32_t ms) { until_ = ms + QUIET_MS; }
  bool quieting(uint32_t ms) const { return os::before(ms, until_); }
  bool wakes(bool down, uint32_t ms) const { return down && !quieting(ms); }   // lights a dark glass (not just after a sleep tap)
 private:
  bool swallow_ = false;
  uint32_t until_ = 0;
};

class InputTracker {
 public:
  static constexpr int TAP_PX = 8;   // logical px: a press that went further from where it began is no tap
  Input step(bool rawDown, int rx, int ry, uint32_t ms) {
    Input in = last_;
    in.pressed = in.released = in.tap = in.longPress = in.longTap = false;
    in.px = in.x; in.py = in.y;
    if (rawDown) { in.x = rx; in.y = ry; }
    if (rawDown && !in.down) { in.pressed = true; in.downX = rx; in.downY = ry; downMs_ = ms; longFired_ = false; moved_ = false; }
    if (rawDown) {
      in.heldMs = ms - downMs_;
      int dx = in.x - in.downX, dy = in.y - in.downY;
      if (dx * dx + dy * dy > TAP_PX * TAP_PX) moved_ = true;
      if (!longFired_ && in.heldMs >= 600 && !moved_) { in.longPress = true; longFired_ = true; }
    }
    if (!rawDown && in.down) {
      in.released = true;
      if (!moved_) { in.tap = true; in.longTap = longFired_; }
      in.heldMs = 0;
    }
    in.down = rawDown;
    last_ = in;
    return in;
  }
 private:
  Input last_;
  uint32_t downMs_ = 0;
  bool longFired_ = false, moved_ = false;
};
