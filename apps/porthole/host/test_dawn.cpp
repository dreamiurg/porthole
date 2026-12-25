// Two kids can take different routes and stop to wait without balancing their hands.
#include "host/check.h"
#include "games/dawn/art.h"
#include "games/dawn/game.h"
#include "host/board_svc.h"
#include "host/chaos.h"
#include "telemetry_queue.h"
#include <algorithm>
#include <stdio.h>

using namespace dawn;

static void trail() {
  Walker fox(0), mole(1);
  const Point start = fox.pos;
  for (int i = 0; i < 100; i++) fox.tip({50, -44}, 33);
  assert(fox.pos.x == start.x && fox.pos.y == start.y);   // resting hand
  fox.tip({350, 0}, 1000);
  assert(fox.pos.x > start.x && fox.pos.x < start.x + 6);   // no leap after a stall
  for (int i = 0; i < 90; i++) fox.tip({-350, 350}, 33);
  assert(fox.pos.y == START && fox.pos.x == 42);
  fox.aim({42, 83});
  for (int i = 0; i < 80; i++) fox.walk(33);
  assert(fox.pos.y == START - LEAD && fox.done == 0);  // no dragging a stationary friend
  assert(scroll(fox.pos.y, mole.pos.y) == scroll(mole.pos.y, fox.pos.y));
  assert(scroll(fox.pos.y, mole.pos.y) == scroll(START, START) - LEAD / 2);
  assert(scroll(83, 95) == 0);   // the last catch cannot jolt the camera
  assert(sweep({70, 193}, {108, 193}) == 0);  // secret is off to the left
  assert(sweep({42, 193}, {112, 193}) != 0);
  assert(sweep({45, 193}, {45, 193}) != 0);  // both on one spot

  for (int i = 0; i < 165; i++) {
    fox.follow(mole.pos.y, mole.done);
    mole.follow(fox.pos.y, fox.done);
    fox.walk(33);
    mole.tip({0, -350}, 33);
    assert(fabsf(fox.pos.y - mole.pos.y) <= LEAD + (fox.parked ? CATCH : 0));
    if (fox.done) break;
  }
  assert(fox.done == 1 && !mole.done);
}

static void waitingOnMark() {
  Walker fox(0);
  fox.pos = {42, 90};
  fox.follow(90 + LEAD, 0);
  fox.tip({0, -340}, 33);
  assert(fox.done == 1 && fox.parked);  // inside the circle, even with the cord taut
  fox.follow(83, 1);
  fox.tip({}, 33);
  assert(fox.done == 1 && !fox.parked && !fox.leveling());
}

static void grove() {
  Walker fox(0), mole(1);
  fox.pos = {54, 115}; mole.pos = {106, 115};
  for (int stage = 0; stage < STAGES; stage++) {
    fox.follow(mole.pos.y, mole.done);
    mole.follow(fox.pos.y, fox.done);
    const Point target = goal(0, stage);
    fox.aim({target.x + 10, target.y - 7});
    for (int i = 0; i < 90; i++) fox.walk(33);
    assert(fox.done == stage + 1 && mole.done == stage);
    fox.aim(CENTER);
    for (int i = 0; i < 20; i++) fox.walk(33);
    assert(distance(fox.pos, target) == 0);   // cannot undo a lock
    const Point other = goal(1, stage);
    if (stage) {
      const Point last = mole.pos;
      mole.tip({0, -300}, 33);
      assert(mole.leveling() && distance(last, mole.pos) == 0);
      mole.tip({0, 0}, 33);
    }
    for (int i = 0; i < 90; i++)
      mole.tip({(other.x - mole.pos.x) * 24, (other.y - mole.pos.y) * 24}, 33);
    assert(mole.done == fox.done && distance(mole.pos, other) == 0);
    assert(distance({(target.x + other.x) / 2, (target.y + other.y) / 2}, CENTER) == 0);
  }
  assert(fox.done == STAGES && mole.done == STAGES);
}

