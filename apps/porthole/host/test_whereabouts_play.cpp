// Whereabouts, through its taps: a kid plays every mode to the end, misses up the ladder, zooms, leaves and comes back.
// After every step the frame a partial repaint left is the frame drawn whole; every flag question fits the glass.
// Run: make test
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "games/whereabouts/game.h"
#include "games/whereabouts/generated/fonts.h"
#include "games/whereabouts/view.h"
#include "input.h"

using namespace whereabouts;
static int checks = 0;
static constexpr uint32_t NOW = 1790000000u;

struct Taught final : Teach { bool is = false; bool due() const override { return is; } void done() override { is = false; } };
struct Kid {
  Game g;
  Taught teach;
  Save kept{};
  bool have = false;
  uint32_t ms = 1000, now = NOW;
  InputTracker finger;
  uint16_t buffers[2][gfx565::W * gfx565::H], shot[gfx565::W * gfx565::H];

  void enter() {
    Profile p{1, "Pim", 0, 7, 0};
    SaveSlot s{have ? &kept : nullptr, have ? sizeof kept : 0};
    AppEnter e{&p, &p, &s, 1, now, ms, false, nullptr};
    e.teach = &teach;
    canvas::overdrawn()++;
    g.enter(e);
    wait(600);
  }
  void frame(const Input& in = Input{}) {
    g.update(now, ms, in);
    gfx565::target(buffers[ms / 40 % 2]);
    g.render();
    const void* d; size_t n;
    if (g.takeSave(&d, &n, true)) { CHECK(n == sizeof kept); memcpy(&kept, d, n); have = true; }
    ms += 40;
  }
  void wait(uint32_t t) { for (uint32_t i = 0; i < t; i += 40) frame(finger.step(false, 0, 0, ms)); }
  void touch(int x, int y) { frame(finger.step(true, x, y, ms)); }
  void lift(int x, int y) { frame(finger.step(false, x, y, ms)); }
  void tap(int x, int y) { touch(x, y); touch(x, y); lift(x, y); wait(200); whole(); }
  void tap(const canvas::Box& b) { tap((b.x0 + b.x1) / 6, (b.y0 + b.y1) / 6); }
  void back() {
    if (at("where_hunt") || at("where_found") || at("where_clues") || at("where_fact")) { for (int i = 0; i < 20; i++) touch(ui::SIGN_CX, ui::SIGN_CY); lift(ui::SIGN_CX, ui::SIGN_CY); wait(200); }
    else tap(ui::SIGN_CX, ui::SIGN_CY);
    wait(600);
  }
  bool at(const char* s) const { return !strcmp(g.screenName(), s); }
  void whole() {
    frame();
    memcpy(shot, gfx565::fb, sizeof shot);
    canvas::overdrawn()++;
    g.render();
    int n = 0;
    for (int y = 0; y < gfx565::H; y++) for (int x = 0; x < gfx565::W; x++)
      n += gfx565::inCircle(x, y) && shot[y * gfx565::W + x] != gfx565::fb[y * gfx565::W + x];
    if (n) printf("%s: %d px\n", g.screenName(), n);
    CHECK(!n);
  }
  const Round& r() const { return *g.round(); }
  void look() { char show[] = "show"; g.debugCmd(show); wait(1200); whole(); }
  void answer() {   // the question asked, right
    const Question& q = r().now();
    int right = 0;
    while (isFlag(q.way) && q.choice[right] != q.place) right++;
    if (q.way == Way::FLAG_IN_BAND) { wait(1000); tap(view::BAND[right]); return; }
    if (q.way == Way::FLAG_ON_MAP) wait(1000);
    else { if (at("where_clues")) { tap(view::RIGHT); wait(400); } look(); }
    for (int i = 0; i < 2 && at("where_hunt"); i++) {   // twice where it is crowded
      const auto s = g.globe().earth().spot(PLACES[q.place].lon, PLACES[q.place].lat);
      tap(s.x / 3, s.y / 3);
      wait(400);
    }
  }
  void play() {   // from a question to the end of the round
    for (int i = r().at(); i < STOPS; i++) {
      answer();
      CHECK(at("where_found") || at("where_fact"));
      wait(1300); whole();
      CHECK(at("where_fact") && has(kept.found, r().now().place));
      tap(view::ONWARD);
      wait(600);
    }
    CHECK(at("where_done"));
  }
};

static void everyWay(Kid& k) {
  for (int mode = 0; mode < 4; mode++) for (int again = 0; again < 4; again++) {
    k.enter();
    CHECK(k.at("where_menu"));
    k.tap(view::MENU[mode]);
    k.wait(600);
    k.play();
    k.wait(4000); k.whole();
    k.tap(view::PASSPORT); k.wait(500);
    CHECK(k.at("where_cover"));
    k.back(); CHECK(k.at("where_menu"));
    k.g.leave();
    k.now += 86400;
  }
  CHECK(k.kept.rounds == 16 && k.kept.trip == NOW / 86400 + 15 - (NOW % 86400 < 7 * 3600));
}

static uint32_t words(const Kid& k, int y = 0) {   // what stands where the game speaks, in both of the panel's buffers
  uint32_t sum = 0;
  if (!y) { for (int at = 380; at < 460; at++) sum = sum * 31 + words(k, at); return sum; }
  for (const auto& b : k.buffers) for (int x = 180; x < 300; x++) sum = sum * 31 + b[y * gfx565::W + x];
  return sum;
}

static void ladder(Kid& k) {
  k.enter();
  k.tap(view::MENU[0]); k.wait(600);
  const int before = count(k.kept.found);
  for (int miss = 1; miss <= 3; miss++) {   // the sea, west of Africa or wherever the place is not
    for (int y = 60; y < 110 && k.r().misses() < miss; y += 6) for (int x = 30; x < 130 && k.r().misses() < miss; x += 6) {
      Near near[16];
      if (!k.g.globe().earth().near(x * 3 + 1, y * 3 + 1, CROWD_PX, near, 16)) { k.tap(x, y); k.wait(1200); }
    }
    CHECK(k.r().misses() == miss && k.at("where_hunt"));
    k.wait(4600);
    const uint32_t lead = words(k);
    k.tap(ui::SIGN_CX, ui::SIGN_CY); if (miss < 3) CHECK(words(k) == lead);   // "Hold to leave" stands elsewhere
    if (miss == 1) {
      for (int x = 60; x <= 90; x += 5) k.touch(x, 90);
      k.lift(90, 90); k.wait(900);
    }
  }
  CHECK(k.r().glowing());
  k.answer(); CHECK(k.at("where_found")); k.tap(ui::SIGN_CX, ui::SIGN_CY); CHECK(k.at("where_found")); k.wait(1400);
  CHECK(k.at("where_fact") && count(k.kept.found) >= before);
  k.back(); CHECK(k.at("where_menu"));   // halfway: the stamp stays
  k.g.leave();
}

