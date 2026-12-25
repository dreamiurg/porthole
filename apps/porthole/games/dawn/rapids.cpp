#include "river.h"
#include "art.h"
#include "bun_art.h"
#include <cstdlib>
#include <initializer_list>

namespace dawn {
namespace {
using namespace gfx;
using namespace art;

// Bends run from the house to the flag. Only the pilot sees which way to
// move a sluice. Only the keeper sees where the stranded kits are waving.
struct Reach { int stage; const char* water[3]; };
constexpr Reach river[] = {
  {1, {"###F" "#..^" ".^.#" "S###"}},
  {2, {"Fv#." "#^.v" "B#^." "v..S",
       "B^vF" "v##^" ".^v." "S#^B"}},
  {5, {"F#^B" "v^.v" "^#.#" "S.B#",
       "B^vF" "v##^" ".^#." "#S.v"}},
  {7, {"#BvF" ".^#^" "v#B." "S^v#",
       "F^vB" "v##^" ".v^." "B#vS"}},
  {11, {"Bv#F" "#^#v" ".v^." "S#vB",
        "Fv^B" "##v#" "B^.^" ".v#S",
        "Bv^F" "^##v" "vB#^" "S^v."}},
  {14, {"B#vF" "^.^#" "v#vB" "S^.#",
        "F^#B" "#v#^" "B^v." "v#^S"}},
  {15, {"#BvF" "B^#^" "^#Bv" "S.v.",
        "Fv#B" "#^v^" "Bv##" "#^vS",
        "B^vB" "v#^#" ".^vF" "S#^B"}},
};

enum { BOAT, HIGH, ASK, CREW, PING, FAR, ABOARD };
const Reach& reach(const River& r) {
  for (const auto& k : river) if (k.stage == r.stage) return k;
  return river[0];
}
const char* water(const River& r) { return reach(r).water[r.bend]; }
int pilot(const River& r) { return (r.stage + r.bend + r.data[CREW] + 1) % 2; }
int xAt(int i) { return 44 + 24 * (i % 4); }
int yAt(int i) { return 47 + 23 * (i / 4); }

bool passenger(const River& r, int i) {
  return water(r)[i] == 'B' && !r.data[ABOARD + i];
}

bool near(int a, int b) {
  return abs(a / 4 - b / 4) + abs(a % 4 - b % 4) == 1;
}

void chevron(int x, int y, bool up, int ink) {
  for (int k = -5; k <= 5; ++k)
    rect(x + k, y + (up ? 1 : -1) * (abs(k) - 3) - 1, 1, 4, ink);
}

void tide(int x, bool up, bool selected) {
  roundRect(x - 12, 64, 24, 35, INK);
  roundRect(x - 10, 66, 20, 31, selected ? SUN : MILK);
  chevron(x, 77, up, INK);
  for (int d = -8; d <= 8; ++d) {
    int y = (up ? 85 : 90) + (abs(d) / 3) % 2;
    rect(x + d, y, 1, 95 - y, MOLE);
    pixel(x + d, y, FOAM);
  }
}

constexpr Tile<21, 19> ferry(
  "..............###...."
  "..............#V#...."
  "....###########v#...."
  "...#OOOOOOOoooooo#..."
  "..#ooGGooGGooGGooo#.."
  "..#OOOOOOOOOOOOOoo#.."
  ".#GGooGGooGGooGGooo#."
  ".###################."
  "...#PPPPPPPPPPPPb#..."
  "...#P###PPttPP###t..."
  "...#P#W#PthhtP#W#t..."
  "...#P#I#PthhtP#I#t..."
  "...#P###PthGtP###t..."
  "...#bbbbbthhtbbbbt..."
  "..#################.."
  ".#PPPPPPPPPPPPPPPPP#."
  ".#bcccccccccccccchh#."
  "..#################.."
  "...wwwwIIIIIwwwww....");

void patch(int x, int y, char spot, bool ready) {
  if (spot == '#') {
    roundRect(x - 11, y - 11, 23, 22, FIR);
    roundRect(x - 10, y - 10, 21, 17, LEAF);
    for (int dx : {-6, 0, 5}) {
      const int a = x + dx, b = y - dx % 4;
      roundRect(a - 3, b - 5, 8, 12, IVY);
      roundRect(a - 3, b - 6, 7, 9, LIME);
      hline(a - 2, b - 6, 4, LIGHT);
    }
  } else if (spot == 'F') {
    for (int k = 0; k < 3; ++k) {
      rect(x - 9, y + k * 3, 19, 4, BARK);
      hline(x - 8, y + k * 3, 17, PATH);
    }
    rect(x - 3, y - 9, 2, 15, INK);
    rect(x - 1, y - 9, 10, 8, INK);
    rect(x - 1, y - 8, 9, 6, ready ? SUN : QUARTZ);
  } else if (spot == '^' || spot == 'v') {
    roundRect(x - 10, y + 2, 21, 7, BARK);
    for (int d = -8; d <= 8; d += 4)
      roundRect(x + d - 1, y + 2, 4, 5, ready ? FOAM : OAK);
  }
}

void gateMark(int x, int y, char spot, bool open, bool steering) {
  circle(x, y - 2, 8, INK);
  if (steering) chevron(x, y - 2, spot == '^', open ? LIGHT : SUN);
  else if (open) circle(x, y - 2, 4, LIGHT);
  else textCentered(x, y - 6, "?", MILK);
}

bool ready(const River& r) {
  return r.data[ASK] && (water(r)[r.data[ASK] - 1] == '^') == r.data[HIGH];
}

void markers(int x, int y, bool closed) {
  const auto ink = closed ? POPPY : MILK;
  for (int a : {-10, 8}) for (int b : {-9, 8}) rect(x + a, y + b, 3, 3, ink);
}

void square(const River& r, int i, bool steering, int beat) {
  const int x = xAt(i), y = yAt(i);
  const auto* d = r.data;
  char spot = water(r)[i];
  const bool gate = spot == '^' || spot == 'v';
  const bool open = gate ? d[HIGH] == (spot == '^') : d[CREW] == 0;
  rect(x - 12, y - 11, 24, 23, MOLE);
  rect(x - 11, y - 10, 23, 22, WATER);
  hline(x - 9 + (beat / 230 + i) % 5, y + 6, 6, FOAM);
  patch(x, y, spot, open);
  if (gate) gateMark(x, y, spot, open, steering);
  if (!steering && passenger(r, i)) {
    circle(x, y, 10, SUN);
    kit(x, y - beat / 300 % 2);
  }
  if (steering && near(i, d[BOAT]) && spot != '#') markers(x, y, gate && !open);
  const int radius = 10 + beat / 180 % 2;
  if (d[PING] == i + 1) kit(x, y - beat / 180 % 2);
  if (d[ASK] == i + 1) ring(x, y, radius, open ? MILK : POPPY);
  if (i == d[BOAT]) {
    blit(ferry.sprite(), x - 10, y - 9 - d[HIGH]);
    if (d[ABOARD + i]) kit(x, y - 6);
  }
}

}  // namespace

int bends(const River& r) {
  const auto& k = reach(r);
  return k.water[2] ? 3 : k.water[1] ? 2 : 1;
}

void castOff(River& r) {
  for (auto& b : r.data) b = 0;
  for (int i = 0; i < 16; ++i) {
    if (water(r)[i] == 'S') r.data[BOAT] = i;
    if (water(r)[i] == 'B') ++r.data[CREW];
  }
}

bool validRapids(const River& r) {
  const auto* d = r.data;
  if (r.bend >= bends(r) || d[BOAT] >= 16 || d[HIGH] > 1 || d[ASK] > 16 || d[PING] > 16) return false;
  if (d[PING] && !passenger(r, d[PING] - 1)) return false;
  int missing = 0;
  for (int i = 0; i < 16; ++i) if (passenger(r, i)) ++missing;
  return missing == d[CREW] && water(r)[d[BOAT]] != '#';
}

static bool navigate(River& r, int i) {
  auto* d = r.data;
  if (i < 0 || !near(i, d[BOAT]) || water(r)[i] == '#') {
    d[FAR] = 1;
    return false;
  }
  d[FAR] = 0;
  const char tile = water(r)[i];
  if ((tile == '^' && !d[HIGH]) || (tile == 'v' && d[HIGH])) {
    d[ASK] = i + 1;
    return false;
  }
  d[BOAT] = i;
  d[ASK] = 0;
  if (d[PING] == i + 1) d[PING] = 0;
  if (passenger(r, i)) {
    d[ABOARD + i] = 1;
    --d[CREW];
  }
  if (tile != 'F' || d[CREW]) return false;
  if (r.bend + 1 == bends(r)) return true;
  ++r.bend;
  castOff(r);
  return false;
}

bool steerHouse(River& r, Touch t) {
  if ((unsigned)t.x >= 160 || (unsigned)t.y >= 160) return false;
  const int i = riverCell(t);
  if (t.seat == pilot(r)) return navigate(r, i);
  if (t.y >= 56 && t.y <= 107 && (t.x < 32 || t.x >= 128)) r.data[HIGH] = t.x >= 128;
  if (i >= 0 && passenger(r, i)) r.data[PING] = i + 1;
  return false;
}

static const char* pilotHint(const River& r) {
  if (r.data[FAR]) return "Tap next tile";
  if (ready(r)) return "Tap the ring!";
  if (r.data[ASK]) return water(r)[r.data[ASK] - 1] == '^' ? "Say UP!" : "Say DOWN!";
  if (r.data[CREW]) return "Ask where!";
  return r.stage == 1 ? "Tap next tile" : "To the flag!";
}

const char* drawRapids(const River& r, int me, int beat) {
  stream(beat / 150);
  const bool steering = pilot(r) == me;
  for (int i = 0; i < 16; ++i) square(r, i, steering, beat);
  const int n = bends(r);
  if (n > 1) for (int k = 0; k < n; ++k) {
    const int x = 80 + 10 * k - 5 * (n - 1);
    circle(x, 128, 4, INK);
    circle(x, 128, 3, k <= r.bend ? SUN : SLATE);
  }
  if (!steering) {
    tide(16, false, !r.data[HIGH]);
    tide(144, true, r.data[HIGH]);
    if (ready(r)) return "Gate open!";
    if (r.data[ASK]) return "Up or down?";
    return r.data[CREW] ? "Point to kits" : "Wait for call";
  }
  hero(me, 17, 84, false);
  for (int i = 0; i < r.data[CREW]; ++i) kit(143, 62 + 17 * i);
  if (!r.data[CREW]) {
    circle(143, 82, 9, INK);
    chevron(143, 82, r.data[HIGH], FOAM);
  }
  return pilotHint(r);
}
}  // namespace dawn
