// Fifty with no screen: the map against known neighbour counts and against its own cells, a shape for every state, what
// a round asks and when a state comes back, the miss ladder, taps among small states, the shape questions, road trips,
// the plate wall, its packs and its save.
// Run: make test
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <set>
#include <vector>
#include "games/fifty/generated/shapes.h"
#include "games/fifty/rules.h"

using namespace fifty;
static int checks = 0;
static constexpr uint64_t ALL = (1ull << N_STATES) - 1;

static Save wall(uint64_t found = 0) { Save s{}; s.found = found; return s; }
static uint64_t packs(int n) { uint64_t set = 0; while (n--) set |= packBits(n); return set; }
static int id(const char* code) {
  for (int i = 0; i < N_STATES; i++) if (!strcmp(LANDS[i].code, code)) return i;
  CHECK(!"a state the game has");
  return -1;
}
static bool touch(const char* a, const char* b) { return has(LANDS[id(a)].touches, id(b)); }
static Round asking(int state, Mode mode = Mode::FIND) {   // a round whose question is this state
  for (uint32_t seed = 1;; seed++) {
    Save s = wall(ALL);
    Round r(mode, s, seed);
    if (r.now().state == state) return r;
  }
}
static Verdict miss(Round& r) { return r.tap(nullptr, 0); }   // the sea
static Verdict hit(Round& r) { const Near on = {landOf(r.now().state), 0}; return r.tap(&on, 1); }

static void neighbors() {
  const struct { const char* code; int touches; } KNOWN[] = {
    {"TN", 8}, {"MO", 8}, {"CO", 6}, {"KY", 7}, {"WA", 2}, {"FL", 2}, {"SC", 2}, {"RI", 2}, {"MI", 3}, {"ME", 1}, {"AK", 0}, {"HI", 0}};
  for (const auto& k : KNOWN) CHECK(count(LANDS[id(k.code)].touches) == k.touches);
  CHECK(!touch("AZ", "CO") && !touch("UT", "NM"));   // only a corner
  CHECK(!touch("RI", "NY") && !touch("MI", "IL") && !touch("MI", "MN") && !touch("NJ", "CT") && !touch("MD", "NJ"));   // only water
  CHECK(touch("ME", "NH") && touch("MI", "WI") && touch("NY", "VT") && touch("MD", "WV"));
  for (int a = 0; a < N_STATES; a++) {
    CHECK(!has(LANDS[a].touches, a) && !(LANDS[a].touches & ~ALL));
    for (int b = 0; b < N_STATES; b++) CHECK(has(LANDS[a].touches, b) == has(LANDS[b].touches, a));
  }
}

static std::vector<uint8_t> cellsOf(const earth::Window& w) {
  std::vector<uint8_t> cells;
  for (uint32_t i = w.first; i < w.first + w.bytes; i += 2) cells.insert(cells.end(), RUNS[i], RUNS[i + 1]);
  CHECK(cells.size() == (size_t)w.width * w.height);
  return cells;
}
static int cellAt(const earth::Window& w, const std::vector<uint8_t>& cells, const Land& at) {   // -1: not in this window
  const int x = (int)((at.lon - w.west) * w.scale), y = (int)((w.north - at.lat) * w.scale);
  return at.lon < w.west || x >= w.width || y < 0 || y >= w.height ? -1 : cells[y * w.width + x];
}
using Sides = std::map<std::pair<int, int>, int>;   // how many cells of one land lie beside another's
static void countSides(const earth::Window& w, const std::vector<uint8_t>& c, Sides& sides) {
  auto beside = [&](int i, int j) { if (c[i] && c[j] && c[i] != c[j]) sides[std::minmax(c[i], c[j])]++; };
  for (int i = 0; i < (int)c.size(); i++) {
    if ((i + 1) % w.width) beside(i, i + 1);
    if (i + w.width < (int)c.size()) beside(i, i + w.width);
  }
}
static void cells() {   // the map the board draws and the table say the same
  Sides sides;
  std::set<int> drawn, middles;
  for (const earth::Window& w : WINDOWS) {
    const std::vector<uint8_t> c = cellsOf(w);
    drawn.insert(c.begin(), c.end());
    countSides(w, c, sides);
    for (int s = 0; s < N_STATES; s++) if (cellAt(w, c, LANDS[s]) == landOf(s)) middles.insert(s);
  }
  CHECK(drawn.size() == N_STATES + 5 && *drawn.rbegin() == ELSEWHERE);   // and the sea, D.C. and what lies around
  CHECK(middles.size() == N_STATES);   // each on its own land
  for (int a = 0; a < N_STATES; a++) for (int b = a + 1; b < N_STATES; b++) {
    const int n = sides[{landOf(a), landOf(b)}];
    CHECK(has(LANDS[a].touches, b) ? n >= 5 : n <= 2);   // a corner can come out a cell or two wide
  }
}