static void hands(Kid& k) {
  k.enter();
  k.tap(view::MENU[0]); k.wait(600);
  k.tap(80, 33); CHECK(k.r().misses() == 0);   // on the question's words
  k.back(); k.tap(view::MENU[0]); k.wait(600);
  for (int x = 90; x < 110 && !k.r().zoomed() && !k.r().misses(); x += 3) {   // twice in a hurry where it is crowded
    k.touch(x, 77); k.lift(x, 77); k.touch(x, 77); k.lift(x, 77); k.wait(600);
  }
  if (k.r().zoomed()) CHECK(k.r().misses() == 0 && k.g.globe().earth().zoom() == CLOSE);
  k.back(); k.tap(view::MENU[0]); k.wait(600);
  const float lon = k.g.globe().earth().lon();
  for (int x = 60; x <= 100; x += 5) k.touch(x, 90);
  k.lift(100, 90);
  CHECK(k.g.globe().earth().lon() < lon - 20 && k.r().misses() == 0);   // turned, and no tap
  const float let = k.g.globe().earth().lon();
  k.wait(2500);
  CHECK(fabsf(k.g.globe().earth().lon() - let) > 5 && !k.g.globe().moving());   // it coasts, and stands
  k.whole();
  k.g.leave();
}

static void firstVisit(Kid& k) {
  k.have = false; k.teach.is = true;
  k.enter();
  CHECK(k.at("where_howto") && k.g.globe().moving());
  k.wait(62000);   // nobody there and the glass dim: the globe behind the card stands
  CHECK(!k.g.globe().moving());
  k.whole();
  k.g.leave(); k.enter();
  k.tap(80, 112);
  CHECK(k.at("where_hunt") && k.teach.is);
  k.wait(480);   // the globe still sways: a drag takes it over
  const float lon = k.g.globe().earth().lon();
  for (int x = 40; x <= 110; x += 10) k.touch(x, 90);
  k.lift(110, 90);
  CHECK(k.g.globe().earth().lon() < lon - 25);
  k.wait(2500); k.play();
  CHECK(!k.teach.is);
  k.g.leave();
}

static void closer(Kid& k) {   // taps in the crowd beside the place asked, a new round when it has none
  for (int n = 0; n < 40 && !k.r().zoomed(); n++) {
    if (n) { k.back(); k.tap(view::MENU[0]); k.wait(1500); }
    k.look();
    k.tap(88, 80); k.wait(500);
  }
}

static void quiet(Kid& k) {   // words come by themselves and go again; what is left of a round does not follow into the menu
  k.have = false;
  k.enter();
  k.tap(view::MENU[0]); k.wait(2000);
  const uint32_t none = words(k);
  k.wait(15000); CHECK(words(k) != none);   // how the globe turns, for one who does nothing
  k.wait(5000); CHECK(words(k) != none);   // until a touch
  k.touch(20, 80); k.lift(20, 80); k.wait(4000);
  k.back(); k.tap(view::MENU[0]); k.wait(4000);
  k.tap(80, 153); CHECK(!k.r().misses() && !k.r().zoomed());   // on the dots
  closer(k);
  CHECK(k.r().zoomed());
  k.back(); CHECK(k.g.globe().earth().zoom() == 1);
  k.g.leave();
}

static constexpr int KEY_X = (view::KEY.x0 + view::KEY.x1) / 6, KEY_Y = (view::KEY.y0 + view::KEY.y1) / 6;
static void held(Kid& k) {   // a finger that comes down while the globe zooms
  k.have = false;
  k.enter();
  k.tap(view::MENU[0]); k.wait(1500);
  k.tap(view::KEY); k.wait(1000);
  CHECK(k.r().zoomed());
  k.touch(KEY_X, KEY_Y); k.lift(KEY_X, KEY_Y);
  for (int i = 0; i < 24; i++) k.touch(40 + i * 3, 90);
  k.lift(109, 90); k.wait(2000);
  CHECK(k.g.globe().earth().zoom() == 1);
  k.g.leave();
}

static void key(Kid& k) {   // in and out whenever the kid likes, round the middle, at no cost; a find after it is still a first tap
  k.have = false; k.enter();
  k.tap(view::MENU[0]); k.wait(1500);
  k.look();
  const auto& e = k.g.globe().earth();
  const float lon = e.lon(), lat = e.lat();
  for (bool in : {true, false, true}) {
    k.tap(view::KEY); k.wait(1000); k.whole();
    CHECK(e.zoom() == (in ? CLOSE : 1) && k.r().zoomed() == in && !k.r().misses());
    CHECK(fabsf(e.lon() - lon) < 0.01f && fabsf(e.lat() - lat) < 0.01f);
  }
  k.tap(80, 80); k.wait(1400);
  CHECK(k.at("where_fact") && k.kept.gold);
  k.tap(view::ONWARD); k.wait(1000);
  CHECK(e.zoom() == 1 && !k.r().zoomed());   // the next question starts with the whole globe
  k.touch(30, 80); for (int i = 1; i < 6; i++) k.touch(30 + i * 12, 80);
  k.lift(90, 80); k.wait(80);
  CHECK(k.g.globe().moving());
  k.tap(view::KEY); k.wait(1000);   // also from a globe that still glides
  CHECK(k.r().zoomed() && e.zoom() == CLOSE);
  for (int i = 0; i < 2; i++) { k.touch(KEY_X, KEY_Y); k.lift(KEY_X, KEY_Y); }   // twice in a hurry is once
  k.wait(1000);
  CHECK(!k.r().zoomed() && !k.r().misses());
  k.g.leave();
}

static void wrongCloseUp(Kid& k) {   // a wrong country tapped in the close view the key gave: one miss, and the key still works
  k.enter();
  k.tap(view::MENU[0]); k.wait(1500);
  const auto& e = k.g.globe().earth();
  k.look(); k.tap(view::KEY); k.wait(1000);
  for (int i = 0; i < 900 && !k.r().misses(); i++) {   // a wrong one close up, turned to when the place fills the glass
    if (i % 90 == 89) { for (int at = 0; at <= 60; at += 10) k.touch(110 - at, 80); k.lift(50, 80); k.wait(2500); }
    const int px = 40 + i % 9 * 9, py = 50 + i / 9 % 10 * 7;
    Near near[40];
    const int n = e.near(px * 3 + 1, py * 3 + 1, CROWD_PX, near, 40);
    if (under(near, n) && !k.r().on(near, n)) { k.tap(px, py); k.wait(800); }
  }
  CHECK(k.r().misses() == 1 && k.r().zoomed());
  k.tap(view::KEY); k.wait(1000); k.whole();   // also with a lead on the glass
  CHECK(!k.r().zoomed() && k.r().misses() == 1);
  k.g.leave();
}

