// Fingers that are not clean, seeded and replayable: one fault layer in front of InputTracker (os/api/input.h), so the
// sim (`--touch ROOM[:SEED]`, its touch sweep) and the Rally sweep's kids feed the shell and the games what a real
// glass reports. It plays the touch controller: a single point (the CST820 reports the first contact that landed, so
// a second finger or a palm hides the next one and the point jumps when the first lifts, with no release between),
// position jitter, ghost touches (charger noise, sometimes a burst at one spot), a hand on the case brushing the rim,
// a palm resting on it, and failed reads, which then go through the board's own rule (firmware/touch_hold.h): one
// failed read keeps the press, two in a row are a lift. Logical px (160x160). Every draw comes from the seed.
// Test-only, host-only.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <utility>
#include <vector>
#include "firmware/touch_hold.h"
#include "host/chaos.h"

namespace chaos {

// One room's touch faults. Per mille rates are per frame (a sample, about 40 ms in the sim).
struct Fingers {
  const char* name;
  int jitter;        // logical px each way on every sample (1 = 3 physical px; up to 3 a still finger stays a tap, 8 px drags)
  int miss;          // per mille of samples while anything touches: the read fails
  int twice;         // % of failed reads followed by a second: the board sees a lift, then a new press
  int second;        // per mille of the kid's press frames: a second finger lands somewhere for 80-1200 ms
  int ghost;         // per mille of untouched frames: a phantom contact for 1-3 samples...
  int burst;         // ...and this % of them repeat at the same spot 2-6 times (charger noise)
  int aim;           // % of ghosts on one of the screen's targets (aim()), where a hold or a tap would matter
  int brush;         // per mille of frames: a hand on the case brushes the rim for 40-400 ms
  int palm;          // per mille of frames: a palm rests on the rim for 0.5-3 s
  int quick, slow;   // the kid's mix (sim sweep): % of presses a single sample, % held 2-6 s
  bool kid;          // someone plays: false is the glass with nobody touching it, only the noise
};

// `clean` is the control. `shaky` is noise the board must absorb: a scripted flow passes under it unchanged (failed
// reads; the controller's own jitter is a physical px or two, under the logical px the games see). `slips`
// is a kid's hands: presses cut in two, a second finger, very quick and very long presses. `ghosts` and `palms` play
// with nobody there: nothing that needs a hold may happen from `ghosts`; a resting palm can hold a sign by the rim
// (counted, not failed: that is a hand on the glass, not noise the board can tell apart).
constexpr Fingers FINGERS[] = {
    // name    jitter miss twice second ghost burst aim brush palm quick slow kid
    {"clean",      0,    0,    0,     0,    0,    0,   0,    0,    0,    0,    0, true},
    {"shaky",      0,   30,    0,     0,    0,    0,   0,    0,    0,    0,    0, true},
    {"slips",      3,   40,   35,    25,    0,    0,   0,    0,    0,   15,    5, true},
    {"ghosts",     2,   20,   20,     0,   25,   30,  50,   10,    0,    0,    0, false},
    {"palms",      2,   20,   20,     0,   10,   20,   0,   10,    6,    0,    0, false},
};
// What the fingers did, for the sweep's closing line (all uint64_t: --keep-going adds a child's word by word).
struct TouchStats {
  // Failed reads, those that cut a press in two, second fingers, ghosts, brushes, palms; frames run; and the outcome
  // counted: a resting palm held a sign by the rim.
  uint64_t misses = 0, cuts = 0, seconds = 0, ghosts = 0, brushes = 0, palms = 0, frames = 0, held = 0;
};
inline void report(const TouchStats& st) {
  auto u = [](uint64_t v) { return (unsigned long long)v; };
  printf("; fingers: %llu failed reads (%llu cut a press), %llu second fingers, %llu ghosts, %llu brushes, %llu palms"
         " over %llu frames; outcomes: %llu signs held by a palm\n", u(st.misses), u(st.cuts), u(st.seconds),
         u(st.ghosts), u(st.brushes), u(st.palms), u(st.frames), u(st.held));
}
inline const Fingers* fingers(const char* name) {
  for (const Fingers& f : FINGERS) if (!strcmp(f.name, name)) return &f;
  return nullptr;
}

class Touch {
 public:
  Touch(const Fingers& f, uint64_t seed, TouchStats* st) : f_(f), rng_(seed), st_(st) {}
  // The kid's finger this frame (down, x, y) in; what the board reports out.
  board::Touch step(bool down, int x, int y) {
    if (down && !kidDown_) kidSeq_ = ++seq_;
    kidDown_ = down;
    age();
    spawn(down);
    board::Touch t = reported(down, x, y);
    if (t.down && f_.jitter && !calm_) {
      t.x = clamp(t.x + (int)rng_.below((uint32_t)f_.jitter * 2 + 1) - f_.jitter);
      t.y = clamp(t.y + (int)rng_.below((uint32_t)f_.jitter * 2 + 1) - f_.jitter);
    }
    // A failed read on a press's first sample would only start it a frame late (scripts hold to the frame): mid-press only.
    last_ = hold_.step(readOk(t.down && last_.down), t);
    return last_;
  }
  // The screen's targets (centers, logical px) for the aimed ghosts, filled by the caller each frame.
  std::vector<std::pair<int, int>>& aims() { return aims_; }
  // The room settles: from now on the kid's finger alone, clean, until settle(false).
  void settle(bool calm) { calm_ = calm; if (calm) { extra_.clear(); missLeft_ = 0; burstLeft_ = 0; } }

