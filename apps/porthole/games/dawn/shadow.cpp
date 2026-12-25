#include "trial.h"
#include "art.h"

namespace dawn {
namespace {
using namespace art;
using namespace gfx;

constexpr int TOP = 54, LOW = 110, MID = 82;
constexpr int START_X = 85, END_X = 124;
int across(int x, bool back) { return back ? 160 - x : x; }
int goalY(int stage) { return stage % 2 ? TOP : LOW; }
int cast(int y, bool back) { return back ? y - MID : MID - y; }

bool connected(int stage, int lampY) {
  return abs(MID + cast(lampY, stage >= 3) - goalY(stage)) <= 14;
}

void land(Run& r, int stage) {
  const int lamp = stage >= 3;
  r.t.stage = stage;
  r.p[lamp] = {lamp ? 130.f : 30.f, MID};
  r.p[1 - lamp] = {(float)across(START_X, lamp), MID};
}

constexpr Tile<19, 26> hare(
  "....uu.......uu...."
  "...uPVu.....uPVu..."
  "...uPVvu....uVvu..."
  "...uPVvu...uPVvu..."
  "...uPVvu...uPVvu..."
  "...uPVvu...uVvuu..."
  "....uVVuuuuVVvu...."
  "....uVPPPVVVvvu...."
  "...uPPVVVVVVvvvu..."
  "..uPPVVVVVVVvvvvu.."
  "..uPVVjVVVVVjvvvu.."
  "..uPVVjVVVVVjvvvu.."
  "..uVVVPPVjVPPVvvu.."
  "...uvVVPPPPPVvvu..."
  "....uuvvvvvvvuu...."
  "....uVVVVVVVVvu...."
  "...uPVVPPPPPVvvu..."
  "...uPVVPVWVPVvvu..."
  ".uuuVVVVPPPVvvvvu.."
  "uPVuVVVVVVVVVvvvu.."
  "uVvuVVvVVVVVvvuVu.."
  ".uuuuvvuuuuuvvuu..."
  "..uVVVVu...uVVVVu.."
  "..uuuuuuuuuuuuuuu.."
  ".uPPPVVVVVVVVvvvvv."
  ".uvvvvvvvvvvvvvuuu.");

void island(int x, int y) {
  roundRect(x - 15, y + 5, 31, 14, INDIGO);
  for (int d : {-10, 0, 10}) {
    roundRect(x + d - 4, y + 6, 9, 11, SLATE);
    rect(x + d - 4, y + 7, 3, 9, ASH);
  }
  roundRect(x - 15, y - 1, 31, 12, ASH);
  roundRect(x - 15, y - 1, 31, 9, QUARTZ);
  roundRect(x - 12, y - 4, 25, 6, QUARTZ);
  hline(x - 12, y - 4, 24, PATH);
  for (int d : {-9, 11}) {
    hline(x + d - 3, y + 7, 6, IVY);
    rect(x + d, y + 7, 2, d < 0 ? 8 : 5, FIR);
    rect(x + d - 2, y + 6, 3, 2, LEAF);
  }
}

void glass(int x, int y, bool lit) {
  roundRect(x - 8, y - 10, 17, 20, BARK);
  roundRect(x - 7, y - 9, 15, 18, lit ? GOLD : ASH);
  roundRect(x - 5, y - 7, 11, 14, lit ? WATER : SLATE);
  for (int i = 0; i < 6; i++) hline(x + 1 - i, y - 5 + i, 3, lit ? MILK : QUARTZ);
  rect(x + 2, y + 1, 2, 2, lit ? FOAM : QUARTZ);
  hline(x - 5, y + 8, 11, lit ? SUN : QUARTZ);
}

void ruins(bool back, int beat) {
  gfx::clear(INDIGO);
  for (int i = 0; i < 14; i++) {
    const int x = i * 13;
    const int y = (i * 43) % 31;
    rect(x, y, 11, 48, SLATE);
    rect(x, y, 2, 43, ASH);
    roundRect(x - 2, y, 15, 4, ASH);
  }
  circle(80, 90, 65, MAUVE);
  circle(80, 90, 57, ASH);
  for (int i = 0; i < 12; i++) {
    const int x = (17 * i + 9) % 130 + 15, y = (41 * i + beat / 140) % 116 + 30;
    hline(x - 1, y, 3, QUARTZ);
    pixel(x, y - 1, QUARTZ);
  }
  const int x = across(30, back);
  roundRect(x - 12, 49, 25, 75, SLATE);
  for (int y = 50; y < 121; y += 10) {
    roundRect(x - 12, y, 23, 9, QUARTZ);
    hline(x - 11, y, 21, PATH);
  }
  for (int d : {-1, 1}) {
    for (int i = -5; i <= 5; i++) rect(x + i, MID + d * (29 - abs(i)) - 1, 1, 3, INK);
  }
  island(across(70, back), MID);
  island(across(END_X, back), TOP);
  island(across(END_X, back), LOW);
}

// Trace the silhouette from the very same stone rabbit, feet first.
void rabbitShadow(bool back, int lampY, bool lit) {
  const int delta = cast(lampY, back);
  const int span = 37 + std::min(abs(delta), 15);
  for (int i = 0; i < span; i++) {
    const int x = across(67 + i, back);
    const int y = MID + 7 + i * delta / (END_X - 67);
    const int row = 25 - i * 26 / span;
    for (int j = 0; j < 19; j++) {
      if (hare.px[row * 19 + j] == C_T) continue;
      const int yy = y + (j - 9) * 3 / 2;
      rect(x, yy - 1, 1, 2, INK);
      if (lit && (j == 0 || hare.px[row * 19 + j - 1] == C_T)) pixel(x, yy - 2, SUN);
      if (lit && (j == 18 || hare.px[row * 19 + j + 1] == C_T)) pixel(x, yy + 1, SUN);
    }
  }
  blit(hare.sprite(), across(64, back) - 9, 63, back);
}

void light(const View& v, int lamp) {
  const int x = across(42, lamp), y = (int)v.p[lamp].y + 4;
  const int pivot = across(67, lamp);
  const int start = lamp ? 106 : x, h = lamp ? 2 * (MID + 4) - y : y;
  if (lamp) line(x, y, start, h, SUN);
  for (int d = -2; d <= 2; d++) line(start, h + d, pivot, MID + 5 + 2 * d, d ? GOLD : MILK);
  if (lamp) {
    roundRect(start - 5, h - 6, 11, 13, GOLD);
    rect(start - 3, h - 4, 7, 9, WATER);
    line(start - 2, h + 2, start + 2, h - 2, MILK);
  }
  circle(x, y, 8 + (v.beat / 300) % 2, ORANGE);
  circle(x, y, 6, SUN);
  traveler(v, lamp);
  roundRect(x - 4, y - 6, 9, 12, BARK);
  rect(x - 3, y - 4, 7, 8, GOLD);
  rect(x - 2, y - 3, 4, 6, MILK);
  hline(x - 2, y - 6, 5, PATH);
}

const char* instruction(int stage, bool holding, bool lit) {
  if (holding) {
    if (lit) return "Hold still!";
    return stage >= 3 ? "Glass up/down" : "Lamp up/down";
  }
  if (lit) return stage >= 3 ? "Walk left!" : "Walk right!";
  return (stage == 1 || stage == 4) ? "Say DOWN!" : "Say UP!";
}
}  // namespace

bool shadow(Run& r) {
  auto& t = r.t;
  if (!t.stage) {
    land(r, 1);
    return false;
  }
  const int lamp = t.stage >= 3;
  auto& bearer = r.p[lamp];
  auto& walker = r.p[1 - lamp];
  if (!t.hold) {
    bearer.y = r.slide(lamp, true, TOP, LOW);
    if (!connected(t.stage, lroundf(bearer.y))) return false;
    const auto& stick = r.input[1 - lamp];
    if (!stick.tilt && fabsf(stick.aim.y - goalY(t.stage)) > 40) return false;
    const int from = across(START_X, lamp), to = across(END_X, lamp);
    walker.x = r.slide(1 - lamp, false, std::min(from, to), std::max(from, to));
    walker.y = MID + (goalY(t.stage) - MID) * (walker.x - from) / (to - from);
    if (fabsf(to - walker.x) > 13) return false;
    walker = {(float)to, (float)goalY(t.stage)};
  }
  t.hold = std::min<unsigned>(600, t.hold + r.dt);
  if (t.hold < 600) return false;
  if (t.stage == 4) return true;
  land(r, t.stage + 1);
  return false;
}

const char* drawShadow(const View& v) {
  const int s = v.t.stage, lamp = s >= 3;
  const auto walker = v.p[1 - lamp];
  const bool lit = connected(s, v.p[lamp].y);
  const int end = across(END_X, lamp);
  ruins(lamp, v.beat);
  light(v, lamp);
  rabbitShadow(lamp, v.p[lamp].y, lit);
  for (int y : {TOP, LOW}) {
    const bool goal = goalY(s) == y && lit;
    if (!v.t.hold || !goal) glass(end, y, goal);
    if (goal) targetRing(end, y, v.beat);
  }
  if (!lit && walker.x != across(START_X, lamp)) {
    roundRect(walker.x - 10, walker.y + 6, 21, 9, SLATE);
    roundRect(walker.x - 10, walker.y + 5, 21, 6, QUARTZ);
  }
  if (s == 4 && v.t.hold) {
    island(89, 104);
    token(10, 89, 103 - (v.beat / 300) % 2);
  }
  traveler(v, 1 - lamp);
  steps(s - 1 + (v.t.hold != 0), 4);
  if (v.t.hold) return s == 2 ? "Swap jobs!" : "Safe!";
  return instruction(s, v.me == lamp, lit);
}
}  // namespace dawn