static void miss(Kid& k);
static void keySlips(Kid& k) {   // what must not work the key, or work it wrongly
  auto twice = [&](int x, int y, uint32_t gap) { k.touch(x, y); k.lift(x, y); k.wait(gap); k.touch(x, y); k.lift(x, y); k.wait(1500); };
  k.have = false; k.enter();
  for (uint32_t gap : {320, 400, 480, 560}) {   // a second tap meant for the button before it
    twice(view::KEY.x0 / 3 + 4, view::MENU[3].y1 / 3 - 4, gap);
    CHECK(k.at("where_hunt") && !k.r().zoomed());
    k.back(); k.tap(view::MENU[2]); k.wait(1500);
    CHECK(k.at("where_clues"));
    twice(view::KEY.x0 / 3 + 2, view::RIGHT.y0 / 3 + 3, gap);
    CHECK(k.at("where_hunt") && !k.r().zoomed());
    k.back();
  }
  k.tap(view::MENU[2]); k.wait(1500); k.tap(view::RIGHT); k.wait(1500);
  k.tap(view::KEY); k.wait(600); CHECK(k.r().zoomed());   // a mystery has it too
  k.back(); k.tap(view::MENU[0]); k.wait(1500); k.look();
  const auto& e = k.g.globe().earth();
  const float lon = e.lon();
  for (int i = 0; i <= 10; i++) k.touch(KEY_X - 5 + i, KEY_Y);   // a finger that slides on it turns nothing
  k.lift(KEY_X + 5, KEY_Y); k.wait(1000);
  CHECK(e.zoom() == CLOSE && fabsf(e.lon() - lon) < 0.01f);
  k.tap(view::KEY); k.wait(1000);
  k.back(); k.tap(view::MENU[0]); k.wait(1500);
  miss(k);
  for (int i = 0; i < 180 && k.r().misses() == 1; i++) {   // on the way to the place it zooms in there
    const int x = 30 + i % 18 * 6, y = 50 + i / 18 * 6;
    Near near[40];
    if (!e.near(x * 3 + 1, y * 3 + 1, CROWD_PX, near, 40)) { k.touch(x, y); k.lift(x, y); k.wait(200); }
  }
  CHECK(k.r().centered() && k.g.globe().moving());
  k.tap(view::KEY); k.wait(1000);
  const Place& p = PLACES[k.r().now().place];
  CHECK(e.zoom() == CLOSE && apart({e.lon(), e.lat()}, p) < 1);
  for (int i = 0; i < 3; i++) { for (int at = 0; at <= 60; at += 10) k.touch(110 - at, 80); k.lift(50, 80); k.wait(400); }
  k.wait(20000);   // left alone close up, the globe goes to the place
  CHECK(e.zoom() == 1 && apart({e.lon(), e.lat()}, p) < 1);
  k.g.leave();
}

static void miss(Kid& k) {   // a tap on open water
  const int before = k.r().misses();
  for (int i = 0; i < 180 && k.r().misses() == before; i++) {
    const int x = 36 + i % 17 * 6, y = 50 + i / 17 * 6;   // clear of the keys
    Near near[40];
    if (!k.g.globe().earth().near(x * 3 + 1, y * 3 + 1, CROWD_PX, near, 40)) { k.tap(x, y); k.wait(1200); }
  }
  CHECK(k.r().misses() == before + 1);
}

static void crowded() {   // where small countries crowd, a wobbly tap still means the one the finger went down on
  static Globe g;
  uint32_t ms = 1000;
  InputTracker finger;
  CHECK(g.open(nullptr));
  int asked = 0, other = 0;
  for (int y = 50; y <= 110; y += 6) for (int x = 50; x <= 110; x += 6) {
    g.go({{-86, 13}, 1}, 1); ms += 2000; g.step(ms);
    Near near[40];
    const int still = under(near, g.earth().near(x * 3 + 1, y * 3 + 1, CROWD_PX, near, 40));
    for (auto [dx, dy] : {std::pair{0, 3}, {3, 0}, {-3, 4}, {8, 0}, {-8, 0}, {0, 8}, {0, -8}}) {
      g.go({{-86, 13}, 1}, 1); ms += 2000; g.step(ms);
      ms += 2000; g.step(ms);
      g.hand(finger.step(true, x, y, ms), ms);
      ms += 40; g.hand(finger.step(true, x + dx, y + dy, ms), ms);
      ms += 40; g.hand(finger.step(false, x + dx, y + dy, ms), ms);
      asked++;
      other += under(g.pressed().near, g.pressed().n) != still;
      CHECK(!g.moving());
    }
  }
  CHECK(asked > 800 && !other);
}

static void besideKeys(Kid& k) {   // a tap that just misses a round key is no guess
  const int before = k.r().misses();
  auto& e = const_cast<earth::Earth&>(k.g.globe().earth());
  const earth::Earth::Geo was = {e.lon(), e.lat()};
  const View v = lookAt(k.r().now().place);
  e.turn(v.middle.lon + 180, -v.middle.lat, 1);   // the place itself is behind the globe
  constexpr struct { int x, y; } BESIDE[] = {{21 + 16, 57}, {21, 57 - 16}, {21, 57 + 16}, {140 - 16, 100}, {140, 100 - 16}, {140, 100 + 16}};
  for (auto [x, y] : BESIDE) {
    k.tap(x, y); k.wait(1200);
    CHECK(k.r().misses() == before && !k.r().zoomed() && k.at("where_hunt"));
  }
  e.turn(was.lon, was.lat, 1);
}

static void placeBesideKey(Kid& k) {   // but the place asked for counts there too
  k.enter(); k.tap(view::MENU[0]); k.wait(1500);
  while (PLACES[k.r().now().place].lat > 50) { k.back(); k.now++; k.tap(view::MENU[0]); k.wait(1500); }   // the globe stops short of the pole
  auto& e = const_cast<earth::Earth&>(k.g.globe().earth());
  const View v = lookAt(k.r().now().place);
  for (int i = 0; i < 80 * 40; i++) {   // turned until it stands left of the magnifier
    e.turn(v.middle.lon - i % 80, std::min(80.f, v.middle.lat + i / 80), 1);
    const auto s = e.spot(PLACES[k.r().now().place].lon, PLACES[k.r().now().place].lat);
    if (hypotf(s.x - 376.f, s.y - 288.f) > 9) continue;
    k.tap(125, 96); CHECK(k.at("where_found"));
    k.g.leave();
    return;
  }
  printf("never beside the key\n"); CHECK(false);
}

static void offButtons(Kid& k) {   // a drag along a button of the menu starts nothing, and a slip off one over the globe answers nothing
  k.have = false;
  k.enter();
  const auto& b = view::MENU[0];
  for (int slip : {9, 20, 45}) {
    const int x = (b.x0 + 9) / 3, y = (b.y0 + b.y1) / 6;
    if (x + slip >= b.x1 / 3) continue;
    for (int i = 0; i <= slip; i++) k.touch(x + i, y);
    k.lift(x + slip, y); k.wait(600);
    CHECK(k.at("where_menu"));
  }
  k.tap(view::MENU[2]); k.wait(1500); k.tap(view::RIGHT); k.wait(1500);
  if (k.r().now().way != Way::MYSTERY || !k.at("where_hunt")) { printf("no mystery: %s\n", k.g.screenName()); CHECK(false); }
  const int before = k.r().misses();
  const auto& e = k.g.globe().earth();
  const float lon = e.lon(), lat = e.lat();
  for (int y = view::CLUE_AGAIN.y0 / 3 + 3; y < view::CLUE_AGAIN.y1 / 3; y += 4) {   // nor does a slide on it turn the globe
    for (int x = 20; x <= 44; x += 4) k.touch(x, y);   // from its middle
    k.lift(44, y); k.wait(1200);
    CHECK(k.r().misses() == before && k.at("where_hunt") && e.lon() == lon && e.lat() == lat);
  }
  for (int x : {view::CLUE_AGAIN.x0 / 3, view::CLUE_AGAIN.x1 / 3 - 1}) {   // from its very rim it is the key too
    k.touch(x, 57); k.lift(x, 57); k.wait(400);
    CHECK(k.at("where_clues"));
    k.tap(view::RIGHT); k.wait(1500);
  }
  besideKeys(k);
  k.tap(80, 36); k.wait(1200);   // near the top is the globe, not the clues
  CHECK(k.at("where_hunt") && (k.r().misses() == before + 1 || k.r().zoomed()));
  k.g.leave();
}