 private:
  struct Contact { int x, y, left, seq; bool palm; };
  Fingers f_;
  Rng rng_;
  TouchStats* st_;
  board::TouchHold hold_;
  board::Touch last_ = {false, 0, 0};
  std::vector<Contact> extra_;
  std::vector<std::pair<int, int>> aims_;
  bool kidDown_ = false, calm_ = false, missed_ = false;
  int kidSeq_ = 0, seq_ = 0, missLeft_ = 0;
  int burstLeft_ = 0, burstGap_ = 0, burstX_ = 0, burstY_ = 0;

  static int clamp(int v) { return v < 0 ? 0 : v > 159 ? 159 : v; }
  void age() {
    for (size_t i = 0; i < extra_.size();)
      if (--extra_[i].left <= 0) extra_.erase(extra_.begin() + (long)i); else i++;
    for (Contact& c : extra_) if (c.palm) { c.x = clamp(c.x + (int)rng_.below(3) - 1); c.y = clamp(c.y + (int)rng_.below(3) - 1); }
  }
  void point(int& x, int& y) {   // anywhere on the glass
    do { x = (int)rng_.below(160); y = (int)rng_.below(160); } while ((x - 80) * (x - 80) + (y - 80) * (y - 80) > 78 * 78);
  }
  void rim(int& x, int& y) {     // the glass's last few px, where a hand on the case meets it
    const double a = rng_.below(3600) * 3.14159265358979 / 1800, r = 72 + rng_.below(7);
    x = clamp(80 + (int)lround(r * cos(a))); y = clamp(80 + (int)lround(r * sin(a)));
  }
  void add(int x, int y, int frames, bool palm, uint64_t TouchStats::*count) {
    extra_.push_back({x, y, frames, ++seq_, palm});
    if (st_) st_->*count += 1;
  }
  void spawn(bool kid) {
    if (calm_) return;
    int x, y;
    if (kid && f_.second && rng_.permille(f_.second)) { point(x, y); add(x, y, (int)rng_.range(2, 30), false, &TouchStats::seconds); }
    if (f_.brush && rng_.permille(f_.brush)) { rim(x, y); add(x, y, (int)rng_.range(1, 10), false, &TouchStats::brushes); }
    if (f_.palm && rng_.permille(f_.palm)) { rim(x, y); add(x, y, (int)rng_.range(12, 75), true, &TouchStats::palms); }
    ghost(kid);
  }
  void ghost(bool kid) {
    if (burstLeft_ && extra_.empty() && --burstGap_ <= 0) {   // the burst's next touch, a few samples after the last
      burstLeft_--; burstGap_ = (int)rng_.range(2, 4);
      add(clamp(burstX_ + (int)rng_.below(3) - 1), clamp(burstY_ + (int)rng_.below(3) - 1), (int)rng_.range(1, 2), false, &TouchStats::ghosts);
      return;
    }
    if (kid || !extra_.empty() || !f_.ghost || !rng_.permille(f_.ghost)) return;
    int x, y;
    point(x, y);
    if (f_.aim && !aims_.empty() && rng_.pct(f_.aim)) {
      const auto& a = aims_[rng_.below((uint32_t)aims_.size())];
      x = clamp(a.first + (int)rng_.below(5) - 2); y = clamp(a.second + (int)rng_.below(5) - 2);
    }
    add(x, y, (int)rng_.range(1, 3), false, &TouchStats::ghosts);
    if (f_.burst && rng_.pct(f_.burst)) { burstLeft_ = (int)rng_.range(2, 6); burstGap_ = (int)rng_.range(2, 4); burstX_ = x; burstY_ = y; }
  }
  // The controller's one point: whichever contact landed first and is still down.
  board::Touch reported(bool kid, int x, int y) const {
    board::Touch t = {kid, x, y};
    int first = kid ? kidSeq_ : 1 << 30;
    for (const Contact& c : extra_) if (c.seq < first) { first = c.seq; t = {true, c.x, c.y}; }
    return t;
  }
  // Two failed reads in a row only as `twice` draws them: on their own they would be a lift the board cannot help.
  bool readOk(bool touched) {
    if (missLeft_) { missLeft_--; missed_ = true; return false; }
    const bool after = missed_;
    missed_ = false;
    if (calm_ || after || !touched || !f_.miss || !rng_.permille(f_.miss)) return true;
    missed_ = true;
    if (st_) st_->misses++;
    if (f_.twice && rng_.pct(f_.twice)) { missLeft_ = 1; if (st_) st_->cuts++; }
    return false;
  }
};

}  // namespace chaos
