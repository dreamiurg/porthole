// Fifty, through its taps: a kid plays every way to its end, misses up the ladder, looks closer, drives, leaves and comes
// back. After every step the frame a partial repaint left is the frame drawn whole.
// Run: make test. With FIFTY_SHOTS=<folder> it writes the pictures of its longest words and fullest pages there.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "font.h"
#include "games/fifty/game.h"
#include "games/fifty/generated/fonts.h"
#include "games/fifty/view.h"
#include "gfx565.h"
#include "input.h"

using namespace fifty;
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
  uint16_t buffers[2][gfx565::W * gfx565::H], held[gfx565::W * gfx565::H];

  void enter() {
    Profile p{1, "Pim", 0, 7, 0};
    SaveSlot s{have ? &kept : nullptr, have ? sizeof kept : 0};
    AppEnter e{&p, &p, &s, 1, now, ms, false, nullptr};
    e.teach = &teach;
    canvas::overdrawn()++;
    g.enter(e);
    wait(600);
  }
  void with(uint64_t found) { have = true; kept = Save{}; kept.found = found; seal(kept); enter(); }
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
  void drag(int dx, int dy) {   // slow at its end, so no flick
    for (int i = 0; i <= 5; i++) touch(80 + dx * i / 5, 85 + dy * i / 5);
    for (int i = 0; i < 10; i++) touch(80 + dx, 85 + dy);
    lift(80 + dx, 85 + dy); wait(400); whole();
  }
  bool inRound() const { return at("fifty_hunt") || at("fifty_found") || at("fifty_clues") || at("fifty_fact") || at("fifty_road"); }
  void back() {
    if (inRound()) { for (int i = 0; i < 20; i++) touch(ui::SIGN_CX, ui::SIGN_CY); lift(ui::SIGN_CX, ui::SIGN_CY); wait(200); }
    else tap(ui::SIGN_CX, ui::SIGN_CY);
    wait(1600);
  }
  bool at(const char* s) const { return !strcmp(g.screenName(), s); }
  void whole() {
    frame();
    memcpy(held, gfx565::fb, sizeof held);
    canvas::overdrawn()++;
    g.render();
    int n = 0;
    for (int y = 0; y < gfx565::H; y++) for (int x = 0; x < gfx565::W; x++)
      n += gfx565::inCircle(x, y) && held[y * gfx565::W + x] != gfx565::fb[y * gfx565::W + x];
    if (n) fprintf(stderr, "%s: %d px\n", g.screenName(), n);
    CHECK(!n);
  }
  void shot(const char* name) const {
    const char* dir = getenv("FIFTY_SHOTS");
    if (!dir) return;
    char path[256];
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE* f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6 %d %d 255\n", gfx565::W, gfx565::H);
    for (int i = 0; i < gfx565::W * gfx565::H; i++) { const uint32_t c = gfx565::rgb888(gfx565::fb[i]); fputc(c >> 16, f); fputc(c >> 8 & 255, f); fputc(c & 255, f); }
    fclose(f);
  }
  const Round& r() const { return *g.round(); }
  const Trip& t() const { return *g.trip(); }
  earth::Earth::Spot spot(int state) const { return g.globe().earth().spot(LANDS[state].lon, LANDS[state].lat); }
  void start(int mode) { tap(view::MENU[mode]); wait(3500); }
  void look() { char show[] = "show"; g.debugCmd(show); wait(1700); whole(); }
  void answer() {   // the question asked, right
    const Question& q = r().now();
    int right = 0;
    while (isShape(q.way) && q.choice[right] != q.state) right++;
    if (q.way == Way::SHAPE_IN_BAND) { wait(1600); tap(view::BAND[right]); return; }
    if (q.way == Way::SHAPE_ON_MAP) wait(1600);
    else { if (at("fifty_clues")) { tap(view::RIGHT); wait(3500); } look(); }
    for (int i = 0; i < 2 && at("fifty_hunt"); i++) {   // twice where it is crowded
      const auto s = spot(q.state);
      tap(s.x / 3, s.y / 3);
      wait(900);
    }
  }
  void play() {   // from a question to the end of the round
    for (int i = r().at(); i < STOPS; i++) {
      const int state = r().now().state;
      answer();
      CHECK(at("fifty_found") || at("fifty_fact"));
      wait(2800); whole();
      CHECK(at("fifty_fact") && has(kept.found, state));
      tap(view::NEXT);
      wait(600);
    }
    CHECK(at("fifty_done"));
  }
  void driveTo(int state) {
    for (int i = 0; i < 3 && t().at() != state; i++) { const auto s = spot(state); tap(s.x / 3, s.y / 3); wait(900); }
    CHECK(t().at() == state);
  }
};

static void everyWay(Kid& k) {
  for (int mode = 0; mode < 3; mode++) for (int again = 0; again < 4; again++) {
    k.enter();
    CHECK(k.at("fifty_menu"));
    k.start(mode);
    k.play();
    k.tap(view::PLATES); k.wait(500);
    CHECK(k.at("fifty_wall"));
    k.back(); CHECK(k.at("fifty_menu"));
    k.g.leave();
    k.now += 86400;
  }
}

static uint32_t rows(const Kid& k, int y0, int y1) {   // what stands there, in both of the panel's buffers
  uint32_t sum = 0;
  for (const auto& b : k.buffers) for (int y = y0; y < y1; y++) for (int x = 150; x < 330; x++) sum = sum * 31 + b[y * gfx565::W + x];
  return sum;
}

static bool onKey(int x, int y) {
  for (const auto& b : view::KEYS) if (x * 3 + 1 >= b.x0 && x * 3 + 1 < b.x1 && y * 3 + 1 >= b.y0 && y * 3 + 1 < b.y1) return true;
  return false;
}