static void shortPull(Kid& k) {   // a pull that ends within a tap's reach, at the sea, is no answer
  k.have = false;
  k.enter();
  k.tap(view::MENU[0]); k.wait(1500);
  const int before = k.r().misses();
  for (int y = 50; y <= 110; y += 6) for (int x = 50; x <= 110; x += 6) {
    Near near[40];   // near a coast too, but not right by the place asked for
    const int n = k.g.globe().earth().near(x * 3 + 1, y * 3 + 1, CROWD_PX, near, 40);
    if (under(near, n) || k.r().on(near, n)) continue;
    for (int i = 0; i <= 8; i++) k.touch(x + i, y);
    k.lift(x + 8, y); k.wait(1200);
  }
  CHECK(k.r().misses() == before && k.at("where_hunt"));
  k.g.leave();
}

static void wobbles(Kid& k) {   // a tap that slips 8 px still answers for the land it was meant for; 9 px only turn the globe
  for (int slip : {8, 9}) {
    k.have = false;
    k.enter();
    k.tap(view::MENU[0]); k.wait(1500);
    k.look();
    const Place& p = PLACES[k.r().now().place];
    const auto s = k.g.globe().earth().spot(p.lon, p.lat);
    for (int i = 0; i <= slip; i++) k.touch(s.x / 3 + i, s.y / 3);
    k.lift(s.x / 3 + slip, s.y / 3);
    k.wait(400);
    CHECK((!k.at("where_hunt") || k.r().zoomed()) == (slip == 8));
    k.g.leave();
  }
}

static void led(Kid& k) {   // a drag along the pull arrow brings the place nearer, one against it takes it away; left alone, the globe goes there
  k.have = false;
  k.enter();
  k.tap(view::MENU[0]); k.wait(1500);
  miss(k);
  const Place& p = PLACES[k.r().now().place];
  auto off = [&] { return apart({k.g.globe().earth().lon(), k.g.globe().earth().lat()}, p); };
  const float first = off();
  const Compass to = toward(k.g.globe().earth().lon(), k.g.globe().earth().lat(), p);
  const int dx = to == Compass::EAST ? -1 : to == Compass::WEST ? 1 : 0, dy = to == Compass::NORTH ? 1 : to == Compass::SOUTH ? -1 : 0;
  k.wait(2500); k.whole();   // the fingertip has come to rest
  for (int i = 0; i <= 5; i++) k.touch(80 + dx * i * 5, 90 + dy * i * 5);
  for (int i = 0; i < 12; i++) k.touch(80 + dx * 25, 90 + dy * 25);
  k.lift(80 + dx * 25, 90 + dy * 25); k.wait(400); k.whole();
  CHECK(off() < first);
  const float before = off();
  const int way = remainderf(p.lon - k.g.globe().earth().lon(), 360) > 0 ? 1 : -1;
  for (int i = 0; i <= 12; i++) k.touch(80 + way * i * 5, 90);
  for (int i = 0; i < 12; i++) k.touch(80 + way * 60, 90);
  k.lift(80 + way * 60, 90); k.wait(400); k.whole();
  CHECK(off() > before);
  k.wait(17000); k.whole();
  CHECK(off() < 5 && k.r().misses() == 1);
  k.g.leave();
}

static int tip() {   // the pull arrow on the glass: 0..3 as Compass, -1 for none, by the fingertip at rest on its tail
  constexpr int TAIL[4][2] = {{240, 166}, {452, 236}, {240, 318}, {28, 236}};
  for (int i = 0; i < 4; i++) {
    int white = 0;
    for (int d = -9; d <= 9; d++) white += gfx565::fb[TAIL[i][1] * gfx565::W + TAIL[i][0] + d] == view::WHITE && gfx565::fb[(TAIL[i][1] + d) * gfx565::W + TAIL[i][0]] == view::WHITE;
    if (white == 19) return i;
  }
  return -1;
}

static void drag(Kid& k, int dx, int dy) {   // slow at its end, so no flick
  for (int i = 0; i <= 4; i++) { k.touch(80 + dx * i / 4, 85 + dy * i / 4); CHECK(i < 4 || tip() < 0); }
  for (int i = 0; i < 10; i++) k.touch(80 + dx, 85 + dy);
  k.lift(80 + dx, 85 + dy); k.wait(400); k.whole();
}

static void pullIn(Kid& k) {   // each pull along the arrow helps, and they end with the place in the ring
  constexpr int INWARD[4][2] = {{0, 24}, {-24, 0}, {0, -24}, {24, 0}};
  const Place& p = PLACES[k.r().now().place];
  auto off = [&] { return apart({k.g.globe().earth().lon(), k.g.globe().earth().lat()}, p); };
  for (int n = 0, way = tip(); way >= 0; way = tip()) {
    const float before = off();
    drag(k, INWARD[way][0], INWARD[way][1]); k.wait(2200);
    CHECK(off() < before && ++n < 15);
  }
  CHECK(gfx565::fb[240 * gfx565::W + 140] == view::CREAM && gfx565::fb[240 * gfx565::W + 340] == view::CREAM && off() < 28);
}

static void farSide(Kid& k) {   // pulled the long way round until that is the short way: the words follow the arrow, and no scolding
  k.have = false;
  do { k.enter(); k.tap(view::MENU[0]); k.wait(1500); miss(k); k.wait(2500); k.now++; } while (tip() != 1);
  const uint32_t pull = words(k);
  int same = 0, other = 0;
  uint32_t scold = 0;
  for (int i = 0; i < 12 && tip() == 1; i++) { drag(k, 30, 0); k.wait(2500); if (tip() == 1) { other++; scold = words(k); } else same++; }   // against it
  CHECK(other && scold != pull);   // "Turn it the other way!"
  CHECK(tip() == 3 && same == 1 && words(k) != pull && words(k) != scold);
  const uint32_t west = words(k);
  drag(k, -20, 0); k.wait(2500);   // against the new one: back over the far side
  drag(k, 20, 0); k.wait(2500);
  CHECK(tip() == 3 && words(k) == west);
  k.g.leave();
}

static void quickPull(Kid& k) {   // quick pulls along the arrow, all alike, bring any place into the ring: none bounces to and fro
  int most = 0;
  uint64_t asked = 0;
  for (int n = 0; n < 60; n++) {
    k.have = false; k.now += 61;
    k.enter();
    k.tap(view::MENU[0]); k.wait(1500); miss(k); k.wait(2500);
    asked |= bitOf(k.r().now().place);
    int pulls = 0;
    for (; tip() >= 0 && pulls < 12; pulls++) {
      const int way = tip(), dx = way == 1 ? -1 : way == 3 ? 1 : 0, dy = way == 0 ? 1 : way == 2 ? -1 : 0, step = 6 + n % 5;
      for (int m = 0; m < 5; m++) k.touch(80 + dx * m * step, 85 + dy * m * step);
      k.lift(80 + dx * 4 * step, 85 + dy * 4 * step);
      auto off = [&] { return apart({k.g.globe().earth().lon(), k.g.globe().earth().lat()}, PLACES[k.r().now().place]); };
      float best = off();
      for (int f = 0; f < 75; f++) { k.wait(40); best = std::min(best, off()); }
      CHECK(off() < best + 6);   // it rolls on to where the place comes closest, and no further
    }
    most = std::max(most, pulls);
    CHECK(gfx565::fb[240 * gfx565::W + 140] == view::CREAM);
    k.g.leave();
  }
  printf("in the ring after %d quick pulls at most, %d places\n", most, count(asked));
  CHECK(most <= 8 && count(asked) > 8);
}

