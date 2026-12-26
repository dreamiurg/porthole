// Two kids can take different routes and stop to wait without balancing their hands.
#include "host/check.h"
#include "games/dawn/art.h"
#include "games/dawn/game.h"
#include "host/board_svc.h"
#include "host/chaos.h"
#include "telemetry_queue.h"
#include <algorithm>
#include <stdio.h>
#include <string>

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
  assert(target(a, MORNING, 0).spot == BEAVERS && target(a, MORNING, 0).zone == CREEK);
  assert(target(a, MORNING, RIVER_RIM).zone == MINE);
  constexpr uint8_t RIMS = RIVER_RIM | MINE_RIM;
  assert(target(a, MORNING, RIMS).zone == BAKERY);
  for (auto z : BELLS) a.found[z] = FOOD | 2;
  assert(target(a, MORNING, RIMS).zone == HOLLOW && target(a, MORNING, RIMS).spot == 2);
  a.found[WOODS] |= FAMILY | 1;
  assert(target(a, POST, 0).zone == address(WOODS));
  // An awake stag still leaves a rebuilt quest to do, and only then is everything done.
  a.awake = 1;
  assert(target(a, MORNING, RIVER_RIM).zone == MINE && target(a, MORNING, RIMS).spot < 0);
  a.awake = 0;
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
  assert(n == sizeof(Save) && os::save::mine(data, n, MAGIC, SAVE_VERSION));
  return *(const Save*)data;
}

static Book saved(Game& game) { return checkpoint(game).book; }