static void shapes() {
  CHECK(sizeof SHAPES / sizeof SHAPES[0] == N_STATES);
  for (const Shape& s : SHAPES) {
    int at = 0, land = 0;
    for (int i = s.first; i < s.first + s.bytes; i += 2) { at += SHAPE_RUNS[i] + SHAPE_RUNS[i + 1]; land += SHAPE_RUNS[i + 1]; }
    CHECK(std::max(s.width, s.height) == 96 && at <= s.width * s.height && land * 20 > s.width * s.height);   // Hawaii is mostly sea
  }
  CHECK(STATES[id("CO")].alike && STATES[id("CO")].alike == STATES[id("WY")].alike);
}

static void ladder() {
  Round r = asking(id("KS"));
  const Near nebraska = {landOf(id("NE")), 0};
  CHECK(r.tap(&nebraska, 1) == Verdict::NUDGE && !r.glowing());
  CHECK(miss(r) == Verdict::TURN && !r.glowing());
  CHECK(miss(r) == Verdict::GLOW && r.glowing());
  CHECK(miss(r) == Verdict::GLOW);
  Save s = wall();
  CHECK(hit(r) == Verdict::FOUND);
  const Plate hard = r.stamp(s);
  CHECK(hard.first && !hard.gold && has(s.found, id("KS")) && !s.gold && s.soon == bitOf(id("KS")));
  r.next();
  CHECK(r.misses() == 0 && r.at() == 1 && hit(r) == Verdict::FOUND);
  const Plate easy = r.stamp(s);
  CHECK(easy.gold && easy.fact == 0 && has(s.gold, easy.state) && !has(s.soon, easy.state));
  CHECK(r.stamp(s).fact == 1 && !r.stamp(s).first);   // the other fact the next time
}

static void taps() {
  const uint8_t ri = landOf(id("RI")), ct = landOf(id("CT")), ma = landOf(id("MA")), ny = landOf(id("NY"));
  Round r = asking(id("RI"));
  const Near on[] = {{ri, 0}, {ct, 3}, {ma, 4}}, beside[] = {{ct, 0}, {ri, 5}, {ma, 9}};
  Round lucky = r;
  CHECK(lucky.tap(on, 3) == Verdict::FOUND && !lucky.zoomed());   // however crowded it is
  CHECK(r.tap(beside, 3) == Verdict::ZOOM && r.zoomed() && !r.misses());   // not judged yet
  r.zoomOut();
  const Near offshore[] = {{ct, 24}, {ri, 25}};
  CHECK(r.near(offshore, 2, 0) && !r.near(offshore, 2, 90) && !r.near(offshore, 0, 0));   // a slid tap on the water: only among small ones it is meant
  CHECK(r.tap(beside, 3) == Verdict::ZOOM);
  const Near far[] = {{ct, 0}, {ri, 12}}, close[] = {{ct, 3}, {ri, 12}};
  CHECK(r.tap(far, 2) == Verdict::NUDGE && r.zoomed());   // right on another; zoomed in, a miss stays there
  Round near = r;
  CHECK(near.tap(close, 2) == Verdict::FOUND);
  CHECK(r.tap(far, 2) == Verdict::TURN && !r.zoomed());
  CHECK(r.tap(beside, 3) == Verdict::FOUND);   // in the middle by now: near is right
  Round away = asking(id("TX"));   // small states, but nowhere near: a miss, no closer look
  CHECK(away.tap(beside, 3, REGION + 1) == Verdict::NUDGE && !away.zoomed());
  Round big = asking(id("NY"));   // a big one beside small ones
  const Near edge[] = {{ct, 0}, {ny, 6}};
  CHECK(big.tap(edge, 2, 2) == Verdict::ZOOM);
  Round plain = asking(id("HI"));   // alone in the ocean: near is right
  const Near shore = {landOf(id("HI")), 20}, off = {landOf(id("HI")), 21};
  CHECK(plain.tap(&off, 1) == Verdict::NUDGE && plain.tap(&shore, 1) == Verdict::FOUND);
  const Near capital[] = {{DC, 0}, {landOf(id("VA")), 5}};
  Round dc = asking(id("KS"));
  CHECK(dc.tap(capital, 2) == Verdict::NUDGE && under(capital, 2) == DC && under(capital + 1, 1) == 0 && under(nullptr, 0) == 0);
}