// A one-pixel diagonal pan across a tile boundary must preserve every overlapping pixel.
static void scrolling() {
  static uint8_t before[gfx::W * gfx::H];
  for (int z = 0; z < ZONES; ++z) {
    const World& w = world((Zone)z);
    for (int y = -TILE; y < w.height * TILE; y += 3 * TILE)
      for (int x = -TILE; x < w.width * TILE; x += 3 * TILE) {
        art::landscape(w, x - 1, y - 1, z == VILLAGE);
        memcpy(before, gfx::fb, sizeof before);
        art::landscape(w, x, y, z == VILLAGE);
        for (int j = 0; j < gfx::H - 1; ++j)
          assert(!memcmp(before + (j + 1) * gfx::W + 1, gfx::fb + j * gfx::W, gfx::W - 1));
      }
  }
}

static void valley() {
  const World& w = world(VILLAGE);
  const Point at = center(w.start);
  Walker fox(0);
  fox.pos = at;
  for (int i = 0; i < 90; ++i) fox.roam(w, at, {340, 340}, true, 33);
  assert(distance(at, fox.pos) <= REACH + 0.01f && distance(at, fox.pos) > 85);
  assert(fox.pos.x > at.x + 45 && fox.pos.y > at.y + 45);
  fox.pos = at;
  for (int i = 0; i < 25; ++i) fox.roam(w, at, {0, -340}, true, 33);
  assert(fox.pos.y < at.y - 32 && fox.pos.y >= at.y - 43);  // above the door is wall
  Book a{}, b{};
  a.found[WOODS] = 4;
  b.found[WOODS] = 8;
  b.visited = 1 << WOODS;
  b.zone = WOODS;
  combine(a, b);
  assert(a.zone == WOODS && a.found[WOODS] == 12);
  assert(target(a, MORNING).zone == BAKERY);
  for (auto z : BELLS) a.found[z] = FOOD | 2;
  assert(target(a, MORNING).zone == HOLLOW && target(a, MORNING).spot == 2);
  a.found[WOODS] |= FAMILY | 1;
  assert(target(a, POST).zone == address(WOODS));
  a.zone = ECHO;
  assert(!strcmp(clue(a, 3), "Catch notes") && floats(ECHO, 3) && !floats(MINE, 3));
  a.found[ECHO] |= (3 << 8) | (1 << 12);
  assert(total(a, FIREFLIES) == 2 && total(a, COINS | 0x8000) == 1);
  a.found[HOLLOW] = 2;
  assert(!good(a));
}

static Save checkpoint(Game& game) {
  const void* data;
  size_t n;
  assert(!game.takeSave(&data, &n, false));
  assert(game.takeSave(&data, &n, true));
  assert(n == sizeof(Save) && os::save::mine(data, n, MAGIC, 2));
  return *(const Save*)data;
}

static Book saved(Game& game) { return checkpoint(game).book; }

struct Pair {
  chaos::Bus air;
  chaos::Port left{&air, 7}, right{&air, 2};
  BoardSvc ownLeft{&left}, ownRight{&right};
  Game a, b;
  uint32_t ms = 0;
  InputTracker fingers[2];
  Input input[2];
  bool late = false;