static void pulls(Kid& k) {   // wherever the globe stood and whatever was tapped
  constexpr int TAPS[5][2] = {{16, 100}, {144, 100}, {80, 62}, {30, 110}, {130, 75}};
  int pulled = 0;
  for (int i = 0; i < 60; i++) {
    k.have = false; k.now += 60;
    k.enter();
    k.tap(view::MENU[0]); k.wait(1500);
    drag(k, i % 3 * 20 - 20, i % 4 < 2 ? -48 : 48); k.wait(400);   // the globe turned some way first
    k.tap(TAPS[i % 5][0], TAPS[i % 5][1]); k.wait(2500);
    if (k.at("where_hunt") && k.r().misses() == 1 && tip() >= 0) { pullIn(k); pulled++; }
    k.g.leave();
  }
  CHECK(pulled > 15);
}

static void under(Kid& k) {   // a glowing place dragged under the words that say so can still be tapped
  k.have = false;
  k.enter();
  do { k.back(); k.enter(); k.tap(view::MENU[0]); k.wait(1500); k.now++; } while (PLACES[k.r().now().place].lat > 25);   // the globe stops short of the pole
  for (int i = 0; i < 3; i++) miss(k);
  k.touch(80, 80);
  for (int i = 1; i <= 53; i++) k.touch(80, 80 + i);
  for (int i = 0; i < 12; i++) k.touch(80, 133);   // no flick
  k.lift(80, 133); k.wait(300);
  CHECK(k.r().glowing());
  const Place& p = PLACES[k.r().now().place];
  const auto s = k.g.globe().earth().spot(p.lon, p.lat);
  CHECK(s.front && abs(s.x - 240) < 40 && s.y > 370 && s.y < 425);
  k.tap(s.x / 3, s.y / 3);
  CHECK(k.at("where_found"));
  k.g.leave();
}

static void hidden(Kid& k) {   // one under the words of a first miss too, with no drag in between
  int tried = 0;
  for (int n = 0; n < 30; n++) {
    k.have = false; k.now += 60;
    k.enter();
    k.tap(view::MENU[0]); k.wait(1500);
    const Place& p = PLACES[k.r().now().place];
    auto spot = [&] { return k.g.globe().earth().spot(p.lon, p.lat); };
    for (int i = 0; i < 12 && !(spot().front && abs(spot().x - 240) < 60); i++) drag(k, remainderf(p.lon - k.g.globe().earth().lon(), 360) > 0 ? -12 : 12, 0);
    for (int i = 0; i < 16 && spot().y < 388; i++) drag(k, 0, 9);   // 8 is still a tap
    if (abs(spot().x - 240) < 120 && spot().y >= 388 && spot().y < 408) {
      miss(k); k.wait(1000);
      k.tap(spot().x / 3, spot().y / 3);
      CHECK(k.at("where_found"));
      tried++;
    }
    k.g.leave();
  }
  CHECK(tried > 5);
}

static void alone(Kid& k) {   // left alone with a hint, the globe goes there once and then stands still
  k.have = false;
  k.enter();
  k.tap(view::MENU[0]); k.wait(1500); miss(k); drag(k, 0, 12);
  k.wait(18000);
  const uint32_t there = words(k);
  int still = 0;
  for (int i = 0; i < 1000; i++) { k.wait(40); still += words(k) == there; }
  CHECK(still == 1000);
  k.g.leave();
}

static void away(Kid& k) {   // the countries of a flag question turned out of sight come back; a finger at rest picks nothing
  k.have = false;
  k.enter();
  k.tap(view::MENU[1]); k.wait(1500);
  for (int n = 0; n < 20 && k.r().now().way != Way::FLAG_ON_MAP; n++) { k.back(); k.tap(view::MENU[1]); k.wait(1500); }
  const Question q = k.r().now();
  CHECK(q.way == Way::FLAG_ON_MAP);
  auto all = [&] { bool in = true; for (int p : q.choice) in = in && k.g.globe().earth().spot(PLACES[p].lon, PLACES[p].lat).front; return in; };
  for (int n = 0; n < 3; n++) { for (int y = 130; y >= 40; y -= 10) k.touch(80 - n, y); k.lift(80 - n, 40); k.wait(200); }   // to the South Pole
  CHECK(!all());
  k.wait(9000); CHECK(all());
  k.tap(view::KEY); CHECK(!k.r().zoomed() && k.g.globe().earth().zoom() == 1);   // no key there
  k.g.leave();
  k.enter();
  k.tap(view::MENU[0]); k.wait(1500);
  for (int i = 0; i < 110; i++) k.touch(80, 80);
  k.lift(80, 80); k.wait(400);
  CHECK(!k.r().misses() && !k.r().zoomed() && k.at("where_hunt"));
  k.g.leave();
}

static void slowTwice(Kid& k) {   // a slow second press on Next is no answer to the question behind it
  constexpr int X = 92, TOP = 136;   // of Next, where a flag or the way to the passport comes up under it
  int flags = 0;
  for (int day = 0; day < 16; day++) for (uint32_t pause : {500, 640}) {
    k.now++;
    k.have = true; k.kept = Save{}; k.kept.found = packBits(0) | packBits(1); seal(k.kept);
    k.enter(); k.tap(view::MENU[day % 2]); k.wait(1500);
    k.answer(); k.wait(1500); CHECK(k.at("where_fact"));
    k.touch(X, TOP); k.lift(X, TOP); k.wait(pause);
    flags += k.r().now().way == Way::FLAG_IN_BAND;
    k.touch(X, TOP); k.lift(X, TOP); k.wait(1200);
    CHECK(k.at("where_hunt") && k.r().at() == 1 && !k.r().misses() && !k.r().zoomed());
    while (!k.at("where_done")) { k.answer(); k.wait(1500); CHECK(k.at("where_fact")); k.touch(X, TOP); k.lift(X, TOP); k.wait(pause); }
    k.touch(X, TOP); k.lift(X, TOP); k.wait(900); CHECK(k.at("where_done"));
    k.tap(view::PASSPORT); k.wait(400); CHECK(k.at("where_cover"));
    k.g.leave();
  }
  CHECK(flags > 4);
}