static void miss(Kid& k) {   // a tap on open water, or wherever nothing small and not the answer is
  const int before = k.r().misses();
  for (int i = 0; i < 180 && k.r().misses() == before && k.at("fifty_hunt"); i++) {
    const int x = 30 + i % 18 * 6, y = 50 + i / 18 * 6;
    if (onKey(x, y)) continue;
    Near own[64];
    earth::Earth::Near near[64];
    const int n = k.g.globe().earth().near(x * 3 + 1, y * 3 + 1, 40, near, 64);
    bool good = true;
    for (int j = 0; j < n; j++) { own[j] = {near[j].country, near[j].px}; good = good && own[j].land != landOf(k.r().now().state) && !(own[j].land <= N_STATES && LANDS[own[j].land - 1].small); }
    if (good) { k.tap(x, y); k.wait(1800); }
  }
  CHECK(k.r().misses() == before + 1);
}

static void ladder(Kid& k) {
  k.with(packBits(0));
  k.start(0);
  for (int m = 1; m <= 3; m++) { miss(k); CHECK(k.at("fifty_hunt")); }
  CHECK(k.r().glowing() && hypotf(k.spot(k.r().now().state).x - 240.f, k.spot(k.r().now().state).y - 240.f) < 40);
  k.tap(80, 80); k.wait(2800);
  CHECK(k.at("fifty_fact") && !has(k.kept.gold, k.r().now().state) && has(k.kept.soon, k.r().now().state));
  k.back(); CHECK(k.at("fifty_menu"));   // halfway: the plate stays
  k.g.leave();
}

static void hands(Kid& k) {
  k.with(0);
  k.start(0);
  k.tap(80, 32); CHECK(!k.r().misses());   // on the question's words
  const float lon = k.g.globe().earth().lon();
  k.drag(20, 0);
  CHECK(fabsf(k.g.globe().earth().lon() - lon + 20 * 0.75f / PLAY) < 0.2f && !k.r().misses());   // the land stays under the finger
  for (int x = 60; x <= 100; x += 8) k.touch(x, 90);
  k.lift(100, 90);
  const float let = k.g.globe().earth().lon();
  k.wait(1500);
  CHECK(let - k.g.globe().earth().lon() > 0.5f && let - k.g.globe().earth().lon() < 5 && !k.g.globe().moving());   // on a little, and it stands
  for (int i = 0; i < 110; i++) k.touch(80, 80);
  k.lift(80, 80); k.wait(400);
  CHECK(!k.r().misses() && !k.r().zoomed());   // a finger at rest picks nothing
  k.g.leave();
}

static void firstVisit(Kid& k) {
  k.have = false; k.teach.is = true;
  k.enter();
  CHECK(k.at("fifty_howto"));
  k.whole();
  k.tap(80, 134); k.wait(3500);
  CHECK(k.at("fifty_hunt") && k.teach.is && k.g.globe().earth().zoom() == PLAY);
  k.play();
  CHECK(!k.teach.is);
  k.g.leave();
}

static void led(Kid& k) {   // pulls along the arrow bring any state into the ring, after a key where it lies in another part
  constexpr int INWARD[4][2] = {{0, 40}, {-40, 0}, {0, -40}, {40, 0}};
  uint64_t asked = 0;
  int most = 0;
  for (int n = 0; n < 40; n++) {
    k.now += 61;
    k.with(0);
    k.start(0);
    miss(k); k.wait(2500);
    const int state = k.r().now().state;
    asked |= bitOf(state);
    if (state < 2) { k.tap(view::KEYS[state]); k.wait(2500); }
    int pulls = 0;
    auto off = [&] { return earth::apart(k.g.globe().now().middle, middleOf(state)); };
    for (; off() * 20.5f > 92 && pulls < 20; pulls++) {
      const float before = off();
      const int to = (int)earth::toward(k.g.globe().now().middle, middleOf(state));
      k.drag(INWARD[to][0], INWARD[to][1]);
      k.wait(600);
      CHECK(off() < before);
    }
    most = std::max(most, pulls);
    CHECK(pulls < 20 && k.r().misses() == 1);
    k.g.leave();
  }
  printf("any of %d states comes into the ring within %d pulls\n", count(asked), most);
}

static bool sees(const Kid& k) {   // land of some state on the glass, within a finger's reach of the middle half
  for (int y = 90; y <= 390; y += 12) for (int x = 90; x <= 390; x += 12) {
    earth::Earth::Near near[64];
    const int n = k.g.globe().earth().near(x, y, 3, near, 64);
    for (int i = 0; i < n; i++) if (near[i].country >= 1 && near[i].country <= N_STATES) return true;
  }
  return false;
}