static void mystery() {
  Round r = asking(id("OH"), Mode::MYSTERY);
  CHECK(!r.hunting() && r.clues() == 1 && hit(r) == Verdict::NOTHING);
  r.nextClue(); r.know();
  Save s = wall();
  CHECK(r.clues() == 2 && hit(r) == Verdict::FOUND);
  const Plate told = r.stamp(s);   // the riddle's own fact, and the other one next time
  CHECK(told.gold && !s.soon && told.fact == STATES[told.state].riddle && has(s.second, told.state) == !told.fact);
  r.next();
  CHECK(!r.hunting() && r.clues() == 1);
  for (int i = 0; i < 5; i++) r.nextClue();
  r.know();
  CHECK(r.clues() == CLUES && hit(r) == Verdict::FOUND && r.stamp(s).gold && s.soon == bitOf(r.now().state));   // gold, and it comes back
}

static void shapeQuestion(const Question& q, uint64_t from) {
  const std::set<int> three(q.choice, q.choice + 3);
  CHECK(three.size() == 3 && three.count(q.state));
  std::set<int> groups;
  int grouped = 0;
  for (const int c : three) { CHECK(has(from, c)); if (STATES[c].alike) { grouped++; groups.insert(STATES[c].alike); } }
  CHECK((int)groups.size() == grouped);   // no two that look alike
  if (q.way != Way::SHAPE_ON_MAP) return;
  bool fits = false;
  lookAtAll(q.choice, &fits);
  CHECK(fits && !three.count(id("AK")) && !three.count(id("HI")));
}
static void whoseShape() {
  std::set<int> onMap[N_PACKS + 1];
  for (uint32_t seed = 1; seed <= 1500; seed++) {
    const int n = 1 + seed % N_PACKS;
    uint64_t late = packBits(n - 1);
    for (int i = 4; i--;) late &= ~bitOf(63 - __builtin_clzll(late));   // new states come easy ones first: now and then only the hard are left
    Save s = wall(packs(n - 1) | (n == N_PACKS && seed % 2 ? late : 0));
    for (Round r(Mode::SHAPE, s, seed); !r.over(); r.next()) {
      CHECK(isShape(r.now().way) && (r.at() % 2 == 0 || r.now().way == Way::SHAPE_IN_BAND));
      shapeQuestion(r.now(), open(s));
      if (r.now().way == Way::SHAPE_ON_MAP) onMap[n].insert(r.now().state);
    }
  }
  printf("on the map, by open packs: %zu %zu %zu %zu %zu states\n", onMap[1].size(), onMap[2].size(), onMap[3].size(), onMap[4].size(), onMap[5].size());
  CHECK(onMap[N_PACKS].size() == N_STATES - 2);   // each but Alaska and Hawaii fits in one view with two others
}
static void shapeAnswers() {
  Save s = wall(ALL);
  Round r(Mode::SHAPE, s, 7);
  const Question& q = r.now();
  int right = 0;
  while (q.choice[right] != q.state) right++;
  const int wrong = (right + 1) % 3;
  const Near between[] = {{landOf(q.choice[wrong]), 20}, {landOf(q.state), 4}}, off = {landOf(q.state), 21};
  CHECK(r.lit(between, 2) == right && r.lit(&off, 1) == -1 && r.choose(-1) == Verdict::NOTHING);
  CHECK(r.choose(wrong) == Verdict::WRONG && r.dimmed(wrong) && r.choose(wrong) == Verdict::NOTHING && r.misses() == 1);
  CHECK(r.choose(right) == Verdict::FOUND && !r.stamp(s).gold);
}

