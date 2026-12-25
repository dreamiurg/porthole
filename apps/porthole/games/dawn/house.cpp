#include "trial.h"
#include "art.h"
#include "bun_art.h"

namespace dawn {
namespace {
using namespace art;
using namespace gfx;

constexpr int PASS = 1500;
bool left(int stage) { return stage == 1 || stage == 4; }
bool high(int stage) { return stage % 2; }

void board(Run& r, int stage) {
  r.t.stage = stage;
  const int pilot = stage >= 3;
  r.p[pilot] = {80, 79};
  r.p[1 - pilot] = {pilot ? 34.f : 126.f, 82};
}

constexpr Tile<15, 14> beaver(
  "...tt.....tt..."
  "..thhttttthht.."
  "..tbhhhhcccbt.."
  "..thhhhhhccct.."
  ".thhhhhhhhccct."
  ".thh##hhh##cct."
  ".thhhP###PPcct."
  ".thPPPP#PPPPct."
  "..tPPPtttPPPt.."
  "...tttWWWttt..."
  "..thhcWWWchht.."
  ".tchhccccchhct."
  ".tbccbbbbcccbt."
  "..ttttttttttt..");

}  // namespace

static void kit(int x, int y) { gfx::blit(beaver.sprite(), x - 7, y - 7); }

static void cabin(int x, int y, int beat, bool awake) {
  roundRect(x - 16, y + 30, 34, 6, MOLE);
  hline(x - 11, y + 35, 16, FOAM);
  roundRect(x - 16, y + 12, 33, 20, BARK);
  rect(x - 15, y + 14, 31, 15, PATH);
  for (int d : {-1, 1}) {
    const int a = x + d * 8;
    const int bob = (beat / 520 + (d > 0)) % 2;
    kit(a, y + 22 - bob);
    if (awake) {
      for (int eye : {-3, 3}) {
        rect(a + eye - 1, y + 18 - bob, 2, 3, INK);
        pixel(a + eye - 1, y + 18 - bob, MILK);
      }
    }
  }
  roundRect(x - 17, y + 28, 35, 5, BARK);
  hline(x - 16, y + 29, 33, PATH);
  hline(x - 16, y + 30, 33, OAK);
  for (int i = 0; i < 3; i++) {
    const int l = x - 14 - 2 * i, top = y + 3 + 3 * i;
    roundRect(l, top, 29 + 4 * i, 5, FOX);
    rect(l + 1, top, 27 + 4 * i, 3, EMBER);
    for (int k = l + 2; k < x + 12; k += 6) hline(k, top, 4, ORANGE);
  }
  if (!awake) {
    const int z = y + 9 - beat / 210 % 5;
    const int a = x + (x <= 80 ? 11 : -11);
    hline(a - 2, z, 5, MILK);
    line(a + 1, z + 1, a - 1, z + 3, MILK);
    hline(a - 2, z + 4, 5, MILK);
  }
}

namespace {
void bridge(int y) {
  for (int x : {42, 113}) {
    rect(x, y - 8, 6, 20, BARK);
    rect(x + 1, y - 7, 3, 17, RUSSET);
    hline(x + 1, y - 8, 4, PATH);
  }
  rect(42, y - 5, 77, 12, BARK);
  for (int x = 43; x < 118; x += 5) {
    rect(x, y - 4, 4, 8, OAK);
    hline(x, y - 4, 4, PATH);
    pixel(x + 1, y + 2, WOOD);
  }
  hline(42, y + 5, 77, RUSSET);
}

void arrow(int x, int y, int dx, int dy, bool say = false) {
  if (say) {
    roundRect(x - 9, y - 8, 19, 17, INK);
    roundRect(x - 8, y - 7, 17, 15, MILK);
    for (int i = 0; i < 5; ++i) hline(x - 5, y + 7 + i, 5 - i, MILK);
  } else circle(x, y, 7, INK);
  const int color = say ? INK : SUN;
  for (int i = -4; i <= 4; i++) {
    int d = 1 - abs(i);
    if (dx) hline(x + dx * d - 1, y + i, 4, color);
    else rect(x + i, y + dy * d - 1, 1, 4, color);
  }
}

// Only the roof sees the height of the crossing. Only the bank sees the clear channel.
void crossing(const View& v, bool pilot, int y) {
  const int s = v.t.stage;
  if (!pilot || v.t.hold) shoal(y, left(s));
  if (pilot && !high(s) && !v.t.hold) bridge(y);
  if ((pilot || v.t.hold) && high(s)) {
    for (int x = 49; x < 114; x += 10) {
      roundRect(x, y, 8, 5, MOLE);
      roundRect(x, y - 1, 7, 4, ASH);
      hline(x + 1, y - 1, 4, QUARTZ);
      hline(x + 2, y + 4, 6, FOAM);
    }
  }
}

void sluice(int x, int y) {
  roundRect(x - 6, 46, 13, 73, BARK);
  rect(x - 4, 47, 9, 70, OAK);
  rect(x - 1, 49, 3, 65, WOOD);
  for (int h = 50; h <= 114; h += 8) hline(x - 4, h, 3, PATH);
  const int gate = x < 80 ? 40 : 111;
  roundRect(gate, y - 3, 10, 7, BARK);
  rect(gate + 1, y - 2, 8, 4, GOLD);
  hline(gate + 2, y - 2, 6, SUN);
}

void guides(const View& v, bool roof, Point lever) {
  const int s = v.t.stage;
  if (roof) {
    for (int d : {-1, 1}) arrow(80 + d * 30, 81, d, 0);
    arrow(80, 45, 0, high(s) ? -1 : 1, true);
  } else {
    for (int d : {-1, 1}) arrow(lever.x, 82 + d * 28, 0, d);
    arrow(left(s) ? 61 : 99, 45, left(s) ? -1 : 1, 0, true);
  }
}

const char* call(int stage, bool pilot) {
  if (pilot) return high(stage) ? "Say UP!" : "Say DOWN!";
  return left(stage) ? "Say LEFT!" : "Say RIGHT!";
}
}  // namespace

bool house(Run& r) {
  auto& t = r.t;
  if (!t.stage) {
    board(r, 1);
    return false;
  }
  const int pilot = t.stage >= 3;
  auto& rider = r.p[pilot];
  auto& lever = r.p[1 - pilot];
  if (!t.hold) {
    rider.x = r.slide(pilot, false, 53, 107);
    lever.y = r.slide(1 - pilot, true, 54, 110);
    rider.y = 79 + (lever.y - 82) / 4;
    if (left(t.stage) ? rider.x > 67 : rider.x < 93) return false;
    if (high(t.stage) ? lever.y > 69 : lever.y < 95) return false;
  }
  // The current takes over once both choices agree. Settle in the middle of the gap.
  t.hold = std::min<unsigned>(PASS, t.hold + r.dt);
  const float speed = r.dt * 0.063f;
  rider.x += std::clamp((left(t.stage) ? 53 : 107) - rider.x, -speed, speed);
  if (t.hold < PASS) return false;
  if (t.stage == 4) return true;
  if (t.stage == 2) board(r, 3);
  else t.stage++;
  return false;
}

const char* drawHouse(const View& v) {
  const int s = v.t.stage, pilot = s >= 3;
  const bool roof = v.me == pilot;
  const auto rider = v.p[pilot], lever = v.p[1 - pilot];
  const int drift = v.t.hold / 15, y = 45 + drift;
  stream((s - 1) * 100 + drift);
  crossing(v, roof, y);
  sluice(lever.x, lever.y);
  if (!v.t.hold) guides(v, roof, lever);
  const int x = 80 + (int)(rider.x - 80) * 2 / 3;
  if (v.t.hold >= 1000 && !high(s)) {
    const int dock = s == 2 ? 113 : 33;
    roundRect(dock, 96, 15, 22, BARK);
    for (int h = 97; h < 117; h += 5) rect(dock + 1, h, 13, 4, OAK);
  }
  cabin(x, rider.y, v.beat, s == 4 && v.t.hold >= 1000);
  traveler(v, 0);
  traveler(v, 1);
  if (v.t.hold && !high(s)) bridge(y);
  steps(s - 1 + (v.t.hold != 0), 4);
  if (!v.t.hold) return call(s, roof);
  if (s == 2 && v.t.hold >= 800) return "Swap jobs!";
  return high(s) ? "Float over!" : "Duck down!";
}
}  // namespace dawn