// The game keeps these to itself; naming a member in an explicit instantiation may read it.
struct Hang { friend auto member(Hang); };
struct Walkers { friend auto member(Walkers); };
struct Reroute { friend auto member(Reroute); };
struct Follow { friend auto member(Follow); };
struct Live { friend auto member(Live); };
template <class Tag, auto M> struct Open { friend auto member(Tag) { return M; } };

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
    load(0, &slot, sizeof slot);
    Save other;
    other.book.zone = ending ? BAKERY : start;
    other.book.visited = 1 << other.book.zone;
    if (!ending) {
      other.book.found[VILLAGE] = FAMILY;
      other.book.found[HEIGHTS] = 1 | FAMILY;
    }
    seal(other);
    load(1, &other, sizeof other);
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
  // Each picks touch (50) or tilt (110), and reads the opening card. It waits for the slower reader.
  void begin(int left, int right) {
    tick(18); tap(0, left, 110); tap(1, right, 110, 200);
    both("dawn_pair");
    tap(1, 80, 100, 300);
    both("dawn_pair");
    tap(0, 80, 100, 60);
  }
  void rescue(int carrier) {
    begin(50, 50);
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
    begin(50, 110);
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
  // One pile: dig, fetch the post that stands at x, take it to the hole.
  void prop(int digger, int rocks, int x, int hole) {
    tap(digger, rocks, 100, 75);
    tap(1 - digger, x, 45, 55);
    tap(1 - digger, hole, 45, 255);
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
        both("dawn_mine");
        tap(2, 80, 100);
        prop(1, 56, 100, 36);
        prop(1, 88, 112, 68);
        tap(2, 80, 100);  // the lift: the fox digs now
        prop(0, 120, 24, 100);
        tick(60);
        tap(0, 80, 80);
        both("dawn_mine");  // the badger waves until both have seen him
        tap(1, 80, 80, 1);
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
  void drop(int quest);
  void walkFrom(int quest, int starts, int& runs);
  // Finds the guide in the picture, as a player does.
  static Cell star() {
    Cell at = {-1, -1};
    for (int y = 30; y < 125; ++y) for (int x = 20; x < 140; ++x) {
      if (hypot(abs(x - 80) - 44, y - 35) < 20) continue;  // the word Map and the bell are the same yellow
      auto* p = gfx::fb + y * gfx::W + x;
      const auto lit = [p](int r) {
        return p[r] == art::SUN && p[-r] == art::SUN && p[-r * gfx::W] == art::SUN;  // a hero may hide the foot
      };
      if (lit(11)) at = {x, y};  // the ring around whoever is waiting
      else if (*p == art::SUN && lit(5) && at.x < 0) at = {x, y};  // or the small star over their head
    }
    return at;
  }
  // After the rescue, follow only the star, with one tap each for a whole room. A shortcut through the wrong door loops
  // forever.
  void followStar() {
    for (int step = 0; step < 45; ++step) {
      if (!strcmp(a.screenName(), "dawn_river")) { tick(16); jobs(); bringHome(2); }
      else if (strcmp(a.screenName(), "dawn_play")) clearTrip(saved(a).zone);
      const Cell tap = star();
      if (tap.x < 0) break;
      tick(3, 2, tap.x, tap.y);
      tick(1000);
    }
    for (auto book : {saved(a), saved(b)})
      assert(bells(book) == 6 && book.zone == HOLLOW && has(book, HOLLOW, FOOD));
  }
  void vote() {
    begin(50, 50);
    tap(2, 124, 35, 2); tap(2, 124, 35);
    both("dawn_map");
    tap(2, 80, 12);
    tap(2, 36, 44, 2); tap(2, 36, 44);
    both("dawn_trips");
    duo(80, 85, 36, 85);
    both("dawn_trips");
    tap(1, 80, 85);
    both("dawn_house");
    tap(0, 51, 80, 120);
    assert(!bells(saved(a)) && !bells(saved(b)));
    clearTrip(WOODS);
    tap(2, 36, 35); tap(2, 80, 85);
    // Replay keeps each animal and trades jobs. A second win cannot mint a bell.
    duo(126, 54, 51, 80); duo(125, 111, 109, 80);
    duo(110, 80, 33, 55); duo(51, 80, 33, 110);
    tick(110);
    both("dawn_play");
    tick(25, 0, 80, 12); tick(25);
  }
  void goTrip(int x, int y, const char* screen) {  // where it stands in the list of quests
    begin(50, 50);
    tap(2, 36, 35); tap(2, x, y);
    both(screen);
  }
  void goRiver() { goTrip(58, 51, "dawn_river"); }
  // Puts a save on one board, as its own release wrote it.
  void load(int seat, const void* data, size_t n) {
    const Profile kid{};
    const SaveSlot old{data, n};
    AppEnter e{&kid, &kid, &old, 1};
    e.svc = (seat ? ownRight : ownLeft).svc();
    (seat ? b : a).enter(e);
  }
  void swapJobs() {
    both("dawn_river");
    tap(2, 80, 90);
    tap(2, 50, 70, 90);
  }
  void jobs() {
    both("dawn_river");
    tap(2, 80, 90);
    tap(0, 50, 70);
    tap(1, 50, 70);  // the same job twice is not a crew
    tap(1, 110, 70, 90);
    assert(checkpoint(a).job != checkpoint(b).job);
  }
  void gate(int seat) { tap(seat, 80, 118, 30); }
  void sail(int seat, int x, int y) { tap(seat, x, y, 80); }
  // The whole trip through the visible controls, wrong tries and all.
  void bringHome(int rung = 1) {
    const int steer = 0, water = 1;
    sail(steer, 82, 80);  // aground at low water, then back where it was
    gate(water);
    sail(steer, 82, 80);
    sail(steer, 126, 80); tick(100);
    assert(checkpoint(a).marks.river == 1 && checkpoint(b).marks.river == 1);
    sail(steer, 82, 80);  // the roof meets the bridge at high water
    gate(water);
    sail(steer, 82, 80); sail(steer, 126, 80); tick(100);
    sail(steer, 66, 45);
    sail(steer, 134, 45); gate(water); sail(steer, 134, 45);  // no water is right up here
    sail(steer, 30, 45); sail(steer, 37, 90); sail(steer, 73, 90);
    gate(water); sail(steer, 107, 90);
    gate(water); sail(steer, 143, 90); tick(100);
    sail(steer, 96, 80);
    for (Game* game : {&a, &b}) {
      const auto s = checkpoint(*game);
      assert(s.marks.rims == RIVER_RIM && !s.marks.river && has(s.book, WOODS, 2) && bells(s.book) == rung);
    }
    tick(240);
    both("dawn_river");  // the party has no clock
    tap(water, 80, 90);
    both("dawn_play");
  }
  // Saves as the first two releases of Dawn wrote them, byte for byte. Neither may lose a thing.
  void oldBooks() {
    uint8_t v1[44]{}, v2[48]{};
    v1[8 + 2 * WOODS] = v2[8 + 2 * MINE] = 2;
    v1[32] = v2[32] = 1 << VILLAGE;
    v2[40] = 12; v2[42] = 5; v2[43] = MILL;
    os::save::seal(v1, sizeof v1, MAGIC, 1);
    os::save::seal(v2, sizeof v2, MAGIC, 2);
    load(0, v1, sizeof v1);
    load(1, v2, sizeof v2);
    goRiver();
    for (Game* game : {&a, &b}) {
      const auto s = checkpoint(*game);
      assert(has(s.book, WOODS, 2) && has(s.book, MINE, 2) && bells(s.book) == 2);
      assert(s.river.clear[FORK] == 12 && s.river.clear[MILL] == 5 && s.river.ending == MILL);
      assert(!s.marks.rims && !s.marks.river);
    }
  }
  void trip() {
    goRiver();
    jobs();
    bringHome();
    // The next trip starts over, and each player's first card is the job they did not have.
    tap(2, 36, 35); tap(2, 58, 51);
    swapJobs();
    assert(checkpoint(a).job == SLUICE && checkpoint(b).job == STEER);
    gate(0); sail(1, 82, 80); sail(1, 126, 80); tick(100);
    const Marks begun = checkpoint(b).marks;
    assert(begun.river == 1 && begun.rims == RIVER_RIM);
    tick(25, 0, 80, 12); tick(25);  // leaving here keeps the boards behind them
    goRiver();
    swapJobs();
    gate(1); sail(0, 82, 80); sail(0, 126, 80); tick(100);
    assert(checkpoint(a).marks.river == 2 && checkpoint(b).marks.river == 2);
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
    begin(50, 50);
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
    begin(110, 110);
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
      begin(50, 110);
      both("dawn_play");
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
  p.begin(50, 110);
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
    p.begin(50, 50);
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

// The star stands clear of the buttons and both travelers, and never points far from the way to go.
template struct Open<Hang, &Game::hang>;
template struct Open<Walkers, &Game::player_>;
template struct Open<Reroute, &Game::route>;
template struct Open<Follow, &Game::follow_>;
template struct Open<Live, &Game::state_>;

// From anywhere in a room, with one tap each, both reach the goal: out of a wrong door, around a wall, past a corner.
static void byStar() {
  srand(7);
  int runs = 0;
  for (int z = 0; z < ZONES; ++z) for (int quest = 0; quest < QUESTS; ++quest) {
    Pair p(false, (Zone)z);
    p.begin(50, 50);
    p.walkFrom(quest, 12, runs);
  }
  assert(runs > 300);
}

// Puts the pair down somewhere in the room.
void Pair::drop(int quest) {
  auto& live = a.*member(Live{});
  auto& walkers = a.*member(Walkers{});
  for (Game* g : {&a, &b}) g->*member(Follow{}) = 0;
  live.book.quest = (Quest)quest;
  (a.*member(Reroute{}))();
  const World& w = world(live.book.zone);
  do {
    const Point p = {(float)(rand() % (w.width * TILE)), (float)(rand() % (w.height * TILE))};
    walkers[0].pos = p;
    walkers[1].pos = {p.x + rand() % 57 - 28, p.y + rand() % 57 - 28};
  } while (!clear(w, walkers[0].pos) || !clear(w, walkers[1].pos));
  tick(30);
  while ((b.*member(Live{})).epoch != live.epoch) tick(1);
  tick(5);
}

// Both have tapped the star. They reach a door, a quest or a find.
void Pair::walkFrom(int quest, int starts, int& runs) {
  const auto& live = a.*member(Live{});
  for (int n = 0; n < starts && !strcmp(a.screenName(), "dawn_play"); ++n) {
    drop(quest);
    const auto goal = [&] { return target(live.book, live.book.quest, live.marks.rims); };
    const Target was = goal();
    const int scene = live.epoch;
    if (was.spot < 0 || strcmp(a.screenName(), "dawn_play")) return;
    if (was.spot == 1 && live.book.zone == BAKERY) return;  // no star over the bun
    // Every third pair taps one after the other.
    a.*member(Follow{}) = scene;
    if (n % 3 == 2) tick(60);
    if (live.epoch == scene) b.*member(Follow{}) = scene;
    int left = 50;
    while (live.epoch == scene && goal().zone == was.zone && goal().spot == was.spot && --left) tick(30);
    if (!left) a.debugPrint();
    assert(left);
    ++runs;
  }
}

// One player taps the star and the other stands still. The first walks as far as the rope is loose, and then stands.
static void calmAlone() {
  srand(9);
  for (int n = 0; n < 60; ++n) {
    Pair p(false, (Zone)(n % ZONES));
    p.begin(50, 50);
    p.drop(MORNING);
    const auto& live = p.a.*member(Live{});
    const int scene = live.epoch, seat = n / ZONES % 2;
    (seat ? p.b : p.a).*member(Follow{}) = scene;
    p.tick(150);
    if (live.epoch != scene) continue;  // it reached a find or a door
    const Point was = live.hero[seat].point();
    for (int i = 0; i < 90; ++i) {
      p.tick(1);
      assert(live.epoch != scene || distance(was, live.hero[seat].point()) < 3);
    }
  }
}

// Two players who keep tapping along the path still get to see who is in trouble.
static void storyFirst() {
  Pair p(false, CREEK);
  p.begin(50, 50);
  const auto& live = p.a.*member(Live{});
  for (int i = 0; i < 99 && !strcmp(p.a.screenName(), "dawn_play"); ++i) {
    const Cell at = Pair::star();
    p.tap(2, at.x, at.y, 8);
  }
  for (int i = 0; i < 6; ++i) p.tap(2, 80, 90, 8);
  p.both("dawn_river");
  assert(!live.river.read);
  p.tick(30);
  p.tap(2, 80, 90);
  assert(live.river.read == 3);
}

static void trueStar() {
  for (int rope = 8; rope <= 44; rope += 9) for (int turn = 0; turn < 180; turn += 10) for (int go = 0; go < 360; go += 3) {
    const float t = turn * M_PI / 180, way = go * M_PI / 180;
    const Point fox = {80 - rope * cosf(t), 80 - rope * sinf(t)}, mole = {160 - fox.x, 160 - fox.y};
    const Cell at = member(Hang{})(96 * cosf(way), 96 * sinf(way), fox, mole);
    const float off = remainderf(atan2f(at.y - 80, at.x - 80) - way, 2 * M_PI);
    assert(fabsf(off) < 0.65f && at.y >= 40 && at.y <= 114);
    for (Point p : {fox, mole, Point{124, 35}, Point{36, 35}}) assert(hypotf(at.x - p.x, at.y - p.y) > 14);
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

// The trip without screens: S steers to a pool, W works the gate, and each letter waits for the river to settle.
static River voyage(int board, const char* route) {
  River r{};
  r.job[0] = STEER; r.job[1] = SLUICE;
  launch(r, board);
  const auto settle = [&] {
    for (int i = 0; i < 100 && !r.arrived(); ++i) { drift(r, 33); assert(r.valid()); }
    for (int seat : {0, 1}) { riverView(r, seat, 300); riverStory(r, seat, STEER, 300); }
  };
  settle();
  assert(r.at == 1);
  for (const char* p = route; *p; ++p) {
    assert(!r.arrived());
    if (*p == 'W') riverTap(r, {1, 80, 118});
    else {
      const auto& to = reach(r).pools[*p - '0'];
      riverTap(r, {0, to.x, to.bed - 14});
    }
    settle();
  }
  return r;
}

static void riverRules() {
  // Sand needs high water, a bridge needs low water, and a wrong try costs nothing but the way back.
  assert(voyage(1, "2").at == 1 && voyage(1, "2").tries == 1);
  assert(voyage(1, "W2").at == 2 && !voyage(1, "W2").tries);
  assert(voyage(1, "W23").arrived() && voyage(1, "W23").kits() == 1);
  assert(voyage(2, "2").at == 1 && voyage(2, "2").tries == 1);
  assert(voyage(2, "W23").arrived() && voyage(2, "W23").kits() == 2);
  // Sand right under a bridge stops the house at either water. The other channel always goes through.
  assert(voyage(3, "23W3").at == 2 && voyage(3, "23W3").tries == 2);
  // Once both have stopped it there, the river points back to the other way.
  assert(ahead(voyage(3, "2"), 3) && !ahead(voyage(3, "2"), 1));
  assert(ahead(voyage(3, "23W3"), 1) && !ahead(voyage(3, "23W3"), 3));
  assert(ahead(voyage(3, "23W31"), 4) && !ahead(voyage(3, "23W31"), 2));
  assert(voyage(3, "4").at == 4 && voyage(3, "41").at == 4);  // nothing floats back up a fall
  assert(voyage(3, "23W3145W6").kits() == 3);
  assert(voyage(3, "4W5W6W7").arrived());
  assert(voyage(3, "4W5W65").at == 6 && voyage(3, "4W5W65").kits() == 3);  // nobody aboard is put back
  assert(voyage(4, "2").arrived() && voyage(4, "2").kits() == 3);
}

// The player who steers is asked for a tap only when it is their turn.
static void riverWords() {
  const auto asked = [](int board, const char* route) { return !strcmp(riverView(voyage(board, route), 0, 300), "Tap the river"); };
  assert(asked(1, "") && !asked(1, "2") && asked(1, "W"));
  assert(!asked(2, "") && asked(2, "W"));
  assert(!asked(3, "4") && asked(3, "4W") && !asked(3, "4W5") && asked(3, "4W5W"));
  assert(asked(3, "2") && !asked(3, "23") && asked(3, "23W"));  // the closed way needs a try at either water
}

static void riverTaps() {
  // A tap on the sand or the bridge itself is a try too.
  for (int board = 1; board <= 3; ++board) {
    const River start = voyage(board, board == 3 ? "2" : "");
    for (const Link& k : reach(start).links) {
      if (!k.block || k.a != start.at) continue;
      River r = start;
      riverTap(r, {0, k.x, reach(r).pools[k.a].bed - 10});
      assert(r.to == k.b);
    }
  }
  // At the fork the baby beaver is down the fall, on the bank of the lower channel.
  for (int y : {58, 65, 73}) {
    River fork = voyage(3, "");
    riverTap(fork, {0, 115, y});
    assert(fork.to == 4);
  }
}

static void riverTurns() {
  // The water waits while the house is over the sand, so nobody can be dropped on it.
  River r = voyage(1, "W");
  riverTap(r, {0, 82, 84});
  while (r.ms < 700) drift(r, 33);
  riverTap(r, {1, 80, 118});
  drift(r, 33);
  assert(!r.high && r.tide == 100);
  for (int i = 0; i < 100; ++i) drift(r, 33);
  assert(r.at == 2 && !r.tide && !r.tries);
  // Each player has one job. The other one's controls do nothing.
  const River before = r;
  riverTap(r, {1, 126, 84});
  riverTap(r, {0, 80, 118});
  riverTap(r, {0, 32767, -32768});
  assert(!memcmp(&before, &r, sizeof r));
}

static void riverMarks() {
  const River before = voyage(1, "");
  // What a damaged frame could say.
  for (auto harm : {+[](River& x) { x.board = 5; }, +[](River& x) { x.at = 8; }, +[](River& x) { x.to = 0; x.at = 3; },
                    +[](River& x) { x.job[1] = STEER; }, +[](River& x) { x.tide = 101; }, +[](River& x) { x.ms = 9000; }}) {
    River bad = before;
    harm(bad);
    assert(!bad.valid());
  }
  Marks one{RIVER_RIM, 0}, two{0, 3};
  one.merge(two);
  two.merge(one);
  assert(one.rims == RIVER_RIM && one.river == 3 && !memcmp(&one, &two, sizeof one));
  Logbook left{{12, 10, 2}, FERRY}, right{{12, 1, 5}, MILL};
  left.merge(right);
  right.merge(left);
  assert(left.valid() && left.ending == FERRY && left.clear[MILL] == 5);
  assert(right.valid() && right.ending == MILL && right.clear[FERRY] == 10);
}

// A stag awake, the Mine bell rung long ago, no gold rims, and the pair last looked for lights.
static void rebuiltFirst() {
  Pair p(false);
  Save old;
  old.book.zone = MINE;
  old.book.visited = ALL;
  old.book.awake = 1;
  old.book.quest = SPARKS;
  for (Zone z : BELLS) old.book.found[z] = FOOD | 2;
  old.book.found[HOLLOW] = FOOD | 2;
  old.marks.rims = RIVER_RIM;
  seal(old);
  p.load(0, &old, sizeof old);
  old.book.quest = POST;
  seal(old);
  p.load(1, &old, sizeof old);
  p.begin(50, 50);
  p.both("dawn_play");
  for (Game* g : {&p.a, &p.b}) assert(checkpoint(*g).book.quest == MORNING);  // what the card promised
  assert(Pair::star().x > 0);
}

// A board on the last release: its lobby id is one version behind, both ways.
struct LastRelease final : lan::Radio {
  static constexpr uint8_t NOW = party::game<party::Id::Dawn, 9>(), THEN = party::game<party::Id::Dawn, 8>();
  lan::Radio* in;
  int swapped = 0;
  explicit LastRelease(lan::Radio* r) : in(r) {}
  void start() override { in->start(); }
  void stop() override { in->stop(); }
  lan::State state() override { return in->state(); }
  uint32_t self() override { return in->self(); }
  void send(const void* d, size_t len, uint32_t to) override {
    uint8_t f[lan::MAX_PACKET];
    assert(len > 5 && len <= sizeof f);
    memcpy(f, d, len);
    if (f[5] == NOW) { f[5] = THEN; ++swapped; }
    in->send(f, len, to);
  }
  size_t recv(void* d, size_t cap, uint32_t* from) override {
    const size_t n = in->recv(d, cap, from);
    uint8_t& id = ((uint8_t*)d)[5];
    if (n > 5 && (id == NOW || id == THEN)) id = id == NOW ? THEN : NOW;
    return n;
  }
  int8_t rssi() override { return in->rssi(); }
};

static void apartUntilUpdated() {
  Pair p(false);
  LastRelease old(&p.right);
  p.ownRight.use(&old);
  p.begin(50, 50);
  p.both("dawn_pair");
  assert(old.swapped);
}

static int eventsIn(const char* body, const char* event) {
  int n = 0;
  while ((body = strstr(body, event))) { ++n; ++body; }
  return n;
}

static int stepsIn(const char* body) { return eventsIn(body, "\"dawn_step\""); }

static telemetry::Queue& listening() {
  static telemetry::Queue q;
  q.begin([]() -> uint32_t { return 100; }, "test");
  telemetry::install(&q);
  q.configure(telemetry::withLevel({}, telemetry::PERSONAL));
  return q;
}

// Every step of a trip leaves one event on each board, with that player's own job.
static void riverSteps() {
  telemetry::Queue& q = listening();
  Pair p(false);
  p.goRiver();
  drain(q);
  p.jobs();
  p.bringHome();
  const char* body = drain(q);
  assert(stepsIn(body) == 2 * BOARDS);
  assert(strstr(body, "\"quest\":\"river\"") && strstr(body, "\"job\":\"steer\"") && strstr(body, "\"job\":\"water\""));
  assert(peak(body, "\"step\":") == BOARDS && peak(body, "\"tries\":") == 2 && peak(body, "\"secs\":") > 3);
  assert(eventsIn(body, "dawn_river_stage") == BOARDS && eventsIn(body, "dawn_river_end") == 1);
  assert(eventsIn(body, "dawn_river_choice") == 3 && peak(body, "\"conflict\":") == 1);
  assert(strstr(body, R"("result":"upper","changed":0)") && strstr(body, R"("result":"lower","changed":1)"));
  assert(strstr(body, R"("steer":8,"water":3,"misses":0,"tries":2)") && peak(body, "\"gap_ms\":") > 0);
  assert(strstr(body, R"("start_stage":1,"replay":0,"arrived":1)"));
  // Leaving half way through a board still says where.
  p.tap(2, 36, 35); p.tap(2, 58, 51);
  p.swapJobs();
  p.tick(25, 0, 80, 12); p.tick(25);
  const char* replay = drain(q);
  assert(stepsIn(replay) && eventsIn(replay, "dawn_river_end") == 1);
  assert(strstr(replay, R"("trip":2,"stage":1,"result":"leave")") && peak(replay, "\"replay\":") == 1);
  telemetry::install(nullptr);
}

static void riverInterruptions() {
  auto& q = listening();
  Pair p(false);
  p.goRiver();
  p.jobs();
  p.gate(1);
  p.sail(0, 82, 80);
  p.sail(0, 126, 80);
  p.tick(25, 1, 80, 12); p.tick(25);  // Leave during the solved board, before board two.
  const char* left = drain(q);
  assert(eventsIn(left, "dawn_river_stage") == 1 && eventsIn(left, "dawn_river_end") == 1);
  assert(strstr(left, R"("stage":1,"result":"peer_left")") && peak(left, "\"arrived\":") == 1);
  p.goRiver();
  p.swapJobs();
  p.left.away = 1;
  p.tick(15);
  p.ms += 10000;  // The next update goes straight from waiting to disconnected.
  p.tick(1);
  const char* lost = drain(q);
  assert(eventsIn(lost, "dawn_river_end") == 1 && peak(lost, "\"start_stage\":") == 2);
  assert(eventsIn(lost, "dawn_river_stage") == 1);
  const char* row = strstr(lost, "dawn_river_stage");
  const std::string stage(row, strchr(row, '}'));
  assert(stage.find(R"("stage":2,"result":"timeout")") != std::string::npos);
  const int link = peak(stage.c_str(), "\"link_ms\":");
  assert(link >= 10000 && peak(stage.c_str(), "\"gap_ms\":") + link <= peak(stage.c_str(), "\"ms\":"));
  telemetry::install(nullptr);
}

static void riverPrivacy() {
  auto& q = listening();
  for (auto level : {telemetry::ANONYMOUS, telemetry::OFF, telemetry::PERSONAL}) {
    q.configure(telemetry::withLevel({}, level));
    Pair p(false);
    p.goRiver();
    p.jobs();
    if (level != telemetry::PERSONAL) assert(!q.size());
    q.configure(telemetry::withLevel({}, telemetry::OFF));
    q.configure(telemetry::withLevel({}, telemetry::PERSONAL));
    p.bringHome();
    assert(!q.size());
  }
  telemetry::install(nullptr);
}

static void mineSteps() {
  telemetry::Queue& q = listening();
  Pair p(false);
  p.goTrip(102, 51, "dawn_mine");
  p.tap(2, 80, 100);
  p.prop(1, 56, 100, 36);
  drain(q);
  p.tap(1, 88, 100, 75);
  p.tap(0, 30, 45, 75);  // the shorter post
  p.tap(0, 68, 45, 255);
  p.tap(0, 112, 45, 75);
  p.tap(0, 68, 45, 255);
  const char* body = drain(q);
  assert(stepsIn(body) == 2 && peak(body, "\"step\":") == 2 && peak(body, "\"tries\":") == 1);
  assert(strstr(body, "\"quest\":\"mine\"") && strstr(body, "\"job\":\"dig\"") && strstr(body, "\"job\":\"prop\""));
  p.tap(2, 80, 100);
  p.tick(25, 0, 80, 12); p.tick(25);
  assert(peak(drain(q), "\"step\":") == PILES);  // left at the last pile
  telemetry::install(nullptr);
}

static void run(Mine& m, int ms, int seat = 0) {
  for (; ms > 0; ms -= 33) { work(m, 33); assert(m.valid()); }
  m.card() ? mineCard(m, seat, 300) : mineView(m, seat, 300);
}

// Digs the pile the pair is at and drops one post, right or wrong.
static void attempt(Mine& m, Post p) {
  const int digger = m.digger();
  if (m.act == Mine::DIG) mineTap(m, digger, SPAN[m.pile].rocks, 100);
  run(m, 2500, 0);
  assert(m.act == Mine::HOLE);
  mineTap(m, 1 - digger, lying(m, p), 45);
  run(m, 2000, 1);
  assert(m.carried && m.post == p);
  mineTap(m, 1 - digger, SPAN[m.pile].hole, 45);
  run(m, 1700);
  run(m, 300, 1);
}

static void mineRules() {
  for (int mix = 0; mix < 3; ++mix) {
    Mine m;
    enterMine(m, mix);
    mineTap(m, 0, 80, 80);
    assert(!m.pile);  // the story waits for both
    mineTap(m, 1, 80, 80);
    for (int pile = 1; pile <= PILES; ++pile) {
      assert(m.pile == pile && !m.tries && m.digger() == (pile < PILES));
      int lies = 0, wrong = 0;
      for (Post p : {SHORT, MIDDLE, TALL}) {
        if (!lying(m, p)) continue;
        ++lies;
        if (p == needed(m)) continue;
        attempt(m, p);
        run(m, 4000);
        assert(m.act == Mine::HOLE && m.tries == ++wrong && lying(m, p) && !m.post);  // back on the grass, nothing lost
      }
      assert(lies == pile && lying(m, needed(m)));
      attempt(m, needed(m));
      run(m, 6000);
      if (pile == 2) {
        assert(m.act == Mine::LIFT);
        mineTap(m, 1, 80, 80);
        assert(m.act == Mine::LIFT);
        mineTap(m, 0, 80, 80);
      }
    }
    assert(m.act == Mine::FREE);
  }
}

static void mineJobs() {
  Mine m;
  enterMine(m, 0);
  mineTap(m, 0, 80, 80); mineTap(m, 1, 80, 80);
  // Each player has one job, and there is nothing to carry until the roof sags.
  const Mine before = m;
  mineTap(m, 0, 56, 100); mineTap(m, 0, 100, 45); mineTap(m, 1, 100, 45); mineTap(m, 1, 32767, -32768);
  assert(!memcmp(&before, &m, sizeof m));
  mineTap(m, 1, 56, 100);
  run(m, 2500);
  // An empty-handed tap on the hole does nothing, and another post can be taken instead.
  mineTap(m, 0, 36, 45);
  assert(!m.going && m.act == Mine::HOLE);
  // What a damaged frame could say.
  for (auto harm : {+[](Mine& x) { x.pile = 4; }, +[](Mine& x) { x.act = Mine::LIFT; }, +[](Mine& x) { x.post = TALL; },
                    +[](Mine& x) { x.mix = 3; }, +[](Mine& x) { x.x[1] = -1; }, +[](Mine& x) { x.act = Mine::DROP; }}) {
    Mine bad = m;
    harm(bad);
    assert(!bad.valid());
  }
}

int main() {
  mineRules();
  mineJobs();
  riverRules();
  riverWords();
  riverTaps();
  riverTurns();
  riverMarks();
  Pair(false).oldBooks();
  Pair(false).trip();
  apartUntilUpdated();
  riverSteps();
  riverInterruptions();
  riverPrivacy();
  mineSteps();
  trail();
  waitingOnMark();
  grove();
  scrolling();
  valley();
  rebuiltFirst();
  trueStar();
  byStar();
  calmAlone();
  storyFirst();
  Pair(false).rescue(1);
  Pair(false, BAKERY).mixedRescue();
  Pair story(false);
  story.rescue(0);
  story.followStar();
  Pair(false).cancelControls();
  Pair(false, HEIGHTS).doors();
  visits();
  puts("test_dawn: shared camera, fireflies, tilt, tap, paired stops, replay, exit, River trip and Mine OK");
}