static void rounds() {
  std::set<int> starts;
  for (uint32_t seed = 1; seed < 200; seed++) { Save fresh{}; starts.insert(Round(Mode::FIND, fresh, seed).now().state); }
  CHECK(starts.size() > 5);   // not the same first question for everyone
  Save s{};
  uint64_t last = 0, owed = 0;
  uint32_t seed = 99;
  for (int n = 0; n < 4000; n++) {
    const uint64_t due = s.next, met = s.found, from = open(s);
    Round r(Mode(n % 3), s, roll(seed), last);
    const uint64_t asked = r.states();
    CHECK(count(asked) == STOPS && !(asked & ~from));
    CHECK(!(due & ~asked));   // what waited one round is asked now
    const uint64_t rest = met & from & ~last & ~asked & ~s.next;   // met, not just asked, not kept for the next round
    if (rest) CHECK(count(asked & ~met) <= NEW_STATES);
    if (from & ~met & ~asked) CHECK(!(asked & last & ~due & ~owed));   // the last round's come back only when due
    CHECK(!(owed & ~(asked | s.next)));   // the round before's hard ones: now or next
    for (; !r.over(); r.next()) {
      const bool find = !isShape(r.now().way);
      if (find) {
        r.know();
        for (int m = roll(seed) % 5; m; m--) miss(r);
        CHECK(hit(r) == Verdict::FOUND);
      }
      const Plate p = r.stamp(s);
      CHECK(has(s.soon, p.state) == (find && r.glowing()) && !has(s.next, p.state));
    }
    owed = s.soon;
    last = asked;
  }
  CHECK(s.found == ALL && !s.trip);
  Save quit = wall(packBits(0));   // a round left before its first answer still owes what it asked
  quit.soon = bitOf(3);
  Round left(Mode::FIND, quit, 5);
  CHECK(has(left.states(), 3) && has(quit.next, 3) && !quit.soon);
}

static void openPacks() {
  const int SIZES[] = {10, 7, 11, 12, 10}, OPENS[] = {7, 5, 8, 8};
  Save s = wall();
  for (int p = 0; p < N_PACKS; p++) {
    CHECK(count(packBits(p)) == SIZES[p] && packsOpen(s) == p + 1 && open(s) == packs(p + 1));
    if (p == N_PACKS - 1) break;
    CHECK(packOpens(p) == OPENS[p]);
    uint64_t left = packBits(p);
    for (int i = 0; i < OPENS[p]; i++, left &= left - 1) {   // found one by one in rounds of their own
      CHECK(packsOpen(s) == p + 1);
      Round r = asking(__builtin_ctzll(left));
      CHECK(hit(r) == Verdict::FOUND && r.stamp(s).openedPack == (i == OPENS[p] - 1));
    }
  }
}