  explicit Pair(bool ending, Zone start = VILLAGE) {
    air.ports = {&left, &right};
    Save slot;
    if (ending) {
      slot.book.zone = HOLLOW;
      slot.book.visited = ALL;
      for (Zone z : BELLS) slot.book.found[z] = FOOD | 2;
      slot.book.found[HOLLOW] = FOOD;
      seal(slot);
    } else if (start != VILLAGE) {
      slot.book.zone = start;
      slot.book.visited = 1 << start;
      seal(slot);
    }
    const Profile kid{};
    const SaveSlot blob = {&slot, sizeof slot};
    AppEnter e{&kid, &kid, &blob, 1};
    e.svc = ownLeft.svc(); a.enter(e);
    Save other;
    other.book.zone = ending ? BAKERY : start;
    other.book.visited = 1 << other.book.zone;
    if (!ending) {
      other.book.found[VILLAGE] = FAMILY;
      other.book.found[HEIGHTS] = 1 | FAMILY;
    }
    seal(other);
    const SaveSlot second = {&other, sizeof other};
    e.saves = &second;
    e.svc = ownRight.svc(); b.enter(e);
    static uint16_t fb[gfx565::W * gfx565::H];
    gfx565::target(fb);
  }
  void tick(int frames, int seat = -1, int x = 0, int y = 0) {
    for (int n = 0; n < frames; n++) {
      ms += 33;
      for (int i : {0, 1}) {
        if (i && late && !strcmp(a.screenName(), "dawn_won")) continue;
        Input in = fingers[i].step(i == seat || seat == 2, x, y, ms);
        in.gx = input[i].gx; in.gy = input[i].gy; in.gz = input[i].gz;
        (i ? b : a).update(0, ms, in);
      }
    }
    a.render(); b.render();
  }
  void both(const char* screen) {
    if (strcmp(a.screenName(), screen) || strcmp(b.screenName(), screen)) {
      fprintf(stderr, "expected %s got %s %s\n", screen, a.screenName(), b.screenName());
      a.debugPrint(); b.debugPrint();
    }
    assert(!strcmp(a.screenName(), screen) && !strcmp(b.screenName(), screen));
  }
  void tap(int seat, int x, int y, int frames = 35) {
    tick(3, seat, x, y);
    tick(frames);
  }
  void rescue(int carrier) {
    tick(18); tick(3, 0, 50, 110); tick(17); tick(3, 1, 50, 110); tick(190);
    both("dawn_play");
    tap(2, 80, 48, 60);
    for (int i = 0; i < 4; ++i) tap(2, 80, 33);
    tap(carrier, 80, 86);
    tap(1 - carrier, carrier ? 128 : 32, 81);
    tap(carrier, carrier ? 106 : 54, 49, 80);
    tap(0, 44, 82);
    tap(1, 116, 82, 220);
    // At each bend going the same way must leave the pair safely waiting.
    for (int bend = 0; bend < 3; ++bend) {
      const int low = (carrier + bend) % 2;
      tap(2, 80, 115, 155);
      // The visible bend counter must still show exactly the crossings we earned.
      for (int dot = 0; dot < 3; ++dot)
        assert(gfx::fb[29 * gfx::W + 68 + dot * 12] == (dot < bend ? art::SUN : art::SLATE));
      tap(low, 80, 115);
      tap(1 - low, 80, 50, 155);
    }
    tap(0, 34, 82, 145);  // one child pulling cannot break the crust
    for (auto book : {saved(a), saved(b)}) assert(book.zone == BAKERY && bells(book) == 0);
    tap(1, 126, 82, 160);
    for (auto book : {saved(a), saved(b)})
      assert(book.zone == VILLAGE && bells(book) == 1 && has(book, BAKERY, 2));
  }
  void mixedRescue() {
    tick(18); tap(0, 50, 110); tap(1, 110, 110, 200);
    both("dawn_play");
    auto tilt = [&](int x, int y, int frames) {
      input[1].gx = x; input[1].gy = y; input[1].gz = -940;
      tick(frames);
      input[1] = {};
      tick(18);
    };
    input[1].gy = -345; input[1].gz = -940;
    for (int i = 0; i < 4; ++i) tap(0, 80, 32, 19);
    input[1] = {};
    tick(25);
    tap(0, 80, 86);
    tilt(0, -345, 14);
    tilt(-345, 0, 48);
    tap(0, 54, 49, 85);
    tap(0, 40, 82);
    tilt(345, 0, 180);
    tap(0, 38, 120);
    tilt(345, -20, 105);  // horizontal lean with a little vertical jitter
    assert(gfx::fb[29 * gfx::W + 68] == art::SLATE);
    for (int d : {1, -1, 1}) {
      tap(0, 38, 85 + d * 35);
      tilt(0, -345 * d, 155);
    }
    tap(0, 34, 82);
    tilt(345, 0, 150);
    assert(bells(saved(a)) == 1 && bells(saved(b)) == 1);
  }
  void duo(int x, int y, int u, int v, int wait = 72) {
    tap(0, x, y, 1);
    tap(1, u, v, wait);
  }
  void clearTrip(Zone z) {
    tick(16);
    switch (z) {
      case WOODS:
        duo(51, 80, 126, 54); duo(109, 80, 125, 111);
        duo(33, 55, 110, 80); duo(33, 110, 51, 80);
        break;
      case RUINS:
        duo(30, 110, 124, 54); duo(30, 54, 124, 110);
        duo(36, 54, 130, 54); duo(36, 110, 130, 110);
        break;
      case MINE:
        duo(120, 52, 120, 104);  // The prop must face the shaft across the seam.
        tap(0, 40, 52, 39); tick(24);
        duo(120, 52, 80, 104, 50); tick(51);
        duo(40, 104, 40, 52); duo(120, 104, 80, 52, 48);
        tick(10); tick(24);
        break;
      case ECHO:
        duo(32, 80, 128, 110); tap(0, 64, 80); tap(0, 48, 49, 105);
        // A missed ghost comes around again without restarting the route.
        both("dawn_echo");
        tap(1, 96, 110, 92);
        duo(64, 49, 96, 80); tap(1, 128, 80); tap(1, 112, 49, 105);
        duo(48, 110, 112, 110);
        break;
      case LAKE:
        duo(36, 110, 36, 50); duo(124, 110, 36, 82); tap(0, 36, 110, 60);
        duo(124, 82, 124, 110); duo(124, 50, 36, 110); tap(1, 124, 110, 60);
        duo(124, 68, 36, 68, 45);
        break;
      default: assert(false);
    }
    tick(110);
    both("dawn_play");
    for (auto book : {saved(a), saved(b)}) assert(has(book, z, 2));
  }
  // After the rescue, follow only the star. A shortcut through the wrong door loops forever.
  void followStar() {
    for (int step = 0; step < 450; ++step) {
      if (strcmp(a.screenName(), "dawn_play")) clearTrip(saved(a).zone);
      Cell tap = {-1, -1};
      for (int y = 30; y < 125; ++y) for (int x = 24; x < 136; ++x) {
        auto* p = gfx::fb + y * gfx::W + x;
        if (*p == art::SUN && p[5] == art::SUN && p[-5] == art::SUN &&
            p[5 * gfx::W] == art::SUN && p[-5 * gfx::W] == art::SUN) tap = {x, y};
      }
      if (tap.x < 0) break;
      tick(3, 2, tap.x, tap.y);
      tick(33);
    }
    for (auto book : {saved(a), saved(b)})
      assert(bells(book) == 6 && book.zone == HOLLOW && has(book, HOLLOW, FOOD));
  }
  void vote() {
    tick(18); tap(0, 50, 110); tap(1, 50, 110, 200);
    tap(2, 124, 35, 2); tap(2, 124, 35);
    both("dawn_map");
    tap(2, 80, 12);
    tap(2, 36, 44, 2); tap(2, 36, 44);
    both("dawn_trips");
    duo(110, 55, 50, 84);
    both("dawn_trips");
    tap(1, 110, 55);
    both("dawn_house");
    tap(0, 51, 80, 120);
    assert(!bells(saved(a)) && !bells(saved(b)));
    clearTrip(WOODS);
    tap(2, 36, 35); tap(2, 110, 55);
    // Replay keeps each animal and trades jobs. A second win cannot mint a bell.
    duo(126, 54, 51, 80); duo(125, 111, 109, 80);
    duo(110, 80, 33, 55); duo(51, 80, 33, 110);
    tick(110);
    both("dawn_play");
    tick(25, 0, 80, 12); tick(25);
  }
  void goRiver() {
    tick(18); tap(0, 50, 110); tap(1, 50, 110, 200);
    tap(2, 36, 35); tap(2, 80, 125);
    both("dawn_river");
  }
  void oldBook() {
    // A v1 profile with the original House stamp. It still starts at the first bend.
    uint8_t v1[44]{};
    v1[8 + 2 * WOODS] = 2;
    v1[32] = 1 << VILLAGE;
    os::save::seal(v1, sizeof v1, MAGIC, 1);
    const Profile kid{};
    const SaveSlot old{v1, sizeof v1};
    AppEnter e{&kid, &kid, &old, 1};
    e.svc = ownLeft.svc();
    a.enter(e);
    goRiver();
    tap(0, 116, 47); tap(0, 44, 93); tap(0, 68, 93);
    assert(checkpoint(a).river.clear[FORK] == 0);
    tap(1, 145, 82); tap(0, 68, 93);
    tap(0, 92, 93); tap(0, 92, 70); tap(0, 116, 70); tap(0, 116, 47, 90);
    for (Game* game : {&a, &b}) {
      const auto s = checkpoint(*game);
      assert(s.river.clear[FORK] == 1 && has(s.book, WOODS, 2));
    }
  }
  void fork() {
    Save slot;
    slot.river = {{12, 0, 4}, FORK};
    seal(slot);
    const Profile kid{};
    const SaveSlot blob{&slot, sizeof slot};
    AppEnter e{&kid, &kid, &blob, 1};
    e.svc = ownRight.svc();
    b.enter(e);
    goRiver();
    duo(50, 110, 110, 110);
    tap(0, 110, 110);
    for (char c : "RURDRURDRULDLU") if (c)
      tap(c == 'R' || c == 'L', c == 'R' || c == 'D' ? 120 : 40, 117, 10);
    tick(70);
    for (Game* game : {&a, &b}) {
      const auto s = checkpoint(*game);
      assert(s.river.ending == MILL && s.river.clear[MILL] == 5 && bells(s.book) == 1);
    }
    tap(2, 50, 110);
    tap(2, 50, 110);
    both("dawn_river");
    tick(32, 0, 80, 12); tick(44);
    goRiver();
    tap(2, 110, 110);
    both("dawn_river");
  }
  unsigned mapView() {
    tick(3, 0, 124, 35); tick(20);
    assert(!strcmp(a.screenName(), "dawn_map"));
    a.render();
    const unsigned view = os::crc32(gfx::fb, gfx::W * gfx::H);
    tick(3, 0, 80, 12); tick(20);
    return view;
  }
  void cancelControls() {
    tick(18); tick(3, 0, 50, 110); tick(17); tick(3, 1, 50, 110); tick(190);
    const unsigned before = mapView();  // Map shows both positions without animation.
    for (bool back : {true, false}) {
      tick(9, 0, back ? 80 : 124, back ? 12 : 35);
      tick(5, 0, 70, 55); tick(40);
      both("dawn_play");
      assert(mapView() == before);
    }
    tick(3, 0, 70, 55); tick(40);
    assert(mapView() != before);  // a fresh tap still walks
  }
  void doors() {
    tick(18); tick(3, 0, 110, 110); tick(17); tick(3, 1, 110, 110); tick(190);
    both("dawn_play");
    for (auto& in : input) { in.gx = 345; in.gz = -940; }
    tick(357);  // east across the bridge to Echo
    for (auto& in : input) { in.gx = 0; in.gy = -345; }
    tick(20);
    assert(saved(a).zone == ECHO);
    tick(16);  // same tilt must not send us straight back
    assert(saved(b).zone == ECHO);
    input[0] = input[1] = {};
    tick(15);
    for (auto& in : input) { in.gy = -345; in.gz = -940; }
    tick(30);
    assert(saved(a).zone == HEIGHTS && saved(b).zone == HEIGHTS);
  }
  void blackout() {
    air.ports = {&left};   // The second player can transmit but cannot hear.
    input[1].gx = 340; input[1].gz = -940;
    tick(23);
    a.render();
    const unsigned still = os::crc32(gfx::fb, gfx::W * gfx::H);
    // The map shows both positions without animation. It must hold still before timeout.
    tick(37);
    a.render();
    assert(still == os::crc32(gfx::fb, gfx::W * gfx::H));
    input[1] = {};
    air.ports = {&left, &right};
    tick(10);
  }
  void journal() {
    tick(3, 0, 122, 80); tick(30);  // cross to the mole's right
    tick(3, 0, 124, 35); tick(20);
    a.render();
    auto* end = gfx::fb + gfx::W * gfx::H;
    const int red = std::count(gfx::fb, end, art::FOX);
    assert(red > 0 && red == std::count(gfx::fb, end, art::WATER));
    tick(3, 0, 80, 133); tick(20);
    assert(saved(a).quest == RESCUE && saved(b).quest == RESCUE);
    tick(3, 1, 124, 35); tick(18);
    tick(3, 1, 55, 128); tick(18);
    assert(saved(a).quest == SPARKS && saved(b).quest == SPARKS);
    tick(3, 1, 110, 128); tick(20);
    assert(!strcmp(a.screenName(), "dawn_map") && !strcmp(b.screenName(), "dawn_tale"));
    tick(3, 1, 80, 12); tick(20);
  }
  void play(bool ending) {
    for (int run = 0; run < 2; run++) {
      tick(18); both("dawn_pick");
      tick(3, 0, 50, 110); tick(17);
      tick(3, 1, 110, 110); tick(12); both("dawn_pair");
      tick(65); tick(115); both("dawn_play");
      if (run) break;
      if (!ending) {
        tick(3, 0, 80, 48); tick(28);
        input[1].gy = 340; input[1].gz = -940;
        tick(16); input[1] = {}; tick(8);
        const Book fox = saved(a), mole = saved(b);
        assert(fox.zone == VILLAGE && mole.zone == VILLAGE);  // alone at a door
        assert(has(fox, VILLAGE, 1) && has(mole, VILLAGE, 1));  // partner can still deliver
        assert((fox.letters & (1 << HEIGHTS)) && fox.letters == mole.letters);
        input[1].gy = -340; input[1].gz = -940;
        tick(38); input[1] = {}; tick(24);
        assert(saved(a).zone == BAKERY && saved(b).zone == BAKERY);
        journal();
        blackout();
        tick(3, 0, 80, 65); tick(20);
        break;
      }
      assert(telemetry::slot()->size() == 2);  // two starts, no phantom Bakery visit from the other save
      assert(saved(b).zone == HOLLOW);
      tick(9, 0, 76, 35);
      input[1].gy = -340; input[1].gz = -940;
      tick(77, 0, 76, 35);
      input[1] = {}; tick(22);
      both("dawn_play");
      input[1].gy = -340; input[1].gz = -940;
      tick(65); both("dawn_play");
      for (int i = 0; i < 6; i++) { tick(3, 0, 45, 34); tick(42); }
      input[1] = {}; tick(24);
      const int lean[STAGES][2] = {{0, 0}, {-310, 135}, {335, 26}};
      for (int i = 0; i < STAGES; i++) {
        const Point p = goal(0, i);
        tick(3, 0, p.x, p.y); tick(42);
        both("dawn_play");  // one child alone never wins
        input[1].gx = lean[i][0]; input[1].gy = lean[i][1]; input[1].gz = -940;
        late = i == STAGES - 1;
        tick(50);
        input[1] = {}; tick(24);
      }
      assert(!strcmp(a.screenName(), "dawn_won"));
      // The second board reads the last snapshot and goodbye together after a stall.
      tick(3, 0, 80, 114); tick(16);
      assert(saved(a).awake && saved(b).awake);
      assert(!left.on && !right.on && !strcmp(b.screenName(), "dawn_won"));
      tick(3, 1, 80, 114);
    }
    tick(3, 0, 80, 12); tick(4);
    both("dawn_play");  // a brush on Back offers a hint and keeps both children together
    tick(24, 0, 80, 12); tick(30);
    both("dawn_pick");
    assert(!left.on && !right.on);
    tick(3, 1, 80, 12); tick(2);
    assert(b.wantsHome());
  }
};

