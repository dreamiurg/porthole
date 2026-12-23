// Same touch coordinates and country data as the browser atlas, scaled to the board.
#include "host/check.h"
#include <cstdio>
#include <cstring>
#include "games/one-more-night/globe.h"
#include "games/one-more-night/globe_data.h"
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
  CHECK(globe.reset());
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
  CHECK(globe.reset());
  CHECK(tap(80, 39) == Globe::PORTUGAL);
  globe.close();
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
  labels();
  printf("test_island_globe: %d checks passed\n", checks);
}