static void shores(Kid& k) {   // wherever a finger or a flick takes the map there is a state to see, no jump on the way, and it comes back at once
  constexpr int WAYS[8][2] = {{40, 0}, {28, 28}, {0, 40}, {-28, 28}, {-40, 0}, {-28, -28}, {0, -40}, {28, -28}};
  for (int part = 0; part < 3; part++) for (const auto& way : WAYS) {
    k.with(0); k.start(0);
    if (part) { k.tap(view::KEYS[part - 1]); k.wait(2500); }
    CHECK((int)partOf(k.g.globe().now().middle) == part);
    const auto from = k.g.globe().now().middle;
    for (int i = 0; i < 12; i++) {
      for (int j = 0; j <= 5; j++) {
        const auto was = k.g.globe().now();
        k.touch(80 + way[0] * j / 5, 85 + way[1] * j / 5);
        CHECK(earth::apart(was.middle, k.g.globe().now().middle) < 2.5f);
      }
      k.lift(80 + way[0], 85 + way[1]); k.wait(i % 2 ? 1500 : 40);   // flicks, one into the next too
    }
    k.wait(1500); k.whole();
    if (way[1] == 0) CHECK(fabsf(k.g.globe().now().middle.lat - from.lat) < 3);   // straight to the side, no long slide up a slanting shore
    if (way[0] == 0) CHECK(fabsf(k.g.globe().now().middle.lon - from.lon) * cosf(from.lat * 0.01745f) < 3);
    CHECK(sees(k) && !k.g.globe().moving() && (int)partOf(k.g.globe().now().middle) == part && !k.r().misses());
    const auto edge = k.g.globe().now().middle;
    for (int j = 0; j <= 8; j++) k.touch(80 + way[0] * j / 8, 85 + way[1] * j / 8);   // on against it, then back without letting go
    const auto held = k.g.globe().now().middle;
    CHECK(earth::apart(edge, held) < 8);
    for (int j = 7; j >= 4; j--) k.touch(80 + way[0] * j / 8, 85 + way[1] * j / 8);
    CHECK(earth::apart(held, k.g.globe().now().middle) > 1);
    k.lift(80 + way[0] / 2, 85 + way[1] / 2); k.wait(400);
    k.g.leave();
  }
}

static void panhandle(Kid& k) {   // the long way round, along Alaska's shore toward Canada, and on the menu
  k.with(0); k.start(0);
  k.tap(view::KEYS[0]); k.wait(2500);
  for (auto [dx, dy] : {std::pair{-40, 0}, {-40, 0}, {0, -40}, {-40, 0}, {-40, 0}, {-40, 0}, {-40, 0}, {-40, 0}, {0, -40}, {-40, 0}}) { k.drag(dx, dy); CHECK(partOf(k.g.globe().now().middle) == Part::ALASKA && sees(k)); }
  k.back();
  for (int i = 0; i < 10; i++) k.drag(28, 28);
  CHECK(k.at("fifty_menu") && partOf(k.g.globe().now().middle) == Part::LOWER && k.g.globe().now().middle.lat < 51.5f);
  k.g.leave();
}

// From where any state was just found to any other: big pulls the way the arrow says always move the map, until it is in view.
static void obeying(Kid& k) {
  constexpr int INWARD[4][2] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}};
  k.with(0);
  earth::Spin globe(80);
  Paint paint;
  uint32_t ms = 0;
  CHECK(openGlobe(globe, nullptr, paint));
  InputTracker finger;
  auto step = [&](bool down, int x, int y) { globe.hand(finger.step(down, x, y, ms), ms); globe.step(ms); ms += 40; };
  int most = 0;
  for (int from = 2; from < N_STATES; from++) for (int to = 2; to < N_STATES; to++) {
    globe.go(lookAt(from, 92), 1); step(false, 0, 0); step(false, 0, 0);
    auto seen = [&] { const auto s = globe.earth().spot(LANDS[to].lon, LANDS[to].lat); return s.front && gfx565::inCircle(s.x, s.y, 38); };
    int pulls = 0;
    for (; !seen() && pulls < 12; pulls++) {
      const auto was = globe.now().middle;
      const int* way = INWARD[(int)earth::toward(was, middleOf(to))];
      for (int i = 0; i <= 5; i++) step(true, 80 - way[0] * 30 + way[0] * 60 * i / 5, 80 - way[1] * 30 + way[1] * 60 * i / 5);
      for (int i = 0; i < 40; i++) step(false, 80 + way[0] * 30, 80 + way[1] * 30);
      CHECK(earth::apart(was, globe.now().middle) > 1.5f);
    }
    CHECK(seen());
    most = std::max(most, pulls);
  }
  globe.close();
  printf("from any state to any other within %d pulls\n", most);
}

static void inTheClear(Kid& k) {   // no question starts with its state under a key
  uint64_t asked = 0;
  for (int n = 0; n < 120; n++) {
    k.now += 61;
    k.with(~0ull >> 14); k.start(0);
    for (int i = 0; i < 2; i++) {
      const int state = k.r().now().state;
      asked |= bitOf(state);
      const auto s = k.spot(state);
      CHECK(!s.front || !onKey(s.x / 3, s.y / 3));
      if (i || state < 2) break;
      k.answer(); k.wait(2800);
      if (!k.at("fifty_fact")) break;
      k.tap(view::NEXT); k.wait(1800);
    }
    k.g.leave();
  }
  int west = 0;
  for (int s = 0; s < N_STATES; s++) west += has(asked, s) && (!strcmp(LANDS[s].code, "WY") || !strcmp(LANDS[s].code, "NM"));
  CHECK(west && count(asked) > 30);
}

static void inPlainView(Kid& k) {   // whatever the drags after a miss, no arrow leads away from a state in plain view
  int seen = 0;
  for (int n = 0; n < 12; n++) {
    k.now += 61;
    k.with(0); k.start(0);
    miss(k); k.wait(1500);
    const int state = k.r().now().state;
    if (state < 2 || k.r().misses() != 1) { k.g.leave(); continue; }
    for (auto [x, y] : {std::pair{100, 240}, {380, 240}, {130, 290}}) {
      for (int i = 0; i < 5; i++) { const auto at = k.spot(state); if (hypotf(x - (float)at.x, y - (float)at.y) > 36) k.drag(std::clamp((x - at.x) / 3, -50, 50), std::clamp((y - at.y) / 3, -40, 40)); }
      k.wait(200);
      const auto s = k.spot(state);
      if (hypotf(s.x - (float)x, s.y - (float)y) > 36) continue;   // at a shore the map stops
      seen++;
      const uint32_t before = rows(k, 150, 330);
      k.wait(440);   // the arrow's fingertip slides, the ring stands still
      k.whole(); CHECK(rows(k, 150, 330) == before);
    }
    if (!n) k.shot("plain_view");
    k.g.leave();
  }
  CHECK(seen > 5);
}

