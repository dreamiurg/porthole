// Whereabouts' rules, with no screen: what a round asks and when a place comes back, the miss ladder, crowded and near
// taps, the way a miss points, the flag questions, the trip of a day, the passport and its packs, and every flag drawn.
// Run: make test
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <set>
#include "games/whereabouts/generated/flags.h"
#include "games/whereabouts/rules.h"

using namespace whereabouts;
static int checks = 0;

static Save passport(uint64_t found = 0) { Save s{}; s.found = found; return s; }
static int id(const char* name) {
  for (int i = 0; i < N_PLACES; i++) if (!strcmp(PLACES[i].name, name)) return i;
  CHECK(!"a place the game has");
  return -1;
}
static uint8_t mapOf(int place) { return PLACES[place].map; }
static Round asking(int place, Mode mode = Mode::FIND) {   // a round whose question is this place
  for (uint32_t seed = 1;; seed++) {
    Save s = passport(packBits(0) | packBits(1));
    Round r(mode, s, seed);
    if (r.now().place == place) return r;
  }
}
static Verdict miss(Round& r) { return r.tap(nullptr, 0); }   // the sea
static Verdict hit(Round& r) { const Near on = {mapOf(r.now().place), 0}; return r.tap(&on, 1); }

static void ladder() {
  Round r = asking(id("Japan"));
  const Near china = {mapOf(id("China")), 0};
  CHECK(r.tap(&china, 1) == Verdict::NUDGE && !r.glowing());
  CHECK(miss(r) == Verdict::TURN && !r.glowing());
  CHECK(miss(r) == Verdict::GLOW && r.glowing());
  CHECK(miss(r) == Verdict::GLOW);
  Save s = passport();
  CHECK(hit(r) == Verdict::FOUND);
  const Stamp hard = r.stamp(s);
  CHECK(hard.first && !hard.gold && has(s.found, id("Japan")) && !s.gold && s.soon == bitOf(id("Japan")));
  r.next();
  CHECK(r.misses() == 0 && r.at() == 1 && hit(r) == Verdict::FOUND);
  const Stamp easy = r.stamp(s);
  CHECK(easy.gold && easy.fact == 0 && has(s.gold, easy.place) && !has(s.soon, easy.place));
  CHECK(r.stamp(s).fact == 1 && !r.stamp(s).first);   // the other fact the next time
}

static void taps() {
  const int france = id("France");
  const uint8_t at = mapOf(france), ua = mapOf(id("Ukraine")), es = mapOf(id("Spain"));
  Round r = asking(france);
  const Near on[] = {{at, 0}, {ua, 9}, {es, 26}}, crowd[] = {{at, 9}, {ua, 0}, {es, 26}};   // right on it, and beside it
  Round lucky = r;
  CHECK(lucky.tap(on, 3) == Verdict::FOUND && !lucky.zoomed());   // however crowded it is
  CHECK(r.tap(crowd, 3) == Verdict::ZOOM && r.zoomed() && r.misses() == 0);   // not judged yet
  r.zoom(false);
  CHECK(!r.zoomed() && r.tap(crowd, 3) == Verdict::ZOOM);
  const Near far[] = {{ua, 0}, {at, 13}, {es, 20}}, close[] = {{ua, 0}, {at, 12}, {es, 20}};
  CHECK(r.tap(far, 3) == Verdict::NUDGE && r.zoomed());   // zoomed in, a miss stays there
  Round near = r;
  CHECK(near.tap(close, 3) == Verdict::FOUND);
  CHECK(r.tap(far, 3) == Verdict::TURN && !r.zoomed());
  CHECK(r.tap(crowd, 3) == Verdict::FOUND);   // in the middle by now: right is right
  CHECK(!r.zoomed() && r.tap(crowd, 3) == Verdict::FOUND);   // it glows: beside it is right too
  CHECK(under(far, 3) == ua && under(far + 1, 2) == 0 && under(nullptr, 0) == 0);   // beside a coast is the sea: no name
  Round away = asking(france);   // crowded, but nowhere near: a miss, no closer look
  const Near there[] = {{mapOf(id("Kenya")), 0}, {mapOf(id("Egypt")), 9}, {ua, 20}};
  CHECK(away.tap(there, 3, REGION + 1) == Verdict::NUDGE && !away.zoomed());
  Round two = asking(france);
  const Near sea[] = {{at, 20}, {es, 27}}, edge[] = {{ua, 0}, {at, 12}, {es, 27}}, over[] = {{ua, 0}, {at, 13}};
  Round coast = two, border = two;
  CHECK(coast.tap(sea, 2) == Verdict::FOUND && border.tap(edge, 3) == Verdict::FOUND);   // near is good enough
  CHECK(two.tap(over, 2) == Verdict::NUDGE);   // well inside another place is that place
  miss(two); miss(two);
  CHECK(two.glowing() && two.tap(over, 2) == Verdict::FOUND);
}