static const char* drain(telemetry::Queue& q) {
  static char body[32768];
  int n;
  assert(q.batch(body, sizeof body, &n) && n == q.size());
  q.drop(n);
  return body;
}

static int peak(const char* body, const char* field) {
  int high = -1;
  while ((body = strstr(body, field))) {
    body += strlen(field);
    high = std::max(high, atoi(body));
  }
  return high;
}

static void steering(telemetry::Queue& q) {
  Pair p(false);
  p.tick(18); p.tick(3, 0, 50, 110); p.tick(25); p.tick(3, 0, 80, 12); p.tick(20);
  assert(q.size() == 1 && strstr(drain(q), "\"result\":\"leave\""));
  p.tick(3, 0, 50, 110); p.tick(17); p.tick(3, 1, 110, 110); p.tick(190);
  p.both("dawn_play");
  const char* starts = drain(q);
  assert(strstr(starts, "\"result\":\"ready\"") && strstr(starts, "\"shared\":7"));
  p.tick(16, 0, 53, 46); p.tick(3800);   // hold on the wall, then wait two minutes
  assert(q.size() == 2);
  const char* input = drain(q);
  assert(peak(input, "\"taps\":") == 1 && peak(input, "\"misses\":") == 1);
  assert(peak(input, "\"stuck_ms\":") > 0 && peak(input, "\"stuck_ms\":") < 2000);
  p.tick(25, 0, 80, 12); p.tick(25);
  const char* done = drain(q);
  assert(strstr(done, "\"result\":\"peer_left\"") && strstr(done, "\"first_s\":-1"));
  assert(!strstr(done, "\"misses\":1") && strstr(done, "\"new_finds\":0"));
}

