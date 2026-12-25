#include "river.h"
#include "art.h"
#include "bun_art.h"
#include <algorithm>
#include <cstdlib>

namespace dawn {
namespace {
using namespace art;
using namespace gfx;

// Open ends, clockwise. Left and right bank masks count rows from the top.
enum : uint8_t {
  N = 1, E = 2, S = 4, W = 8,
  NE = N | E, ES = E | S, SW = S | W, NW = N | W, NS = N | S, EW = E | W,
  NSW = NS | W, ESW = EW | S
};
struct Layout {
  int stage;
  Route route;
  int inlet, outlet;
  uint8_t start[16];
};
constexpr Layout layouts[] = {
  {3, FORK, 0b0010, 0b0100,  // Through the broken dam
   {NW, NE,  0,  0,
    NW, SW, NW,  0,
     0,  0, EW, SW,
     0,  0, SW, ES}},
  {8, FORK, 0b1000, 0b0001,  // Drain the courtyard to uncover the steps
   { 0,  0,  0, NE,
    SW, NS, ES, EW,
    NW, NE, NW, ES,
    EW, ES,  0,  0}},
  {11, MILL, 0b0100, 0b1010,  // Split the stream between both paddles
   { 0,  NE, NS, ES,
     0, NSW, NW, ES,
    SW,  EW, EW,  0,
    NW,  NE, ES, NS}},
  {12, MILL, 0b0011, 0b0011,  // Two cellar drains, two reed beds
   {EW, NW, SW, NS,
    ES, NW, ES, NW,
    EW, SW, ES, EW,
    SW, ES, ES, NE}},
  {14, MILL, 0b0010, 0b1011,  // Blow flour through two forks to dust the steps
   { 0,  NW,  NS, NS,
    SW, ESW,  ES, SW,
    EW,  EW, ESW, NE,
    ES,  SW,  ES, NS}},
  {12, FERRY, 0b0100, 0b0001,  // Fold out a long deck from the window
   {NW, NS, NE, SW,
    ES, NE, EW, EW,
    SW, EW, EW, EW,
    NW, NE, ES, ES}},
};

const Layout* layout(const River& r) {
  for (const auto& l : layouts) if (l.stage == r.stage && l.route == r.route) return &l;
  return nullptr;
}

int owner(int i) { return (i / 4 + i % 4) % 2; }
int turn(int ends) { return ((ends << 1) & 15) | (ends >> 3); }

struct Flow {
  bool wet[16]{};
  int reached = 0;
  int outlets = 0;
};

Flow trace(const River& r, const Layout& l) {
  Flow flow;
  int queue[16];
  auto enter = [&](int i, int from) {
    if (flow.wet[i] || !(r.data[i] & from)) return;
    queue[flow.reached++] = i;
    flow.wet[i] = true;
  };
  for (int row = 0; row < 4; ++row) if (l.inlet & (1 << row)) enter(4 * row, W);
  for (int j = 0; j < flow.reached; ++j) {
    const int i = queue[j], ends = r.data[i];
    if (i >= 4 && (ends & N)) enter(i - 4, S);
    if (i < 12 && (ends & S)) enter(i + 4, N);
    if (i % 4 && (ends & W)) enter(i - 1, E);
    if (!(ends & E)) continue;
    if (i % 4 < 3) enter(i + 1, W);
    else flow.outlets |= 1 << (i / 4);
  }
  return flow;
}

void channel(int x, int y, int ends, int half, int color) {
  int left = ends & W ? 12 : half, right = ends & E ? 11 : half;
  int top = ends & N ? 11 : half, bottom = ends & S ? 11 : half;
  rect(x - left, y - half, left + right + 1, 2 * half + 1, color);
  rect(x - half, y - top, 2 * half + 1, top + bottom + 1, color);
}

void panel(int x, int y, bool mine, int me) {
  roundRect(x - 12, y - 11, 24, 23, BARK);
  roundRect(x - 11, y - 10, 22, 21, mine ? (me ? FOAM : PATH) : INDIGO);
  roundRect(x - 9, y - 8, 18, 17, mine ? (me ? MOLE : ORANGE) : SLATE);
  if (!mine) return;
  for (int dx : {-9, 9}) {
    rect(x + dx - 1, y - 10, 3, 3, MILK);
    rect(x + dx - 1, y + 8, 3, 3, MILK);
  }
}

int material(const River& r) {
  if (r.route == FERRY) return PATH;
  return r.stage == 14 ? MILK : WATER;
}

void tile(const River& r, int i, bool wet, int me, int beat) {
  const int x = 44 + i % 4 * 24, y = 47 + i / 4 * 23, ends = r.data[i];
  panel(x, y, owner(i) == me, me);
  channel(x, y, ends, 5, INK);
  channel(x, y, ends, 3, wet ? material(r) : ASH);
  if (!wet) return;
  if (r.route == FERRY) {
    for (int d : {-1, 1}) {
      if (ends & (d < 0 ? W : E)) rect(x + d * 7, y - 3, 1, 7, WOOD);
      if (ends & (d < 0 ? N : S)) hline(x - 3, y + d * 7, 7, WOOD);
    }
    rect(x - 1, y - 1, 3, 3, OAK);
    pixel(x - 1, y - 1, MILK);
    return;
  }
  const int offset = (beat / 110 + i) % 4;
  roundRect(x - 3 + offset, y - 2, 4, 3, r.stage == 14 ? PATH : MILK);
  rect(x - 2, y + 1, 2, 2, FOAM);
}

void inlet(int y, const River& r, int beat) {
  roundRect(15, y - 10, 17, 21, BARK);
  roundRect(16, y - 9, 15, 18, OAK);
  rect(18, y - 7, 12, 14, INK);
  for (int i = 0; i < 2; ++i) rect(19 + 6 * i, y - 6, 4, 10, PATH);
  rect(18, y - 3, 14, 7, material(r));
  const int x = 23 + beat / 190 % 3;
  for (int i = -4; i <= 4; ++i) hline(x - abs(i), y + i, 4, INK);
}

void wheel(int y, bool on, int beat) {
  circle(138, y, 9, BARK);
  circle(138, y, 8, on ? GOLD : OAK);
  circle(138, y, 6, BARK);
  const int d = on ? beat / 145 % 4 : 0;
  for (int sign : {-1, 1}) {
    line(138, y, 138 + sign * 7, y + sign * d * 2, PATH);
    line(138, y, 138 - sign * d * 2, y + sign * 7, PATH);
  }
  circle(138, y, 2, on ? SUN : ASH);
}

void outlet(const River& r, int y, bool on, int beat) {
  const int color = on ? SUN : MILK;
  rect(128, y - 5, 9, 11, INK);
  rect(128, y - 3, 9, 7, color);
  if (r.stage == 11) return wheel(y, on, beat);
  roundRect(133, y - 9, 13, 19, BARK);
  roundRect(134, y - 8, 11, 16, on ? GOLD : INDIGO);
  if (r.stage == 8 || r.stage == 14) {
    for (int i = 0; i < 3; ++i) rect(135 + 3 * i, y + 3 - 4 * i, 10 - 3 * i, 3, on ? MILK : ASH);
    if (r.stage == 14 && !on) {
      circle(138, y + 1, 3, FOAM);
      circle(141, y - 1 - beat / 320 % 2, 3, MILK);
    }
  } else if (r.stage == 3) {
    for (int i = -1; i <= 1; ++i) {
      hline(135, y + i * 4, 5, FOAM);
      hline(140, y + i * 4 - 1, 5, WATER);
    }
  } else if (r.route == FERRY) {
    circle(140, y + 3, 4, LEAF);
    rect(139, y - 6, 1, 9, MILK);
    rect(140, y - 6, 5, 4, POPPY);
  } else {
    for (int i = -1; i <= 1; ++i) {
      const int x = 140 + i * 4, top = y - (i ? 4 : 7);
      rect(x, top, 1, y + 6 - top, LIME);
      rect(x - 1, top, 3, 5, PATH);
    }
  }
}

void dam(int reached, int beat) {
  cabin(55, 84 + reached / 2, beat, reached >= 6);
  for (int y : {40, 46, 52}) {
    const int crack = y == 46 ? 98 : 103;
    roundRect(82, y, 41, 7, BARK);
    rect(83, y + 1, 39, 4, RUSSET);
    hline(84, y + 1, 37, PATH);
    rect(crack, y, 6, 7, WATER);
    hline(crack + 1, y + beat / 130 % 5, 4, FOAM);
  }
}

void courtyard(int reached, int beat) {
  for (int i = 0; i < 4; ++i) {
    roundRect(82 + 3 * i, 121 - 5 * i, 22, 6, SLATE);
    rect(83 + 3 * i, 121 - 5 * i, 20, 3, QUARTZ);
  }
  kit(119, 111 + beat / 380 % 2);
  if (reached >= 10) return;
  const int water = 107 + 2 * reached;
  rect(80, water, 47, 128 - water, WATER);
  hline(84, water, 12, FOAM);
  hline(109, water + 1, 9, FOAM);
}
}  // namespace

void openLocks(River& r) {
  const auto* l = layout(r);
  if (l) std::copy_n(l->start, 16, r.data);
}

bool validLocks(const River& r) {
  const auto* l = layout(r);
  if (!l) return false;
  for (int i = 0; i < 16; ++i) {
    int ends = l->start[i];
    for (int k = 0; k < 3 && ends != r.data[i]; ++k) ends = turn(ends);
    if (ends != r.data[i]) return false;
  }
  for (int i = 16; i < 32; ++i) if (r.data[i]) return false;
  return true;
}

bool turnLock(River& r, Touch tap) {
  const auto* l = layout(r);
  const int i = riverCell(tap);
  if (!l || i < 0 || owner(i) != tap.seat || !r.data[i]) return false;
  r.data[i] = turn(r.data[i]);
  return (trace(r, *l).outlets & l->outlet) == l->outlet;
}

const char* drawLocks(const River& r, int me, int beat) {
  stream(0);
  const auto* l = layout(r);
  if (!l) return "";
  const auto flow = trace(r, *l);
  if (r.stage == 3) dam(flow.reached, beat);
  if (r.stage == 8) courtyard(flow.reached, beat);
  for (int i = 0; i < 16; ++i) if (r.data[i]) tile(r, i, flow.wet[i], me, beat);
  for (int row = 0; row < 4; ++row) {
    const int y = 47 + row * 23;
    if (l->inlet & (1 << row)) inlet(y, r, beat);
    if (l->outlet & (1 << row)) outlet(r, y, flow.outlets & (1 << row), beat);
  }
  return me ? "Tap blue" : "Tap orange";
}
}  // namespace dawn