static bool plain(const Kid& k, int state) {   // well in view, under nothing
  const auto s = k.spot(state);
  return s.front && gfx565::inCircle(s.x, s.y, 38) && s.y >= 150 && s.y < 330 && !onKey(s.x / 3, s.y / 3);
}

static void bigSwipes(Kid& k) {   // pulls as long as the glass, always as the arrow says: they get there, never back and forth
  constexpr int INWARD[4][2] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}};
  int most = 0, rounds = 0;
  for (int n = 0; n < 60; n++) {
    k.now += 61;
    k.with(~0ull >> 14); k.start(0);
    miss(k); k.wait(1500);
    const int state = k.r().now().state;
    if (state < 2 || k.r().misses() != 1) { k.g.leave(); continue; }
    int pulls = 0;
    for (; !plain(k, state) && pulls < 12; pulls++) {
      const int* way = INWARD[(int)earth::toward(k.g.globe().now().middle, middleOf(state))];
      const int x = 80 - way[0] * 43, y = 80 - way[1] * 43;
      for (int i = 0; i <= 4; i++) k.touch(x + way[0] * 87 * i / 4, y + way[1] * 87 * i / 4);
      k.lift(x + way[0] * 87, y + way[1] * 87);
      k.wait(1500);
    }
    CHECK(plain(k, state) && k.r().misses() == 1);
    most = std::max(most, pulls); rounds++;
    k.g.leave();
  }
  CHECK(rounds > 30 && most <= 6);
  printf("big swipes: %d at most in %d rounds\n", most, rounds);
}

static bool hinted() { return gfx565::fb[396 * gfx565::W + 240] == view::YELLOW; }

static void helpStays(Kid& k) {   // "Look to the left!" and the map pulled away from it: an arrow comes
  int came = 0;
  for (int n = 0; n < 60; n++) {
    k.now += 61;
    k.with(0); k.start(0);
    miss(k); k.wait(1500);
    const int state = k.r().now().state;
    if (state < 2 || k.r().misses() != 1 || !plain(k, state)) { k.g.leave(); continue; }
    const int away = k.spot(state).x < 240 ? -1 : 1;
    for (int i = 0; i < 2 && plain(k, state); i++) { k.drag(away * 50, 0); k.wait(300); }
    if (plain(k, state)) { k.g.leave(); continue; }
    k.wait(8000); k.whole();   // long enough for words said before to go
    k.shot("help_stays");
    CHECK(hinted());
    came++;
    k.g.leave();
  }
  CHECK(came > 2);
}

static void stillThere(Kid& k) {   // the map brought the state in by itself: the words stay, and a pull away from it brings the arrow
  int brought = 0;
  for (int n = 0; n < 12; n++) {
    k.now += 61;
    k.with(0); k.start(0);
    miss(k); k.wait(1500);
    const int state = k.r().now().state;
    if (state < 2 || k.r().misses() != 1 || plain(k, state)) { k.g.leave(); continue; }
    k.wait(18000); k.whole();
    CHECK(plain(k, state));
    const uint32_t words = rows(k, 390, 430);
    CHECK(hinted());
    k.wait(20000); k.whole();
    CHECK(hinted() && rows(k, 390, 430) == words);
    k.drag(50, 0); k.wait(300); k.drag(50, 0); k.wait(8000); k.whole();
    CHECK(hinted() && rows(k, 390, 430) != words);
    brought++;
    k.g.leave();
  }
  CHECK(brought > 2);
}

static void touchedEarly(Kid& k) {   // a touch at the whole country brings the map closer there
  for (auto [x, y] : {std::pair{25, 70}, {135, 75}, {80, 100}}) {
    k.with(0); k.tap(view::MENU[0]); k.wait(700);
    CHECK(k.g.globe().now().zoom < 3);
    const auto at = k.g.globe().earth().at(x * 3 + 1, y * 3 + 1);
    k.tap(x, y); k.wait(1500);
    CHECK(k.g.globe().now().zoom == PLAY && earth::apart(k.g.globe().now().middle, at) < 8 && !k.r().misses());
    k.g.leave();
  }
  for (int n = 0; n < 60; n++) {   // whatever is asked, what they reached for stays in view
    k.now += 61;
    k.with(~0ull >> 14); k.tap(view::MENU[0]); k.wait(700);
    const auto texas = k.g.globe().earth().at(70 * 3 + 1, 100 * 3 + 1);
    k.tap(70, 100); k.wait(1500);
    const auto s = earth::Earth::spot(k.g.globe().now().middle, k.g.globe().now().zoom, texas);
    CHECK(gfx565::inCircle(s.x, s.y, 60));
    k.g.leave();
  }
}

static void keys(Kid& k) {   // there and back, no answer; after a miss the one that leads on is named, and the state is found behind it
  int behind = 0;
  for (int n = 0; n < 60 && behind < 4; n++) {
    k.now += 61;
    k.with(0); k.start(0);
    const int state = k.r().now().state;
    for (int i = 0; i < 2; i++) {
      k.tap(view::KEYS[i]); k.wait(1700); k.whole();
      CHECK((int)partOf(k.g.globe().now().middle) == i + 1 && k.g.globe().now().zoom == PLAY);
      if (i) k.shot("hawaii"); else k.shot("alaska");
      k.tap(view::KEYS[1 - i]); k.tap(view::KEYS[1 - i]); k.wait(1700);   // from one to the other, tapped twice
      CHECK((int)partOf(k.g.globe().now().middle) == 2 - i);
      k.tap(view::KEYS[1 - i]); k.wait(1700); k.whole();
      CHECK(partOf(k.g.globe().now().middle) == Part::LOWER && !k.r().misses() && k.at("fifty_hunt"));
    }
    k.shot("keys");
    if (state >= 2) { k.g.leave(); continue; }
    behind++;
    if (behind % 2) { k.wait(16000); k.shot("round_key"); }
    miss(k); k.shot("glowing_key");
    k.tap(view::KEYS[1 - state]); k.wait(1800); k.whole();   // the wrong one
    k.tap(view::KEYS[state]); k.wait(2500); k.whole();
    CHECK(partOf(k.g.globe().now().middle) == partOf(middleOf(state)) && k.r().misses() == 1);
    const auto s = k.spot(state);
    k.tap(s.x / 3, s.y / 3); k.wait(300);
    CHECK(k.at("fifty_found"));
    k.g.leave();
  }
  CHECK(behind == 4);
}

