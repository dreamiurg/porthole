#include "globe.h"
#include <math.h>
#include <algorithm>
#include "earth_data.h"
#include "palette.h"

namespace whereabouts {
namespace {
constexpr float RAD = 0.01745329252f;
constexpr float DEGREES_PX = 0.75f;               // a logical px of drag: the land stays under the finger in the middle
constexpr float FLICK_MAX = 100, FLICK_TAU = 0.45f, STILL = 4, FAST = 30, DRAG_DOWN = 40;   // degrees a second, seconds; slower than STILL it stands
constexpr float POLE = 80;                        // no further north or south: past it, east and west turn over
constexpr int DRAG = 4;                           // logical px that make a press a drag

constexpr uint32_t BRIGHT[INKS] = {
  0x23598f, 0x3d7fb5, 0x0d2a4c, 0x51506b, 0x3d7fb5, 0, 0,             // shelf, sunny coast, far coast, border
  0x163c69, 0x3a6b50, 0x447a5b,                                       // sea, trees, crowns
  0, 0xf0d192, 0xb7d8a2, 0xe9b3a5, 0xc6b7e2, 0x9dd3cd,               // the five tints
  0xff5a36, 0xffd23f, 0x8a4fe0, 0xffffff, 0x47597a};                           // lit, glow, edge, a wrong pick
uint32_t dimmed(uint32_t c) {   // a quarter of it over night blue
  const uint32_t quarter = c >> 2 & 0x3f3f3f;
  return quarter + 0x0a1730;
}
float clampLat(float lat) { return std::clamp(lat, -POLE, POLE); }
}  // namespace

Paint::Paint() : Look(bright, 0) {
  for (int i = 0; i < INKS; i++) { bright[i] = rgb888_to_565(BRIGHT[i]); dark[i] = rgb888_to_565(dimmed(BRIGHT[i])); }
}

uint8_t Paint::land(uint8_t country, int col, int row) const {
  if (TINT[country]) return (uint8_t)(LAND + TINT[country]);
  const int x = (col + row / 5 % 2 * 3) % 6, y = row % 5;   // trees in rows: a crown, wider toward its foot
  return y && abs(x - 2) < (y + 1) / 2 ? CROWNS : TREES;
}

View lookAt(int place, int up) {
  const Place& p = PLACES[place];
  return {{(float)p.lon, clampLat(p.lat - asinf(up / 240.f) / RAD)}, 1};
}

bool Globe::open(const pt_services* svc) {
  if (!earth_.open(svc, paint)) return false;
  goMs_ = 0; spinX_ = spinY_ = 0; dragged_ = false;
  turn({{10, 20}, 1});
  return true;
}

void Globe::turn(const View& to) { earth_.turn(to.middle.lon, clampLat(to.middle.lat), to.zoom); }

void Globe::go(const View& to, uint32_t over) {
  from_ = {{earth_.lon(), earth_.lat()}, earth_.zoom()};
  to_ = to;
  to_.middle.lon = from_.middle.lon + remainderf(to.middle.lon - from_.middle.lon, 360);   // the short way round
  goAt_ = ms_; goMs_ = over;
  spinX_ = spinY_ = 0;
}

void Globe::step(uint32_t ms) {
  const float dt = std::min(0.05f, (ms - ms_) * 0.001f);
  const bool going = ms_ - goAt_ < goMs_;
  ms_ = ms;
  if (going) {
    const float t = std::min(1.f, (float)(ms - goAt_) / goMs_), k = t * t * (3 - 2 * t);
    auto mix = [k](float a, float b) { return a + (b - a) * k; };
    turn({{mix(from_.middle.lon, to_.middle.lon), mix(from_.middle.lat, to_.middle.lat)}, mix(from_.zoom, to_.zoom)});
  } else if (!held_ && moving()) {
    turn({{earth_.lon() + spinX_ * dt, earth_.lat() + spinY_ * dt}, earth_.zoom()});
    const float left = std::max(0.f, 1 - dt / FLICK_TAU - DRAG_DOWN * dt / hypotf(spinX_, spinY_));
    spinX_ *= left; spinY_ *= left;
    if (hypotf(spinX_, spinY_) < STILL) spinX_ = spinY_ = 0;
  }
}

void Globe::grab(int x, int y) {
  down_ = {{earth_.lon(), earth_.lat()}, earth_.zoom()};
  grabX_ = x; grabY_ = y;
}

void Globe::hand(const Input& in, uint32_t ms) {
  if (in.pressed) {
    caught_ = ms_ - goAt_ < goMs_ || hypotf(spinX_, spinY_) > FAST;
    spinX_ = spinY_ = 0; dragged_ = false;
    grab(in.x, in.y);
  }
  int dx = in.x - in.downX, dy = in.y - in.downY;
  const bool pulls = in.down && dx * dx + dy * dy >= DRAG * DRAG;
  if (ms_ - goAt_ < goMs_) {   // on its way: a drag takes over, but a zoom gets there first
    met_ = true;
    if (!pulls || from_.zoom != to_.zoom) return;
    goMs_ = 0;
  }
  if (met_) grab(in.x, in.y);   // the drag starts from where it got to
  met_ = false;
  held_ = in.down;
  if (pulls) dragged_ = true;
  dx = in.x - grabX_; dy = in.y - grabY_;
  if (!dragged_) return;
  if (in.down) pull(in, dx, dy, ms);
  if (in.released) {
    const float slower = std::min(1.f, FLICK_MAX / std::max(1.f, hypotf(spinX_, spinY_)));
    spinX_ *= slower; spinY_ *= slower;
  }
}

void Globe::pull(const Input& in, int dx, int dy, uint32_t ms) {   // the land follows; its speed is for the flick
  const float deg = DEGREES_PX / down_.zoom;
  if (in.x != in.px || in.y != in.py) {
    turn({{down_.middle.lon - dx * deg, down_.middle.lat + dy * deg}, down_.zoom});
    const float rate = 1000.f / std::clamp<uint32_t>(ms - ms_, 10, 100);
    spinX_ += (-(in.x - in.px) * deg * rate - spinX_) * 0.5f;
    spinY_ += ((in.y - in.py) * deg * rate - spinY_) * 0.5f;
  } else {   // held still before it is let go: no flick
    const float left = hypotf(spinX_, spinY_) < STILL ? 0 : 0.7f;
    spinX_ *= left; spinY_ *= left;
  }
}
}  // namespace whereabouts