static void levelChange(telemetry::Queue& q) {
  for (auto level : {telemetry::OFF, telemetry::ANONYMOUS, telemetry::PERSONAL}) {
    Pair p(false);
    q.configure(telemetry::withLevel({}, level));
    p.tick(18); p.tick(3, 0, 50, 110); p.tick(17); p.tick(3, 1, 50, 110); p.tick(190);
    p.both("dawn_play");
    p.tick(3, 0, 53, 46); p.tick(40);
    // Two serial settings commands can arrive between frames.
    q.configure(telemetry::withLevel({}, telemetry::OFF));
    q.configure(telemetry::withLevel({}, telemetry::PERSONAL));
    p.tick(25, 0, 80, 12); p.tick(25);
    p.both("dawn_pick");
    assert(!q.size());
  }
}

static void visits() {
  static telemetry::Queue q;
  q.begin([]() -> uint32_t { return 100; }, "test");
  telemetry::install(&q);
  q.configure(telemetry::withLevel({}, telemetry::PERSONAL));
  Pair(true).play(true);
  const char* body = drain(q);
  assert(strstr(body, "dawn_visit") && strstr(body, "apart_ms") && strstr(body, "round_finished"));
  assert(strstr(body, "Hollow") && !strstr(body, "Bakery"));
  assert(strstr(body, "Grove") && strstr(body, "dawn_walk"));
  assert(peak(body, "\"new_finds\":") == 2 && peak(body, "\"new_bells\":") == 0);
  steering(q);
  Pair(false).vote();
  assert(peak(drain(q), "\"new_bells\":") == 1);
  levelChange(q);
  Pair(false).play(false);
  const char* trip = drain(q);
  assert(strstr(trip, "\"changes\":2") && strstr(trip, "\"new_mail\":1"));
  assert(peak(trip, "\"gate_ms\":") > 0 && peak(trip, "\"link_ms\":") > 0);
  q.configure(telemetry::withLevel({}, telemetry::ANONYMOUS));
  Pair(false).play(false);
  assert(!q.size());
  q.configure(telemetry::withLevel({}, telemetry::OFF));
  Pair(false).play(false);
  assert(!q.size());
  telemetry::install(nullptr);
}