static void driveTo(Trip& t, int state) {
  CHECK(t.lit(state));
  const Near there = {landOf(state), 0};
  CHECK(t.tap(&there, 1) == (state == t.goal() ? Trip::Tap::ARRIVED : Trip::Tap::DROVE));
}
static void roads() {
  CHECK(hops(id("WA"), id("ME")) == 11 && hops(id("AZ"), id("CO")) == 2 && !hops(id("AK"), id("WA")) && !hops(id("TX"), id("HI")));
}
static void ends(const Trip& t) {
  CHECK(!has(packBits(N_PACKS - 1), t.start()) && !has(packBits(N_PACKS - 1), t.goal()));
  CHECK(t.shortest() >= MIN_HOPS && t.shortest() <= MAX_HOPS && t.at() == t.start() && !t.over() && LANDS[t.start()].touches && LANDS[t.goal()].touches);
}
static void trips() {
  uint32_t seed = 5;
  for (int n = 0; n < 300; n++) {
    Trip t(0, roll(seed));
    const int far = t.shortest(), detour = n % 3;
    ends(t);
    for (int state = 0; state < N_STATES; state++) CHECK(t.lit(state) == has(LANDS[t.at()].touches, state));
    const Near away = {landOf(id("HI")), 0}, here = {landOf(t.at()), 0};
    CHECK(t.tap(&away, 1) == Trip::Tap::NOTHING && t.tap(&here, 1) == Trip::Tap::NOTHING && !t.crossed());
    for (int k = 0; k < detour; k++) {   // out and back again: longer, never wrong
      driveTo(t, __builtin_ctzll(LANDS[t.start()].touches));
      driveTo(t, t.start());
    }
    while (!t.over()) driveTo(t, t.onward(t.at()));
    CHECK(t.crossed() == far + detour * 2);
    const Near more = {landOf(t.start()), 0};
    CHECK(t.tap(&more, 1) == Trip::Tap::NOTHING);
  }
}
static void smallRoads() {   // Massachusetts, among the small ones
  Trip t(0, 1);
  for (uint32_t seed = 2; t.at() != id("NY"); seed++) t = Trip(0, seed);
  driveTo(t, id("MA"));
  const uint8_t ri = landOf(id("RI")), ct = landOf(id("CT"));
  const Near crowd[] = {{ct, 0}, {ri, 8}, {ct, 4}}, right[] = {{ri, 0}, {ct, 3}};
  Trip sure = t;
  CHECK(t.lit(id("RI")) && sure.tap(right, 2) == Trip::Tap::DROVE && sure.at() == id("RI"));
  const Near between[] = {{ct, 6}, {ri, 8}};
  CHECK(t.tap(between, 2) == Trip::Tap::ZOOM && t.zoomed() && t.at() == id("MA"));
  t.zoomOut();
  CHECK(t.tap(between, 2) == Trip::Tap::ZOOM && t.tap(between, 2) == Trip::Tap::DROVE && t.at() == id("CT") && !t.zoomed());
  CHECK(sure.tap(crowd, 3) == Trip::Tap::DROVE);   // right on Connecticut
}
static void tripOfTheDay() {
  std::set<std::pair<int, int>> seen;
  for (uint32_t day = 20000; day < 20200; day++) {
    const Trip a(day, 1), b(day, 2);   // two boards
    CHECK(a.start() == b.start() && a.goal() == b.goal());
    seen.insert({a.start(), a.goal()});
  }
  printf("200 days have %zu different trips\n", seen.size());
  CHECK(seen.size() >= 150);
  Save s = wall(packBits(0) >> 4);
  s.second = 0;
  Trip t(20000, 1);
  const bool had = has(s.found, t.goal());
  while (!t.over()) driveTo(t, t.onward(t.at()));
  const Plate p = t.stamp(s);
  CHECK(p.state == t.goal() && p.first == !had && !p.gold && !s.gold && has(s.found, t.goal()) && s.trip == 20000);
  Save surprise = wall();
  Trip(0, 3).stamp(surprise);
  CHECK(!surprise.trip);
}

static void saved() {
  Save s = wall(packs(3)), back{};
  s.gold = 5; s.soon = 2; s.next = 8; s.second = 1; s.trip = 20000;
  seal(s);
  CHECK(loadBlob(&s, sizeof s, back) && !memcmp(&s, &back, sizeof s));
  s.found ^= 1;
  CHECK(!loadBlob(&s, sizeof s, back) && !loadBlob(&s, sizeof s - 1, back) && !loadBlob(nullptr, 0, back));
}

int main() {
  neighbors(); cells(); shapes(); ladder(); taps(); mystery(); whoseShape(); shapeAnswers(); rounds(); openPacks();
  trips(); roads(); smallRoads(); tripOfTheDay(); saved();
  printf("test_fifty: %d checks passed\n", checks);
  return 0;
}