static void small(Kid& k) {   // a tap among the small ones looks closer, and out again; then it is found there
  const uint64_t ALL = ~0ull >> 14;
  int looked = 0;
  for (int n = 0; n < 40; n++) {
    k.now += 61;
    k.with(ALL);
    k.kept.soon = 0;
    k.start(0);
    const int state = k.r().now().state;
    if (!LANDS[state].small) { k.g.leave(); continue; }
    k.look();
    const auto s = k.spot(state);
    for (int d = 5; d < 9 && !k.r().zoomed() && k.at("fifty_hunt"); d++) { k.tap(s.x / 3 + d, s.y / 3); k.wait(240); k.tap(s.x / 3 + d, s.y / 3); k.wait(900); }   // pressed twice
    if (!k.r().zoomed()) { k.g.leave(); continue; }
    looked++;
    CHECK(!k.r().misses() && fabsf(k.g.globe().earth().zoom() - CLOSE) < 0.01f);
    k.wait(4000); k.shot("small");
    k.tap(view::ZOOM_OUT); k.wait(700);
    CHECK(!k.r().zoomed() && k.g.globe().earth().zoom() == PLAY);
    k.answer();
    CHECK(k.at("fifty_found") || k.at("fifty_fact"));
    k.g.leave();
  }
  CHECK(looked > 2);
}

static void roads(Kid& k) {
  k.with(0);
  k.tap(view::MENU[3]); k.wait(600); k.shot("trip_open"); k.wait(3000);
  CHECK(k.at("fifty_road"));
  const int from = k.t().start(), to = k.t().goal(), best = k.t().shortest();
  k.back();
  k.with(packBits(0) | packBits(1));   // another wall, the same day
  k.start(3);
  CHECK(k.t().start() == from && k.t().goal() == to);
  k.tap(80, 80); k.wait(300);   // on the car's own state
  CHECK(!k.t().crossed());
  k.driveTo(__builtin_ctzll(LANDS[from].touches)); k.driveTo(from);   // out and back: longer, never wrong
  while (!k.t().over()) { if (k.t().crossed() == 4) k.shot("trip"); k.driveTo(k.t().onward(k.t().at())); k.whole(); }
  CHECK(k.t().crossed() == best + 2);
  k.wait(3000); CHECK(k.at("fifty_fact") && has(k.kept.found, to) && !k.kept.gold && k.kept.trip);
  k.shot("trip_fact");
  k.tap(view::NEXT); k.wait(1500); k.whole(); k.shot("trip_done");
  CHECK(k.at("fifty_done"));
  k.tap(view::AGAIN); k.wait(3500);
  CHECK(k.at("fifty_road") && !k.t().crossed());   // today's is done: a surprise
  k.back(); CHECK(k.at("fifty_menu"));
  k.g.leave();
}

static void wall(Kid& k) {
  const uint64_t ALL = ~0ull >> 14;
  k.with(ALL);
  k.kept.gold = 0x5555555555555 & ALL; seal(k.kept); k.enter();
  k.tap(view::MENU[4]); k.wait(600);
  for (int page = 0; page < view::PAGES; page++) {
    char name[16];
    snprintf(name, sizeof name, "wall%d", page);
    k.shot(name);
    for (int i = 0; i < view::SLOTS; i++) {
      const canvas::Box b = view::slot(i);
      for (int x : {b.x0, b.x1}) for (int y : {b.y0 + 7, b.y1 - 7}) CHECK(gfx565::inCircle(x, y));
      for (const canvas::Box& o : {view::BEFORE, view::ONWARD}) CHECK(b.x1 <= o.x0 + 8 || b.x0 >= o.x1 - 8 || b.y1 <= o.y0 + 8);
      k.tap(b); k.wait(1700);
      CHECK(k.at("fifty_plate"));
      snprintf(name, sizeof name, "fact_%s", LANDS[view::stateAt(page, i)].code);
      k.shot(name);
      k.tap(view::NEXT);
      k.back(); CHECK(k.at("fifty_wall"));
    }
    k.tap(view::ONWARD); k.wait(400);
  }
  k.back(); CHECK(k.at("fifty_menu"));
  k.back(); CHECK(k.g.wantsHome());
  k.g.leave();
}

static void quiet(Kid& k) {   // left alone it says how the map moves; after a miss it goes there by itself, once, at no cost
  auto inSight = [&k] { return earth::inSight(k.spot(k.r().now().state)); };
  do { k.now += 61; k.with(0); k.start(0); } while (inSight() || k.r().now().state < 2);   // out of view, on this part of the map
  k.wait(16000); k.shot("idle");
  miss(k); k.wait(19000);
  CHECK(earth::apart(k.g.globe().now().middle, middleOf(k.r().now().state)) < 1 && k.r().misses() == 1);
  k.g.leave();
}

