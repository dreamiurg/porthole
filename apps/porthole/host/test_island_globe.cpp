// Same touch coordinates and country data as the browser atlas, scaled to the board.
#include "host/check.h"
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>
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
uint32_t now = 0;
Globe::Result touch(bool down, int x, int y, int ms) {
  now += ms;
  return globe.update(finger.step(down, x, y, now), now);
}
void drag(int dx, int dy) {   // held still before it is let go: it stays where it was put
  touch(true, 80, 80, 0);
  CHECK(touch(true, 80 + dx, 80 + dy, 30) == Globe::SPIN);
  CHECK(touch(true, 80 + dx, 80 + dy, 100) == Globe::NONE);
  CHECK(touch(false, 0, 0, 30) == Globe::NONE && !globe.gliding());
}
constexpr uint16_t INK = rgb888_to_565(0x0b1926);
constexpr int GOAL = 14;   // the row of the button at the top edge

int inkRows(int from, int to) {   // rows of the middle column that a label covers
  int n = 0;
  for (int y = from; y < to; ++y) n += pixels[y * 480 + 240] == INK;
  return n;
}

// Back, Notes and the goal have a ledge that they sink onto, until the finger slides away and turns the globe.
void sinks() {
  const auto still = std::vector(pixels, std::end(pixels));
  for (const auto& [x, y] : {std::pair{88 / 3, 123 / 3}, {392 / 3, 123 / 3}, {80, GOAL}}) {
    int top = 0;
    while (still[top * 480 + x * 3] != INK) ++top;
    auto shot = [&](bool down, int to) {
      globe.update(finger.step(down, to, y, 0), 0);
      globe.draw(0);
      return pixels[top * 480 + x * 3] == INK;
    };
    CHECK(!shot(true, x) && shot(true, x + 9) && shot(false, x + 9));
  }
  CHECK(globe.reset(nullptr));
  globe.draw(0);
}

// A tap that wobbles means the land the finger went down on, whichever way it went.
void wobbles() {
  int asked = 0, other = 0;
  for (int y = 36; y < 140; y += 13) for (int x = 24; x < 140; x += 13) {
    CHECK(globe.reset(nullptr));
    touch(true, x, y, 60);
    touch(false, x, y, 60);
    const char* still = globe.country();
    for (auto [dx, dy] : {std::pair{2, 0}, {0, 3}, {-3, 4}, {8, 0}, {-8, 0}, {0, 8}, {0, -8}}) {
      CHECK(globe.reset(nullptr));
      touch(true, x, y, 60);
      touch(true, x + dx, y + dy, 60);
      touch(false, x + dx, y + dy, 60);
      ++asked;
      other += globe.country() != still;
    }
  }
  CHECK(asked > 400 && !other);
}

void atlas() {
  CHECK(globe.reset(nullptr));
  globe.draw(0);
  CHECK(pixels[0] == 0);
  sinks();
  CHECK(tap(60, GOAL) == Globe::PORTUGAL && tap(100, GOAL) == Globe::PORTUGAL);
  globe.update(finger.step(true, 80, GOAL, 0), 0);
  CHECK(globe.update(finger.step(true, 90, GOAL, 20), 20) == Globe::SPIN);
  CHECK(globe.update(finger.step(true, 80, GOAL, 40), 40) == Globe::NONE);
  CHECK(globe.update(finger.step(false, 80, GOAL, 60), 60) == Globe::NONE);
  CHECK(tap(80, GOAL) == Globe::PORTUGAL);
  CHECK(tap(82, 55) == Globe::PORTUGAL);
  drag(-64, 32);   // 37 E, 45 N
  CHECK(tap(77, 80) == Globe::INSPECT);
  CHECK(strcmp(globe.country(), "Ukraine") == 0);   // Crimea
  globe.draw(0);
  CHECK(pixels[240 * 480 + 231] == rgb888_to_565(0xf68455));
  CHECK(tap(74, 72) == Globe::INSPECT && strcmp(globe.country(), "Ukraine") == 0);
  CHECK(tap(65, 68) == Globe::INSPECT && strcmp(globe.country(), "Poland") == 0);
  CHECK(tap(82, 65) == Globe::MISS && !globe.country());
  // A finger that slips a little still taps the land under it, and the globe stands.
  touch(true, 77, 80, 60);
  touch(true, 85, 80, 60);
  CHECK(touch(false, 85, 80, 60) == Globe::INSPECT && strcmp(globe.country(), "Ukraine") == 0 && !globe.gliding());
  touch(true, 85, 80, 60);
  touch(true, 94, 80, 60);
  touch(true, 85, 80, 200);
  CHECK(touch(false, 85, 80, 60) == Globe::NONE);
  touch(true, 85, 80, 60);
  touch(true, 77, 80, 200);
  touch(false, 77, 80, 60);
  drag(-70, 0);
  // Its button is lit for as long as a lift would press it, as every other button is.
  auto slide = [](int x) {
    auto face = [] {   // the row its gold begins on
      globe.draw(0);
      int y = 0;
      while (y < 100 && pixels[y * 480 + 240] != rgb888_to_565(0xffd06b)) ++y;
      return y;
    };
    touch(true, 80, GOAL, 60);
    const int down = face();
    touch(true, x, GOAL, 60);
    const bool sunk = face() == down;
    const auto result = touch(false, x, GOAL, 60);
    CHECK(sunk == (result == Globe::PORTUGAL || result == Globe::SPIN));
    return result;
  };
  CHECK(slide(89) == Globe::NONE);
  CHECK(slide(87) == Globe::SPIN);
  CHECK(slide(73) == Globe::PORTUGAL);
  for (int dy : {-79, -79, 79, 79, 79, 79}) { drag(68, dy); globe.draw(0); }
  globe.close();
  CHECK(tap(80, GOAL) == Globe::NONE);
  CHECK(globe.reset(nullptr));
  CHECK(tap(80, GOAL) == Globe::PORTUGAL);
  globe.close();
}