static void halfway(Kid& k) {   // a trip left after a stop goes on from the next, after a restart too; the next day has its own
  k.have = false;
  k.enter();
  k.tap(view::MENU[3]); k.wait(1500);
  const uint64_t places = k.r().places();
  k.answer(); k.wait(1500); k.tap(view::ONWARD); k.wait(900);
  CHECK(k.r().at() == 1);
  k.back(); k.g.leave(); k.enter();
  k.tap(view::MENU[3]); k.wait(1500); k.whole();
  CHECK(k.r().at() == 1 && k.r().places() == places);
  while (!k.at("where_done")) { k.answer(); k.wait(1500); k.tap(view::ONWARD); k.wait(900); }
  k.wait(12000);
  const uint32_t over = words(k, 97);   // "What a trip!", also over a globe the kid turns
  for (int i = 0; i < 4; i++) k.touch(60 + i * 12, 80);
  k.lift(96, 80); k.wait(120); k.whole();
  CHECK(k.g.globe().moving() && words(k, 97) == over);
  k.wait(9000); k.whole();
  k.back(); k.tap(view::MENU[3]); k.wait(1500);
  CHECK(k.r().at() == 0 && k.r().places() == places);   // finished: once more from the start
  k.answer();
  k.g.leave();
  k.now += 86400; k.enter();
  k.tap(view::MENU[3]); k.wait(1500);
  CHECK(k.r().at() == 0);
  k.g.leave();
}

static void reading(Kid& k) {   // a long read of a clue is no idling, a trip gone on with asks its question, a globe that helped zooms no more
  k.have = false;
  k.enter();
  k.tap(view::MENU[2]); k.wait(16000);
  k.tap(view::RIGHT); k.wait(1500);
  miss(k);
  CHECK(k.r().misses() == 1);
  auto turned = [&](auto then) { const auto& e = k.g.globe().earth(); const earth::Earth::Geo was = {e.lon(), e.lat()}; then(); return e.lon() != was.lon || e.lat() != was.lat; };
  k.tap(view::CLUE_AGAIN); k.wait(16000);
  k.tap(view::RIGHT);
  CHECK(!turned([&] { k.wait(3000); }) && !k.r().centered());
  k.wait(15000);
  CHECK(k.r().centered() && k.r().misses() == 1);
  k.wait(6000);
  k.tap(88, 86); k.wait(300);
  CHECK(!k.r().zoomed());
  k.back();
  for (int day = 0; day < 20 && (!day || k.r().now().way != Way::FLAG_IN_BAND); day++) {   // a trip whose fourth stop asks for a flag
    k.g.leave(); k.now += 86400; k.enter();
    k.tap(view::MENU[3]); k.wait(1500);
    for (int i = 0; i < 3; i++) { k.answer(); k.wait(1500); k.tap(view::ONWARD); k.wait(900); }
  }
  CHECK(k.r().at() == 3 && k.r().now().way == Way::FLAG_IN_BAND);
  k.wait(5000);
  const uint32_t asks = words(k, 322);
  k.back(); k.tap(view::MENU[3]); k.wait(1500);
  CHECK(k.r().at() == 3 && words(k, 322) != asks);
  k.wait(5000);
  CHECK(words(k, 322) == asks);
  k.back();
  for (int n = 0; n < 12; n++) {   // left alone, a flag question stays where it is
    k.tap(view::MENU[1]); k.wait(2500);
    CHECK(!turned([&] { k.wait(8000); }));
    k.back();
  }
  k.g.leave();
}

static void golden(Kid& k) {   // gold stays gold on the card of a later find that took two taps
  k.have = true; k.kept = Save{}; k.kept.found = k.kept.gold = packBits(0) | packBits(1); seal(k.kept);
  k.enter();
  k.tap(view::MENU[1]); k.wait(1600);
  const Question q = k.r().now();
  int wrong = 0;
  while (q.choice[wrong] == q.place) wrong++;
  const auto s = k.g.globe().earth().spot(PLACES[q.choice[wrong]].lon, PLACES[q.choice[wrong]].lat);
  if (q.way == Way::FLAG_IN_BAND) k.tap(view::BAND[wrong]); else k.tap(s.x / 3, s.y / 3);
  CHECK(k.r().misses() == 1);
  k.answer(); k.wait(1400);
  CHECK(k.at("where_fact"));
  int sun = 0;
  for (int y = 180; y < 300; y++) for (int x = 180; x < 300; x++) sun += gfx565::fb[y * gfx565::W + x] == view::GOLD;
  CHECK(sun > 100);
  k.g.leave();
}

static int told(int place, int top, void (*draw)(int place, int fact)) {   // which of the two facts the glass holds, -1: neither
  constexpr int ROWS = 50;   // of the words, from `top`: away from the sign, the stamp and the buttons
  static uint16_t seen[gfx565::W * ROWS];
  memcpy(seen, gfx565::fb + top * gfx565::W, sizeof seen);
  int is = -1;
  for (int fact = 0; fact < 2; fact++) {
    draw(place, fact);
    if (!memcmp(seen, gfx565::fb + top * gfx565::W, sizeof seen)) is = is < 0 ? fact : -1;
  }
  canvas::overdrawn()++;
  return is;
}
static int onCard(int place) { return told(place, 335, [](int p, int f) { view::factCard({(uint8_t)p, (uint8_t)f}, "", -1); }); }
static int onPage(int place) { return told(place, 220, [](int p, int f) { view::morePage(p, f, false); }); }

static void book(Kid& k) {
  k.have = true; k.kept = Save{}; k.kept.found = packBits(0) | packBits(1); k.kept.gold = 0x5555; seal(k.kept);
  k.enter();
  k.tap(view::MENU[4]); k.wait(600);
  for (int page = 0; page < view::BOOK_PAGES; page++) {
    k.tap(page ? view::ONWARD : view::STAMPS); k.wait(600);
    CHECK(k.at("where_page"));
    for (int i = 0; i < view::BOOK_PAGE; i++) {
      k.tap(view::slot(i)); k.wait(600);
      CHECK(k.at("where_place"));
      k.tap(view::BEFORE); k.wait(600); CHECK(k.at("where_more"));
      k.tap(view::NEXT); k.wait(600); CHECK(k.at("where_place"));
      const int place = page * view::BOOK_PAGE + i;
      CHECK(onCard(place) == 0);
      k.tap(view::ONWARD); k.tap(view::ONWARD); k.wait(600); CHECK(onCard(place) == 1);   // hurried: not there and back
      k.tap(view::BEFORE); k.wait(600); CHECK(onPage(place) == 1);
      k.tap(view::NEXT); k.wait(600); CHECK(k.at("where_place") && onCard(place) == 1);
      k.back(); CHECK(k.at("where_page"));
    }
  }
  k.tap(view::BEFORE); k.wait(600); CHECK(k.at("where_page"));
  k.back(); CHECK(k.at("where_menu"));
  k.back(); CHECK(k.g.wantsHome());
  k.g.leave();
}

static void facts() {   // the longest of them ends above the button
  for (const Place& p : PLACES) for (const char* f : p.facts) CHECK(font::textHeight(FONT24, f, 350, 2) <= 3 * 30);
  // a page: clear of the name and the button, its corners 12 px inside the glass
  const int most = 2 * std::min(view::MORE_Y - 118, view::NEXT.y0 - 8 - view::MORE_Y);
  for (const Place& p : PLACES) for (const char* m : p.more) {
    const int h = font::textHeight(FONT24, m, view::MORE_W, 2);
    CHECK(h <= most && hypotf(view::MORE_W / 2.f, h / 2.f + 240 - view::MORE_Y) <= 228 && hypotf(view::MORE_W / 2.f, h / 2.f + view::MORE_Y - 240) <= 228);
    uint16_t starts[16];
    const int n = font::wrap(FONT24, m, view::evenWidth(m, view::MORE_W), starts, 16);
    for (int i = 1; i < n; i++) CHECK(m[starts[i] - 1] == ' ' || !isdigit(m[starts[i]]));   // no number over two lines
  }
}

