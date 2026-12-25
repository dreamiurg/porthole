#include "trial.h"
#include "art.h"

namespace dawn {
namespace {
using namespace art;
constexpr int LEFT = 36, RIGHT = 124, SHORE = 110, HIGH = 50, LOW = 82;
constexpr int SWING_MS = 2500;

int rung(int stage) { return stage == 1 || stage == 4 ? HIGH : LOW; }
int light(int stage) { return stage == 1 || stage == 4 ? LEFT : RIGHT; }

Point swingingBell(int ms) {
  float arc = ms * (6.2831853f / SWING_MS);
  return {80 + 19 * sinf(arc), 68 - 5 * cosf(2 * arc)};
}

void lake(int beat) {
  gfx::clear(MAUVE);
  gfx::circle(80, 76, 61, ROSE);
  gfx::circle(80, 75, 49, PEACH);
  for (int x = 0; x < 170; x += 13) {
    int y = 75 - x * 7 % 32;
    for (int i = 0; i < 16; ++i) gfx::rect(x - i, y + 2 * i, 2 * i + 1, 2, INDIGO);
    gfx::rect(x - 6, y + 31, 14, 22, INDIGO);
  }
  gfx::rect(0, 89, 160, 71, SHADE);
  gfx::hline(0, 89, 160, FOAM);
  for (int i = 0; i < 21; ++i) {
    int x = i * 59 % 161 + (beat / 320 + i) % 5;
    gfx::hline(x, 93 + i * 17 % 53, i % 7 + 6, i % 3 ? MOLE : WATER);
  }
}

void lily(int x) {
  gfx::roundRect(x - 17, 117, 34, 6, FIR);
  gfx::roundRect(x - 16, 116, 32, 4, LEAF);
  gfx::hline(x - 12, 116, 22, LIME);
  gfx::roundRect(x - 14, 122, 24, 2, WATER);
}

void branch(int x, int y, int endX, int endY) {
  for (int i = -4; i <= 4; ++i) {
    uint8_t c = abs(i) == 4 ? BARK : i < -1 ? PATH : OAK;
    if (abs(x - endX) > abs(y - endY)) gfx::line(x, y + i, endX, endY + i, c);
    else gfx::line(x + i, y, endX + i, endY, c);
  }
}

void antler(int x, int side, int stage) {
  int trunk = 80 + side * 44;
  branch(x + side * 14, 68, trunk, 45);
  branch(trunk, 82, trunk, 35);
  branch(trunk, 66, trunk + side * 14, 50);
  branch(trunk, 48, trunk - side * 9, 30);
  for (int y : {HIGH, LOW}) {
    int loop = side == -1 ? (y == HIGH ? 1 : 2) : (y == HIGH ? 4 : 3);
    if (stage > loop) {
      gfx::circle(trunk + side * 5, y + 3, 4, LEAF);
      gfx::hline(trunk + side * 5 - 2, y + 2, 5, LIGHT);
      continue;
    }
    for (int i : {-3, 3}) {
      gfx::roundRect(trunk - 9, y + i - 2, 19, 6, BARK);
      gfx::roundRect(trunk - 8, y + i - 1, 17, 3, RUSSET);
      gfx::hline(trunk - 6, y + i - 1, 9, PEACH);
    }
    gfx::line(trunk - 6, y - 6, trunk + 5, y + 6, GOLD);
  }
}

void face(int x, int look, bool asleep, bool free) {
  for (int side : {-1, 1}) {
    int ear = x + side * 25;
    gfx::circle(ear, 62, 9, BARK);
    gfx::circle(ear, 61, 7, OAK);
    gfx::circle(ear, 61, 4, ROSE);
  }
  gfx::circle(x, 74, 26, BARK);
  gfx::circle(x, 73, 24, RUSSET);
  gfx::circle(x - 2, 71, 22, OAK);
  for (int side : {-1, 1}) {
    int eye = x + side * 12;
    gfx::circle(eye, 73, 8, PATH);
    gfx::roundRect(eye - 5, 78, 10, 4, ROSE);
    if (asleep) {
      gfx::roundRect(eye - 5, 72, 11, 3, BARK);
      gfx::hline(eye - 3, 75, 7, BARK);
    } else {
      gfx::circle(eye, 70, 6, MILK);
      gfx::circle(eye + look, 71, 4, INK);
      gfx::rect(eye + look - 2, 69, 2, 2, MILK);
    }
    gfx::circle(x + side * 5, 85, 10, PATH);
    gfx::circle(x + side * 5 - 1, 83, 8, MILK);
  }
  for (int side : {-1, 1}) {
    gfx::line(x + look, 86, x + look + side * 4, 88, BARK);
    if (free) gfx::line(x + side * 4, 88, x + side * 7, 85, BARK);
  }
  gfx::roundRect(x - 6 + look, 78, 13, 7, BARK);
  gfx::roundRect(x - 4 + look, 81, 9, 5, INK);
  gfx::rect(x - 4 + look, 79, 4, 2, ASH);
  for (int y : {54, 58}) gfx::roundRect(x - 2, y, 5, 3, PATH);
  gfx::roundRect(x - 18, 95, 37, 3, WATER);
  gfx::hline(x - 11, 95, 15, FOAM);
}

void firefly(const View& v, int guide) {
  int x = v.p[guide].x;
  int glow = guide ? 160 - x - 13 : x + 13;
  if (guide) {
    for (int i = 1; i < 13; ++i)
      gfx::rect(x + (glow - x) * i / 13, 112 - i, 2, 2, FOAM);
    gfx::hline(glow - 5, 105, 11, SUN);
  }
  token(0, glow, 97 + v.beat / 330 % 2);
}

const char* untangle(const View& v, int guide) {
  int stage = v.t.stage;
  if (v.t.step) {
    if (v.me != guide) return "Got the loop!";
    targetRing(160 - light(stage), SHORE, v.beat);
    return light(stage) == LEFT ? "Pull right!" : "Pull left!";
  }
  if (v.me == guide) {
    targetRing(guide ? RIGHT : LEFT, rung(stage), v.beat);
    return rung(stage) == LOW ? "Say go low" : "Say go high";
  }
  targetRing(light(stage), SHORE, v.beat);
  return light(stage) == LEFT ? "Say go left" : "Say go right";
}

bool unhook(Run& r) {
  auto& t = r.t;
  const int guide = t.stage > 2;
  float x = r.p[guide].x = r.slide(guide, false, LEFT, RIGHT);
  if (t.step) return fabsf(x - (160 - light(t.stage))) <= 13;
  float y = r.p[1 - guide].y = r.slide(1 - guide, true, HIGH, LOW);
  bool loose = fabsf(x - light(t.stage)) <= 13 && fabsf(y - rung(t.stage)) <= 13;
  t.hold = loose ? t.hold + r.dt : 0;
  if (t.hold < 300) return false;
  if (t.stage % 2) return true;
  t.step = 1;  // The climber has the last loop. Pull from the far bank.
  return false;
}
}  // namespace

bool giant(Run& r) {
  Trial& t = r.t;
  if (!t.stage) {
    r.p[0] = {80, SHORE};
    r.p[1] = {LEFT, 66};
    t.stage = 1;
    return false;
  }
  if (t.stage == 5) {
    t.ms %= SWING_MS;
    for (int i : {0, 1}) r.p[i].y = r.slide(i, true, HIGH, SHORE);
    if (fabsf(r.p[0].y - r.p[1].y) > 24) return false;
    t.flags = catches(r.p[0], r.p[1], swingingBell(t.ms));
    if (t.flags) r.p[0].y = r.p[1].y = SHORE;
    return t.flags;
  }
  if (unhook(r)) {
    t.step = 0;
    ++t.stage;
    if (t.stage == 3 || t.stage == 5) {
      r.p[0] = {RIGHT, t.stage == 3 ? 66.f : float(SHORE)};
      r.p[1] = {LEFT, SHORE};
    }
  }
  return false;
}

const char* drawGiant(const View& v) {
  int stage = v.t.stage;
  int guide = stage > 2;
  bool free = stage == 5;
  int offset = free ? 0 : (int(v.p[guide].x) - 80) * (guide ? -1 : 1);
  int head = 80 + offset / 8;
  lake(v.beat);
  lily(LEFT);
  lily(RIGHT);
  if (!free && abs(offset) < 24) lily(v.p[guide].x);
  for (int side : {-1, 1}) antler(head, side, stage);
  face(head, offset / 17, (stage <= 1 && abs(offset) < 10) || v.beat / 140 % 19 == 2, free);
  if (free && !v.t.flags) {
    Point bell = swingingBell(v.t.ms);
    gfx::line(LEFT, v.p[1].y, RIGHT, v.p[0].y, INK);
    gfx::line(LEFT, v.p[1].y - 1, RIGHT, v.p[0].y - 1, SUN);
    token(7, lroundf(bell.x), lroundf(bell.y));
    targetRing(v.p[v.me].x, 68, v.beat);
  } else if (v.t.step) {
    gfx::line(v.p[1 - guide].x, rung(stage), v.p[guide].x, SHORE, SUN);
    gfx::line(v.p[1 - guide].x, rung(stage) + 1, v.p[guide].x, SHORE + 1, RUSSET);
  } else if (!free) {
    firefly(v, guide);
  }
  traveler(v, 0);
  traveler(v, 1);
  steps(std::max(stage - 1, 0) + (v.t.flags == 1), 5);
  if (!free) return untangle(v, guide);
  if (v.p[v.me].y < 60) return "Go down!";
  return v.p[v.me].y > 76 ? "Go up!" : "Wait for pal!";
}
}  // namespace dawn