static void keyed() {   // the key costs nothing, and a crowd beside the place zooms after two misses too
  const int france = id("France");
  const Near on[] = {{mapOf(france), 0}, {mapOf(id("Ukraine")), 9}}, beside[] = {{mapOf(france), 21}, {mapOf(id("Ukraine")), 9}, {mapOf(id("Spain")), 26}};
  Round again = asking(france);
  again.zoom(true);
  CHECK(again.tap(on, 2) == Verdict::FOUND && !again.misses());
  miss(again); miss(again);
  CHECK(again.centered() && !again.zoomed() && again.tap(beside, 3) == Verdict::ZOOM && again.misses() == 2);
}

static void compass() {
  auto from = [](const char* a, const char* b) { const Place& p = PLACES[id(a)]; return toward(p.lon, p.lat, PLACES[id(b)]); };
  CHECK(from("China", "Japan") == Compass::EAST && from("Japan", "China") == Compass::WEST);
  CHECK(from("Egypt", "South Africa") == Compass::SOUTH && from("South Africa", "Egypt") == Compass::NORTH);
  CHECK(from("New Zealand", "Chile") == Compass::EAST && from("Mexico", "Australia") == Compass::WEST);   // the short way round
  for (const Place& to : PLACES) for (int lat = -60; lat <= 60; lat += 10) for (int lon = -180; lon < 180; lon += 10) {   // a pull that way always helps
    const float far = apart({(float)lon, (float)lat}, to);
    if (far < 50) continue;
    const Compass way = toward(lon, lat, to);
    const int e = way == Compass::EAST ? 20 : way == Compass::WEST ? -20 : 0, n = way == Compass::NORTH ? 20 : way == Compass::SOUTH ? -20 : 0;
    CHECK(apart({(float)lon + e, (float)lat + n}, to) < far);
  }
}

static void mystery() {
  Round r = asking(id("Sudan"), Mode::MYSTERY);
  CHECK(!r.hunting() && r.clues() == 1 && hit(r) == Verdict::NOTHING);
  r.nextClue(); r.know();
  Save s = passport();
  CHECK(r.clues() == 2 && hit(r) == Verdict::FOUND);
  const Stamp told = r.stamp(s);   // the riddle's own fact, and the other one next time
  CHECK(told.gold && !s.soon && told.fact == PLACES[told.place].riddle && has(s.second, told.place) == !told.fact);
  r.next();
  CHECK(!r.hunting() && r.clues() == 1);
  for (int i = 0; i < 5; i++) r.nextClue();
  CHECK(r.clues() == CLUES);
  r.know();
  CHECK(hit(r) == Verdict::FOUND && r.stamp(s).gold && s.soon == bitOf(r.now().place));   // all three clues: gold, and it comes back
}