static void shapesInView(Kid& k) {   // a shape's three states dragged away come back
  k.with(packBits(0) | packBits(1) | packBits(2));
  k.start(1);
  for (int i = 0; i < 20 && k.r().now().way != Way::SHAPE_ON_MAP; i++) { k.back(); k.start(1); }
  CHECK(k.r().now().way == Way::SHAPE_ON_MAP);
  k.shot("shape");
  for (int i = 0; i < 4; i++) k.drag(0, -40);
  k.wait(7500); k.whole();
  for (int s : k.r().now().choice) CHECK(k.spot(s).front && gfx565::inCircle(k.spot(s).x, k.spot(s).y, 38));
  for (int s : k.r().now().choice) if (s != k.r().now().state && !k.r().misses()) {
    const auto at = k.spot(s);
    k.tap(at.x / 3, at.y / 3); CHECK(k.r().misses() == 1);
    const uint32_t whose = rows(k, 340, 480);
    k.tap(at.x / 3, at.y / 3); CHECK(rows(k, 340, 480) == whose);   // a second press leaves "That is ..." to read
  }
  k.g.leave();
}

// How often the first tap of a finger 2 mm off (18 px) takes the state it means, the state in the middle: straight away,
// or, where small ones are near, after the closer look.
static void firstTap(Kid& k) {
  constexpr int WAYS = 120, OFF = 18;
  k.with(~0ull >> 14);
  earth::Spin globe(70);
  uint32_t clock = 0;
  Paint paint;
  CHECK(openGlobe(globe, nullptr, paint));
  auto tapped = [&](Round& r, const earth::View& v, int way, earth::View* closer) {
    globe.go(v, 1); globe.step(clock += 40); globe.step(clock += 40);
    const auto s = globe.earth().spot(LANDS[r.now().state].lon, LANDS[r.now().state].lat);
    const float a = 6.2832f * way / WAYS;
    const int x = ((int)lroundf(s.x + OFF * cosf(a))) / 3 * 3 + 1, y = ((int)lroundf(s.y + OFF * sinf(a))) / 3 * 3 + 1;
    earth::Earth::Near found[64];
    Near near[64];
    const int n = globe.earth().near(x, y, CROWD_PX, found, 64);
    for (int i = 0; i < n; i++) near[i] = {found[i].country, found[i].px};
    const auto at = globe.earth().at(x, y);
    const Verdict said = r.tap(near, n, earth::apart(at, middleOf(r.now().state)));
    if (closer) *closer = {at, CLOSE};
    if (said == Verdict::ZOOM) return 1;
    return said == Verdict::FOUND ? 2 : 0;
  };
  for (int state = 0; state < N_STATES; state++) {
    Save s = k.kept;
    uint32_t seed = 1;
    while (Round(Mode::FIND, s, seed).now().state != state) seed++;
    const Round fresh(Mode::FIND, s, seed);
    int took = 0, second = 0;
    for (int w = 0; w < WAYS; w++) {
      earth::View closer;
      Round r = fresh;
      const int got = tapped(r, lookAt(state), w, &closer);
      took += got == 2;
      if (got == 1) second += tapped(r, closer, (w * 47 + 13) % WAYS, nullptr) == 2;
    }
    CHECK(took + second >= WAYS * 85 / 100);
    if (took + second < WAYS) printf("%s: %d%% at once, %d%% after a closer look\n", LANDS[state].code, took * 100 / WAYS, second * 100 / WAYS);
  }
}

static void last(Kid& k) {   // the fiftieth is not like any other, and an empty place on the wall says whose it is
  const uint64_t ALL = ~0ull >> 14;
  k.with(ALL & ~bitOf(12));
  int page = 0, i = 0;
  while (view::stateAt(page, i) != 12) if (++i == view::SLOTS) { i = 0; page++; }
  k.tap(view::MENU[4]); k.wait(600);
  for (int p = 0; p < page; p++) { k.tap(view::ONWARD); k.wait(400); }
  k.tap(view::slot(i)); k.wait(600);
  CHECK(k.at("fifty_wall"));
  k.shot("missing");
  k.back();
  k.start(0);
  k.play();
  CHECK(count(k.kept.found) == N_STATES);
  k.shot("all_fifty");
  k.g.leave();
}

static void opening(Kid& k) {   // a touch while the whole country shows
  k.enter(); k.start(0);
  for (int after = 640; after <= 840; after += 40) {
    k.drag(10, 0); k.back();   // the last touch on the map was a moment ago
    k.tap(view::MENU[0]); k.wait(after);
    k.tap(80, 75); k.wait(2500);
    CHECK(k.at("fifty_hunt") && !k.r().misses() && !k.r().zoomed());   // it ends the look, and picks nothing
  }
  for (int after = 640; after <= 840; after += 40) {
    k.back(); k.wait(1000);
    k.tap(view::MENU[0]); k.wait(after);
    k.touch(ui::SIGN_CX, ui::SIGN_CY); k.lift(ui::SIGN_CX, ui::SIGN_CY); k.wait(2500);
    CHECK(k.at("fifty_hunt") && !k.r().misses());   // a tap on the sign leaves nothing
    k.back(); CHECK(k.at("fifty_menu") && k.g.globe().now().zoom < 3);   // a hold does, to the whole country again
    k.start(0);
  }
  k.g.leave();
}

static void wobbles(Kid& k) {   // a tap that slips 8 px answers for the state it went down on, and the map stays; 9 px only turn the map
  for (int slip : {3, 6, 8, 9}) {
    k.with(0); k.start(0);
    miss(k); miss(k);   // the state is in the middle now
    k.wait(1500);
    const auto s = k.spot(k.r().now().state);
    const float lon = k.g.globe().earth().lon();
    const int before = k.r().misses();
    for (int i = 0; i <= slip; i++) k.touch(s.x / 3 + i, s.y / 3);
    k.lift(s.x / 3 + slip, s.y / 3);
    CHECK((k.g.globe().earth().lon() == lon) == (slip <= 8));
    k.wait(2800);
    CHECK(k.at("fifty_fact") == (slip <= 8) && k.r().misses() == before);
    k.g.leave();
  }
}

