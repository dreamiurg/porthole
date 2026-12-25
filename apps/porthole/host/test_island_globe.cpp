// Same touch coordinates and country data as the browser atlas, scaled to the board.
#include "host/check.h"
#include <cstdio>
#include <cstring>
#include <utility>
#include "games/one-more-night/globe.h"
#include "earth_data.h"
#include "games/one-more-night/north_cards.h"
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
  std::fill_n(pixels, 480 * 480, 0x1234);
  CHECK(globe.reset(nullptr, true));
  globe.draw(0);
  auto baked = [](int x, int y) { return pixels[y * 480 + x] == 0x1234; };
  for (const auto& [x, y] : {std::pair{240, 42}, {80, 116}, {240, 395}, {136, 395}, {343, 395}, {240, 362}, {240, 429}, {114, 116}, {366, 116}, {80, 150}})
    CHECK(baked(x, y));
  // Nothing baked shows through around the buttons or at the edge of the glass.
  for (const auto& [x, y] : {std::pair{133, 395}, {347, 395}, {240, 358}, {136, 362}, {344, 430}, {119, 116}, {361, 116}, {80, 156}, {3, 219}})
    CHECK(!baked(x, y));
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
  using island::MapMove;
  auto swim = [&](int x, int y) { return northMapTap(s, true, x, y, stats) == MapMove::Won; };
  CHECK(s.valid() && !swim(84, 132));   // rock
  CHECK(!swim(396, 245) && (s.flock[0] & 31) == 19);
  drawNorthMap(s, true, 0, false);
  CHECK(!swim(240, 410) && s.flock[0] == 9);   // Undo restores collected ducklings too
  CHECK(!swim(396, 336) && !swim(240, 336) && !swim(240, 132));
  CHECK(!swim(318, 132) && !swim(318, 336) && !swim(396, 336));
  drawNorthMap(s, true, 600, false);
  CHECK(!swim(396, 200) && !swim(162, 200) && !swim(162, 268) && !swim(84, 268));
  drawNorthMap(s, true, 1200, false);
  CHECK(!ducksHome(s) && !swim(84, 336) && s.valid() && ducksHome(s));
  s.reset(true);
  CHECK(s.flock[0] == 9 && !s.flock[1]);
  s.flock[0] = 4;
  CHECK(!s.valid());
}

// A swipe takes the same step as the arrow on that side, so one Undo takes it back.
void duckSwipes() {
  using island::MapMove;
  island::NorthMapSave s, tapped;
  island::TripStats stats;
  auto swipe = [&](int dx, int dy, int y = 80) {
    Input in;
    in.downX = 80; in.downY = y; in.x = 80 + dx; in.y = y + dy;
    return duckSwipe(s, in, stats);
  };
  northMapTap(tapped, true, 396, 245, stats);
  CHECK(swipe(7, 30) == MapMove::Swam && !memcmp(&s, &tapped, sizeof s));   // down, a little to the right
  CHECK(northMapTap(s, true, 240, 410, stats) == MapMove::None && s.flock[0] == 9 && !s.flock[1]);
  const auto before = s;
  CHECK(swipe(33, 0) == MapMove::Stuck);                            // the bank
  CHECK(northMapTap(s, true, 396, 200, stats) == MapMove::Stuck);    // the mother duck
  CHECK(swipe(5, -5) == MapMove::None);                            // no longer than a tap
  CHECK(swipe(0, -37, 137) == MapMove::None);   // began on Undo
  CHECK(!memcmp(&s, &before, sizeof s));
  gfx565::clear(0x1234);
  drawNorthMap(s, true, 0, false);
  const int beside = (200 + 44) * 480 + 396 + 14;
  CHECK(pixels[beside] == 0x1234);
  drawNorthMap(s, true, 0, true);
  CHECK(pixels[beside] == rgb888_to_565(0xfff495));
  MapMove last = MapMove::Swam;
  for (const char* p = "DLURDRULDLD"; *p; ++p) {
    CHECK(last == MapMove::Swam && !ducksHome(s));
    last = swipe(*p == 'R' ? 20 : *p == 'L' ? -20 : 0, *p == 'D' ? 20 : *p == 'U' ? -20 : 0);
  }
  CHECK(last == MapMove::Swam && s.valid() && ducksHome(s));
}

void nest() {
  island::NorthMapSave s;
  s.flock[0] = 15 | 63 << 6;
  gfx565::clear(0x1234);
  drawNorthMap(s, true, 0, false);
  bool inside = true;
  for (int y = 0; y < 480; ++y) for (int x = 0; x < 480; ++x)
    inside &= pixels[y * 480 + x] == 0x1234 || gfx565::inCircle(x, y);
  CHECK(inside);   // The nest fits on the round glass.
}