static void readOn(Kid& k) {   // the page behind a fact: there and back, by the button and by the sign, and the round goes on
  k.enter(); k.tap(view::MENU[0]); k.wait(1500); k.answer(); k.wait(1500);
  const int at = k.r().at();
  const Save before = k.kept;
  for (int way = 0; way < 2; way++) {
    CHECK(k.at("where_fact"));
    const int place = k.r().now().place, fact = onCard(place);
    k.tap(view::BEFORE); k.wait(600);
    CHECK(k.at("where_more") && fact >= 0 && onPage(place) == fact);
    if (way) k.back(); else k.tap(view::NEXT);
    k.wait(600);
  }
  CHECK(k.at("where_fact") && k.r().at() == at && !memcmp(&before, &k.kept, sizeof before));
  k.tap(view::ONWARD); k.wait(900); CHECK(k.r().at() == at + 1 && !k.at("where_fact"));
  k.back(); CHECK(k.at("where_menu"));
  k.g.leave();
}

static void pressTwice(Kid& k) {   // a slow second press on what opened or closed a page is not one on the next, in a round and in the passport
  constexpr struct { int x, y; } SHUT[] = {{80, 12}, {92, 141}, {68, 141}};   // the sign, and both ends of Back
  k.have = true; k.kept = Save{}; k.kept.found = packBits(0); seal(k.kept);
  auto hold = [&k](int x, int y) { for (int i = 0; i < 4; i++) k.touch(x, y); k.lift(x, y); };
  for (int book = 0; book < 2; book++) {
    k.enter(); k.wait(600);
    k.tap(view::MENU[book ? 4 : 0]); k.wait(1500);
    if (book) { k.tap(view::STAMPS); k.wait(600); k.tap(view::slot(0)); k.wait(900); }
    else { k.answer(); k.wait(1500); }
    const char* card = book ? "where_place" : "where_fact";
    for (const auto& at : SHUT) {
      CHECK(k.at(card));
      hold(75, 141); k.wait(520); hold(75, 141); k.wait(900); CHECK(k.at("where_more"));   // More, over an end of Back
      k.whole();   // nothing on it still looks pressed
      hold(at.x, at.y); k.wait(520); hold(at.x, at.y); k.wait(900); CHECK(k.at(card));
      k.whole();
    }
    for (uint32_t pause : {240, 320, 400, 520}) {   // however often
      k.tap(view::BEFORE); k.wait(900); CHECK(k.at("where_more"));
      for (int i = 0; i < 5; i++) { hold(80, 12); k.wait(pause); CHECK(k.at(card)); }
      k.wait(900); k.whole();
    }
    k.tap(view::BEFORE); k.wait(900);
    hold(80, 12); k.wait(200);
    for (int i = 0; i < 25; i++) k.touch(80, 12);   // a longer press, begun too early to count
    k.lift(80, 12); k.wait(200); hold(80, 12); k.wait(900); CHECK(k.at(card));
    if (book) hold(80, 12); else k.back();
    k.wait(520); CHECK(k.at(book ? "where_page" : "where_menu"));   // later it is a way out again
    k.g.leave();
  }
}

static uint32_t name(const Kid& k) {   // of the question; "Hold to leave" stands there for a while
  uint32_t sum = 0;
  for (int y = 76; y < 146; y++) sum = sum * 31 + words(k, y);
  return sum;
}

static void tapOnSign(Kid& k, int y, bool riddle) {
  k.whole();
  const uint32_t asked = name(k);
  k.tap(ui::SIGN_CX, y); k.whole(); CHECK(name(k) != asked);
  k.wait(1200); CHECK(name(k) != asked);
  k.wait(1000); k.whole(); CHECK(name(k) == asked);
  k.tap(ui::SIGN_CX, y); k.tap(80, 36); k.wait(200); CHECK(k.at("where_hunt") && !k.r().misses());   // the words themselves are no button, and no place
  k.wait(2200); k.tap(ui::SIGN_CX, y);
  const uint32_t told = name(k);
  k.touch(8, 80); k.touch(8, 80); k.whole(); CHECK(name(k) != told && (riddle || name(k) == asked));   // a finger anywhere else, and it is gone; a riddle's arrow may show by now
  k.lift(8, 80); k.wait(900);
}

static void holdToLeave(Kid& k) {   // a tap on the sign or just under it, while a question waits, leaves the round where it is
  for (int mode = 0; mode < 3; mode++) for (int day = 0; day < 4; day++) for (int y : {ui::SIGN_CY, ui::SIGN_CY + ui::SIGN_HIT_R}) {
    k.now++; k.enter(); k.wait(600); k.tap(view::MENU[mode]); k.wait(1500);
    if (k.at("where_clues")) { k.tap(view::RIGHT); k.wait(900); }
    const auto geo = k.g.globe().earth().lon();
    k.tap(ui::SIGN_CX, y); CHECK(k.at("where_hunt") && !k.r().misses() && !k.r().at() && k.g.globe().earth().lon() == geo);
    k.wait(2200);
    tapOnSign(k, y, mode == 2);
    if (k.at("where_hunt")) { k.back(); CHECK(k.at("where_menu") && !k.g.wantsHome()); k.whole(); }   // unless the last touch was an answer; and the lifted finger is no tap on the house
    k.g.leave();
  }
}

static void pokeTheWords(Kid& k) {   // "Hold to leave" itself: a slow finger on it, or one with the place asked for under it, answers nothing
  k.enter(); k.wait(600); k.tap(view::MENU[2]); k.wait(1500); k.tap(view::RIGHT); k.wait(900);
  const uint32_t foot = words(k);
  k.tap(ui::SIGN_CX, ui::SIGN_CY); k.tap(80, 36); CHECK(words(k) == foot);   // what the game said stays
  k.wait(900); k.tap(ui::SIGN_CX, ui::SIGN_CY); k.wait(1500);
  for (int i = 0; i < 15; i++) k.touch(80, 36);
  k.lift(80, 36); k.wait(400); CHECK(k.at("where_hunt") && !k.r().misses());
  auto& e = const_cast<earth::Earth&>(k.g.globe().earth());
  const Place& p = PLACES[k.r().now().place];
  for (float lat = p.lat; lat > p.lat - 90; lat -= 1) {
    e.turn(p.lon, lat, 1);
    if (abs(e.spot(p.lon, p.lat).y - 109) > 3) continue;
    k.tap(ui::SIGN_CX, ui::SIGN_CY); k.tap(80, 36); k.wait(400); CHECK(k.at("where_hunt") && !k.r().misses());
    k.tap(80, 36); CHECK(k.at("where_found"));   // without the words it counts
    k.g.leave();
    return;
  }
  CHECK(false);
}

