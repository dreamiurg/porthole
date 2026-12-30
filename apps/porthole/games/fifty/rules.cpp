#include "rules.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <utility>

namespace fifty {
namespace {
constexpr float RAD = 0.01745329252f, RADIUS = 240 * PLAY;   // of the globe, px
constexpr int N_LANDS = sizeof LANDS / sizeof LANDS[0];
static_assert(N_LANDS == N_STATES, "the map and the ledger hold the same states");

struct Turn { float sin, cos; };
Turn turn(float degrees) { return {sinf(degrees * RAD), cosf(degrees * RAD)}; }
struct Spot { float x, y; };   // px right of the glass's middle and below it
Spot spot(const Turn& mid, const Turn& east, const Turn& lat) {   // the view's latitude, how far east of it the place is, its latitude
  if (east.cos * lat.cos * mid.cos + lat.sin * mid.sin <= 0) return {1e4f, 1e4f};   // behind the globe
  return {RADIUS * lat.cos * east.sin, RADIUS * (mid.sin * lat.cos * east.cos - mid.cos * lat.sin)};
}

int pick(uint64_t set, uint32_t& seed) {   // one of a set that is not empty
  for (int skip = roll(seed) % count(set); skip; skip--) set &= set - 1;
  return __builtin_ctzll(set);
}
int pickEasy(uint64_t fresh, uint32_t& seed) {   // new states come easy ones first, but not in the same order for everyone
  constexpr int AMONG = 6;
  uint64_t first = 0;
  for (int i = 0; i < AMONG && fresh; i++, fresh &= fresh - 1) first |= fresh & -fresh;
  return pick(first, seed);
}

bool alike(int a, int b) { return STATES[a].alike && STATES[a].alike == STATES[b].alike; }

// Clear of each other and near enough for one view: a quick look before lookAtAll's slow one.
bool mayShare(int a, int b) {
  constexpr int APART = 56;   // px
  const Spot s = spot(turn(LANDS[a].lat), turn(LANDS[b].lon - LANDS[a].lon), turn(LANDS[b].lat));
  const float far = hypotf(s.x, s.y);
  return far >= APART && far <= 2 * RIM;
}

// Two of a set beside q's state, into three[1] and [2], every pair that may stand there as likely. False: none may.
bool pickTwo(const Question& q, uint64_t from, uint32_t& seed, uint8_t (&three)[3]) {
  auto together = [&](int a, int b) { return !alike(a, b) && (q.way != Way::SHAPE_ON_MAP || mayShare(a, b)); };
  for (int i = 0; i < N_STATES; i++) if (has(from, i) && !together(q.state, i)) from &= ~bitOf(i);
  uint32_t seen = 0;
  for (int i = 0; i < N_STATES; i++) for (int j = i + 1; j < N_STATES; j++) {
    if (!has(from, i) || !has(from, j) || !together(i, j)) continue;
    if (roll(seed) % ++seen == 0) { three[1] = (uint8_t)i; three[2] = (uint8_t)j; }
  }
  return seen;
}

// Two more states beside the answer's. False when no two were found that fit in one view with it.
bool choices(Question& q, uint64_t from, uint32_t& seed) {
  from &= ~bitOf(q.state);
  uint8_t three[3] = {q.state};
  for (int tries = 0; tries < 12 && pickTwo(q, from, seed, three); tries++) {
    bool fits = true;
    if (q.way == Way::SHAPE_ON_MAP) lookAtAll(three, &fits);
    if (!fits) continue;
    const int turn = roll(seed) % 3;
    for (int i = 0; i < 3; i++) q.choice[(i + turn) % 3] = three[i];
    return true;
  }
  return false;
}

int gap(const Near* near, int n, int state) {   // from the tap to a state, px
  int px = 255;
  for (int i = 0; i < n; i++) if (near[i].land == landOf(state)) px = std::min<int>(px, near[i].px);
  return px;
}

bool isSmall(uint8_t land) { return land >= 1 && land <= N_STATES && LANDS[land - 1].small; }

Plate addPlate(Save& s, int state, int fact, bool gold) {
  const uint64_t bit = bitOf(state);
  const int packs = packsOpen(s);
  Plate out = {(uint8_t)state, (uint8_t)fact, !has(s.found, state), gold, false};
  s.found |= bit;
  if (gold) s.gold |= bit;
  s.second = fact ? s.second & ~bit : s.second | bit;
  out.openedPack = packsOpen(s) > packs;
  return out;
}

uint64_t reach(uint64_t from) {   // one border further
  uint64_t out = from;
  for (; from; from &= from - 1) out |= LANDS[__builtin_ctzll(from)].touches;
  return out;
}
}  // namespace

uint32_t roll(uint32_t& seed) {
  if (!seed) seed = 0x9E3779B9;
  seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
  return seed;
}

int under(const Near* near, int n) {
  for (int i = 0; i < n; i++) if (!near[i].px) return near[i].land;
  return 0;
}

// Their middle first, then a little off it, until each stands clear of the card above and of the edge.
View lookAtAll(const uint8_t (&three)[3], bool* fits) {
  constexpr int GAP = 28;   // px between a state's middle and the card
  constexpr int SOUTH = 2, NORTH = 10, SIDE = 10;   // how far it looks, degrees
  View mid = {};
  for (int i : three) { mid.lon += LANDS[i].lon / 3; mid.lat += LANDS[i].lat / 3; }
  Turn lat[3], east[3][2 * SIDE + 1];   // a sine takes long on the board, and the search asks for the same few
  for (int i = 0; i < 3; i++) {
    const Land& to = LANDS[three[i]];
    lat[i] = turn(to.lat);
    for (int e = -SIDE; e <= SIDE; e++) east[i][e + SIDE] = turn(to.lon - (mid.lon + e));
  }
  View best = mid;
  float most = -1e9f;
  Turn from = {};
  for (int n = -SOUTH; n <= NORTH; n++) for (int e = -SIDE; e <= SIDE; e++) {
    if (e == -SIDE) from = turn(mid.lat + n);
    float room = 0;   // under 0: how far the worst of the three is out of place, px
    auto score = [&] { return room * 100 - abs(n) - abs(e); };
    for (int i = 0; i < 3; i++) {
      if (score() <= most) break;   // it only gets worse
      const Spot s = spot(from, east[i][e + SIDE], lat[i]);
      room = std::min({room, RIM - hypotf(s.x, s.y), std::max(fabsf(s.x) - CARD_HALF, s.y + CARD_FOOT) - GAP});
    }
    if (score() > most) { most = score(); best = {mid.lon + e, mid.lat + n}; if (fits) *fits = room >= 0; }
  }
  return best;
}

Round::Round(Mode mode, Save& s, uint32_t seed, uint64_t last) {
  const uint64_t all = open(s);
  int n = 0;
  uint64_t left = all;
  auto take = [&](uint64_t set, int upTo, bool easy = false) {
    while (n < STOPS && upTo-- > 0 && (set & left)) {
      const int state = easy ? pickEasy(set & left, seed) : pick(set & left, seed);
      left &= ~bitOf(state);
      q_[n++].state = (uint8_t)state;
    }
  };
  // Due states come first, three at least: those that had to wait then fit in the next round, and a kid who leaves
  // halfway has still answered some, so they never pile up.
  take(s.next, STOPS);
  take(s.soon, 3 - n);
  const int due = n;
  const uint64_t waiting = s.soon & left;
  s.next |= s.soon;   // those asked now too: a round left halfway still owes them
  s.soon = 0;
  take(~s.found, NEW_STATES, true);
  take(s.found & ~last & ~waiting, STOPS);
  take(~s.found, STOPS, true);   // too few met yet: rather more new ones than the last round's again
  take(s.found & ~waiting, STOPS);
  take(all, STOPS);
  for (int i = STOPS - 1; i > due; i--) {
    const int j = due + roll(seed) % (i + 1 - due);
    std::swap(q_[i].state, q_[j].state);
  }
  for (int i = 0; i < STOPS; i++) {
    Question& q = q_[i];
    q.way = mode == Mode::FIND ? Way::FIND : mode == Mode::MYSTERY ? Way::MYSTERY : i % 2 ? Way::SHAPE_IN_BAND : Way::SHAPE_ON_MAP;
    if (isShape(q.way) && !choices(q, all, seed)) {   // Alaska and Hawaii, and those with too few open states around
      q.way = Way::SHAPE_IN_BAND;
      choices(q, all, seed);
    }
  }
  begin();
}

void Round::begin() {
  clues_ = 1; misses_ = dimmed_ = 0; zoomed_ = false;
  hunting_ = over() || now().way != Way::MYSTERY;
}

void Round::next() { if (!over()) { at_++; begin(); } }

uint64_t Round::states() const {
  uint64_t set = 0;
  for (const Question& q : q_) set |= bitOf(q.state);
  return set;
}

Verdict Round::tap(const Near* near, int n, float off) {
  if (over() || !hunting_) return Verdict::NOTHING;
  const int px = gap(near, n, now().state);
  if (!px) return Verdict::FOUND;   // right on it, however crowded it is there
  if (looksCloser(near, n, off)) { zoomed_ = true; return Verdict::ZOOM; }
  // Close is right beside water, or once the map brought it to the middle. Well inside another state it is that state.
  if (px <= (centered() || !under(near, n) ? reach() : EDGE_PX)) return Verdict::FOUND;
  if (misses_ < 255) misses_++;
  if (misses_ == 1) return Verdict::NUDGE;
  zoomed_ = false;
  return misses_ == 2 ? Verdict::TURN : Verdict::GLOW;
}

bool Round::looksCloser(const Near* near, int n, float off) const {
  const bool small = std::any_of(near, near + n, [](const Near& c) { return c.px <= CROWD_PX && isSmall(c.land); });
  return small && !zoomed_ && !centered() && off <= REGION;
}

bool Round::near(const Near* near, int n, float off) const {
  return under(near, n) || gap(near, n, now().state) <= reach() || looksCloser(near, n, off);
}

int Round::lit(const Near* near, int n) const {
  int best = -1, off = NEAR_PX + 1;
  for (int c = 0; c < 3; c++) {
    const int px = gap(near, n, now().choice[c]);
    if (px < off) { best = c; off = px; }
  }
  return best;
}

Verdict Round::choose(int i) {
  if (over() || i < 0 || i > 2 || dimmed(i)) return Verdict::NOTHING;
  if (now().choice[i] == now().state) return Verdict::FOUND;
  dimmed_ |= 1 << i; misses_++;
  return Verdict::WRONG;
}

Plate Round::stamp(Save& s) const {
  const int state = now().state;
  const bool mystery = now().way == Way::MYSTERY, hard = glowing() || (mystery && clues_ == CLUES);
  s.next &= ~bitOf(state); s.soon &= ~bitOf(state);
  if (hard) s.soon |= bitOf(state);
  return addPlate(s, state, mystery ? STATES[state].riddle : has(s.second, state), misses_ == 0);   // a riddle ends in its answer
}

int hops(int from, int to) {
  uint64_t seen = bitOf(from);
  for (int n = 0;; n++) {
    if (has(seen, to)) return n;
    const uint64_t more = reach(seen);
    if (more == seen) return 0;
    seen = more;
  }
}

Trip::Trip(uint32_t day, uint32_t seed) : day_(day) {
  if (day) seed = day * 2654435761u;   // neighbouring days, unlike seeds
  const uint64_t ends = ~packBits(N_PACKS - 1);
  uint32_t seen = 0;
  for (int a = 0; a < N_STATES; a++) for (int b = 0; b < N_STATES; b++) {
    if (!has(ends, a) || !has(ends, b)) continue;
    const int far = hops(a, b);   // 0 to and from Alaska and Hawaii
    if (far < MIN_HOPS || far > MAX_HOPS) continue;
    if (roll(seed) % ++seen == 0) { start_ = (uint8_t)a; goal_ = (uint8_t)b; }
  }
  at_ = start_;
}

int Trip::onward(int from) const {
  const int far = hops(from, goal_);
  for (uint64_t set = LANDS[from].touches; far && set; set &= set - 1) {
    const int state = __builtin_ctzll(set);
    if (hops(state, goal_) == far - 1) return state;
  }
  return from;
}

Trip::Tap Trip::tap(const Near* near, int n) {
  int best = -1, off = (zoomed_ ? NEAR_ZOOMED_PX : NEAR_PX) + 1, crowd = 0;
  bool small = false;
  for (int i = 0; i < n; i++) {
    const auto [land, px] = near[i];
    if (!lit(land - 1)) continue;
    if (px < off) { best = land - 1; off = px; }
    if (px <= CROWD_PX) { crowd++; small |= isSmall(land); }
  }
  const bool sure = !off && isSmall(landOf(best));   // right on a small one
  if (crowd > 1 && small && !sure && !zoomed_) { zoomed_ = true; return Tap::ZOOM; }
  if (best < 0) return Tap::NOTHING;
  at_ = (uint8_t)best; crossed_++; zoomed_ = false;
  return over() ? Tap::ARRIVED : Tap::DROVE;
}

Plate Trip::stamp(Save& s) const {
  if (day_) s.trip = day_;
  return addPlate(s, goal_, has(s.second, goal_), false);
}
}  // namespace fifty