// Each pair names the board and the visible tile (row-major hex) or tide button.
static void passage(uint8_t stage, const char* route) {
  River r{stage, stage > 10 ? FERRY : FORK};
  castOff(r);
  bool done = false;
  for (const char* p = route; *p; p += p[2] ? 3 : 2) {
    assert(!done && validRapids(r));
    const int seat = p[0] == 'b';
    const char target = p[1];
    if (target == '^' || target == 'v') done = steerHouse(r, {seat, target == '^' ? 144 : 16, 80});
    else {
      const int i = target >= 'a' ? 10 + target - 'a' : target - '0';
      done = steerHouse(r, {seat, 44 + i % 4 * 24, 47 + i / 4 * 23});
    }
    drawRapids(r, seat, 300);
  }
  assert(done);
}

static void riverTrip() {
  Pair(false).oldBook();
  Pair(false).fork();
  Logbook left{{12, 10, 2}, FERRY}, right{{12, 1, 5}, MILL};
  left.merge(right);
  right.merge(left);
  assert(left.valid() && left.ending == FERRY && left.clear[MILL] == 5);
  assert(right.valid() && right.ending == MILL && right.clear[FERRY] == 10);
  River r{1, FORK};
  castOff(r);
  const auto start = r;
  assert(!steerHouse(r, {1, 32767, 81}));
  assert(!memcmp(start.data, r.data, sizeof r.data));
  r.bend = 3;
  assert(!validRapids(r));
  passage(1, "a8 b^ a9 a5 a6 a7 a3");
  passage(2, "ae ad ac a8 bc bd be a^ ba b6 b5 av b1 b0 a8 a4 a0 b4 b8 a^ b9 av ba a^ be bf ab a7 a3");
  passage(5, "ad ae ba b6 a^ b2 b3 bv a7 a6 b^ a5 bv a4 a0 b^ a9 a8 bv a4 a0 a^ b1 av b2 b3");
  passage(7, "b^ ad bv ae aa bb a^ b7 b3 av b2 b1 a2 a3 bb a^ b7 b3 a7 ab aa bv a9 a8 ac b8 b4 b0");
  passage(11, "a8 a9 b^ a5 bv a1 a0 b1 a^ b5 av b9 a^ ba av be bf ab a7 a3 a^ bb ba b9 b8 a9 aa bv a6 b^ a2 a3 b2 av b1 b0 a8 a9 b8 a^ b4 b0 bv a1 b^ a2 a3");
  passage(14, "b8 a^ b4 b0 a4 a5 a6 bv aa ab ba a^ b6 av b2 b3 ab b^ a7 a3 b7 bb av ba a^ b9 b8 a9 bv a5 b^ a1 a0");
  passage(15, "a^ b8 b4 a5 a1 av b2 b3 a^ b7 av bb ba ab b^ a7 a3 be a^ bd av b9 b8 a9 b^ a5 bv a6 b^ a7 a3 b7 av b6 a^ b5 av b1 b0 b8 b4 b0 b^ a1 bv a2 a3 b2 a^ b6 av ba a^ be bf ab");
}

int main() {
  riverTrip();
  trail();
  waitingOnMark();
  grove();
  scrolling();
  valley();
  Pair(false).rescue(1);
  Pair(false, BAKERY).mixedRescue();
  Pair story(false);
  story.rescue(0);
  story.followStar();
  Pair(false).cancelControls();
  Pair(false, HEIGHTS).doors();
  visits();
  puts("test_dawn: shared camera, fireflies, tilt, tap, paired stops, replay and exit OK");
}
