// Same touch coordinates and country data as the browser atlas, scaled to the board.
#include "host/check.h"
#include <cstdio>
#include <cstring>
#include "games/one-more-night/globe.h"
#include "games/one-more-night/globe_data.h"
#include "games/one-more-night/north_map.h"
#include "gfx565.h"
#include "palette.h"
#include "uk_fonts.h"

using island::Globe;
namespace {
int checks = 0;
uint16_t pixels[480 * 480];
InputTracker finger;
Globe globe;

Globe::Result tap(int x, int y) {
  CHECK(globe.update(finger.step(true, x, y, 0), 0) == Globe::NONE);
  return globe.update(finger.step(false, x, y, 60), 60);
}
void drag(int dx, int dy) {
  globe.update(finger.step(true, 80, 80, 0), 0);
  CHECK(globe.update(finger.step(true, 80 + dx, 80 + dy, 30), 30) == Globe::SPIN);
  CHECK(globe.update(finger.step(true, 80 + dx, 80 + dy, 60), 60) == Globe::NONE);
  CHECK(globe.update(finger.step(false, 0, 0, 90), 90) == Globe::NONE);
}

void atlas() {
  CHECK(globe.reset(nullptr));
  globe.draw(0);
  CHECK(pixels[0] == 0 && pixels[112 * 480 + 108] == 0 && pixels[112 * 480 + 372] == 0);
  CHECK(tap(57, 39) == Globe::PORTUGAL);
  globe.update(finger.step(true, 80, 39, 0), 0);
  CHECK(globe.update(finger.step(true, 86, 39, 20), 20) == Globe::SPIN);
  CHECK(globe.update(finger.step(true, 80, 39, 40), 40) == Globe::NONE);
  CHECK(globe.update(finger.step(false, 80, 39, 60), 60) == Globe::NONE);
  CHECK(tap(80, 39) == Globe::PORTUGAL);
  CHECK(tap(82, 55) == Globe::PORTUGAL);
  drag(-52, 26);   // 37.36 E, 45.18 N
  CHECK(tap(77, 80) == Globe::INSPECT);
  CHECK(strcmp(globe.country(), "Ukraine") == 0);   // Crimea
  globe.draw(0);
  CHECK(pixels[240 * 480 + 231] == rgb888_to_565(0xf68455));
  CHECK(tap(74, 72) == Globe::INSPECT && strcmp(globe.country(), "Ukraine") == 0);
  CHECK(tap(65, 68) == Globe::INSPECT && strcmp(globe.country(), "Poland") == 0);
  CHECK(tap(82, 65) == Globe::MISS && !globe.country());
  CHECK(tap(80, 39) == Globe::SPIN);
  CHECK(tap(80, 39) == Globe::PORTUGAL);
  for (int dy : {-79, -79, 79, 79, 79, 79}) { drag(68, dy); globe.draw(0); }
  globe.close();
  CHECK(tap(80, 39) == Globe::NONE);
  CHECK(globe.reset(nullptr));
  CHECK(tap(80, 39) == Globe::PORTUGAL);
  globe.close();
}

void iceland() {
  CHECK(globe.reset(nullptr, true));
  pixels[42 * 480 + 240] = pixels[116 * 480 + 80] = pixels[395 * 480 + 240] = 0;
  globe.draw(0);
  CHECK(!pixels[42 * 480 + 240] && !pixels[116 * 480 + 80] && !pixels[395 * 480 + 240]);
  CHECK(tap(80, 15) == Globe::MISS);
  CHECK(tap(40, 75) == Globe::MISS);
  CHECK(tap(55, 49) == Globe::INSPECT && strcmp(globe.country(), "Portugal") == 0);
  CHECK(tap(82, 49) == Globe::INSPECT && strcmp(globe.country(), "Portugal") == 0);
  globe.draw(0);
  CHECK(tap(80, 132) == Globe::SPIN);
  globe.draw(0);
  CHECK(tap(78, 72) == Globe::ICELAND);
  CHECK(tap(81, 70) == Globe::ICELAND && globe.country());  // just offshore
  CHECK(tap(106, 72) == Globe::ICELAND);   // tap the country name
  CHECK(globe.reset(nullptr, true));
  drag(6, 46);
  CHECK(tap(78, 72) == Globe::ICELAND);
  drag(70, -72);
  globe.draw(0);
  globe.close();
}

void ducks() {
  island::NorthMapSave s;
  island::TripStats stats;
  auto swim = [&](int x, int y) { return northMapTap(s, true, x, y, stats); };
  CHECK(s.valid() && !swim(84, 132));   // rock
  CHECK(!swim(396, 245) && (s.flock[0] & 31) == 19);
  drawNorthMap(s, true, 0);
  CHECK(!swim(240, 410) && s.flock[0] == 9);   // Undo restores collected ducklings too
  CHECK(!swim(396, 336) && !swim(240, 336) && !swim(240, 132));
  CHECK(!swim(318, 132) && !swim(318, 336) && !swim(396, 336));
  drawNorthMap(s, true, 600);
  CHECK(!swim(396, 200) && !swim(162, 200) && !swim(162, 268) && !swim(84, 268));
  drawNorthMap(s, true, 1200);
  CHECK(swim(84, 336) && s.valid());
  s.reset(true);
  CHECK(s.flock[0] == 9 && !s.flock[1]);
  s.flock[0] = 4;
  CHECK(!s.valid());
}

void road() {
  island::NorthMapSave s;
  island::TripStats stats;
  auto tapRoad = [&](int x, int y) { return northMapTap(s, false, x, y, stats); };
  CHECK(!tapRoad(240, 398) && !s.drive());
  gfx565::clear(rgb888_to_565(0x556478));
  pixels[243 * 480 + 138] = rgb888_to_565(0xfff2cf);
  for (int i = 0; i < 3; i++) CHECK(!tapRoad(138, 243));
  drawNorthMap(s, false, 0);
  CHECK(pixels[244 * 480 + 138] == rgb888_to_565(0xffcf45));
  CHECK(!tapRoad(138, 321) && !tapRoad(138, 321) && !tapRoad(216, 321));
  for (int i = 0; i < 3; i++) CHECK(!tapRoad(294, 321));
  CHECK(!tapRoad(294, 243) && !tapRoad(294, 165) && !tapRoad(294, 165));
  CHECK(s.valid() && s.drive());
  drawNorthMap(s, false, 0);
  CHECK(tapRoad(240, 398));
  s.reset(false);
  CHECK(!s.drive() && s.valid());
  s.turns |= 2 << 4;  // bridge only has two orientations
  CHECK(!s.valid());
}

void labels() {
  for (const char* name : island::earth::NAMES) {
    if (!name) continue;
    for (const char* p = name; *p; p++) assert(font::glyphIndex(ukfont::FONT24, *p));
    int h = font::textHeight(ukfont::FONT24, name, 282, -2);
    CHECK(gfx565::inCircle(391, 367 + h / 2));
  }
}
}  // namespace
int main() {
  gfx565::target(pixels);
  atlas();
  iceland();
  ducks();
  road();
  labels();
  printf("test_island_globe: %d checks passed\n", checks);
}