// A hint leaves once its move is made, and comes back after a while without a touch.
void teaching() {
  auto said = [] { gfx565::clear(0); globe.draw(0); return inkRows(380, 470) > 0; };
  CHECK(globe.reset(nullptr));
  touch(false, 0, 0, 20);
  CHECK(said());                             // Drag to spin
  drag(-40, 0);
  CHECK(said());                             // Tap a country
  touch(true, 80, 80, 20);
  CHECK(touch(false, 80, 80, 60) == Globe::INSPECT && said() && globe.country());
  drag(-10, 0);
  CHECK(!said());
  touch(false, 0, 0, 14900);
  CHECK(!said());
  touch(false, 0, 0, 200);
  CHECK(said() && !globe.country());
  touch(false, 0, 0, 20000);
  drag(10, 0);
  CHECK(said());
  globe.close();
}

// A flick turns it on a very little; a touch stops it, and is no tap on what goes by.
void flick() {
  for (int frame : {16, 68}) {
    CHECK(globe.reset(nullptr));
    touch(true, 120, 80, 20);
    for (int x = 120, step = frame / 4; x > 60; x -= step) touch(true, x, 80, frame);
    touch(false, 0, 0, frame);
    int ms = 0;
    for (; globe.gliding() && ms < 2000; ms += frame) CHECK(touch(false, 0, 0, frame) == Globe::NONE);
    CHECK(ms > 300 && ms <= 500 + frame);
    touch(true, 120, 80, 20);
    for (int x = 110; x > 60; x -= 10) touch(true, x, 80, 20);
    touch(false, 0, 0, 20);
    CHECK(globe.gliding());
    touch(true, 80, 80, 20);
    CHECK(!globe.gliding() && touch(false, 80, 80, 60) == Globe::NONE && !globe.country());
    globe.close();
  }
}

void iceland() {
  std::fill_n(pixels, 480 * 480, 0x1234);
  CHECK(globe.reset(nullptr, true));
  globe.draw(0);
  auto baked = [](int x, int y) { return pixels[y * 480 + x] == 0x1234; };
  // Nothing of the picture under it shows through.
  for (const auto& [x, y] : {std::pair{240, 42}, {150, 60}, {240, 395}, {133, 395}, {240, 358}, {119, 116}, {361, 116}, {80, 156}, {3, 219}})
    CHECK(!baked(x, y));
  CHECK(tap(50, 80) == Globe::MISS);
  CHECK(tap(58, 56) == Globe::INSPECT && strcmp(globe.country(), "Portugal") == 0);
  CHECK(tap(82, 56) == Globe::INSPECT && strcmp(globe.country(), "Portugal") == 0);
  globe.draw(0);
  CHECK(tap(80, GOAL) == Globe::SPIN);
  globe.draw(0);
  CHECK(tap(78, 72) == Globe::ICELAND);
  CHECK(tap(81, 70) == Globe::ICELAND && globe.country());  // just offshore
  CHECK(tap(106, 72) == Globe::ICELAND);   // tap the country name
  CHECK(tap(80, GOAL) == Globe::ICELAND);
  CHECK(globe.reset(nullptr, true));
  drag(7, 50);
  CHECK(tap(78, 72) == Globe::ICELAND);
  drag(70, -72);
  globe.draw(0);
  globe.close();
}

void explore() {
  CHECK(globe.explore(nullptr));
  globe.draw(0);
  CHECK(tap(29, 41) == Globe::BACK && tap(131, 41) == Globe::PASSPORT);
  touch(true, 87, 98, 60);
  globe.draw(now);
  CHECK(pixels[337 * 480 + 156] == INK);   // the Portugal pin sinks its button
  CHECK(touch(false, 0, 0, 60) == Globe::PORTUGAL && tap(78, 62) == Globe::ICELAND);
  drag(-64, -10);
  CHECK(tap(82, 79) == Globe::INSPECT && strcmp(globe.country(), "Ukraine") == 0);
  globe.draw(now);
  CHECK(tap(52, 122) == Globe::PORTUGAL && tap(108, 122) == Globe::ICELAND);
  // Wobbling onto the next button still picks the first. A drag across the row only spins.
  touch(true, 77, 122, 60);
  CHECK(touch(true, 85, 122, 60) == Globe::NONE);
  CHECK(touch(false, 0, 0, 60) == Globe::PORTUGAL && !globe.gliding());
  touch(true, 52, 122, 60);
  CHECK(touch(true, 108, 122, 60) == Globe::SPIN);
  CHECK(touch(false, 0, 0, 60) == Globe::NONE);
  CHECK(tap(108, 122) == Globe::ICELAND && !globe.gliding());
  CHECK(globe.reset(nullptr) && tap(80, GOAL) == Globe::PORTUGAL);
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

// Every name fits at the bottom edge.
void labels() {
  for (const char* name : earth::NAMES) {
    if (!name) continue;
    for (const char* p = name; *p; p++) assert(font::glyphIndex(ukfont::FONT24, *p));
    uint16_t starts[3] = {};
    const int w = island::edgeWidth(name), lines = font::wrap(ukfont::FONT24, name, w, starts, 3);
    CHECK(strlen(name) < 64 && w <= 250 && lines <= 2 && (lines < 2 || name[starts[1] - 1] == ' '));   // never inside a word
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
  wobbles();
  teaching();
  flick();
  iceland();
  explore();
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
