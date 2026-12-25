#include "trial.h"
#include "art.h"

namespace dawn {
namespace {
using namespace art;
constexpr int GRASS_Y = 52, TUNNEL_Y = 104;
constexpr Tile<23, 16> badger(
  "....###.........###...."
  "...#Wuu#########uuW#..."
  "...#u##vvWWWWWvv##u#..."
  "....#vWWjjWWWjjWWv#...."
  "...#vWWjjjWWWjjjWWv#..."
  "..#vWWjW#jWWWj#WjWWv#.."
  "..#vWWj##jWWWj##jWWv#.."
  "..#vWjjjjWWWWWjjjjWv#.."
  "...#vWjjWW###WWjjWv#..."
  "...#vWWWVWW#WWVWWWv#..."
  "....#vWWWWWWWWWWWv#...."
  "....#uvvWWWWWWWvvu#...."
  "...#jjjuuvvvvvuujjj#..."
  "...#vWv#jjjjjjj#vWv#..."
  "....###uuuuuuuuu###...."
  ".......#########.......");

// Picking the first shaft determines which way the seam runs on both levels.
int shaft(const Trial& t) { return t.choice == 1 ? 40 : 120; }

int dig(const Trial& t) {
  if (t.stage == 2) return 80;
  return t.stage == 4 ? 160 - shaft(t) : shaft(t);
}

int prop(const Trial& t) {
  if (t.stage == 5) return 80;
  return t.stage == 2 ? shaft(t) : 160 - shaft(t);
}

void timber(int x, int y) {
  gfx::roundRect(x - 14, y, 29, 6, BARK);
  gfx::rect(x - 13, y + 1, 27, 3, RUSSET);
  gfx::hline(x - 13, y + 1, 25, PATH);
  for (int dx : {-11, 10}) gfx::rect(x + dx, y + 2, 2, 2, INK);
}

void cutaway(const View& v) {
  gfx::clear(FOAM);
  for (int i = 0; i < 9; ++i) {
    int y = 48 - i * 11 % 21;
    gfx::circle(i * 20, y + 9, 19, LEAF);
    gfx::circle(i * 20 - 4, y + 6, 15, LIME);
    gfx::rect(i * 20 - 2, y + 13, 6, 12, FIR);
  }
  gfx::rect(0, 55, 160, 105, BARK);
  gfx::rect(0, 55, 160, 10, IVY);
  gfx::rect(0, 55, 160, 6, GRASS);
  for (int x = 2; x < 160; x += 7) {
    gfx::rect(x, 53 + x % 4, 3, 5, LIGHT);
    gfx::rect(x, 63, 5, x % 6, IVY);
    gfx::rect(x, 115, 6, x % 9, WOOD);
  }
  gfx::rect(0, 71, 160, 44, INDIGO);
  for (int x : {20, 60, 100, 140}) {
    gfx::rect(x - 4, 71, 10, 44, INK);
    gfx::rect(x - 3, 71, 6, 42, WOOD);
    gfx::rect(x - 3, 71, 2, 39, RUSSET);
    gfx::line(x, 82, x + 11, 71, RUSSET);
    gfx::line(x, 82, x - 11, 71, WOOD);
    gfx::rect(x - 4, 105, 9, 5, SLATE);
    gfx::hline(x - 4, 105, 9, ASH);
  }
  gfx::rect(0, 68, 160, 4, WOOD);
  for (int x : {40, 80, 120}) {
    timber(x, 62);
    // After the lift there's a second, deeper rock below the first shaft.
    bool dug = (x == 80 && v.t.stage >= 3) || (x == shaft(v.t) && v.t.stage == 2) ||
               (x != shaft(v.t) && v.t.stage >= 5) || v.t.stage == 6;
    if (dug) {
      gfx::roundRect(x - 11, 101, 23, 14, INK);
      gfx::roundRect(x - 11, 109, 9, 6, SLATE);
      gfx::roundRect(x + 3, 106, 8, 9, ASH);
      continue;
    }
    int y = 104;
    gfx::circle(x, y, 10, SLATE);
    gfx::circle(x - 2, y - 2, 8, ASH);
    gfx::roundRect(x - 7, y - 6, 9, 4, QUARTZ);
    gfx::line(x - 2, y - 10, x + 2, y - 6, INK);
    gfx::line(x + 2, y - 6, x - 2, y - 2, INK);
  }
  gfx::hline(0, 115, 160, OAK);
}

void sneeze(const View& v) {
  bool free = v.t.stage == 6;
  bool achoo = free && (v.t.flags || v.t.ms >= 260);
  int y = achoo ? 100 : 80 + v.beat / 360 % 2;
  gfx::blit(badger.sprite(), 69, y - 8);
  if (v.t.flags) {
    token(7, 80, 70 + v.beat / 230 % 2);
    return;
  }
  if (achoo || v.beat / 150 % 18 == 2) {
    for (int x : {76, 84}) {
      gfx::rect(x - 1, y - 3, 2, 2, INDIGO);
      gfx::hline(x - 2, y - 2, 4, INK);
    }
  }
  if (!free) return;
  if (!achoo) {
    gfx::circle(80, y, 3, ROSE);
    return;
  }
  int burst = std::min(24, (v.t.ms - 260) / 16);
  for (int s : {-1, 1}) {
    gfx::circle(80 + s * burst, 93 - burst / 2, 4, FOAM);
    gfx::circle(80 + s * (burst + 4), 91 - burst / 2, 3, MILK);
  }
  token(7, 80, 79 - burst / 2);
}

const char* directions(const View& v, int scout) {
  const Trial& t = v.t;
  if (t.stage == 1 && !t.choice) {
    if (v.me == scout) return "Ask where!";
    for (int x : {40, 120}) targetRing(x, TUNNEL_Y, v.beat);
    return "Pick a rock";
  }
  if (v.me == scout) {
    targetRing(dig(t), TUNNEL_Y, v.beat);
    if (dig(t) == 80) return "Say dig mid";
    return dig(t) == 40 ? "Say dig left" : "Say dig right";
  }
  targetRing(prop(t), GRASS_Y, v.beat);
  if (prop(t) == 80) return "Say top mid";
  return prop(t) == 40 ? "Say top left" : "Say top right";
}
}  // namespace

bool burrow(Run& r) {
  Trial& t = r.t;
  if (!t.stage) {
    r.p[0] = {80, GRASS_Y};
    r.p[1] = {80, TUNNEL_Y};
    t.stage = 1;
    return false;
  }
  if (t.stage == 3) {
    float lift = std::min(1.f, t.ms / 850.f) * (TUNNEL_Y - GRASS_Y);
    r.p[0].y = GRASS_Y + lift;
    r.p[1].y = TUNNEL_Y - lift;
    if (t.ms >= 850) t.stage++;
    return false;
  }
  if (t.stage == 6) {
    t.flags = t.ms >= 730;
    return t.flags;
  }
  int top = t.stage >= 4;
  for (int i : {0, 1}) r.p[i].x = r.slide(i, false, 40, 120);
  float below = r.p[1 - top].x;
  if (t.stage == 1) t.choice = below < 68 ? 1 : below > 92 ? 2 : 0;
  bool ready = fabsf(r.p[top].x - prop(t)) <= 13 && fabsf(below - dig(t)) <= 13;
  t.hold = ready ? t.hold + r.dt : 0;
  if (t.hold >= 300) {
    r.p[top].x = prop(t);
    r.p[1 - top].x = dig(t);
    ++t.stage;
  }
  return false;
}

const char* drawBurrow(const View& v) {
  cutaway(v);
  int top = v.t.stage >= 4;
  int x = v.p[top].x;
  if (v.t.stage == 3) {
    for (auto p : v.p) {
      gfx::rect(p.x - 1, 27, 2, p.y - 19, BARK);
      timber(p.x, p.y + 9);
    }
  } else {
    gfx::rect(x - 4, 66, 9, 22, BARK);
    gfx::rect(x - 2, 66, 4, 21, OAK);
    for (int s : {-1, 1}) gfx::line(x, 82, x + s * 10, 68, PATH);
    timber(x, 83);
    gfx::rect(x - 12, 61, 25, 3, v.t.hold ? SUN : GOLD);
  }
  if (v.t.stage != 3) sneeze(v);
  traveler(v, 0);
  traveler(v, 1);
  if (v.t.hold) {
    int spread = 9 + v.t.hold / 55;
    for (int s : {-1, 1}) {
      int chip = int(v.p[1 - top].x) + s * spread;
      gfx::rect(chip, 112 - spread, 3, 3, QUARTZ);
      gfx::rect(chip, 118 - spread, 2, 2, SUN);
    }
  }
  steps(std::max(0, v.t.stage - 1 - (v.t.stage >= 4)), 4);
  if (v.t.stage == 3) return "Swap jobs!";
  if (v.t.stage == 6) return "Achoo!";
  return directions(v, top);
}
}  // namespace dawn