static void flagQuestion(const Round& r, uint64_t from) {
  const Question& q = r.now();
  if (!isFlag(q.way)) return;
  std::set<int> three(q.choice, q.choice + 3);
  CHECK(three.size() == 3 && three.count(q.place));
  for (const int c : three) CHECK(has(from, c) && !three.count(PLACES[c].twin));
}
static void flags() {
  std::set<int> onMap;
  for (uint32_t seed = 1; seed <= 3000; seed++) {
    Save s = passport(seed % 2 ? packBits(0) : packBits(0) | packBits(1));
    const uint64_t from = open(s);
    for (Round r(Mode::FLAGS, s, seed); !r.over(); r.next()) {
      const bool alone = r.now().place == id("New Zealand");   // two others in view with it are hard to find
      CHECK(r.now().way == (r.at() % 2 ? Way::FLAG_IN_BAND : Way::FLAG_ON_MAP) || (alone && r.now().way == Way::FLAG_IN_BAND));
      flagQuestion(r, from);
      if (r.now().way == Way::FLAG_ON_MAP) onMap.insert(r.now().place);
    }
  }
  CHECK(onMap.size() == N_PLACES);   // each fits in one view with two others
  Save s = passport(packBits(0));
  Round r(Mode::FLAGS, s, 7);
  const Question& q = r.now();
  int right = 0, wrong;
  while (q.choice[right] != q.place) right++;
  wrong = (right + 1) % 3;
  const Near between[] = {{mapOf(q.choice[wrong]), 20}, {mapOf(q.place), 4}}, off[] = {{mapOf(q.place), 21}};
  CHECK(r.lit(between, 2) == right && r.lit(off, 1) == -1 && r.choose(-1) == Verdict::NOTHING);
  CHECK(r.choose(wrong) == Verdict::WRONG && r.dimmed(wrong) && r.choose(wrong) == Verdict::NOTHING && r.misses() == 1);
  CHECK(r.choose(right) == Verdict::FOUND && !r.stamp(s).gold);
}

static void rounds() {
  Save s{};
  std::set<int> starts;
  for (uint32_t seed = 1; seed < 200; seed++) { Save fresh{}; starts.insert(Round(Mode::FIND, fresh, seed).now().place); }
  CHECK(starts.size() > 5);   // not the same first question for everyone
  uint64_t last = 0, owed = 0;
  uint32_t seed = 99;
  for (int n = 0; n < 4000; n++) {
    const uint64_t due = s.next, met = s.found, from = open(s);
    const Mode mode = Mode(n % 3);
    Round r(mode, s, roll(seed), last);
    const uint64_t asked = r.places();
    CHECK(count(asked) == STOPS && !(asked & ~from));
    CHECK(!(due & ~asked));   // what waited one round is asked now
    const uint64_t rest = met & from & ~last & ~asked & ~s.next;   // met, not just asked, not kept for the next round
    if (rest) CHECK(count(asked & ~met) <= NEW_PLACES);
    if (from & ~met & ~asked) CHECK(!(asked & last & ~due & ~owed));   // the last round's come back only when due
    CHECK(!(owed & ~(asked | s.next)));   // the round before's hard ones: now or next
    for (; !r.over(); r.next()) {
      const bool find = !isFlag(r.now().way);
      if (find) {
        r.know();
        for (int m = roll(seed) % 5; m; m--) miss(r);
        CHECK(hit(r) == Verdict::FOUND);
      }
      const Stamp st = r.stamp(s);
      CHECK(has(s.soon, st.place) == (find && r.glowing()) && !has(s.next, st.place));
    }
    owed = s.soon;
    last = asked;
    r.finish(s);
  }
  CHECK(count(s.found) == N_PLACES && s.rounds == 4000 && !s.trip);
  Save quit = passport(packBits(0));   // a round left before its first answer still owes what it asked
  quit.soon = bitOf(3);
  Round left(Mode::FIND, quit, 5);
  CHECK(has(left.places(), 3) && has(quit.next, 3) && !quit.soon);
}

