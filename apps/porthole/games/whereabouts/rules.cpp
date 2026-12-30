#include "rules.h"
#include <math.h>
#include <algorithm>
#include <utility>

namespace whereabouts {
namespace {
constexpr float RAD = 0.01745329252f;
constexpr float APART = 12, IN_VIEW = 60;   // degrees between lit countries, and from the middle of the three to each
struct Vec { float x, y, z; };
Vec vec(float lon, float lat) {
  lon *= RAD; lat *= RAD;
  return {cosf(lat) * cosf(lon), cosf(lat) * sinf(lon), sinf(lat)};
}
Vec vec(int place) { return vec(PLACES[place].lon, PLACES[place].lat); }
earth::Earth::Geo middleOf(const Vec& v) { return {atan2f(v.y, v.x) / RAD, atan2f(v.z, hypotf(v.x, v.y)) / RAD}; }
float dot(const Vec& a, const Vec& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

bool inOneView(const Vec& a, const Vec& b, const Vec& c) {
  const Vec v[3] = {a, b, c};
  const Vec mid = {v[0].x + v[1].x + v[2].x, v[0].y + v[1].y + v[2].y, v[0].z + v[1].z + v[2].z};
  const float edge = sqrtf(dot(mid, mid)) * cosf(IN_VIEW * RAD), close = cosf(APART * RAD);
  for (int i = 0; i < 3; i++)
    if (dot(v[i], mid) < edge || dot(v[i], v[(i + 1) % 3]) > close) return false;
  return true;
}

int pick(uint64_t set, uint32_t& seed) {   // one of a set that is not empty
  for (int skip = roll(seed) % count(set); skip; skip--) set &= set - 1;
  return __builtin_ctzll(set);
}
int pickEasy(uint64_t fresh, uint32_t& seed) {   // new places come easy ones first, but not in the same order for everyone
  constexpr int AMONG = 6;
  uint64_t first = 0;
  for (int i = 0; i < AMONG && fresh; i++, fresh &= fresh - 1) first |= fresh & -fresh;
  return pick(first, seed);
}

// Two of a set beside q's place, into three[1] and [2], every pair that may stand there as likely. False: none may.
bool pickTwo(const Question& q, uint64_t from, uint32_t& seed, uint8_t (&three)[3]) {
  Vec at[N_PLACES];
  for (int i = 0; i < N_PLACES; i++) at[i] = vec(i);
  uint32_t seen = 0;
  for (int i = 0; i < N_PLACES; i++) for (int j = i + 1; j < N_PLACES; j++) {
    if (!has(from, i) || !has(from, j) || PLACES[i].twin == j) continue;
    if (q.way == Way::FLAG_ON_MAP && !inOneView(at[q.place], at[i], at[j])) continue;
    if (roll(seed) % ++seen == 0) { three[1] = (uint8_t)i; three[2] = (uint8_t)j; }
  }
  return seen;
}

// Two more flags beside the answer's. On the map all three countries must fit in one view, clear of each other and of the
// flag: false when no two were found that do.
bool choices(Question& q, uint64_t from, uint32_t& seed) {
  from &= ~bitOf(q.place);
  if (PLACES[q.place].twin >= 0) from &= ~bitOf(PLACES[q.place].twin);
  uint8_t three[3] = {q.place};
  for (int tries = 0; tries < 12 && pickTwo(q, from, seed, three); tries++) {
    bool fits = true;
    if (q.way == Way::FLAG_ON_MAP) lookAtAll(three, &fits);
    if (!fits) continue;
    const int turn = roll(seed) % 3;
    for (int i = 0; i < 3; i++) q.choice[(i + turn) % 3] = three[i];
    return true;
  }
  return false;
}
}  // namespace

uint32_t roll(uint32_t& seed) {
  if (!seed) seed = 0x9E3779B9;
  seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
  return seed;
}

// Their middle first, then a little off it, until each stands clear of the flag above, the words below and the edge.
View lookAtAll(const uint8_t (&three)[3], bool* fits) {
  constexpr int INSIDE = 205, FLAG_HALF = 96, FLAG_FOOT = 147, GAP = 28, WORDS_HALF = 130, WORDS_TOP = 392;   // px
  Vec sum = {};
  for (int i : three) { const Vec v = vec(i); sum.x += v.x; sum.y += v.y; sum.z += v.z; }
  const auto [lon, lat] = middleOf(sum);
  View best = {};
  int most = INT32_MIN;
  for (int north = -24; north <= 48; north += 6) for (int east = -48; east <= 48; east += 6) {
    const View v = {{lon + east, std::clamp(lat + north, -78.f, 78.f)}, 1};
    if (-abs(north) - abs(east) <= most) continue;   // no better, even if all fits
    int room = 0;   // under 0: how far the worst of the three is out of place, px
    for (int i : three) {
      const auto s = earth::Earth::spot(v.middle, 1, {(float)PLACES[i].lon, (float)PLACES[i].lat});
      const int edge = INSIDE - (int)hypotf(s.x - 240.f, s.y - 240.f), flag = std::max(abs(s.x - 240) - FLAG_HALF, s.y - FLAG_FOOT) - GAP;
      const int words = std::max(abs(s.x - 240) - WORDS_HALF, WORDS_TOP - s.y);
      room = std::min({room, edge, flag, words, s.front ? 0 : -500});
    }
    const int score = room * 100 - abs(north) - abs(east);
    if (score > most) { most = score; best = v; if (fits) *fits = !room; }
  }
  return best;
}

earth::Earth::Geo between(const Place& a, const Place& b, float t) {
  const Vec u = vec(int(&a - PLACES)), v = vec(int(&b - PLACES));
  const float far = acosf(std::clamp(dot(u, v), -1.f, 1.f)), p = sinf((1 - t) * far), q = sinf(t * far);
  return middleOf({p * u.x + q * v.x, p * u.y + q * v.y, p * u.z + q * v.z});
}
float apart(const earth::Earth::Geo& a, const Place& b) { return acosf(std::clamp(dot(vec(a.lon, a.lat), vec(b.lon, b.lat)), -1.f, 1.f)) / RAD; }
float apart(const Place& a, const Place& b) { return apart(earth::Earth::Geo{(float)a.lon, (float)a.lat}, b); }

Compass toward(float lon, float lat, const Place& to) {
  const float east = remainderf(to.lon - lon, 360) * cosf((lat + to.lat) / 2 * RAD), north = to.lat - lat;
  if (fabsf(east) > fabsf(north)) return east > 0 ? Compass::EAST : Compass::WEST;
  return north > 0 ? Compass::NORTH : Compass::SOUTH;
}

Round::Round(Mode mode, Save& s, uint32_t seed, uint64_t last) {
  const uint64_t all = open(s);
  int n = 0;
  uint64_t left = all;
  auto take = [&](uint64_t set, int upTo, bool easy = false) {
    while (n < STOPS && upTo-- > 0 && (set & left)) {
      const int place = easy ? pickEasy(set & left, seed) : pick(set & left, seed);
      left &= ~bitOf(place);
      q_[n++].place = (uint8_t)place;
    }
  };
  // Due places come first, three at least: those that had to wait then fit in the next round, and a kid who leaves
  // halfway has still answered some, so they never pile up.
  take(s.next, STOPS);
  take(s.soon, 3 - n);
  const int due = n;
  const uint64_t waiting = s.soon & left;
  s.next |= s.soon;   // those asked now too: a round left halfway still owes them
  s.soon = 0;
  take(~s.found, NEW_PLACES, true);
  take(s.found & ~last & ~waiting, STOPS);
  take(~s.found, STOPS, true);   // too few met yet: rather more new ones than the last round's again
  take(s.found & ~waiting, STOPS);
  take(all, STOPS);
  for (int i = STOPS - 1; i > due; i--) {
    const int j = due + roll(seed) % (i + 1 - due);
    std::swap(q_[i].place, q_[j].place);
  }
  ask(mode, all, seed);
}

Round::Round(uint32_t day, uint32_t seed) : day_(day) {
  if (day) seed = day * 2654435761u;   // neighbouring days, unlike seeds
  uint64_t left = packBits(0);         // the pack every passport has open
  for (Question& q : q_) { q.place = (uint8_t)pick(left, seed); left &= ~bitOf(q.place); }
  // Eastward round the globe, so the line never doubles back.
  const int from = PLACES[q_[0].place].lon;
  auto ahead = [&](const Question& q) { return (PLACES[q.place].lon - from + 360) % 360; };
  std::stable_sort(q_ + 1, q_ + STOPS, [&](const Question& a, const Question& b) { return ahead(a) < ahead(b); });
  ask(Mode::TRIP, packBits(0), seed);
}

void Round::ask(Mode mode, uint64_t from, uint32_t& seed) {
  constexpr Way TRIP[STOPS] = {Way::FIND, Way::FLAG_ON_MAP, Way::MYSTERY, Way::FLAG_IN_BAND, Way::FIND};
  for (int i = 0; i < STOPS; i++) {
    q_[i].way = mode == Mode::TRIP ? TRIP[i] : mode == Mode::FIND ? Way::FIND : mode == Mode::MYSTERY ? Way::MYSTERY
              : i % 2 ? Way::FLAG_IN_BAND : Way::FLAG_ON_MAP;
    if (isFlag(q_[i].way) && !choices(q_[i], from, seed)) {   // New Zealand in pack 1: only its twin is near enough
      q_[i].way = Way::FLAG_IN_BAND;
      choices(q_[i], from, seed);
    }
  }
  begin();
}

void Round::begin() {
  clues_ = 1; misses_ = dimmed_ = 0; zoomed_ = centered_ = false;
  hunting_ = over() || now().way != Way::MYSTERY;
}
void Round::goOn(const Save& s) {
  if (day_ && s.tripDay == day_ && s.tripAt < STOPS) { at_ = s.tripAt; begin(); }
}

void Round::next() { if (!over()) { at_++; begin(); } }

uint64_t Round::places() const {
  uint64_t set = 0;
  for (const Question& q : q_) set |= bitOf(q.place);
  return set;
}

int Round::gap(const Near* near, int n) const {
  int px = 255;
  for (int i = 0; i < n; i++) if (near[i].country == PLACES[now().place].map) px = std::min<int>(px, near[i].px);
  return px;
}

bool Round::on(const Near* near, int n) const {   // well inside another place is that place, not one near by
  return gap(near, n) <= (zoomed_ || (under(near, n) && !glowing()) ? NEAR_ZOOMED_PX : NEAR_PX);
}

Verdict Round::tap(const Near* near, int n, float off) {
  if (over() || !hunting_) return Verdict::NOTHING;
  const int crowd = (int)std::count_if(near, near + n, [](const Near& c) { return c.px <= CROWD_PX; });
  const int px = gap(near, n);
  if (px && crowd >= CROWD && !zoomed_ && !(centered_ && on(near, n)) && off <= REGION) { zoomed_ = true; return Verdict::ZOOM; }
  if (on(near, n)) return Verdict::FOUND;
  if (misses_ < 255) misses_++;
  if (misses_ == 1) return Verdict::NUDGE;
  center();
  return misses_ == 2 ? Verdict::TURN : Verdict::GLOW;
}

int under(const Near* near, int n) {
  for (int i = 0; i < n; i++) if (!near[i].px) return near[i].country;
  return 0;
}

int Round::lit(const Near* near, int n) const {
  int best = -1, off = NEAR_PX + 1;
  for (int i = 0; i < n; i++)
    for (int c = 0; c < 3; c++)
      if (near[i].country == PLACES[now().choice[c]].map && near[i].px < off) { best = c; off = near[i].px; }
  return best;
}

Verdict Round::choose(int i) {
  if (over() || i < 0 || i > 2 || dimmed(i)) return Verdict::NOTHING;
  if (now().choice[i] == now().place) return Verdict::FOUND;
  dimmed_ |= 1 << i; misses_++;
  return Verdict::WRONG;
}

Stamp Round::stamp(Save& s) const {
  const int p = now().place, packs = packsOpen(s);
  const bool hard = !isFlag(now().way) && (glowing() || (now().way == Way::MYSTERY && clues_ == CLUES));
  const uint8_t fact = now().way == Way::MYSTERY ? PLACES[p].riddle : has(s.second, p);   // a riddle ends in its answer
  Stamp out = {(uint8_t)p, fact, !has(s.found, p), misses_ == 0, false};
  s.found |= bitOf(p);
  s.second = fact ? s.second & ~bitOf(p) : s.second | bitOf(p);
  if (out.gold) s.gold |= bitOf(p);
  s.next &= ~bitOf(p); s.soon &= ~bitOf(p);
  if (hard) s.soon |= bitOf(p);
  out.openedPack = packsOpen(s) > packs;
  if (day_) { s.tripDay = day_; s.tripAt = (uint8_t)((at_ + 1) % STOPS); if (!s.tripAt) s.trip = day_; }
  return out;
}

void Round::finish(Save& s) const {
  if (s.rounds < 65535) s.rounds++;
}
}  // namespace whereabouts
