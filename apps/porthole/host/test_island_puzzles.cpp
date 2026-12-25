// Exercise the physical puzzle gestures through the same tracker as the board.
#include "host/check.h"
#include "telemetry_queue.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "games/one-more-night/puzzles.h"
#include "gfx565.h"
#include "palette.h"

using island::Progress;
using island::Puzzles;
static int checks;
static telemetry::Queue queue;
static constexpr int N = gfx565::W * gfx565::H;
static uint16_t frame[N], base[N], extra[N];
static int pos(int x, int y) { return y * gfx565::W + x; }

struct Play {
  InputTracker finger;
  island::TripStats stats;
  Progress p;
  Puzzles puzzles;
  uint32_t ms = 0;

  explicit Play(Puzzles::Kind kind) {
    std::fill_n(base, N, 0xffff);
    std::fill_n(extra, N, 0);
    puzzles.reset(kind);
  }

  Puzzles::Result touch(bool down, int x, int y) {
    ms += 50;
    return puzzles.update(finger.step(down, x, y, ms), p, stats);
  }

  Puzzles::Result tap(int x, int y) {
    touch(true, x, y);
    return touch(false, x, y);
  }

  Puzzles::Result drag(int x, int y, int toX, int toY) {
    touch(true, x, y);
    touch(true, toX, toY);
    return touch(false, toX, toY);
  }

  void draw(uint32_t elapsed = 0) {
    std::copy_n(base, N, frame);
    puzzles.draw(p, base, elapsed, extra);
  }

  const char* events() {
    stats.close(ms, "home");
    static char body[8192];
    int n;
    CHECK(queue.batch(body, sizeof body, &n) && n == queue.size());
    queue.drop(n);
    return body;
  }
};

static void saveValidation() {
  Progress p;
  CHECK(p.valid() && !p.aligned());
  p.order[0] = 2;
  CHECK(!p.valid());
  p.order[0] = 4;
  CHECK(!p.valid());
  p = {};
  p.tiles[2] = 255;
  CHECK(!p.valid());
  p = {};
  p.paint = 512;
  CHECK(!p.valid());
}

static void tileGestures() {
  Play f(Puzzles::TILES);
  f.stats.open(pt_services_table(), 1, 0, {"tiles", "workshop", "new", 1});
  base[pos(108, 154)] = 1;
  base[pos(241, 154)] = 2;
  f.draw();
  CHECK(frame[pos(108, 154)] == 1);
  // A little jitter still turns the tile. Its top-left corner moves clockwise.
  f.touch(true, 54, 72);
  f.touch(true, 59, 75);
  CHECK(f.touch(false, 59, 75) == Puzzles::CHANGED);
  f.draw();
  CHECK(frame[pos(238, 154)] == 1 && base[pos(108, 154)] == 1);
  f.touch(true, 56, 73);
  f.touch(true, 101, 73);
  f.draw();
  CHECK(frame[pos(241, 154)] == rgb888_to_565(0x8fdfd0));
  CHECK(f.touch(false, 101, 73) == Puzzles::CHANGED);
  f.draw();
  CHECK(frame[pos(108, 154)] == 2 && frame[pos(371, 154)] == 1);
  CHECK(f.p.order[1] == 3 && f.p.tiles[1] == 0);
  CHECK(f.drag(55, 72, 17, 88) == Puzzles::IDLE);  // Off the board.
  f.touch(true, 55, 72);
  f.touch(true, 55, 112);
  f.touch(true, 55, 72);
  CHECK(f.touch(false, 55, 72) == Puzzles::IDLE);  // Returned to source.
  CHECK(f.tap(80, 30) == Puzzles::IDLE);
  f.draw();
  CHECK(frame[pos(108, 154)] == 2 && frame[pos(371, 154)] == 1);
  const auto* events = f.events();
  CHECK(strstr(events, R"("turns":1,"swaps":1)"));
  CHECK(strstr(events, R"("cancel":2)"));
  CHECK(strstr(events, R"("miss":1)"));
}

static void solveTiles() {
  Play f(Puzzles::TILES);
  CHECK(f.drag(55, 72, 55, 110) == Puzzles::CHANGED);
  CHECK(f.drag(101, 72, 101, 110) == Puzzles::CHANGED);
  CHECK(f.drag(55, 110, 101, 110) == Puzzles::CHANGED);
  CHECK(f.p.valid() && !f.p.aligned());
  f.puzzles.reset(Puzzles::TILES);  // Leaving and returning keeps the order and angles.
  for (int i = 0; i < 2; i++) CHECK(f.tap(55, 72) == Puzzles::CHANGED);
  for (int i = 0; i < 3; i++) CHECK(f.tap(55, 110) == Puzzles::CHANGED);
  CHECK(f.tap(101, 110) == Puzzles::SOLVED);
  f.draw();
  CHECK(f.p.valid() && f.p.aligned());
}