static void holdOnCards(Kid& k) {   // on a card of the round too: a tap says how to leave, over neither the text nor the buttons, and goes away
  auto rest = [&k](int y0, int y1) { uint32_t sum = 0; for (int y = y0; y < y1; y++) sum = sum * 31 + words(k, y); return sum; };
  for (int fact = 0; fact < 2; fact++) {
    k.enter(); k.wait(600); k.tap(view::MENU[fact ? 0 : 2]); k.wait(1500);
    if (fact) { k.answer(); k.wait(2500); }
    const char* card = fact ? "where_fact" : "where_clues";
    CHECK(k.at(card));
    k.whole();
    const int y0 = fact ? 130 : 142, y1 = fact ? 460 : 380;
    const uint32_t text = rest(y0, y1), all = rest(0, 480);
    for (int n = 0; n < 2; n++) {
      k.tap(ui::SIGN_CX, ui::SIGN_CY); k.whole();
      CHECK(k.at(card) && rest(y0, y1) == text && rest(0, 480) != all);
      k.wait(4600); k.whole(); CHECK(rest(0, 480) == all);
    }
    k.tap(ui::SIGN_CX, ui::SIGN_CY); k.tap(fact ? view::ONWARD : view::RIGHT); k.wait(1500);
    CHECK(k.at("where_hunt"));   // and the round goes on
    if (!fact) { k.tap(view::CLUE_AGAIN); k.wait(900); }
    else { k.answer(); k.wait(2500); }
    CHECK(k.at(card));
    k.back(); CHECK(k.at("where_menu") && !k.g.wantsHome());
    k.g.leave();
  }
}

static void holdAnyTime(Kid& k) {   // whenever it begins, on the found place or the card that comes up by itself, one hold is enough
  for (int start = 0; start <= 1800; start += 120) {
    k.enter(); k.wait(600); k.tap(view::MENU[0]); k.wait(1500); k.answer(); CHECK(k.at("where_found"));
    k.wait(start);
    for (int i = 0; i < 18; i++) k.touch(ui::SIGN_CX, ui::SIGN_CY);
    CHECK(k.at("where_menu"));
    k.lift(ui::SIGN_CX, ui::SIGN_CY); k.wait(600); CHECK(k.at("where_menu") && !k.g.wantsHome());
    k.g.leave();
  }
}

static void clueTwice(Kid& k) {   // a double press on Next clue is one
  k.enter(); k.wait(600); k.tap(view::MENU[2]); k.wait(1500); CHECK(k.at("where_clues") && k.r().clues() == 1);
  const int x = (view::LEFT.x0 + view::LEFT.x1) / 6, y = (view::LEFT.y0 + view::LEFT.y1) / 6;
  for (int n : {2, 3}) {
    k.touch(x, y); k.lift(x, y); k.wait(560); k.touch(x, y); k.lift(x, y); k.wait(900);
    CHECK(k.r().clues() == n);
  }
  k.g.leave();
}

static void inView() {   // the three countries of a flag question: on the glass, clear of the flag, the sign and the words
  int tight = 0;
  for (uint32_t seed = 1; seed < 1500; seed++) {
    Save s{}; s.found = packBits(0) | packBits(1);
    for (Round r(Mode::FLAGS, s, seed); !r.over(); r.next()) {
      const Question& q = r.now();
      if (q.way != Way::FLAG_ON_MAP) continue;
      const View v = lookAtAll(q.choice);
      for (int i : q.choice) {
        const auto p = earth::Earth::spot(v.middle, v.zoom, {(float)PLACES[i].lon, (float)PLACES[i].lat});
        const bool clear = p.front && hypotf(p.x - 240.f, p.y - 240.f) < 215 && !(p.x > view::WHOSE.x0 - 8 && p.x < view::WHOSE.x1 + 8 && p.y < view::WHOSE.y1 + 14) && !(abs(p.x - 240) < 126 && p.y > 398);
        if (!clear) { if (!tight++) printf("seed %u: %s, %s, %s: %s at %d,%d\n", seed, PLACES[q.choice[0]].name, PLACES[q.choice[1]].name, PLACES[q.choice[2]].name, PLACES[i].name, p.x, p.y); }
      }
    }
  }
  if (tight) printf("%d not in view\n", tight);
  CHECK(!tight);
}

static void gap() {   // what stands at the foot of the glass keeps 12 px to its edge
  auto far = [](const canvas::Box& b, int r) { return hypotf(std::max(240 - b.x0, b.x1 - 240) - (float)r, b.y1 - 240.f - r) + r; };
  for (const auto& b : {view::NEXT, view::STAMPS, view::BEFORE, view::ONWARD, view::AGAIN, view::PASSPORT}) CHECK(far(b, 22) <= 229);
  CHECK(far(view::DOTS, 11) <= 229 && far(view::KEY, 36) <= 229);
  CHECK(hypotf(240 - (view::CLUE_AGAIN.x0 + view::CLUE_AGAIN.x1) / 2.f, 240 - (view::CLUE_AGAIN.y0 + view::CLUE_AGAIN.y1) / 2.f) + 36 <= 229);
  for (const char* s : {"You found it!", "Tap the glowing one!", "That is Iran.\nLook closer!", "That is the Central African Republic.\nPull it in from the south!"}) {
    const canvas::Box b = view::pill(s, view::CREAM, view::FOOT, view::WORDS_W);
    const float reach = far(b, std::min(21, (b.y1 - b.y0) / 2));
    CHECK(reach <= 229 && reach > 224 && b.y0 > 330);
  }
}

static void clearOfClue(Kid& k) {   // the place asked, in the middle: none of it under the clue key, and close up, where a big one runs past the glass, a sliver
  k.enter();
  auto& e = const_cast<earth::Earth&>(k.g.globe().earth());
  const auto& b = view::CLUE_AGAIN;
  for (int i = 0; i < N_PLACES; i++) for (float zoom : {1.f, CLOSE}) {
    const View v = lookAt(i);
    e.turn(v.middle.lon, v.middle.lat, zoom);
    int under = 0, all = 0;
    for (int y = 1; y < 480; y += 3) for (int x = 1; x < 480; x += 3) if (gfx565::inCircle(x, y)) {
      Near on;
      if (e.near(x, y, 0, &on, 1) != 1 || on.country != PLACES[i].map) continue;
      all++;
      under += x >= b.x0 && x < b.x1 && y >= b.y0 && y < b.y1 && hypotf(x - (b.x0 + b.x1) / 2.f, y - (b.y0 + b.y1) / 2.f) < 36;
    }
    CHECK(all && (zoom == 1 ? !under : under * 20 < all));
  }
  k.g.leave();
}

int main() {
  inView(); facts();
  static Kid k;
  everyWay(k); gap(); ladder(k); hands(k); firstVisit(k); readOn(k); book(k); quiet(k); held(k); for (int i = 0; i < 8; i++) { k.now++; key(k); wrongCloseUp(k); } keySlips(k); led(k); wobbles(k); crowded(); shortPull(k); offButtons(k); placeBesideKey(k); pulls(k); for (int i = 0; i < 6; i++) farSide(k); quickPull(k); under(k); hidden(k); alone(k); away(k); halfway(k); slowTwice(k); reading(k); golden(k); clearOfClue(k); pressTwice(k); holdToLeave(k); pokeTheWords(k); holdOnCards(k); holdAnyTime(k); clueTwice(k);
  printf("test_whereabouts_play: %d checks passed\n", checks);
  return 0;
}