// She passes the ducklings one by one, about half a second for the longest lane.
void swims() {
  island::NorthMapSave s;
  island::TripStats stats;
  CHECK(!duckSwimMs(s));
  northMapTap(s, true, 396, 245, stats);
  northMapTap(s, true, 240, 336, stats);   // left from 19, past 18
  CHECK((s.flock[0] & 31) == 17 && duckSwimMs(s) == 310);
  auto at = [&](uint32_t left) {
    gfx565::clear(0x1234);
    drawNorthMap(s, true, 0, false, left);
    return pixels[336 * 480 + 306];        // the duckling at 18
  };
  const auto waiting = at(310);
  CHECK(waiting != 0x1234 && at(1) == 0x1234 && at(0) == 0x1234);
  s.reset(true);
  s.flock[1] = 15 | 1 << 6;
  s.flock[0] = 15 + 4;
  CHECK(duckSwimMs(s) == 520);
}

// Each duckling she has found swims in its own place around her, also on the way, inside the round glass.
void family() {
  constexpr int seats[][2] = {{32, 22}, {2, 26}, {-30, 23}, {32, -20}, {6, -21}, {-28, -27}};
  auto together = [&](int cx, int cy, bool right) {
    bool seen = true;
    for (auto [dx, dy] : seats) {
      int gold = 0;
      for (int y = -8; y < 8; ++y) for (int x = -8; x < 8; ++x)
        gold += pixels[(cy + dy + y) * 480 + cx + (right ? -dx : dx) + x] == rgb888_to_565(0xffcf45);
      seen &= gold > 12;
    }
    for (int y = 0; y < 480; ++y) for (int x = 0; x < 480; ++x)
      seen &= pixels[y * 480 + x] == 0x1234 || gfx565::inCircle(x, y);
    return seen;
  };
  island::NorthMapSave s;
  for (int cell : {2, 3, 6, 7, 8, 9, 10, 11, 12, 13, 14, 17, 18, 19}) for (int right : {0, 32}) {
    s.flock[0] = cell | right | 63 << 6;
    gfx565::clear(0x1234);
    drawNorthMap(s, true, 0, false);
    CHECK(together(84 + cell % 5 * 78, 132 + cell / 5 * 68, right));
  }
  s.flock[1] = 17 | 63 << 6;
  s.flock[0] = 19 | 32 | 63 << 6;
  gfx565::clear(0x1234);
  drawNorthMap(s, true, 0, false, duckSwimMs(s) / 2);
  CHECK(together(318, 336, true));
  for (int right : {0, 32}) {   // The first one trails behind her, whichever way she faces.
    island::NorthMapSave one;
    one.flock[0] = 12 | right | 1 << 6;
    gfx565::clear(0x1234);
    drawNorthMap(one, true, 0, false);
    CHECK((pixels[290 * 480 + 240 + (right ? -32 : 32)] != 0x1234) && pixels[290 * 480 + 240 + (right ? 32 : -32)] == 0x1234);
  }
}

void road() {
  island::NorthMapSave s;
  island::TripStats stats;
  using island::MapMove;
  auto tapRoad = [&](int x, int y) { return northMapTap(s, false, x, y, stats) == MapMove::Won; };
  CHECK(!tapRoad(240, 398) && !s.drive());
  gfx565::clear(rgb888_to_565(0x556478));
  pixels[243 * 480 + 138] = rgb888_to_565(0xfff2cf);
  for (int i = 0; i < 3; i++) CHECK(!tapRoad(138, 243));
  drawNorthMap(s, false, 0, false);
  CHECK(pixels[244 * 480 + 138] == rgb888_to_565(0xffcf45));
  CHECK(!tapRoad(138, 321) && !tapRoad(138, 321) && !tapRoad(216, 321));
  for (int i = 0; i < 3; i++) CHECK(!tapRoad(294, 321));
  CHECK(!tapRoad(294, 243) && !tapRoad(294, 165) && !tapRoad(294, 165));
  CHECK(s.valid() && s.drive());
  drawNorthMap(s, false, 0, false);
  CHECK(tapRoad(240, 398));
  s.reset(false);
  CHECK(!s.drive() && s.valid());
  s.turns |= 2 << 4;  // bridge only has two orientations
  CHECK(!s.valid());
}

void labels() {
  for (const char* name : earth::NAMES) {
    if (!name) continue;
    for (const char* p = name; *p; p++) assert(font::glyphIndex(ukfont::FONT24, *p));
    int h = font::textHeight(ukfont::FONT24, name, 282, -2);
    CHECK(gfx565::inCircle(391, 367 + h / 2));
  }
}

// The font has only the accents that the hints use.
void hints() {
  for (const auto& hint : island::north::hints) {
    for (const char* p = hint.text; *p;) {
      const uint8_t c = *p++;
      uint32_t code = c;
      if (c >= 0xe0) { code = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
      else if (c >= 0xc0) code = (c & 31) << 6 | (*p++ & 63);
      CHECK(font::glyphIndex(ukfont::FONT24, code));
    }
    const int half = font::textWidth(ukfont::FONT24, hint.text) / 2 + 10;
    CHECK(hint.y < 150 || (half < 205 && gfx565::inCircle(240 + half, hint.y + 19)));
  }
}
}  // namespace
int main() {
  gfx565::target(pixels);
  atlas();
  iceland();
  ducks();
  duckSwipes();
  nest();
  swims();
  family();
  road();
  labels();
  hints();
  printf("test_island_globe: %d checks passed\n", checks);
}