static void crowded() {   // after any wobble the glass shows what it shows after a still tap: the same state named, on the same map
  auto after = [](int x, int y, int dx, int dy) {
    const auto k = std::make_unique<Kid>();   // a new one at the same moment, so it gets the same question
    k->with(0); k->start(0);
    k->touch(x, y); k->touch(x + dx, y + dy); k->lift(x + dx, y + dy); k->wait(1500); k->whole();
    CHECK(k->r().misses() || k->r().zoomed() || !k->at("fifty_hunt"));
    k->g.leave();
    return std::vector<uint16_t>(k->held, k->held + gfx565::W * gfx565::H);
  };
  for (int y = 68; y <= 116; y += 12) for (int x = 44; x <= 116; x += 12) {
    const auto still = after(x, y, 0, 0);
    for (auto [dx, dy] : {std::pair{3, 0}, {-3, 4}, {8, 0}, {0, -8}}) CHECK(after(x, y, dx, dy) == still);
  }
}

static void shortPull(Kid& k) {   // a pull that ends within a tap's reach, at the sea, is no answer
  k.with(0); k.start(0);
  k.drag(0, -45); k.drag(0, -45);   // the Gulf of Mexico
  int sea = 0;
  for (int y = 60; y <= 116; y += 8) for (int x = 44; x <= 116; x += 8) {
    Near near[40];
    earth::Earth::Near found[40];
    const int n = k.g.globe().earth().near(x * 3 + 1, y * 3 + 1, CROWD_PX, found, 40);
    for (int i = 0; i < n; i++) near[i] = {found[i].country, found[i].px};
    if (k.r().near(near, n, 90)) continue;
    k.touch(x, y); k.touch(x + 8, y); k.lift(x + 8, y); k.wait(1500);
    CHECK(!k.r().misses() && !k.r().zoomed());
    sea++;
  }
  CHECK(sea > 10);
  k.g.leave();
}

static void offButtons(Kid& k) {   // a drag along a button of the menu starts nothing, a slip off one over the map answers nothing
  k.with(0);
  const auto& b = view::MENU[0];
  const int x = (b.x0 + 9) / 3, y = (b.y0 + b.y1) / 6;
  for (int i = 0; i <= 12; i++) k.touch(x + i, y);
  k.lift(x + 12, y); k.wait(600);
  CHECK(k.at("fifty_menu"));
  k.tap(view::MENU[2]); k.wait(1500); k.tap(view::RIGHT); k.wait(3500);
  CHECK(k.r().now().way == Way::MYSTERY && k.at("fifty_hunt"));
  const int low = view::CLUE_AGAIN.y0 / 3 + 1, up = low < 80 ? 1 : -1;
  for (int at = view::CLUE_AGAIN.x0 / 3 + 3; at < view::CLUE_AGAIN.x1 / 3; at += 6) {
    const int from = up > 0 ? view::CLUE_AGAIN.y1 / 3 - 1 : low;
    k.touch(at, from); k.touch(at, from + up * 7); k.lift(at, from + up * 7); k.wait(1200);
    CHECK(!k.r().misses() && k.at("fifty_hunt"));
  }
  k.g.leave();
}

static void toScreen(Kid& k, int which) {   // a question of each way, a clue card, a trip, and both kinds of fact card
  k.with(packBits(0) | packBits(1));
  k.start(which == 5 ? 0 : which);
  if (which == 2) CHECK(k.at("fifty_clues"));
  if (which == 5) { k.answer(); k.wait(2800); CHECK(k.at("fifty_fact")); }
}

static void holdToLeave(Kid& k) {   // a tap on the sign or just under it keeps the round or the trip, and says how to leave
  for (int which : {0, 1, 2, 3, 5}) for (int y : {ui::SIGN_CY, ui::SIGN_CY + ui::SIGN_HIT_R}) {
    toScreen(k, which);
    k.wait(5000); k.whole();
    const char* on = k.g.screenName();
    const float lon = k.g.globe().earth().lon();
    const int below = which == 1 ? 210 : 130;   // the shape asked is a card
    const uint32_t all = rows(k, 72, 460), rest = rows(k, below, 460);
    for (int n = 0; n < 2; n++) {
      k.tap(ui::SIGN_CX, y);
      CHECK(k.at(on) && k.g.globe().earth().lon() == lon && rows(k, 72, 460) != all && rows(k, below, 460) == rest);   // clear of the fact, the hint and the buttons
      if (!n) k.shot((std::string("leave_") + char('0' + which)).c_str());
      k.wait(2100); k.whole();
      CHECK(rows(k, 72, 460) == all);   // and the question is back
    }
    if (k.g.round()) CHECK(!k.r().misses());
    k.back(); CHECK(k.at("fifty_menu") && !k.g.wantsHome());
    k.g.leave();
  }
}

static void questionComesBack(Kid& k) {   // a touch anywhere else brings the question back at once, and counts
  k.with(0); k.start(0);
  miss(k); miss(k);
  k.wait(1000); k.whole();
  const uint32_t asks = rows(k, 72, 130);
  k.tap(ui::SIGN_CX, ui::SIGN_CY); CHECK(rows(k, 72, 130) != asks);
  const auto s = k.spot(k.r().now().state);
  k.touch(s.x / 3, s.y / 3); k.touch(s.x / 3, s.y / 3);
  k.whole(); CHECK(rows(k, 72, 130) == asks && k.at("fifty_hunt"));
  k.touch(s.x / 3, s.y / 3); k.lift(s.x / 3, s.y / 3); k.wait(900);
  CHECK(!k.at("fifty_hunt"));
  k.g.leave();
}

