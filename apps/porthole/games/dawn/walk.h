#pragma once
#include <algorithm>
#include "tilt.h"
#include "world.h"

namespace dawn {
using Point = tilt::Vec;
constexpr Point CENTER = {80, 83};
constexpr float RADIUS = 48;
constexpr int STAGES = 3;
constexpr int START = 371, LEAD = 56, CATCH = 12;
constexpr Point FLIES[] = {{80, 328}, {122, 246}, {38, 193}};

inline Point goal(int seat, int stage) {
  constexpr Point fox[STAGES] = {{42, 83}, {105, 54}, {55, 54}};
  const Point p = fox[stage];
  return seat ? Point{160 - p.x, 166 - p.y} : p;
}

inline float distance(Point a, Point b) { return hypotf(a.x - b.x, a.y - b.y); }

// Look ahead by one catch radius so snapping onto the last steps cannot jolt either camera.
inline int scroll(int a, int b) {
  constexpr int end = (int)CENTER.y + CATCH;
  return (std::max(0, a - end) + std::max(0, b - end) + 1) / 2;
}

// Sweep the thread over a firefly. Neither end has to hit a small target.
inline bool catches(Point a, Point b, Point p) {
  const float dx = b.x - a.x, dy = b.y - a.y;
  const float len2 = std::max(1.f, dx * dx + dy * dy);
  const float t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.f, 1.f);
  return distance(p, {a.x + t * dx, a.y + t * dy}) <= 11;
}
inline uint8_t sweep(Point a, Point b) {
  uint8_t caught = 0;
  for (int i = 0; i < 3; ++i)
    if (catches(a, b, FLIES[i])) caught |= 1 << i;
  return caught;
}

constexpr float REACH = 88, DEAD_ZONE = 85;
inline Point center(Cell c) { return {(float)c.cx(), (float)c.cy()}; }
inline bool clear(const World& w, Point p) {
  for (int x : {-5, 5}) for (int y : {-5, 5})
    if (solid(w.at((int)(p.x + x) / TILE, (int)(p.y + y) / TILE))) return false;
  return true;
}

class Walker {
 public:
  explicit Walker(int seat) : pos{seat ? 110.f : 50.f, START}, seat_(seat), aim_(pos) {}
  Point pos;
  void land(Point start, Point gate, float leanY) {
    pos = start;
    if (toward(gate, leanY)) returnGate_ = gate;
  }
  uint8_t done = 0;
  bool parked = false;
  // Each end stays lit until both have arrived, even if one child puts the board down.
  void follow(float y, int peer) {
    otherY_ = y;
    if (parked && peer >= done && done < STAGES) {
      parked = false;
      level_ = true;
    }
  }
  void aim(Point p) {
    if (done >= STAGES) return;
    if (parked) return;
    const Point mark = goal(seat_, done);
    aim_ = distance(p, mark) <= 15 ? mark : bounded(p);
  }
  void walk(uint32_t ms) {
    move({aim_.x - pos.x, aim_.y - pos.y}, 1, ms);
  }
  void tip(Point lean, uint32_t ms) {
    // About five degrees of slack. After a catch, release the old tilt before moving again.
    const float mg = hypotf(lean.x, lean.y);
    if (mg <= DEAD_ZONE) level_ = false;
    if (mg <= DEAD_ZONE || level_) return;
    move(lean, std::min(1.f, (mg - DEAD_ZONE) / 255), ms);
  }
  bool leveling() const { return level_; }
  // World space. Project just the runner's step onto the thread, then slide along walls.
  void roam(const World& w, Point other, Point cmd, bool tilt, uint32_t ms) {
    if (tilt && returnGate_.x) {
      if (toward(returnGate_, cmd.y)) cmd.y = 0;
      else returnGate_ = {};
    }
    Point delta = tilt ? cmd : Point{cmd.x - pos.x, cmd.y - pos.y};
    const float len = hypotf(delta.x, delta.y);
    if (len <= (tilt ? DEAD_ZONE : 0.1f)) return;
    const float speed = tilt ? std::min(1.f, (len - DEAD_ZONE) / 255) : 1;
    const float k = std::min(1.f, speed * 0.068f * std::min<uint32_t>(ms, 66) / len);
    Point to = {pos.x + delta.x * k, pos.y + delta.y * k};
    const float d = distance(to, other);
    if (d > REACH) {
      to.x = other.x + (to.x - other.x) * REACH / d;
      to.y = other.y + (to.y - other.y) * REACH / d;
    }
    if (clear(w, to)) { pos = to; return; }
    Point slide = {to.x, pos.y};
    if (clear(w, slide) && distance(slide, other) <= REACH + 0.01f) pos = slide;
    slide = {pos.x, to.y};
    if (clear(w, slide) && distance(slide, other) <= REACH + 0.01f) pos = slide;
  }

 private:
  int seat_;
  Point aim_, returnGate_{};
  // A held tilt through a door must not walk straight back through it.
  bool toward(Point gate, float y) const {
    return fabsf(pos.x - gate.x) < TILE / 2 && (gate.y < pos.y ? -y : y) > DEAD_ZONE;
  }
  float otherY_ = START;
  bool level_ = false;

  Point bounded(Point p) const {
    if (!done) return {std::clamp(p.x, 42.f, 118.f), std::clamp(p.y, CENTER.y, (float)START)};
    const float d = distance(p, CENTER);
    if (d <= RADIUS) return p;
    return {CENTER.x + (p.x - CENTER.x) * RADIUS / d, CENTER.y + (p.y - CENTER.y) * RADIUS / d};
  }
  void move(Point delta, float speed, uint32_t ms) {
    if (parked) return;
    const float len = hypotf(delta.x, delta.y);
    if (len < 0.001f) return;
    const float k = std::min(1.f, speed * 0.064f * std::min<uint32_t>(ms, 66) / len);
    Point to = bounded({pos.x + delta.x * k, pos.y + delta.y * k});
    // Stop the runner. A delayed packet never pulls a resting player along.
    if (!done) to.y = std::clamp(to.y, std::min(pos.y, otherY_ - LEAD), std::max(pos.y, otherY_ + LEAD));
    pos = to;
    const Point mark = goal(seat_, done);
    // Once inside, the mark can take up the last few pixels even with a taut thread.
    if (distance(pos, mark) > CATCH) return;
    pos = aim_ = mark;
    parked = true;
    done++;
  }
};
}  // namespace dawn