static void variety() {   // four rounds of a kid who needs no help: hardly a face twice, none every time
  int fewest = N_PLACES;
  for (uint32_t first = 1; first < 500; first++) {
    Save s{};
    uint32_t seed = first;
    uint64_t last = 0, all = 0, every = ~0ull;
    for (int n = 0; n < 4; n++) {
      Round r(Mode(n % 3), s, roll(seed), last);
      last = r.places(); all |= last; every &= last;
      for (; !r.over(); r.next()) r.stamp(s);
    }
    CHECK(!every);
    fewest = std::min(fewest, count(all));
  }
  printf("20 questions cover at least %d places\n", fewest);
  CHECK(fewest >= 13);
}

static void leaving() {   // a kid who finds everything the hard way and leaves after a question or two
  Save s = passport(packBits(0));
  uint32_t seed = 3;
  for (int n = 0; n < 2000; n++) {
    Round r(Mode::FIND, s, roll(seed));
    for (int k = 1 + roll(seed) % STOPS; k; k--, r.next()) {
      for (int m = 0; m < 3; m++) miss(r);
      r.stamp(s);
    }
    CHECK(count(s.next | s.soon) <= 2 * STOPS);
  }
}

static void trips() {
  std::set<uint64_t> seen;
  for (uint32_t day = 20000; day < 20400; day++) {
    Round a(day, 1), b(day, 2);   // two boards
    seen.insert(a.places());
    CHECK(count(a.places()) == STOPS && !(a.places() & ~packBits(0)));
    int turned = 0, ways = 0;
    for (int i = 0; i < STOPS; i++) {
      CHECK(!memcmp(&a.stop(i), &b.stop(i), sizeof(Question)));
      if (i) turned += (PLACES[a.stop(i).place].lon - PLACES[a.stop(i - 1).place].lon + 360) % 360;
      ways |= 1 << int(a.stop(i).way);
    }
    CHECK(turned < 360 && (ways | 1 << int(Way::FLAG_ON_MAP)) == 15);   // once round at most, all three ways to play
    for (; !a.over(); a.next()) flagQuestion(a, packBits(0));
  }
  CHECK(seen.size() > 350);
  CHECK(Round(0, 1).places() != Round(0, 2).places());   // no date: a surprise
  Save s{};
  Round(0, 1).finish(s);
  CHECK(!s.trip);
  Round day(20000, 1);
  while (!day.over()) { CHECK(!s.trip); day.stamp(s); CHECK(s.tripDay == 20000 && s.tripAt == (day.at() + 1) % STOPS); day.next(); }
  day.finish(s);
  CHECK(s.trip == 20000 && s.rounds == 2);
}

static void book() {
  Save s = passport(packBits(0) >> 6);   // 10 of the first pack
  CHECK(packsOpen(s) == 1 && open(s) == packBits(0));
  Round r = asking(id("Ukraine"));
  CHECK(hit(r) == Verdict::FOUND && r.stamp(s).openedPack && packsOpen(s) == 2 && open(s) == (packBits(0) | packBits(1)));
  CHECK(!r.stamp(s).openedPack);
  seal(s);
  Save back{};
  CHECK(loadBlob(&s, sizeof s, back) && !memcmp(&s, &back, sizeof s));
  s.found ^= 1;
  CHECK(!loadBlob(&s, sizeof s, back) && !loadBlob(&s, sizeof s - 1, back));
}

static void pictures() {
  static uint16_t px[FLAG_W * FLAG_H];
  for (int i = 0; i < N_PLACES; i++) {
    CHECK(packed565::decode(FLAGS[i], px));
    int n = 0;
    for (const uint16_t p : px) n += p == FLAG_CLEAR;
    CHECK(!n);   // each a whole rectangle, for now
  }
  CHECK(sizeof FLAGS / sizeof FLAGS[0] == N_PLACES);
}

int main() {
  ladder(); taps(); keyed(); compass(); mystery(); flags(); rounds(); leaving(); variety(); trips(); book(); pictures();
  printf("test_whereabouts: %d checks passed\n", checks);
  return 0;
}
