// Native moving parts for the Iceland postcards. Positions match north/maps.js and north/ducks.js.
#include "north_map.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include "gfx565.h"
#include "ground.h"
#include "palette.h"
#include "uk_fonts.h"

namespace island {
namespace {
constexpr uint16_t INK = rgb888_to_565(0x102139), PAPER = rgb888_to_565(0xfff4cf);
constexpr uint16_t GOLD = rgb888_to_565(0xffcf45);
constexpr int NEST = 15, STROKE = 105;   // milliseconds to swim past one cell
constexpr int CHICKS[] = {19, 6, 8, 14, 3, 18};
constexpr int STEPS[] = {1, 5, -1, -5};
constexpr int ROAD_X[] = {138, 138, 216, 294, 294, 294};
constexpr int ROAD_Y[] = {243, 321, 321, 321, 243, 165};
constexpr int x(int cell) { return 84 + cell % 5 * 78; }
constexpr int y(int cell) { return 132 + cell / 5 * 68; }
bool water(int cell) {
  return cell >= 2 && cell < 20 && cell != 4 && cell != 5 && cell != 16;
}
bool open(int cell, int step) {
  return water(cell + step) && abs(x(cell + step) - x(cell)) <= 78;
}
// The bit of the duckling that waits here, if any.
int chick(int cell) {
  for (int i = 0; i < 6; ++i) if (cell == CHICKS[i]) return 1 << i;
  return 0;
}
int angle(uint16_t turns, int i) { return (turns >> (2 * i)) & 3; }
int period(int i) { return i == 2 || i == 4 ? 2 : 4; }

MapMove roadTap(NorthMapSave& s, int px, int py, TripStats& stats) {
  if (s.drive() && abs(px - 240) <= 113 && abs(py - 398) <= 34) return MapMove::Won;
  for (int i = 0; i < 6; i++) {
    if (abs(px - ROAD_X[i]) > 38 || abs(py - ROAD_Y[i]) > 38) continue;
    int old = angle(s.turns, i), next = (old + 1) % period(i);
    s.turns ^= (old ^ next) << (i * 2);
    stats.note(Action::Turn);
    return MapMove::None;
  }
  stats.note(Action::Miss);
  return MapMove::None;
}

// Any duck or arrow along a clear lane sends the mother to its far end.
int lane(int cell, int px, int py) {
  for (int step : STEPS) {
    for (int i = cell; open(i, step); i += step) {
      int tx = x(i + step), ty = y(i + step);
      int dx = i == cell ? (x(i) - tx) / 8 : 0;
      int dy = i == cell ? (y(i) - ty) / 7 : 0;
      if (abs(px - tx - dx) <= 38 + abs(dx) && abs(py - ty - dy) <= 33 + abs(dy)) return step;
    }
  }
  return 0;
}

constexpr auto TRAIL = sizeof NorthMapSave::flock - sizeof NorthMapSave::flock[0];
bool undo(int px, int py) { return abs(px - 240) <= 50 && abs(py - 410) <= 33; }

MapMove glide(NorthMapSave& s, int step, TripStats& stats) {
  int cell = s.flock[0] & 31, found = s.flock[0] >> 6;
  if (!step || !open(cell, step)) { stats.note(Action::Miss); return MapMove::Stuck; }
  int right = step == 1 ? 32 : step == -1 ? 0 : s.flock[0] & 32;
  while (open(cell, step)) {
    cell += step;
    found |= chick(cell);
  }
  memmove(s.flock + 1, s.flock, TRAIL);
  s.flock[0] = cell | right | (found << 6);
  stats.note(Action::Turn);
  return MapMove::Swam;
}

MapMove swim(NorthMapSave& s, int px, int py, TripStats& stats) {
  if (undo(px, py)) {
    if (s.flock[1]) {
      memmove(s.flock, s.flock + 1, TRAIL);
      s.flock[10] = 0;
    }
    stats.note(Action::Retry);
    return MapMove::None;
  }
  return glide(s, lane(s.flock[0] & 31, px, py), stats);
}

void centered(const char* label, int top, uint16_t color) {
  const auto& face = ukfont::FONT24;
  const int w = font::textWidth(face, label);
  ground::mark(238 - w / 2, top, w + 4, 34);
  font::text(face, label, 240 - w / 2, top, color);
}

void rotateTile(int cx, int cy, int turns) {
  // Rotate the packed browser tile in-place by quadrant, without a second framebuffer.
  auto* p = gfx565::fb + cy * 480 + cx;
  for (int dy = 0; dy < 39; dy++) for (int dx = 0; dx < 39; dx++) {
    uint16_t* q[] = {p + dy * 480 + dx, p + dx * 480 - dy - 1,
                     p - (dy + 1) * 480 - dx - 1, p - (dx + 1) * 480 + dy};
    uint16_t colors[] = {*q[0], *q[1], *q[2], *q[3]};
    for (int i = 0; i < 4; i++) *q[(i + turns) & 3] = colors[i];
  }
}

void drawRoad(const NorthMapSave& s) {
  bool linked = true;
  for (int i = 0; i < 6; ++i) {
    const int a = angle(s.turns, i);
    const int rotations = (a + 4 - angle(NorthMapSave{}.turns, i)) % period(i);
    if (rotations) rotateTile(ROAD_X[i], ROAD_Y[i], rotations);
    if (a) linked = false;
    if (rotations || linked) ground::mark(ROAD_X[i] - 39, ROAD_Y[i] - 39, 78, 78);
    if (!linked) continue;
    for (int dy = -39; dy < 39; ++dy) for (int dx = -39; dx < 39; ++dx) {
      uint16_t& c = gfx565::fb[(ROAD_Y[i] + dy) * 480 + ROAD_X[i] + dx];
      if (c == rgb888_to_565(0x556478)) c = GOLD;
      else if (c == rgb888_to_565(0xfff2cf)) c = (abs(dx) >= 31 || abs(dy) >= 31) ? rgb888_to_565(0x89e5ce) : INK;
    }
  }
  if (!s.drive()) return;
  ground::mark(87, 51, 306, 31);
  ground::mark(124, 362, 232, 72);
  gfx565::rect(87, 51, 306, 31, rgb888_to_565(0x0c1c35));
  centered("First stop, the falls!", 51, PAPER);
  gfx565::roundRect({124, 362, 232, 72}, 12, INK);
  gfx565::roundRect({128, 366, 224, 64}, 10, GOLD);
  centered("Drive to the falls", 383, INK);
}

void duck(int cx, int cy, bool mother, bool right) {
  static constexpr const char* art[] = {
    "  ######         ",
    " #oooooo#        ",
    " #o..ooo#        ",
    " #o##ooo#        ",
    "##o##ooo#        ",
    "bbbooooo#        ",
    "bbbooooo#    ### ",
    "  #rrrrr#####oo# ",
    "  #oooooo.....o# ",
    "  #oooooowwwwwo# ",
    "   #ooooowwwwo#  ",
    "    #oooooooo#   ",
    "     ########    "
  };
  const int d = mother ? 4 : 2;
  ground::mark(cx - 8 * d, cy - 7 * d, 17 * d, 13 * d);
  for (int row = 0; row < 13; row++) for (int col = 0; col < 17; col++) {
    const char a = art[row][col];
    if (a == ' ') continue;
    uint16_t c = mother ? PAPER : GOLD;
    switch (a) {
      case '#': c = INK; break;
      case '.': c = PAPER; break;
      case 'b': c = rgb888_to_565(0xff893b); break;
      case 'r': if (mother) c = rgb888_to_565(0xee4743); break;
      case 'w': c = mother ? rgb888_to_565(0x905236) : rgb888_to_565(0xffb021); break;
    }
    gfx565::rect(cx + ((right ? 16 - col : col) - 8) * d, cy + (row - 7) * d, d, d, c);
  }
}

// Lit, it sits on a yellow disc like the browser's pulse.
void arrow(int cell, int step, bool lit) {
  int dx = (x(cell + step) - x(cell)) / 78, dy = (y(cell + step) - y(cell)) / 68;
  const int cx = x(cell) + dx * 50, cy = y(cell) + dy * 44, r = lit ? 21 : 8;
  ground::mark(cx - r, cy - r, 2 * r + 2, 2 * r + 2);
  if (lit) gfx565::circle(cx, cy, 20, rgb888_to_565(0xfff495));
  for (int i = -8; i <= 8; i += 2) {
    for (int j = -8; j <= 8; j += 2) {
      if (i + abs(j) > 8) continue;
      uint16_t c = i >= -4 && abs(j) <= 4 && i + abs(j) <= 4 ? rgb888_to_565(0xfff487) : INK;
      gfx565::rect(x(cell) + dx * (50 + i) - dy * j, y(cell) + dy * (44 + i) + dx * j, 2, 2, c);
    }
  }
}

int laneLength(const NorthMapSave& s) {
  const int far = abs((s.flock[0] & 31) - (s.flock[1] & 31));
  return s.flock[1] ? far % 5 ? far : far / 5 : 0;
}

// The ducklings that have joined by now, each as the mother reaches it.
int joined(const NorthMapSave& s, uint32_t swum) {
  const int from = s.flock[1] & 31, n = laneLength(s);
  const int step = ((s.flock[0] & 31) - from) / n;
  int found = s.flock[1] >> 6;
  for (int i = 1; i <= n; ++i) {
    if (swum < 80u + STROKE * (i - 1)) break;
    found |= chick(from + i * step);
  }
  return found;
}

// In front of the bank, clear of the rock beside the nest and inside the glass.
void drawNest() {
  constexpr int seats[][2] = {{50, 304}, {84, 294}, {116, 304}, {62, 366}, {92, 372}, {118, 354}};
  auto row = [&](int first) {
    for (int i = first; i < first + 3; ++i) duck(seats[i][0], seats[i][1], false, i == first);
  };
  row(0);
  duck(x(NEST), y(NEST), true, false);
  row(3);
  centered("Ducklings 6/6", 19, GOLD);
  centered("Everyone is home!", 50, PAPER);
  // Cover the packed Undo button once the family is home.
  ground::mark(181, 373, 118, 76);
  gfx565::roundRect({181, 373, 118, 76}, 12, INK);
  gfx565::roundRect({185, 377, 110, 66}, 10, GOLD);
  centered("Next", 395, INK);
}

// The mother with the ducklings she has found close around her, on their way or at rest between the arrows.
void drawMother(const NorthMapSave& s, int found, bool lit, int left) {
  constexpr int seats[][2] = {{32, 22}, {2, 26}, {-30, 23}, {32, -20}, {6, -21}, {-28, -27}};
  const int cell = s.flock[0] & 31, from = s.flock[1] & 31, total = left ? duckSwimMs(s) : 1;
  const int cx = x(cell) + (x(from) - x(cell)) * left / total, cy = y(cell) + (y(from) - y(cell)) * left / total;
  const bool right = s.flock[0] & 32;
  auto follow = [&](int i) { duck(cx + (right ? -seats[i][0] : seats[i][0]), cy + seats[i][1], false, right); };
  for (int i = 3; i < found; ++i) follow(i);
  duck(cx, cy, true, right);
  for (int i = 0; i < std::min(found, 3); ++i) follow(i);
  if (!left) for (int step : STEPS) if (open(cell, step)) arrow(cell, step, lit);
}

void drawFamily(const NorthMapSave& s, uint32_t elapsed, bool lit, uint32_t left) {
  const int cell = s.flock[0] & 31;
  if (!left && ducksHome(s)) return drawNest();
  const int here = left ? joined(s, duckSwimMs(s) - left) : s.flock[0] >> 6;
  int found = 0;
  for (int i = 0; i < 6; ++i) {
    if (here & (1 << i)) ++found;
    else duck(x(CHICKS[i]), y(CHICKS[i]) - 2 * ((elapsed / 540 + i) % 2), false, false);
  }
  drawMother(s, found, lit, left);
  char title[] = "Ducklings 0/6";
  title[10] += found;
  centered(title, 19, GOLD);
  centered(found == 6 ? "Nest: go in from the top!" : cell == NEST && !left ? "Some are still out there!" :
           "Swipe Mom to get them!", 50, PAPER);
}
}  // namespace

bool NorthMapSave::valid() const {
  if (!flock[0] || turns >= 4096) return false;
  for (auto state : flock) if (state && (state >= 4096 || !water(state & 31))) return false;
  for (int i = 0; i < 6; ++i) if (angle(turns, i) >= period(i)) return false;
  return true;
}

void NorthMapSave::reset(bool ducks) {
  if (ducks) {
    memset(flock, 0, sizeof flock);
    flock[0] = 9;
  } else turns = NorthMapSave{}.turns;
}

uint32_t duckSwimMs(const NorthMapSave& s) { return s.flock[1] ? 100 + STROKE * laneLength(s) : 0; }
bool ducksHome(const NorthMapSave& s) { return (s.flock[0] & 31) == NEST && s.flock[0] >> 6 == 63; }

MapMove northMapTap(NorthMapSave& s, bool ducks, int px, int py, TripStats& stats) {
  return ducks ? swim(s, px, py, stats) : roadTap(s, px, py, stats);
}

MapMove duckSwipe(NorthMapSave& s, const Input& in, TripStats& stats) {
  const int dx = in.x - in.downX, dy = in.y - in.downY;
  if (undo(in.downX*3+1, in.downY*3+1) || dx*dx + dy*dy <= 64) return MapMove::None;
  return glide(s, abs(dx) >= abs(dy) ? (dx > 0 ? 1 : -1) : (dy > 0 ? 5 : -5), stats);
}

void drawNorthMap(const NorthMapSave& s, bool ducks, uint32_t elapsed, bool lit, uint32_t left) {
  if (ducks) drawFamily(s, elapsed, lit, left);
  else drawRoad(s);
}
}  // namespace island