static void pokeTheWords(Kid& k) {   // a tap on "Hold to leave" is no answer and no button, even if they run out under the finger
  for (int mode : {0, 1, 2, 3}) for (int x : {52, 80, 108}) for (int late : {80, 1640}) {
    k.with(packBits(0) | packBits(1)); k.tap(view::MENU[mode]); k.wait(3500);
    if (mode == 2) { k.tap(view::RIGHT); k.wait(3500); }
    if (mode == 0) {   // the state asked right under them
      const auto s = k.spot(k.r().now().state);
      for (int i = 0; i < 6; i++) k.drag((x * 3 - s.x) / 18, (96 - s.y) / 18);
    }
    const std::string page = k.g.screenName();
    const int misses = mode == 3 ? k.t().crossed() : k.r().misses();
    k.tap(ui::SIGN_CX, ui::SIGN_CY); k.wait(late);
    for (int i = 0; i < 6; i++) k.touch(x, 32);
    k.lift(x, 32); k.wait(900);
    CHECK(k.at(page.c_str()) && (mode == 3 ? k.t().crossed() : k.r().misses()) == misses);
    if (mode < 3) CHECK(!k.r().zoomed());
    k.g.leave();
  }
}

static void holdAnyTime(Kid& k) {   // from the found state on, whenever it begins, one hold is enough
  for (int start = 0; start <= 2000; start += 160) {
    k.with(0); k.start(0); k.look();
    const auto s = k.spot(k.r().now().state);
    k.tap(s.x / 3, s.y / 3);
    CHECK(k.at("fifty_found"));
    k.tap(ui::SIGN_CX, ui::SIGN_CY); CHECK(k.inRound());
    k.wait(start);
    for (int i = 0; i < 18; i++) k.touch(ui::SIGN_CX, ui::SIGN_CY);
    CHECK(k.at("fifty_menu"));
    k.lift(ui::SIGN_CX, ui::SIGN_CY); k.wait(600); CHECK(k.at("fifty_menu") && !k.g.wantsHome());
    k.g.leave();
  }
}

static void pressTwice(Kid& k) {   // a slow second press on the button that brought a page up does nothing there
  auto twice = [&k](const canvas::Box& b, int pause) {
    const int x = (b.x0 + b.x1) / 6, y = (b.y0 + b.y1) / 6;
    k.touch(x, y); k.lift(x, y); k.wait(pause); k.touch(x, y); k.lift(x, y); k.wait(200);
  };
  for (int pause : {200, 440, 520, 600}) for (int mode = 0; mode < 3; mode++) {
    k.with(packBits(0) | packBits(1)); k.now++; k.tap(view::MENU[mode]); k.wait(3500);
    for (int i = 0; i < STOPS; i++) {
      k.answer(); k.wait(2800); CHECK(k.at("fifty_fact"));
      twice(view::NEXT, pause);
      if (i + 1 < STOPS) { CHECK(k.r().at() == i + 1 && !k.r().misses() && k.r().clues() == 1); k.wait(1500); CHECK(!k.r().misses()); }
    }
    CHECK(k.at("fifty_done"));
    k.wait(900);
    twice(view::AGAIN, pause);
    CHECK(k.at(mode == 2 ? "fifty_clues" : "fifty_hunt") && k.r().clues() == 1);
    k.g.leave();
  }
  auto off = [](const canvas::Box& b, int side) { return canvas::Box{b.x0 + side, b.y0, b.x1 + side, b.y1}; };   // where something of the wall lies under it
  for (int pause : {440, 600}) for (int side : {-30, 30}) {
    k.with(packBits(0)); twice(off(view::MENU[4], side), pause);
    CHECK(k.at("fifty_wall")); k.whole();
    const uint32_t first = rows(k, 60, 380);
    k.g.leave(); k.with(packBits(0)); k.tap(view::MENU[4]); k.wait(900); k.whole(); CHECK(rows(k, 60, 380) == first);   // still its first page
    k.tap(view::slot(0)); k.wait(900); CHECK(k.at("fifty_plate"));
    twice({216, 12, 264, 60}, pause); CHECK(k.at("fifty_wall"));
    k.g.leave();
  }
  k.with(0); k.start(0);
  for (int i = 0; i < 20; i++) k.touch(ui::SIGN_CX, ui::SIGN_CY);
  k.lift(ui::SIGN_CX, ui::SIGN_CY); k.wait(100); k.tap(ui::SIGN_CX, ui::SIGN_CY);
  CHECK(k.at("fifty_menu") && !k.g.wantsHome());   // out of the round, not out of the game
  k.wait(900); k.tap(ui::SIGN_CX, ui::SIGN_CY); CHECK(k.g.wantsHome());
  k.g.leave();
  k.with(0); k.tap(view::MENU[2]); k.wait(900);
  for (int n : {2, 3}) { twice(view::LEFT, 560); k.wait(900); CHECK(k.r().clues() == n); }
  k.g.leave();
}

int main() {
  static Kid k;
  opening(k); everyWay(k); ladder(k); hands(k); shores(k); panhandle(k); obeying(k); inTheClear(k); inPlainView(k); bigSwipes(k); helpStays(k); stillThere(k); touchedEarly(k); keys(k); firstVisit(k); led(k); small(k); roads(k); wall(k); quiet(k); shapesInView(k); last(k); firstTap(k); wobbles(k); crowded(); shortPull(k); offButtons(k); holdToLeave(k); questionComesBack(k); pokeTheWords(k); holdAnyTime(k); pressTwice(k);
  printf("test_fifty_play: %d checks passed\n", checks);
  return 0;
}