static void mural() {
  Play f(Puzzles::PAINT);
  f.stats.open(pt_services_table(), 2, 0, {"paint", "mural", "new", 4});
  f.draw();
  CHECK(frame[pos(240, 290)] == 0xffff);
  CHECK(f.touch(true, 45, 96) == Puzzles::CHANGED);
  CHECK(f.touch(true, 112, 96) == Puzzles::CHANGED);
  f.touch(false, 112, 96);
  CHECK(f.p.paint == 7);   // Crossing the wall in one sample paints the middle too.
  f.draw();
  CHECK(frame[pos(240, 290)] == 0 && frame[pos(240, 330)] == 0xffff);
  f.tap(45, 96);
  f.drag(45, 108, 112, 122);
  CHECK(f.p.paint == (7 | 8 | 16 | 256));
  f.touch(true, 112, 108);
  f.touch(true, 105, 78);
  f.touch(true, 45, 122);
  f.touch(false, 45, 122);
  CHECK(f.p.paint == (511 ^ 128));  // Leaving the wall breaks the stroke.
  f.puzzles.reset(Puzzles::PAINT);
  CHECK(f.tap(80, 34) == Puzzles::SOLVED);
  CHECK(f.p.paint == 511 && f.p.valid());
  const auto* events = f.events();
  CHECK(strstr(events, R"("paint":9)"));
  Play pots(Puzzles::PAINT);
  CHECK(pots.tap(83, 135) == Puzzles::CHANGED && pots.p.paint == 1);
  pots.drag(54, 32, 105, 32);
  CHECK(pots.p.paint == 3);
  CHECK(strstr(events, R"("miss":1)"));
}

static void boat() {
  Play f(Puzzles::BOAT);
  f.stats.open(pt_services_table(), 3, 0, {"boat", "photo", "new", 2});
  f.draw();
  const auto top = pos(137, 211);
  CHECK(frame[top] == 0xffff);
  f.draw(700);
  CHECK(frame[top] != 0xffff);
  CHECK(f.tap(80, 137) == Puzzles::IDLE);
  f.draw();
  CHECK(frame[pos(240, 154)] != 0xffff);
  f.tap(128, 80);
  f.draw();
  CHECK(frame[pos(240, 154)] == 0xffff);
  CHECK(f.tap(80, 137) == Puzzles::IDLE);
  f.draw();
  f.tap(80, 44);
  f.tap(32, 80);
  CHECK(f.tap(80, 137) == Puzzles::SOLVED);
  const auto* events = f.events();
  CHECK(strstr(events, R"("retries":2)"));
  CHECK(strstr(events, R"("miss":1)"));
}

static void balcony() {
  Play f(Puzzles::BALCONY);
  f.draw();
  const auto water = pos(80, 220);
  const uint16_t dark = frame[water];
  CHECK(dark != 0xffff && frame[pos(240, 415)] == 0xffff);
  CHECK(f.tap(80, 137) == Puzzles::IDLE);
  f.draw();
  f.tap(80, 28);
  f.draw();
  CHECK(frame[water] != dark && frame[water] != 0xffff);
  CHECK(f.tap(80, 137) == Puzzles::IDLE);
  // The sun follows the finger between stops, then settles on the nearest one.
  f.touch(true, 60, 28);
  f.touch(true, 87, 28);
  f.draw();
  CHECK(frame[pos(262, 84)] == rgb888_to_565(0xffc047) && frame[pos(240, 84)] != rgb888_to_565(0xffc047));
  f.touch(false, 87, 28);
  f.draw();
  CHECK(frame[pos(240, 84)] == rgb888_to_565(0xffc047));
  f.drag(80, 28, 108, 39);
  f.draw();
  CHECK(frame[water] == 0xffff && frame[pos(240, 280)] != 0xffff);
  f.touch(true, 84, 139);
  f.draw();
  CHECK(frame[pos(240, 415)] == 0xc618);   // The shutter dims under a finger.
  f.touch(true, 84, 120);
  f.draw();
  CHECK(frame[pos(240, 415)] == 0xffff);
  f.touch(false, 84, 120);
  CHECK(f.tap(80, 137) == Puzzles::SOLVED);
}

static void compare() {
  Play f(Puzzles::COMPARE);
  f.stats.open(pt_services_table(), 4, 0, {"compare", "photo", "new", 3});
  f.draw();
  CHECK(frame[pos(150, 222)] == 0xffff && frame[pos(330, 222)] == 0);
  const auto gold = rgb888_to_565(0xffca71);
  f.drag(80, 104, 152, 101);
  f.draw();
  CHECK(frame[pos(478, 222)] == 0xffff && frame[pos(456, 300)] == gold);   // The handle stays on its line.
  f.drag(152, 104, 130, 104);   // It can be picked up again where it rests.
  f.draw();
  CHECK(frame[pos(385, 222)] == 0xffff && frame[pos(400, 222)] == 0 && frame[pos(391, 300)] == gold);
  f.drag(130, 100, 8, 80);
  f.draw();
  CHECK(frame[pos(4, 222)] == 0 && frame[pos(24, 300)] == gold);
  f.tap(80, 127);
  const auto* events = f.events();
  CHECK(strstr(events, R"("inspect":3)"));
  CHECK(strstr(events, R"("miss":1)"));
}

int main() {
  gfx565::target(frame);
  queue.begin(nullptr, "dev");
  queue.configure({.level = telemetry::PERSONAL, .token = "test"});
  telemetry::install(&queue);
  saveValidation();
  tileGestures();
  solveTiles();
  mural();
  boat();
  balcony();
  compare();
  telemetry::install(nullptr);
  printf("test_island_puzzles: %d checks passed\n", checks);
}
